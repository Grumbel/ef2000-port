#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception

"""Isolated original-vs-in-place-patched EF2000 function differential runner.

This is an ABI/RAM-state oracle, not proof of full-game equivalence. It runs
one bounded call in each fresh flat Unicorn guest. Functions depending on
DOS services, custom segment descriptors, interrupt delivery or x87 ST0
need their own platform/stub support before use.
"""

import argparse
import dataclasses
import csv
import functools
from dataclasses import dataclass
from pathlib import Path
import re
import struct

try:
    from .efpatch import apply_patches, decode as decode_patch
    from .highscores_differential import load_image
    from .call_capture import load as load_capture
except ImportError:
    from efpatch import apply_patches, decode as decode_patch
    from highscores_differential import load_image
    from call_capture import load as load_capture


ROOT = Path(__file__).resolve().parent.parent
GENERAL_REGS = ('eax', 'ebx', 'ecx', 'edx', 'esi', 'edi', 'ebp', 'esp')
INITIAL_REGS = {
    'eax': 0x10203040, 'ebx': 0x21324354, 'ecx': 0x32435465,
    'edx': 0x43546576, 'esi': 0x54657687, 'edi': 0x65768798,
    'ebp': 0x768798a9,
}


def number(value, label):
    if type(value) is int:
        result = value
    elif isinstance(value, str):
        result = int(value, 0)
    else:
        raise ValueError(f'{label} must be an integer or 0x-prefixed string')
    if not 0 <= result <= 0xffffffff:
        raise ValueError(f'{label} is outside 32-bit range')
    return result


def register_part(part):
    """Return the parent GPR, shift and width of a reviewed ABI operand."""
    raw = part.lower()
    if raw == 'fpcw':
        return raw, 0, 16
    if raw == 'fpsw':
        # Exception, stack-fault and summary bits only; condition codes and
        # TOP are not part of any recorded contract.
        return raw, 0, 8
    if raw in GENERAL_REGS:
        return raw, 0, 32
    aliases = {'al': ('eax', 0, 8), 'ah': ('eax', 8, 8),
               'bl': ('ebx', 0, 8), 'bh': ('ebx', 8, 8),
               'cl': ('ecx', 0, 8), 'ch': ('ecx', 8, 8),
               'dl': ('edx', 0, 8), 'dh': ('edx', 8, 8),
               'ax': ('eax', 0, 16), 'bx': ('ebx', 0, 16),
               'cx': ('ecx', 0, 16), 'dx': ('edx', 0, 16),
               'si': ('esi', 0, 16), 'di': ('edi', 0, 16),
               'bp': ('ebp', 0, 16)}
    if raw not in aliases:
        raise ValueError(f'unsupported ABI register {part!r} (x87 not yet supported)')
    return aliases[raw]


def get_part(regs, part):
    parent, shift, bits = register_part(part)
    return (regs[parent] >> shift) & ((1 << bits) - 1)


@dataclass(frozen=True)
class Signature:
    address: int
    name: str
    outputs: tuple
    preserved: tuple
    stack_bytes: int
    stack_args_bytes: int | None = None

    def __post_init__(self):
        if self.stack_args_bytes is None:
            object.__setattr__(self, 'stack_args_bytes', self.stack_bytes)


@functools.lru_cache(maxsize=8)
def rows_by_address(path, _modified):
    """All TSV rows by address; _MODIFIED only keys the cache."""
    rows = {}
    with Path(path).open(newline='') as stream:
        for row in csv.DictReader(stream, delimiter='\t'):
            rows.setdefault(number(row['addr'], 'address'), []).append(row)
    return rows


def rows_at(path, address):
    return rows_by_address(str(path), Path(path).stat().st_mtime_ns).get(address, [])


