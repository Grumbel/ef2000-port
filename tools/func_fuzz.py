#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception

"""Randomised original-vs-patched differential runner over many functions.

``func_differential.py`` needs a hand-written spec per function.  This tool
generates seeded random register/stack-argument/memory scenarios instead:
register inputs are small integers, pointers into a pseudo-random data arena,
pointers into the real initialised game image, or arbitrary dwords.  Every
scenario runs the original and the patched image; scenarios in which the
original faults or exceeds the budget are skipped, and a function counts as
checked when at least ``--min-cases`` scenarios ran to completion.  Any
difference in the reviewed output/preserved registers, ESP cleanup or written
RAM (outside dead stack scratch) is a failure.

Like func_differential this is an ABI/RAM oracle, not a proof.
"""

import argparse
import csv
import json
import math
from pathlib import Path
import random
import struct
import sys
from concurrent.futures import ProcessPoolExecutor

try:
    import func_differential as fd
except ImportError:  # imported as tools.func_fuzz
    from . import func_differential as fd

ARENA = 0x2000000
ARENA_SIZE = 0x20000
GUEST = 0x4000000
STACK = GUEST - 0x1000
SENTINEL = GUEST - 0x2000
SCRATCH = 0x10000

# The game runs with 53-bit x87 precision, round to nearest.
FPU_CONTROL = 0x127f
# Cells that hold a stack pointer, which differs between two compilers.
STACK_POINTER_CELLS = {0x159064}

_STATE = {}


def _double(rng):
    kind = rng.random()
    if kind < 0.25:
        return float(rng.choice((0, 1, -1, 2, -2, 0.5, 10, 100, 90, 180, 360)))
    if kind < 0.6:
        return rng.uniform(-3.2, 3.2)
    return rng.uniform(-1, 1) * 10.0 ** rng.randrange(0, 5)


def _double_arena(rng):
    """An arena of plausible doubles, with a few pointers between them."""
    data = bytearray()
    while len(data) < ARENA_SIZE:
        if rng.random() < 0.1:
            data += (ARENA + rng.randrange(0, ARENA_SIZE - 0x400) & ~7).to_bytes(4, 'little') * 2
        else:
            data += struct.pack('<d', _double(rng))
    return bytes(data)


def _extended(value):
    """The 80-bit x87 image of a finite double."""
    mantissa, exponent = math.frexp(abs(value))
    sign = 0x8000 if math.copysign(1.0, value) < 0 else 0
    if not mantissa:
        return struct.pack('<QH', 0, sign)
    return struct.pack('<QH', int(mantissa * (1 << 64)), sign | (exponent + 16382))


def _input_types(path, address):
    with open(path, newline='') as stream:
        for row in csv.DictReader(stream, delimiter='\t'):
            if int(row['addr'], 0) == address:
                return dict(item.split(':', 1) for item in row['inputs'].split(',') if ':' in item)
    return {}


def _pick(rng, image_size):
    kind = rng.random()
    if kind < 0.30:
        return rng.choice((0, 1, 2, 3, 4, 5, 7, 8, 0x10, 0x20, 0xff, 0x100, 0x7fff, 0xffff,
                           0xffffffff, 0x80000000, rng.randrange(0, 512)))
    if kind < 0.65:
        return ARENA + rng.randrange(0, ARENA_SIZE - 0x400) & ~3
    if kind < 0.80:
        return rng.randrange(0x100000, min(image_size, 0x300000)) & ~3
    return rng.getrandbits(32)


def _arena(rng):
    data = bytearray(ARENA_SIZE)
    for i in range(0, ARENA_SIZE, 4):
        kind = rng.random()
        if kind < 0.5:
            value = rng.randrange(0, 256)
        elif kind < 0.7:
            value = ARENA + rng.randrange(0, ARENA_SIZE - 0x400) & ~3
        else:
            value = rng.getrandbits(32)
        data[i:i + 4] = value.to_bytes(4, 'little')
    return bytes(data)


def _init(executable, payload, patches):
    original = fd.load_image(executable=Path(executable) if executable else None,
                             payload_path=Path(payload) if payload else None)
    patched, _ = fd.apply_patches(original, [Path(p) for p in patches], GUEST)
    _STATE.update(original=original, patched=patched)


