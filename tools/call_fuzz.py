#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception

"""Compare the calls a recovered function makes with those of the original.

``func_fuzz.py`` runs callees for real, so swapped arguments stay hidden when
the callee finds nothing to do.  Here every called function with a known
signature is replaced by a recorder: it notes its arguments, returns a random
value and cleans up the stack.  Globals the original reads get random values
too.  The recorded calls, the written RAM and the outputs must agree.

Callees that only one side calls (inlined helpers) run normally instead and
are listed as ``not recorded``.  Pointers into the dead stack compare equal.
Findings need review: uninitialised buffers, registers a signature lists but
the callee ignores, and rounding differences show up as well.
"""

import argparse
from concurrent.futures import ProcessPoolExecutor
import csv
import json
from pathlib import Path
import random
import re
import struct
import sys

try:
    import func_differential as fd
    import func_fuzz as ff
except ImportError:  # imported as tools.call_fuzz
    from . import func_differential as fd
    from . import func_fuzz as ff

DATA_BEGIN = 0x120000       # first address after the code
READ_ROUNDS = 3
RUN_MICROSECONDS = 400000   # random counts can make REP instructions very slow
_STATE = {}


def pick(rng):
    """A small number, a pointer into the arena or any dword.

    No pointers into the game image: the patched entry jumps would read
    differently there."""
    kind = rng.random()
    if kind < 0.45:
        return rng.choice((0, 1, 2, 3, 5, 8, 0x20, 0xff, 0x7fff, 0xffffffff, rng.randrange(0, 512)))
    if kind < 0.85:
        return ff.ARENA + rng.randrange(0, ff.ARENA_SIZE - 0x400) & ~3
    return rng.getrandbits(32) | 0x40000000


class Callee:
    """Arguments and cleanup of one function, from its signature row."""

    def __init__(self, row):
        self.address = int(row['addr'], 16)
        self.name = row['name']
        self.stack_bytes = int(row['stack_bytes'] or '0', 0)
        self.registers, self.stack, self.usable = [], [], True
        offsets = set(range(4, 4 + self.stack_bytes, 4))
        for part in filter(None, row['inputs'].split(',')):
            place, _, kind = part.partition(':')
            match = re.fullmatch(r'\[ESP\+(\w+)\]', place)
            if match:
                offset = int(match.group(1), 0)
                offsets.update((offset, offset + 4) if kind == 'double' else (offset,))
                continue
            if kind == 'double':
                continue        # on the stack, listed under a register
            try:
                fd.register_part(place)
            except ValueError:
                self.usable = False
                return
            self.registers.append(place)
        self.stack = sorted(offsets)
        if self.stack and self.registers == ['EAX', 'EDX', 'EBX', 'ECX'] and self.all_dwords(row):
            self.registers = []     # stack-only function drafted with all registers
        self.outputs = []
        for part in filter(None, row['outputs'].split(',')):
            place, _, kind = part.partition(':')
            if kind in ('double', 'float', 'float10') or place.upper().startswith('ST'):
                self.usable = False
                return
            try:
                fd.register_part(place)
            except ValueError:
                self.usable = False
                return
            self.outputs.append(place)
            if kind == 'uint64_t' and place == 'EAX':
                self.outputs.append('EDX')

    @staticmethod
    def all_dwords(row):
        return row['inputs'].startswith('EAX:uint32_t,EDX:uint32_t,EBX:uint32_t,ECX:uint32_t,')


def read_callees(path):
    with open(path, newline='') as stream:
        callees = [Callee(row) for row in csv.DictReader(stream, delimiter='\t')]
    return {callee.address: callee for callee in callees if callee.usable}


def redirect_target(image, address):
    """The C body a patched function entry jumps to, if any."""
    if image[address] != 0xe9:
        return None
    return (address + 5 + struct.unpack_from('<i', image, address + 1)[0]) & 0xffffffff


def _init(payload, patches, signatures):
    original = fd.load_image(executable=None, payload_path=Path(payload))
    patched, _ = fd.apply_patches(original, [Path(p) for p in patches], ff.GUEST)
    callees = read_callees(signatures)
    aliases = {}
    for address in callees:
        target = redirect_target(patched, address)
        if target is not None and redirect_target(original, address) != target:
            aliases[target] = address
    redirected = {address + i for address in range(DATA_BEGIN) if original[address] != patched[address]
                  for i in range(-4, 5)}
    _STATE.update(original=original, patched=patched, callees=callees, aliases=aliases,
                  redirected=redirected)


class CodeAccess(RuntimeError):
    """A random pointer led into the code; the two images differ there."""