def read_signature(path, address):
    rows = rows_at(path, address)
    if len(rows) != 1:
        raise ValueError(f'expected one confirmed signature at 0x{address:x}; got {len(rows)}')
    row = rows[0]
    # A ``:double`` output is returned in x87 ST0 (not in the named GPR); compare
    # ST0 instead of the incidental GPR.
    outputs = tuple('ST0' if x.partition(':')[2] == 'double' else x.split(':', 1)[0]
                    for x in row['outputs'].split(',') if x)
    preserved = tuple(x for x in row['preserved'].split(',') if x)
    if row['outputs'].split(',')[0] == 'EAX:uint64_t':
        outputs += ('EDX',)
    for register in outputs + preserved:
        if register != 'ST0':
            register_part(register)
    stack_bytes = number(row['stack_bytes'], 'stack cleanup')
    if stack_bytes % 4 or stack_bytes > 256:
        raise ValueError('unsupported stack cleanup (expected at most 64 dwords)')
    stack_offsets = [int(offset, 0) for offset in re.findall(
        r'\[ESP\+([^]]+)\]:', row['inputs'])]
    stack_args_bytes = max((offset for offset in (offset - 4 + 4
                                                  for offset in stack_offsets)),
                           default=stack_bytes)
    if stack_args_bytes % 4 or stack_args_bytes > 256:
        raise ValueError('unsupported stack argument size (expected at most 64 dwords)')
    return Signature(address, row['name'], outputs, preserved, stack_bytes,
                     stack_args_bytes)


def read_function_extent(path, address):
    rows = rows_at(path, address)
    if len(rows) != 1:
        raise ValueError(f'expected one tracked function at 0x{address:x}')
    row = rows[0]
    if row['sig_status'] != 'confirmed' or row['state'] not in ('compiles', 'spliced', 'verified'):
        raise ValueError('differential execution requires confirmed ABI and compiled function state')
    return number(row['size'], 'function size')