def _run(job):
    address, cases, seed, min_cases, budget, signatures, functions = job
    original, patched = _STATE['original'], _STATE['patched']
    try:
        signature = fd.read_signature(signatures, address)
        size = fd.read_function_extent(functions, address)
    except ValueError as error:
        return address, 'error', str(error), 0, 0
    rng = random.Random(seed ^ address)
    nargs = signature.stack_args_bytes // 4
    types = _input_types(signatures, address)
    x87_inputs = [name for name in ('ST1', 'ST0') if name in types]
    low_words = [i for i in range(nargs) if types.get(f'[ESP+{4 * i + 4}]') == 'double_lo']
    floating = bool(x87_inputs or low_words or 'ST0' in signature.outputs)
    ran = skipped = 0
    fails = []
    soft = []
    for index in range(cases):
        # Random bits are rarely sensible doubles; use plausible ones in most cases.
        plausible = floating and index % 4 != 3
        arena = _double_arena(rng) if plausible else _arena(rng)
        regs = {name: _pick(rng, len(original)) for name in fd.INITIAL_REGS}
        args = [_pick(rng, len(original)) for _ in range(nargs)]
        regs['fpu_control'] = FPU_CONTROL
        if plausible:
            for name in fd.INITIAL_REGS:
                if name.upper() in types and ARENA <= regs[name] < ARENA + ARENA_SIZE:
                    regs[name] &= ~7
            for slot in low_words:
                args[slot:slot + 2] = struct.unpack('<II', struct.pack('<d', _double(rng)))
        if x87_inputs:
            regs['x87_input'] = b''.join(_extended(_double(rng)) for _ in x87_inputs)
        scenario = (f'fuzz{index}', regs, args, [(ARENA, arena)])
        try:
            fd.execute(original, signature, scenario, GUEST, STACK, SENTINEL, budget, size,
                       flat_segments=True)
        except (RuntimeError, ValueError, ImportError) as error:
            if 'x87' in str(error):
                return address, 'error', str(error), 0, 0
            skipped += 1
            continue
        try:
            diffs, _blocks, _written = fd.compare_case(
                original, patched, signature, scenario, GUEST, STACK, SENTINEL,
                SCRATCH, budget, size, dead_arg_bytes=signature.stack_bytes,
                flat_segments=True,  # without descriptors 'pop gs' turns the stack 16-bit
                ignored_cells=STACK_POINTER_CELLS)
        except RuntimeError as error:
            diffs = [f'patched: {error}']
        ran += 1
        diffs = [d for d in diffs if not (d.startswith('ESP cleanup') and
                 len(set(d.rsplit('got ', 1)[1].split('/'))) == 1)]
        hard = [d for d in diffs if d.startswith(('guest RAM', 'ESP', 'patched:')) or
                (d.split(':')[0].lower() in {x.lower() for x in signature.outputs})]
        if hard:
            fails.append((index, hard))
            if len(fails) >= 3:
                break
        elif diffs:
            soft.append((index, diffs))
    if fails:
        return address, 'FAIL', '; '.join(f'{i}: {" | ".join(d)}' for i, d in fails), ran, skipped
    if soft and ran >= min_cases:
        return address, 'SOFT', '; '.join(f'{i}: {" | ".join(d)}' for i, d in soft[:2]), ran, skipped
    if ran < min_cases:
        return address, 'weak', f'only {ran} completed cases', ran, skipped
    return address, 'PASS', '', ran, skipped


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    payload = parser.add_mutually_exclusive_group(required=True)
    payload.add_argument('--executable')
    payload.add_argument('--payload')
    parser.add_argument('--patch', action='append', required=True)
    parser.add_argument('--addresses', required=True,
                        help='file with one hex address per line')
    parser.add_argument('--cases', type=int, default=40)
    parser.add_argument('--min-cases', type=int, default=3)
    parser.add_argument('--seed', type=int, default=1)
    parser.add_argument('--budget', type=int, default=20000)
    parser.add_argument('--jobs', type=int, default=8)
    parser.add_argument('--output', required=True, help='TSV: addr status ran skipped detail')
    parser.add_argument('--signatures', default=str(fd.ROOT / 'decomp/symbols/signatures.tsv'))
    parser.add_argument('--functions', default=str(fd.ROOT / 'decomp/symbols/functions.tsv'))
    args = parser.parse_args()
    addresses = [int(line.split()[0], 0) for line in open(args.addresses) if line.strip()]
    jobs = [(a, args.cases, args.seed, args.min_cases, args.budget,
             args.signatures, args.functions) for a in addresses]
    counts = {}
    with ProcessPoolExecutor(args.jobs, initializer=_init,
                             initargs=(args.executable, args.payload, args.patch)) as pool, \
            open(args.output, 'w') as out:
        for address, status, detail, ran, skipped in pool.map(_run, jobs, chunksize=4):
            counts[status] = counts.get(status, 0) + 1
            out.write(f'0x{address:08x}\t{status}\t{ran}\t{skipped}\t{detail}\n')
            out.flush()
    print(json.dumps(counts))
    return 0


if __name__ == '__main__':
    sys.exit(main())