def recorder(tested, skip, seed, calls, reads=None):
    """A setup hook that records and skips calls to all known functions."""
    from unicorn import UC_HOOK_BLOCK, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, x86_const
    callees, aliases = _STATE['callees'], _STATE['aliases']
    reg = {name: getattr(x86_const, 'UC_X86_REG_' + name.upper())
           for name in fd.GENERAL_REGS}

    def value_of(value):
        return 'stack' if ff.STACK - ff.SCRATCH <= value < ff.STACK else value

    def block(cpu, address, _size, _unused):
        address = aliases.get(address, address)
        callee = callees.get(address)
        if callee is None or address == tested or address in skip:
            return
        sp = cpu.reg_read(reg['esp'])
        words = struct.unpack(f'<{(max(callee.stack, default=0) // 4) + 1}I',
                              cpu.mem_read(sp, max(callee.stack, default=0) + 4))
        values = {name: cpu.reg_read(reg[name]) for name in reg}
        arguments = [(place, value_of(fd.get_part(values, place))) for place in callee.registers]
        arguments += [(f'[ESP+{offset}]', value_of(words[offset // 4])) for offset in callee.stack]
        rng = random.Random(f'{seed}:{len(calls)}:{address}')
        calls.append((address, tuple(arguments)))
        if len(calls) > 400:
            raise RuntimeError('too many calls')
        for place in callee.outputs:
            parent, shift, bits = fd.register_part(place)
            mask = ((1 << bits) - 1) << shift
            value = (cpu.reg_read(reg[parent]) & ~mask) | (pick(rng) << shift & mask)
            cpu.reg_write(reg[parent], value)
        cpu.reg_write(reg['esp'], sp + 4 + callee.stack_bytes)
        cpu.reg_write(x86_const.UC_X86_REG_EIP, words[0])

    def read(_cpu, _access, address, size, _value, _unused):
        if DATA_BEGIN <= address < ff.ARENA:
            reads.add((address, size))

    def code_read(_cpu, _access, address, size, _value, _unused):
        if any(byte in _STATE['redirected'] for byte in range(address, address + size)):
            raise CodeAccess('read a patched function entry as data')

    def code_write(_cpu, _access, address, _size, _value, _unused):
        raise CodeAccess(f'wrote to code at 0x{address:x}')

    def setup(cpu):
        cpu.hook_add(UC_HOOK_BLOCK, block)
        cpu.hook_add(UC_HOOK_MEM_READ, code_read, begin=0, end=DATA_BEGIN - 1)
        cpu.hook_add(UC_HOOK_MEM_WRITE, code_write, begin=0, end=DATA_BEGIN - 1)
        if reads is not None:
            cpu.hook_add(UC_HOOK_MEM_READ, read)
    return setup


def random_globals(rng, reads, known):
    """Give every newly read global a random value."""
    for address, size in sorted(reads):
        if any(byte in known for byte in range(address, address + size)):
            continue
        if size > 4 or rng.random() < 0.15:
            continue
        value = pick(rng)
        for i in range(size):
            known[address + i] = value >> (8 * i) & 0xff


def run_side(side, signature, scenario, size, budget, skip, seed, reads=None):
    calls = []
    cpu, regs, writes, _blocks = fd.execute(
        _STATE[side], signature, scenario, ff.GUEST, ff.STACK, ff.SENTINEL, budget, size,
        flat_segments=True, setup=recorder(signature.address, skip, seed, calls, reads),
        timeout=RUN_MICROSECONDS)
    return cpu, regs, writes, calls


def same_low_half(a, b):
    """Only the upper half differs: usually a 16-bit value in a dword."""
    return 'stack' not in (a, b) and (a ^ b) & 0xffff == 0


def compare(signature, left, right):
    """Differences of two run_side results, calls first."""
    names = _STATE['callees']
    for index, (a, b) in enumerate(zip(left[3], right[3])):
        if a[0] != b[0]:
            return [f'call {index}: original {names[a[0]].name}, C {names[b[0]].name}']
        for (place, x), (_place, y) in zip(a[1], b[1]):
            if x != y:
                width = ' (upper half)' if same_low_half(x, y) else ''
                x, y = (v if v == 'stack' else f'0x{v:x}' for v in (x, y))
                return [f'call {index} {names[a[0]].name} {place}: original {x}, C {y}{width}']
    if len(left[3]) != len(right[3]):
        return [f'call count: original {len(left[3])}, C {len(right[3])}']
    diffs = []
    for part in signature.outputs:
        if part == 'ST0':
            continue
        a, b = fd.get_part(left[1], part), fd.get_part(right[1], part)
        if a != b:
            diffs.append(f'{part}: original 0x{a:x}, C 0x{b:x}'
                         + (' (upper half)' if same_low_half(a, b) else ''))
    for begin, end in fd.visible_ranges(fd.merged_ranges(left[2] | right[2]), ff.STACK, ff.SCRATCH):
        if begin >= ff.STACK:
            continue
        a, b = bytes(left[0].mem_read(begin, end - begin)), bytes(right[0].mem_read(begin, end - begin))
        if a != b:
            at = next(i for i in range(len(a)) if a[i] != b[i])
            diffs.append(f'RAM 0x{begin + at:x}: original 0x{a[at]:02x}, C 0x{b[at]:02x}')
            break
    return diffs


def _run(job):
    address, cases, seed, budget, signatures, functions = job
    if redirect_target(_STATE['patched'], address) in (None, redirect_target(_STATE['original'], address)):
        return address, 'unlinked', '', 0, 0
    try:
        signature = fd.read_signature(signatures, address)
        size = fd.read_function_extent(functions, address)
    except ValueError as error:
        return address, 'error', str(error), 0, 0
    rng = random.Random(seed ^ address)
    nargs = signature.stack_args_bytes // 4
    skip, finding, ran, calls_seen, failed = set(), '', 0, set(), 0
    reason = ''
    for index in range(cases):
        arena = ff._arena(rng)
        regs = {name: pick(rng) for name in fd.INITIAL_REGS}
        regs['fpu_control'] = 0x127f
        args = [pick(rng) for _ in range(nargs)]
        known, left = {}, None
        case_seed = f'{seed}:{address}:{index}'
        for round_ in range(READ_ROUNDS + 1):
            reads = set() if round_ < READ_ROUNDS else None
            memory = [(ff.ARENA, arena)] + [(a, bytes([v])) for a, v in known.items()]
            scenario = (f'case{index}', regs, args, memory)
            try:
                left = run_side('original', signature, scenario, size, budget, skip, case_seed, reads)
            except (RuntimeError, ValueError) as error:
                reason = str(error)
                break
            good, before = scenario, len(known)
            if reads is not None:
                random_globals(rng, reads, known)
                if len(known) == before:
                    break
        if left is None:
            continue
        for _attempt in range(6):
            try:
                left = run_side('original', signature, good, size, budget, skip, case_seed)
            except (RuntimeError, ValueError) as error:
                reason = str(error)
                left = None
                break
            try:
                right = run_side('patched', signature, good, size, budget * 2, skip, case_seed)
            except (RuntimeError, ValueError) as error:
                if 'function entry as data' in str(error) or 'wrote to code' in str(error):
                    reason, left = str(error), None
                    break
                right = None
                diffs = [f'C run: {error}']
                break
            one_sided = {c[0] for c in left[3]} ^ {c[0] for c in right[3]}
            if not one_sided:
                diffs = compare(signature, left, right)
                break
            skip |= one_sided
        else:
            continue
        if left is None:
            continue
        ran += 1
        calls_seen |= {c[0] for c in left[3]}
        if diffs:
            failed += 1
            finding = finding or f'case {index}: ' + ' | '.join(diffs)
            if failed >= 3:
                break
    if skip:
        finding += ' [not recorded: ' + ', '.join(_STATE['callees'][a].name for a in sorted(skip)) + ']'
    if not ran:
        finding = reason
    status = ('WIDTH' if finding.count('(upper half)') == finding.count('original ') > 0 else 'DIFF') \
        if failed else 'PASS' if ran else 'weak'
    return address, status, finding.strip(), ran, len(calls_seen)


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--payload', required=True)
    parser.add_argument('--patch', action='append', required=True)
    parser.add_argument('--addresses', required=True, help='file with one hex address per line')
    parser.add_argument('--cases', type=int, default=8)
    parser.add_argument('--seed', type=int, default=1)
    parser.add_argument('--budget', type=int, default=20000)
    parser.add_argument('--jobs', type=int, default=8)
    parser.add_argument('--output', required=True, help='TSV: address, status, cases, callees, finding')
    parser.add_argument('--signatures', default=str(fd.ROOT / 'decomp/symbols/signatures.tsv'))
    parser.add_argument('--functions', default=str(fd.ROOT / 'decomp/symbols/functions.tsv'))
    args = parser.parse_args()
    addresses = [int(line.split()[0], 0) for line in open(args.addresses) if line.strip()]
    jobs = [(a, args.cases, args.seed, args.budget, args.signatures, args.functions)
            for a in addresses]
    counts = {}
    with ProcessPoolExecutor(args.jobs, initializer=_init,
                             initargs=(args.payload, args.patch, args.signatures)) as pool, \
            open(args.output, 'w') as out:
        for address, status, detail, ran, called in pool.map(_run, jobs):
            counts[status] = counts.get(status, 0) + 1
            out.write(f'0x{address:08x}\t{status}\t{ran}\t{called}\t{detail}\n')
            out.flush()
    print(json.dumps(counts))
    return 0


if __name__ == '__main__':
    sys.exit(main())