def validate_spec(spec, signature, image_size, default_guest_size=0x4000000):
    if number(spec['address'], 'spec address') != signature.address:
        raise ValueError('test spec and confirmed signature addresses differ')
    guest_size = number(spec.get('guest_size', default_guest_size), 'guest size')
    stack = number(spec.get('stack_top', guest_size - 0x1000), 'stack top')
    sentinel = number(spec.get('return_sentinel', guest_size - 0x2000), 'sentinel')
    scratch = number(spec.get('stack_scratch_bytes', 0x10000), 'scratch size')
    budget = number(spec.get('max_instructions', 20000), 'instruction limit')
    function_size = number(spec['function_size'], 'function size')
    if (guest_size % 0x1000 or guest_size < image_size + 0x3000 or
            stack < scratch + 0x100 or
            stack + 4 + max(signature.stack_bytes, signature.stack_args_bytes) > guest_size or
            sentinel >= guest_size or sentinel == signature.address or budget == 0 or
            not 0 < function_size <= 0x10000 or
            signature.address + function_size > image_size):
        raise ValueError('invalid guest memory, stack, sentinel or instruction budget')
    # The live x87 control word of the game (0x127f: 53-bit precision, round
    # to nearest) when the spec gives one; Unicorn otherwise starts at 0x37f.
    default_fpu_control = spec.get('fpu_control')
    cases = spec.get('cases')
    if not isinstance(cases, list) or not cases:
        raise ValueError('spec must contain at least one case')
    validated = []
    for case in cases:
        name = case.get('name', '')
        if not isinstance(name, str) or not name:
            raise ValueError('case needs a name')
        registers = {}
        for key, value in case.get('registers', {}).items():
            if key not in INITIAL_REGS:
                raise ValueError(f'case {name}: only full input GPRs are supported: {key}')
            registers[key] = number(value, key)
        fpu_control = case.get('fpu_control', default_fpu_control)
        if fpu_control is not None:
            fpu_control = number(fpu_control, 'fpu control word')
            if fpu_control >= 0x10000:
                raise ValueError(f'case {name}: invalid fpu control word')
            registers['fpu_control'] = fpu_control
        if 'x87_input' in case:
            value = bytes.fromhex(case['x87_input'])
            if not 0 < len(value) <= 80 or len(value) % 10 or sentinel + 6 + len(value) > guest_size:
                raise ValueError(f'case {name}: invalid sequence of 80-bit x87 inputs')
            registers['x87_input'] = value
        if 'port_reads' in case:
            reads = [(number(item['port'], 'I/O port'), number(item['value'], 'port byte'))
                     for item in case['port_reads']]
            if any(port >= 0x10000 or value >= 0x100 for port, value in reads):
                raise ValueError(f'case {name}: invalid byte port read')
            registers['port_reads'] = reads
        args = [number(item, 'stack argument') for item in case.get('stack_args', [])]
        if len(args) != signature.stack_args_bytes // 4:
            raise ValueError(f'case {name}: expected {signature.stack_args_bytes // 4} stack arguments')
        memory = []
        for item in case.get('memory', []):
            address = number(item['address'], 'memory address')
            data = bytes.fromhex(item['hex'])
            if not data or address >= guest_size or len(data) > guest_size - address:
                raise ValueError(f'case {name}: invalid memory initialization range')
            if address < stack + 4 + 4 * len(args) and address + len(data) > stack - scratch:
                raise ValueError(f'case {name}: memory initialization overlaps scratch/call frame')
            memory.append((address, data))
        ranges = sorted((address, address + len(data)) for address, data in memory)
        if any(a[1] > b[0] for a, b in zip(ranges, ranges[1:])):
            raise ValueError(f'case {name}: overlapping memory initialization')
        feed = case.get('read_feed')
        if feed is None:
            validated.append((name, registers, args, memory))
            continue
        # A byte that an interrupt handler would fill: whenever the code
        # reads it while it is zero, the next queued value is stored first.
        feed_address = number(feed['address'], 'read feed address')
        feed_values = tuple(number(item, 'read feed value') for item in feed['values'])
        if feed_address >= guest_size or not all(0 < value < 0x100 for value in feed_values):
            raise ValueError(f'case {name}: invalid read feed')
        validated.append((name, registers, args, memory, (feed_address, feed_values)))
    return guest_size, stack, sentinel, scratch, budget, function_size, validated


def merged_ranges(ranges):
    """Combine all runtime-written byte intervals without reading whole RAM."""
    result = []
    for begin, end in sorted(ranges):
        if result and begin <= result[-1][1]:
            result[-1] = (result[-1][0], max(end, result[-1][1]))
        else:
            result.append((begin, end))
    return result


def visible_ranges(writes, stack, scratch):
    """Exclude only dead callee scratch below the caller's original ESP.

    The return address and stack arguments, at/above original ESP, remain
    checked. This exclusion follows §2.2 and does not hide guest globals.
    """
    floor = stack - scratch
    visible = []
    for begin, end in writes:
        if begin < floor:
            visible.append((begin, min(end, floor)))
        if end > stack:
            visible.append((max(begin, stack), end))
    return merged_ranges((a, b) for a, b in visible if a < b)


def read_x87_state(cpu, sentinel, stack):
    # FNSAVE stores 80-bit registers along with status, tags and control.
    # Restrict the comparison to live stack entries and architectural state.
    state_address = stack - 108
    store = b'\xdd\x35' + struct.pack('<I', state_address)
    cpu.mem_write(sentinel, store)
    cpu.emu_start(sentinel, sentinel + len(store), count=1)
    frame = bytes(cpu.mem_read(state_address, 108))
    control, status, tags = struct.unpack_from('<HxxHxxH', frame)
    top = (status >> 11) & 7
    values = tuple(frame[28 + 10 * i:38 + 10 * i] for i in range(8)
                   if (tags >> (2 * ((i + top) & 7))) & 3 != 3)
    return control, status, tags, values


def execute(image, signature, scenario, memory_size, stack, sentinel, budget,
            function_size, flat_segments=False, interrupt_stubs=None, compare_x87_stack=False,
            setup=None, timeout=0):
    """Run one scenario. SETUP(cpu) may install further hooks before the run;
    TIMEOUT limits it to that many microseconds (0: no limit)."""
    # Deferred so pure unit tests do not require Python Unicorn installed.
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_MEM_WRITE, UC_HOOK_MEM_READ, UC_HOOK_BLOCK
    from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_EFLAGS
    from unicorn import x86_const

    name, inputs, args, memory = scenario[:4]
    feed = scenario[4] if len(scenario) > 4 else None
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0, memory_size)
    cpu.mem_write(0, image)
    for address, data in memory:
        cpu.mem_write(address, data)
    cpu.mem_write(stack, struct.pack('<' + 'I' * (len(args) + 1), sentinel, *args))
    registers = dict(INITIAL_REGS, **{key: value for key, value in inputs.items()
                                      if key in INITIAL_REGS})
    registers['esp'] = stack
    for reg, value in registers.items():
        cpu.reg_write(getattr(x86_const, 'UC_X86_REG_' + reg.upper()), value)
    cpu.reg_write(UC_X86_REG_EFLAGS, inputs.get('eflags', 0x202))
    if 'fpu_control' in inputs:
        cpu.reg_write(x86_const.UC_X86_REG_FPCW, inputs['fpu_control'])

    if flat_segments:
        # Separate from guest RAM and stack; descriptors are setup, not payload.
        gdt = 0x10000000
        cpu.mem_map(gdt, 0x1000)
        cpu.mem_write(gdt, bytes(8) + struct.pack('<QQ',
                      0x00cf9b000000ffff, 0x00cf93000000ffff))
        cpu.reg_write(x86_const.UC_X86_REG_GDTR, (0, gdt, 23, 0))
        for segment in ('DS', 'ES', 'SS'):
            cpu.reg_write(getattr(x86_const, 'UC_X86_REG_' + segment), 16)

    x87_input = inputs.get('x87_input')
    if x87_input is not None:
        # Load the supplied values from bottom to top using FLD m80real.
        cpu.mem_write(sentinel + 6, x87_input)
        for offset in range(0, len(x87_input), 10):
            operand = sentinel + 6 + offset
            cpu.mem_write(sentinel, b'\xdb\x2d' + struct.pack('<I', operand))
            cpu.ctl_remove_cache(sentinel, sentinel + 6)
            cpu.emu_start(sentinel, sentinel + 6, count=1)

    # RAM comparison needs the union of touched ranges. Palette fades
    # rewrite the same buffers each frame. Keep I/O events ordered below.
    writes = set()
    blocks = set()

    def write_hook(uc, access, address, size, value, unused):
        if size <= 0 or address + size > memory_size:
            raise RuntimeError(f'{name}: out-of-model guest write 0x{address:x}+{size}')
        writes.add((address, address + size))
        if len(writes) > 100000:
            raise RuntimeError(f'{name}: exceeded 100,000 distinct memory write ranges')

    def block_hook(uc, address, size, unused):
        if signature.address <= address < signature.address + function_size:
            blocks.add(address)

    if interrupt_stubs:
        from unicorn import UC_HOOK_INTR

        def interrupt_hook(uc, vector, unused):
            target = interrupt_stubs.get(vector)
            if target is None:
                raise RuntimeError(f'{name}: unexpected interrupt 0x{vector:x}')
            sp = uc.reg_read(x86_const.UC_X86_REG_ESP) - 4
            uc.mem_write(sp, struct.pack('<I', uc.reg_read(UC_X86_REG_EIP)))
            uc.reg_write(x86_const.UC_X86_REG_ESP, sp)
            uc.reg_write(UC_X86_REG_EIP, target)

        cpu.hook_add(UC_HOOK_INTR, interrupt_hook)
    cpu.hook_add(UC_HOOK_MEM_WRITE, write_hook)
    cpu.hook_add(UC_HOOK_BLOCK, block_hook)
    if feed is not None:
        feed_address, pending = feed[0], list(feed[1])

        def feed_hook(uc, access, address, size, value, unused):
            if pending and uc.mem_read(feed_address, 1)[0] == 0:
                uc.mem_write(feed_address, bytes([pending.pop(0)]))
                writes.add((feed_address, feed_address + 1))

        cpu.hook_add(UC_HOOK_MEM_READ, feed_hook, begin=feed_address, end=feed_address)
    if 'port_reads' in inputs:
        from collections import deque
        from unicorn import UC_HOOK_INSN
        from unicorn.x86_const import UC_X86_INS_IN

        pending_reads = deque(inputs['port_reads'])

        def port_read(uc, port, size, unused):
            if not pending_reads or pending_reads[0][0] != port or size != 1:
                raise RuntimeError(f'{name}: unexpected {size}-byte read from port 0x{port:x}')
            return pending_reads.popleft()[1]

        cpu.hook_add(UC_HOOK_INSN, port_read, None, 1, 0, UC_X86_INS_IN)
    from unicorn import UC_HOOK_INSN as _UC_HOOK_INSN
    from unicorn.x86_const import UC_X86_INS_OUT
    port_writes = []

    def port_write(uc, port, size, value, unused):
        # With the interrupt flag: device sequences break if a handler runs inside.
        port_writes.append((port, size, value & ((1 << (8 * size)) - 1),
                            uc.reg_read(UC_X86_REG_EFLAGS) >> 9 & 1))

    cpu.hook_add(_UC_HOOK_INSN, port_write, None, 1, 0, UC_X86_INS_OUT)
    if setup is not None:
        setup(cpu)
    try:
        cpu.emu_start(signature.address, sentinel, timeout, budget)
    except Exception as error:
        ip = cpu.reg_read(UC_X86_REG_EIP)
        raise RuntimeError(f'{name}: guest fault at 0x{ip:x}: {error}') from error
    ip = cpu.reg_read(UC_X86_REG_EIP)
    if ip != sentinel:
        raise RuntimeError(f'{name}: instruction budget {budget} exceeded (ip=0x{ip:x})')
    if 'port_reads' in inputs and pending_reads:
        raise RuntimeError(f'{name}: {len(pending_reads)} expected port reads were not consumed')
    regs = {reg: cpu.reg_read(getattr(x86_const, 'UC_X86_REG_' + reg.upper()))
            for reg in GENERAL_REGS}
    regs['eflags'] = cpu.reg_read(UC_X86_REG_EFLAGS)
    regs['port_writes'] = port_writes
    if 'FPCW' in signature.outputs:
        regs['fpcw'] = cpu.reg_read(x86_const.UC_X86_REG_FPCW)
    if 'FPSW' in signature.outputs:
        regs['fpsw'] = cpu.reg_read(x86_const.UC_X86_REG_FPSW)
    if compare_x87_stack:
        regs['x87_state'] = read_x87_state(cpu, sentinel, regs['esp'])
    elif 'ST0' in signature.outputs:
        # Read ST0 through a store because Unicorn's register read drops the
        # exponent. Keep all 80 bits when the fixture provides an x87 input.
        if x87_input is None:
            store, width = b'\xdd\x5c\x24\xf8', 8
        else:
            store, width = b'\xdb\x7c\x24\xf6', 10
        cpu.mem_write(sentinel, store)
        try:
            cpu.emu_start(sentinel, sentinel + len(store), count=1)
            regs['st0'] = bytes(cpu.mem_read(regs['esp'] - width, width))
        except Exception:
            regs['st0'] = None
    return cpu, regs, writes, blocks


def compare_dead_stack_string(left, right, slot, stack, scratch):
    """Compare the expired frame's string without comparing its address."""
    strings = []
    for cpu in (left, right):
        pointer, = struct.unpack('<I', cpu.mem_read(slot, 4))
        if not stack - scratch <= pointer < stack:
            return f'guest RAM 0x{slot:x}: pointer 0x{pointer:x} outside dead stack'
        content = bytes(cpu.mem_read(pointer, stack - pointer))
        terminator = content.find(b'\0')
        if terminator < 0:
            return f'guest RAM 0x{slot:x}: unterminated dead stack string'
        strings.append(content[:terminator])
    if strings[0] != strings[1]:
        return f'guest RAM 0x{slot:x}: dead stack strings differ'
    return None


def compare_case(original, patched, signature, scenario, guest_size, stack,
                 sentinel, scratch, budget, function_size, flags_mask=0,
                 patched_scenario=None, flat_segments=False, dead_arg_bytes=0,
                 dead_stack_string=None, interrupt_stubs=None, compare_x87_stack=False,
                 ignored_cells=()):
    name = scenario[0]
    left, left_regs, left_writes, blocks = execute(
        original, signature, scenario, guest_size, stack, sentinel, budget, function_size, flat_segments, interrupt_stubs, compare_x87_stack)
    right, right_regs, right_writes, _ = execute(
        patched, signature, patched_scenario or scenario, guest_size, stack,
        sentinel, budget, function_size, flat_segments, interrupt_stubs, compare_x87_stack)
    diffs = []
    if interrupt_stubs and flat_segments:
        from unicorn.x86_const import UC_X86_REG_ES
        if left.reg_read(UC_X86_REG_ES) != right.reg_read(UC_X86_REG_ES):
            diffs.append('ES differs after interrupt stub')
    expected_sp = stack + 4 + signature.stack_bytes
    if left_regs['esp'] != expected_sp or right_regs['esp'] != expected_sp:
        diffs.append(f'ESP cleanup expected 0x{expected_sp:x}, got '
                     f'0x{left_regs["esp"]:x}/0x{right_regs["esp"]:x}')
    if compare_x87_stack and left_regs['x87_state'] != right_regs['x87_state']:
        diffs.append('x87 control, status, tags or live register stack differ')
    for part in dict.fromkeys(signature.outputs + signature.preserved):
        if part == 'ST0':
            if left_regs.get('st0') != right_regs.get('st0'):
                diffs.append(f'ST0: original {left_regs.get("st0")}, patched {right_regs.get("st0")}')
            continue
        a, b = get_part(left_regs, part), get_part(right_regs, part)
        if a != b:
            diffs.append(f'{part}: original 0x{a:x}, patched 0x{b:x}')
    if left_regs['port_writes'] != right_regs['port_writes']:
        diffs.append(f'port writes: original {left_regs["port_writes"]}, patched {right_regs["port_writes"]}')
    if flags_mask and ((left_regs['eflags'] ^ right_regs['eflags']) & flags_mask):
        diffs.append(f'EFLAGS differ under mask 0x{flags_mask:x}')
    outside_stack = visible_ranges(merged_ranges(left_writes | right_writes), stack, scratch)
    if dead_arg_bytes:
        # The reviewed prefix belongs to the callee and is discarded by RET n.
        dead_begin, dead_end = stack + 4, stack + 4 + dead_arg_bytes
        outside_stack = [(a, b) for begin, end in outside_stack
                         for a, b in ((begin, min(end, dead_begin)),
                                      (max(begin, dead_end), end)) if a < b]
    for cell in ignored_cells:
        outside_stack = [(a, b) for begin, end in outside_stack
                         for a, b in ((begin, min(end, cell)),
                                      (max(begin, cell + 4), end)) if a < b]
    if dead_stack_string is not None:
        slot = dead_stack_string
        touches = [
            {byte for byte in range(slot, slot + 4)
             if any(begin <= byte < end for begin, end in writes)}
            for writes in (left_writes, right_writes)
        ]
        if any(touches):
            if touches != [set(range(slot, slot + 4))] * 2:
                diffs.append(f'guest RAM 0x{slot:x}: both functions must write the pointer')
            else:
                difference = compare_dead_stack_string(left, right, slot, stack, scratch)
                if difference:
                    diffs.append(difference)
            outside_stack = [(a, b) for begin, end in outside_stack
                             for a, b in ((begin, min(end, slot)),
                                          (max(begin, slot + 4), end)) if a < b]
    for begin, end in outside_stack:
        a = bytes(left.mem_read(begin, end - begin))
        b = bytes(right.mem_read(begin, end - begin))
        if a != b:
            difference = next(i for i, pair in enumerate(zip(a, b)) if pair[0] != pair[1])
            diffs.append(f'guest RAM 0x{begin + difference:x}: '
                         f'original 0x{a[difference]:02x}, patched 0x{b[difference]:02x}')
            break
    return diffs, blocks, sum(b - a for a, b in outside_stack)


def scenarios_from_capture(captured, patch_writes):
    """Construct equal live states, changing only intended patch bytes.

    Never copy the replacement's whole initialized image over live guest
    RAM: that would wipe original game data and BSS modifications.
    """
    if captured.x87 is not None:
        raise ValueError('EFCAP002 requires x87 and segment-context restoration; this ABI oracle does not support it')
    regs = captured.registers
    if any(regs[name] != 7 for name in ('ds', 'es', 'ss')):
        raise ValueError('captured function requires non-flat DS/ES/SS selector handling')
    label = f'captured_{captured.sequence}'
    inputs = {key: regs[key] for key in INITIAL_REGS}
    inputs['eflags'] = regs['eflags']
    left = (label, inputs, [], [(0, captured.guest_ram)])
    right = (label, inputs, [], [(0, captured.guest_ram), *patch_writes])
    return left, right


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('address', help='entry address, e.g. 0x432c')
    payload = parser.add_mutually_exclusive_group(required=True)
    payload.add_argument('--executable', type=Path, help='SHA-pinned _EF2000.EXE')
    payload.add_argument('--payload', type=Path, help='SHA-pinned extracted payload.bin')
    parser.add_argument('--patch', type=Path, action='append', required=True,
                        help='in-place EFPATCH1 replacement (repeatable)')
    parser.add_argument('--spec', type=Path, help='defaults to decomp/tests/0xADDRESS.json')
    parser.add_argument('--captured', type=Path, action='append', default=[],
                        help='EFCAP001 original call snapshot; repeatable, replaces spec cases')
    parser.add_argument('--max-instructions', type=int, default=20000,
                        help='per captured function call (default: 20000)')
    parser.add_argument('--signatures', type=Path, default=ROOT / 'decomp/symbols/signatures.tsv')
    parser.add_argument('--functions', type=Path, default=ROOT / 'decomp/symbols/functions.tsv')
    parser.add_argument("--flat-segments", action="store_true",
                        help="install flat data descriptors for original DS/ES saves")
    args = parser.parse_args()
    try:
        address = number(args.address, 'address')
        signature = read_signature(args.signatures, address)
        tracked_size = read_function_extent(args.functions, address)
        if args.captured and args.spec:
            raise ValueError('use either --captured inputs or an explicit --spec')
        original = load_image(executable=args.executable, payload_path=args.payload)
        patched, hashes = apply_patches(original, args.patch, 0x4000000)
        dead_arg_bytes = 0
        dead_stack_string = None
        interrupt_stubs = {}
        compare_x87_stack = False
        ignored_cells = []
        if args.captured:
            if args.max_instructions <= 0:
                raise ValueError('captured-call instruction budget must be positive')
            patch_writes = []
            for path in args.patch:
                patch_writes.extend(decode_patch(path.read_bytes(), original, 0x4000000))
            cases = []
            for path in args.captured:
                captured = load_capture(path, original, address)
                if len(captured.guest_ram) != 0x4000000:
                    raise ValueError('captured game calls require the complete 64 MiB guest RAM')
                stack = captured.registers['esp']
                if stack < 0x10100 or stack + 4 + max(
                        signature.stack_bytes, signature.stack_args_bytes) > 0x4000000:
                    raise ValueError('captured stack outside replayable guest range')
                left, right = scenarios_from_capture(captured, patch_writes)
                cases.append((left, right, stack))
            flags_mask, function_size = 0, tracked_size
        else:
            spec_path = args.spec or ROOT / 'decomp/tests' / f'0x{address:07x}.json'
            import json
            spec = json.loads(spec_path.read_text())
            guest_size, stack, sentinel, scratch, budget, function_size, generated = validate_spec(
                spec, signature, len(original))
            if function_size != tracked_size:
                raise ValueError('spec function extent differs from reviewed functions.tsv boundary')
            for vector, address_text in spec.get('interrupt_stubs', {}).items():
                vector = number(vector, 'interrupt vector')
                target = number(address_text, 'interrupt stub address')
                if vector > 0xff or target >= guest_size:
                    raise ValueError('invalid interrupt stub')
                interrupt_stubs[vector] = target
            compare_x87_stack = spec.get('compare_x87_stack', False)
            # Dwords that hold a saved stack pointer or the like in both programs.
            ignored_cells = [number(cell, 'ignored cell')
                             for cell in spec.get('ignored_cells', [])]
            # Registers in which the original leaves scratch values.
            dead = spec.get('dead_registers', [])
            if set(dead) - set(signature.preserved):
                raise ValueError('dead registers must be preserved in the signature')
            signature = dataclasses.replace(signature, preserved=tuple(
                name for name in signature.preserved if name not in dead))
            if type(compare_x87_stack) is not bool:
                raise ValueError('compare_x87_stack must be a boolean')
            flags_mask = number(spec.get('eflags_mask', 0), 'eflags mask')
            dead_arg_bytes = number(spec.get('dead_arg_bytes', 0), 'dead argument bytes')
            if dead_arg_bytes % 4 or dead_arg_bytes > signature.stack_bytes:
                raise ValueError('dead argument prefix must fit in callee-popped arguments')
            if 'dead_stack_string' in spec:
                dead_stack_string = number(spec['dead_stack_string'], 'dead stack string slot')
                if dead_stack_string + 4 > min(guest_size, stack - scratch):
                    raise ValueError('dead stack string pointer slot must be below stack scratch')
            cases = [(case, None, stack) for case in generated]
        failures = 0
        observed = set()
        for scenario, replacement, case_stack in cases:
            if args.captured:
                guest_size, sentinel, scratch, budget = (0x4000000, 0x3ffe000,
                                                        0x10000, args.max_instructions)
            diffs, blocks, written = compare_case(original, patched, signature, scenario,
                                                 guest_size, case_stack, sentinel, scratch,
                                                 budget, function_size, flags_mask,
                                                 patched_scenario=replacement,
                                                 flat_segments=args.flat_segments,
                                                 dead_arg_bytes=dead_arg_bytes,
                                                 dead_stack_string=dead_stack_string,
                                                 interrupt_stubs=interrupt_stubs,
                                                 compare_x87_stack=compare_x87_stack,
                                                 ignored_cells=ignored_cells)
            print(f'{scenario[0]}: {"FAIL" if diffs else "PASS"} '
                  f'original_blocks={len(blocks)} compared_ram_bytes={written}')
            for diff in diffs:
                print(f'  {diff}')
            failures += bool(diffs)
            observed.update(blocks)
        print(f'function 0x{address:x} ({signature.name}): '
              f'{len(cases) - failures}/{len(cases)} cases, {len(hashes)} patch(es); '
              f'{len(observed)} unique observed original blocks across cases '
              '(NOT a static coverage percentage)')
        return 1 if failures else 0
    except (OSError, ValueError, RuntimeError, ImportError) as error:
        parser.error(str(error))


if __name__ == '__main__':
    raise SystemExit(main())
