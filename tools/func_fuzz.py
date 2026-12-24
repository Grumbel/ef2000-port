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
difference in the reviewed output/preserved registers, ESP cleanup, RAM
(outside dead stack), port writes or DOS calls is a failure.

``--state`` replaces the initial image by the RAM of a captured game, so that
functions find real objects.  ``--vary`` gives chosen globals another value in
each scenario, so that functions without arguments leave the captured path.

Like func_differential this is an ABI/RAM oracle, not a proof.
"""

import argparse
import ctypes
import json
import math
import mmap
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

# The game runs with 53-bit x87 precision, round to nearest.
FPU_CONTROL = 0x127f

# Layout of a captured game (``--state``): heap, globals, free space above.
HEAP = (0x690000, 0x1540000)
GLOBAL_RANGES = ((0x122000, 0x220000), (0x400000, 0x500000))
STATE_END = 0x1600000
STACK_BEGIN = 0x3f00000
CODE_END = 0x120000
PATCH_ARENA = 0x3000000
DESCRIPTORS = 0x10000000
CHUNK = 0x10000
LIBC = ctypes.CDLL(None)

_STATE = {}
# Building an arena costs more than emulating a case, so each worker keeps a
# fixed pool per kind.  The pool depends only on the seed.
ARENA_POOL = 24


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
    for row in fd.rows_at(path, address):
        return dict(item.split(':', 1) for item in row['inputs'].split(',') if ':' in item)
    return {}


def _harvest_pointers(ram):
    """Heap pointers held by the game's globals in a captured state."""
    found = set()
    for begin, end in GLOBAL_RANGES:
        for value, in struct.iter_unpack('<I', ram[begin:end]):
            if HEAP[0] <= value < HEAP[1]:
                found.add(value)
    return sorted(found)


def _pick(rng, image_size, kind_name=''):
    pointers = _STATE.get('pointers')
    kind = rng.random()
    if pointers:
        # With a live state, prefer real objects where the row names a pointer.
        wanted = 0.85 if kind_name == 'ef_addr32' else 0.3
        if kind < wanted:
            return rng.choice(pointers)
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


def _pooled_arena(rng, plausible, seed):
    key = ('arena', plausible, rng.randrange(ARENA_POOL))
    if key not in _STATE:
        pool_rng = random.Random(f'{seed}/{plausible}/{key[2]}')
        _STATE[key] = _double_arena(pool_rng) if plausible else _arena(pool_rng)
    return _STATE[key]


def _read_vary(path):
    """Lines of ``ADDRESS FORMAT VALUE...``, FORMAT a struct code such as d or B."""
    rows = []
    for line in open(path):
        fields = line.split('#')[0].split()
        if fields:
            convert = float if fields[1] in 'fd' else lambda text: int(text, 0)
            rows.append((int(fields[0], 0),
                         [struct.pack('<' + fields[1], convert(v)) for v in fields[2:]]))
    return rows


def _init(executable, payload, patches, state=None, vary=None):
    _STATE['vary'] = _read_vary(vary) if vary else []
    original = fd.load_image(executable=Path(executable) if executable else None,
                             payload_path=Path(payload) if payload else None)
    patched, _ = fd.apply_patches(original, [Path(p) for p in patches], GUEST)
    _STATE['image_size'] = len(original)
    if state:
        # The captured RAM of the original game, with the same patch writes.
        captured = fd.load_capture(Path(state), original).guest_ram
        if any(captured[STATE_END:STACK_BEGIN]):
            raise ValueError('captured heap reaches the fuzz arena')
        state_ram = captured[:STATE_END]
        changed = bytearray(state_ram.ljust(len(patched), b'\0'))
        for path in patches:
            for address, data in fd.decode_patch(Path(path).read_bytes(), original, GUEST):
                changed[address:address + len(data)] = data
        original, patched = state_ram, bytes(changed)
        _STATE['pointers'] = _harvest_pointers(state_ram)
    _STATE.update(original=Machine(original), patched=Machine(patched))


class Services:
    """A deterministic stand-in for DOS, DPMI and BIOS software interrupts.

    Both images see the same answers as long as they ask the same questions.
    The questions are recorded and compared, including names and written data.
    With FAILING set, DOS calls return error 2 (file not found).
    """

    HANDLE = 5
    MAX_READS = 6
    MAX_EVENTS = 400

    def __init__(self, failing):
        self.failing = failing
        self.events = []
        self.reads = 0

    def interrupt(self, machine, cpu, vector):
        from unicorn import x86_const as x86
        if vector < 0x10:
            raise RuntimeError(f'processor exception {vector}')
        eax, ebx, ecx, edx = (cpu.reg_read(register) for register in (
            x86.UC_X86_REG_EAX, x86.UC_X86_REG_EBX, x86.UC_X86_REG_ECX, x86.UC_X86_REG_EDX))
        if len(self.events) >= self.MAX_EVENTS:
            raise RuntimeError('too many software interrupts')
        carry = False
        ah = eax >> 8 & 0xff
        event = (vector, eax & 0xffff)
        if vector == 0x21:
            if ah not in (0x3d, 0x42, 0x43, 0x44, 0x57):
                event = (vector, eax & 0xff00)  # AL is not an input
            if ah in (0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x41, 0x43, 0x4e, 0x56):
                name = machine.read(edx, 128).split(b'\0')[0]
                event += (name,)
            elif ah in (0x3e, 0x44):
                event += (ebx & 0xffff,)
            elif ah == 0x3f:
                event += (ebx & 0xffff, ecx)
            elif ah == 0x40:
                event += (ebx & 0xffff, ecx, machine.read(edx, min(ecx, 0x1000)))
            elif ah == 0x42:
                event += (ebx & 0xffff, ecx & 0xffff, edx & 0xffff)
            if ah == 0x4c:
                raise RuntimeError('program exit')
            if ah == 0x44:
                edx = 0  # a disk file, not a terminal
            if self.failing and 0x39 <= ah <= 0x57:
                carry, eax = True, eax & 0xffff0000 | 2
            elif ah in (0x3c, 0x3d):
                eax = eax & 0xffff0000 | self.HANDLE
            elif ah == 0x3f:
                self.reads += 1
                count = min(ecx, 0x8000) if self.reads <= self.MAX_READS else 0
                if count:
                    source = _pooled_arena(random.Random(count), False, 0)
                    machine.write(edx, source[:count])
                eax = count
            elif ah == 0x40:
                eax = ecx
            elif ah == 0x42:
                position = 0x1000 if eax & 0xff == 2 else edx & 0xffff
                eax, edx = eax & 0xffff0000 | position, edx & 0xffff0000
            elif ah in (0x1a, 0x4e, 0x4f):
                eax &= 0xffff0000
            elif ah in (0x2a, 0x2c):
                ecx, edx = 0x07cc, 0x0506
        elif vector == 0x31:
            carry = self.failing
        elif vector in (0x10, 0x16, 0x33):
            if vector == 0x10 and ah == 0x0f:
                event = (vector, eax & 0xff00)
            eax &= 0xffff0000
        self.events.append(event)
        for register, value in ((x86.UC_X86_REG_EAX, eax), (x86.UC_X86_REG_ECX, ecx),
                                (x86.UC_X86_REG_EDX, edx)):
            cpu.reg_write(register, value)
        flags = cpu.reg_read(x86.UC_X86_REG_EFLAGS)
        cpu.reg_write(x86.UC_X86_REG_EFLAGS, flags | 1 if carry else flags & ~1)


class Machine:
    """An emulator on host memory that is copied back before every run.

    There is no write hook: runs compare the whole RAM afterwards, which is
    much faster than recording every store.
    """

    # Everything else is unmapped, so stray accesses fault.
    REGIONS = ((0, STATE_END), (ARENA, ARENA_SIZE), (PATCH_ARENA, 0x200000),
               (STACK_BEGIN, GUEST - STACK_BEGIN))

    def __init__(self, image):
        self.images = []
        self.memory = []
        for base, size in self.REGIONS:
            data = image[base:base + size].ljust(size, b'\0')
            self.images.append((ctypes.c_char * size).from_buffer_copy(data))
            self.memory.append(mmap.mmap(-1, size))
        self.views = [(ctypes.c_char * size).from_buffer(memory)
                      for memory, (_, size) in zip(self.memory, self.REGIONS)]
        self.cpu = None

    def _build(self):
        from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_PROT_ALL
        from unicorn import x86_const as x86
        cpu = self.cpu = Uc(UC_ARCH_X86, UC_MODE_32)
        for view, (base, size) in zip(self.views, self.REGIONS):
            cpu.mem_map_ptr(base, size, UC_PROT_ALL, ctypes.addressof(view))
        # Flat descriptors; without them 'pop gs' turns the stack 16-bit.
        # Selector 7 is the one the game holds for DS, ES and SS under X-32.
        cpu.mem_map(DESCRIPTORS, 0x1000)
        cpu.mem_write(DESCRIPTORS, bytes(8) + struct.pack(
            '<QQQ', 0x00cf9b000000ffff, 0x00cf93000000ffff, 0x00cff3000000ffff))
        cpu.reg_write(x86.UC_X86_REG_GDTR, (0, DESCRIPTORS, 23, 0))
        cpu.reg_write(x86.UC_X86_REG_LDTR, (0, DESCRIPTORS + 24, 7, 0x8200))
        cpu.reg_write(x86.UC_X86_REG_SS, 16)
        for register in (x86.UC_X86_REG_DS, x86.UC_X86_REG_ES):
            cpu.reg_write(register, 7)
        self.context = cpu.context_save()
        self.hooks = []

    def _changed(self, region, begin, end):
        base = self.REGIONS[region][0]
        return LIBC.memcmp(ctypes.byref(self.views[region], begin - base),
                           ctypes.byref(self.images[region], begin - base),
                           ctypes.c_size_t(end - begin))

    def read(self, address, size):
        for memory, (base, length) in zip(self.memory, self.REGIONS):
            if base <= address and address + size <= base + length:
                return memory[address - base:address - base + size]
        raise RuntimeError(f'access outside guest RAM 0x{address:x}')

    def write(self, address, data):
        for memory, (base, length) in zip(self.memory, self.REGIONS):
            if base <= address and address + len(data) <= base + length:
                memory[address - base:address - base + len(data)] = data
                return
        raise RuntimeError(f'access outside guest RAM 0x{address:x}')

    def run(self, signature, registers, args, arena, budget, services, read_hook=None):
        """Call the function; raises RuntimeError unless it returns."""
        from unicorn import UC_HOOK_INSN, UC_HOOK_INTR, UC_HOOK_MEM_READ, UcError
        from unicorn import x86_const as x86
        # Translated code may be stale once a run has stored into code, and
        # blocks translated without a read hook never call one.
        if read_hook or self.cpu is None or self._changed(0, 0, CODE_END) or \
                self._changed(2, PATCH_ARENA, PATCH_ARENA + self.REGIONS[2][1]):
            self._build()
        for hook in self.hooks:
            self.cpu.hook_del(hook)
        for view, image, (_, size) in zip(self.views, self.images, self.REGIONS):
            LIBC.memcpy(view, image, ctypes.c_size_t(size))
        cpu = self.cpu
        cpu.context_restore(self.context)
        self.write(ARENA, arena)
        for address, data in registers.get('pokes', ()):
            self.write(address, data)
        self.write(STACK, struct.pack(f'<{len(args) + 1}I', SENTINEL, *args))
        for name in fd.INITIAL_REGS:
            cpu.reg_write(getattr(x86, 'UC_X86_REG_' + name.upper()), registers[name])
        cpu.reg_write(x86.UC_X86_REG_ESP, STACK)
        cpu.reg_write(x86.UC_X86_REG_EFLAGS, 0x202)
        cpu.reg_write(x86.UC_X86_REG_FPCW, FPU_CONTROL)
        extended = registers.get('x87_input', b'')
        for offset in range(0, len(extended), 10):
            cpu.mem_write(SENTINEL, b'\xdb\x2d' + struct.pack('<I', SENTINEL + 6) +
                          extended[offset:offset + 10])
            cpu.ctl_remove_cache(SENTINEL, SENTINEL + 6)
            cpu.emu_start(SENTINEL, SENTINEL + 6, count=1)
        ports = []
        self.hooks = [
            cpu.hook_add(UC_HOOK_INTR, lambda uc, vector, _: services.interrupt(self, uc, vector)),
            cpu.hook_add(UC_HOOK_INSN, lambda uc, port, size, value, _: ports.append(
                (port, size, value & (1 << 8 * size) - 1)), None, 1, 0, x86.UC_X86_INS_OUT)]
        if read_hook:
            cpu.hook_add(UC_HOOK_MEM_READ, read_hook)
            self.cpu = None  # not reused with the hook
        try:
            cpu.emu_start(signature.address, SENTINEL, 0, budget)
        except UcError as error:
            ip = cpu.reg_read(x86.UC_X86_REG_EIP)
            raise RuntimeError(f'guest fault at 0x{ip:x}: {error}') from error
        ip = cpu.reg_read(x86.UC_X86_REG_EIP)
        if ip != SENTINEL:
            raise RuntimeError(f'instruction budget {budget} exceeded (ip=0x{ip:x})')
        result = {name: cpu.reg_read(getattr(x86, 'UC_X86_REG_' + name.upper()))
                  for name in fd.GENERAL_REGS}
        result['ports'] = ports
        if 'FPCW' in signature.outputs:
            result['fpcw'] = cpu.reg_read(x86.UC_X86_REG_FPCW)
        if 'FPSW' in signature.outputs:
            result['fpsw'] = cpu.reg_read(x86.UC_X86_REG_FPSW)
        if 'ST0' in signature.outputs:
            # fstp qword [esp-8]; Unicorn's register read drops the exponent.
            cpu.mem_write(SENTINEL, b'\xdd\x5c\x24\xf8')
            cpu.ctl_remove_cache(SENTINEL, SENTINEL + 4)
            cpu.emu_start(SENTINEL, SENTINEL + 4, count=1)
            result['st0'] = self.read(result['esp'] - 8, 8)
        return result


def _same_number(left, right):
    """Whether the floats ending here differ in ways that carry no meaning.

    NaNs of either sign depend on the operand order, and values near the
    smallest exponent on which intermediates the compiler spilled.
    """
    for size, code, tiny in ((8, '<d', 1e-300), (4, '<f', 1e-36)):
        if len(left) < size:
            continue
        a, b = (struct.unpack(code, side[-size:])[0] for side in (left, right))
        if math.isnan(a) and math.isnan(b) or abs(a) < tiny and abs(b) < tiny and size == 8:
            return True
    return False


def _same_number_near(left, right, index):
    """_same_number for any double (or float) that contains byte INDEX."""
    return any(_same_number(left[max(0, end - 8):end], right[max(0, end - 8):end])
               for end in range(index + 1, min(index + 9, len(left) + 1)))


def _frame_data(left, right):
    """Whether a dword around offset 3 is a stack or return address on both sides.

    Frames and code addresses differ between two compilers, so stored ones do too.
    """
    for start in range(len(left) - 3):
        a, b = (int.from_bytes(side[start:start + 4], 'little') for side in (left, right))
        if STACK - 0x8000 <= a < GUEST and STACK - 0x8000 <= b < GUEST:
            return True
        if 0 < a < CODE_END and PATCH_ARENA <= b < PATCH_ARENA + 0x200000:
            return True
    return False


def _ram_difference(original, patched, signature):
    """Describe the first differing byte the caller could see.

    A difference that could be a meaningless one between two floats is reported
    as such, and only when there is no other: integers beside zero bytes or
    small negative ones look the same.
    """
    doubtful = []
    live_stack = STACK + 4 + signature.stack_bytes
    for region, (base, size) in enumerate(Machine.REGIONS):
        if base == PATCH_ARENA:
            continue
        for begin in range(0, size, CHUNK):
            count = ctypes.c_size_t(min(CHUNK, size - begin))
            left = ctypes.byref(original.views[region], begin)
            right = ctypes.byref(patched.views[region], begin)
            if not LIBC.memcmp(left, right, count):
                continue
            end = begin + count.value
            if not original._changed(region, base + begin, base + end) and \
                    not patched._changed(region, base + begin, base + end):
                continue  # only the redirections themselves
            a, b = original.memory[region][begin:end], patched.memory[region][begin:end]
            c, d = original.images[region][begin:end], patched.images[region][begin:end]
            for index, (x, y, z, w) in enumerate(zip(a, b, c, d)):
                address = base + begin + index
                if x == y or (x == z and y == w) or \
                        STACK_BEGIN <= address < live_stack or \
                        _frame_data(a[max(0, index - 3):index + 4], b[max(0, index - 3):index + 4]):
                    continue
                if _same_number_near(a, b, index):
                    doubtful = doubtful or [f'NaN, tiny float or integer at 0x{address:x}: '
                                            f'original 0x{x:02x}, patched 0x{y:02x}']
                    continue
                return [f'guest RAM 0x{address:x}: original 0x{x:02x}, patched 0x{y:02x}']
    return doubtful


def _compare(signature, left, right):
    original, patched = _STATE['original'], _STATE['patched']
    expected = STACK + 4 + signature.stack_bytes
    diffs = []
    if (left['esp'], right['esp']) != (expected, expected):
        diffs.append(f'ESP cleanup expected 0x{expected:x}, got '
                     f'0x{left["esp"]:x}/0x{right["esp"]:x}')
    for part in dict.fromkeys(signature.outputs + signature.preserved):
        if part == 'ST0':
            if left['st0'] != right['st0'] and not _same_number(left['st0'], right['st0']):
                diffs.append('ST0: original %r, patched %r' % (
                    struct.unpack('<d', left['st0'])[0], struct.unpack('<d', right['st0'])[0]))
            continue
        a, b = fd.get_part(left, part), fd.get_part(right, part)
        if a != b:
            diffs.append(f'{part}: original 0x{a:x}, patched 0x{b:x}')
    if left['ports'] != right['ports']:
        diffs.append(f'port writes: original {left["ports"][:8]}, patched {right["ports"][:8]}')
    return diffs + _ram_difference(original, patched, signature)


def _reads_patched_code(scenario, budget, failing):
    """Whether the original loads bytes that the patch replaces.

    A random pointer into the game's code then yields different data for the
    two images, which says nothing about the function.
    """
    original, patched = _STATE['original'], _STATE['patched']
    hit = []

    def on_read(uc, access, address, size, value, unused):
        if hit or CODE_END <= address < PATCH_ARENA or address >= STACK_BEGIN:
            return
        if address >= PATCH_ARENA:
            hit.append(address)
        elif original.images[0][address:address + size] != \
                patched.images[0][address:address + size]:
            hit.append(address)

    original.run(*scenario, budget, Services(failing), read_hook=on_read)
    return bool(hit)


def _event_difference(original, patched):
    if original == patched:
        return []
    for index, pair in enumerate(zip(original + [None], patched + [None])):
        if pair[0] != pair[1]:
            return [f'interrupt {index}: original {str(pair[0])[:80]}, patched {str(pair[1])[:80]}']
    return []


def _run(job):
    address, cases, seed, min_cases, budget, signatures, functions = job
    try:
        signature = fd.read_signature(signatures, address)
        fd.read_function_extent(functions, address)
    except ValueError as error:
        return address, 'error', str(error), 0, 0
    rng = random.Random(seed ^ address)
    image_size = _STATE['image_size']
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
        arena = _pooled_arena(rng, plausible, seed)
        regs = {name: _pick(rng, image_size, types.get(name.upper(), ''))
                for name in fd.INITIAL_REGS}
        args = [_pick(rng, image_size, types.get(f'[ESP+{4 * i + 4}]', '')) for i in range(nargs)]
        if plausible:
            for name in fd.INITIAL_REGS:
                if name.upper() in types and ARENA <= regs[name] < ARENA + ARENA_SIZE:
                    regs[name] &= ~7
            for slot in low_words:
                args[slot:slot + 2] = struct.unpack('<II', struct.pack('<d', _double(rng)))
        if x87_inputs:
            regs['x87_input'] = b''.join(_extended(_double(rng)) for _ in x87_inputs)
        if _STATE['vary']:
            regs['pokes'] = [(at, rng.choice(values)) for at, values in _STATE['vary']]
        scenario = (signature, regs, args, arena)
        failing = index % 4 == 1
        services, patched_services = Services(failing), Services(failing)
        try:
            left = _STATE['original'].run(*scenario, budget, services)
        except RuntimeError:
            skipped += 1
            continue
        try:
            # C may need more instructions than the original.
            right = _STATE['patched'].run(*scenario, 5 * budget, patched_services)
            diffs = _compare(signature, left, right)
            diffs += _event_difference(services.events, patched_services.events)
        except RuntimeError as error:
            diffs = [f'patched: {error}']
        if diffs and _reads_patched_code(scenario, budget, failing):
            skipped += 1
            continue
        ran += 1
        diffs = [d for d in diffs if not (d.startswith('ESP cleanup') and
                 len(set(d.rsplit('got ', 1)[1].split('/'))) == 1)]
        hard = [d for d in diffs if d.startswith(('guest RAM', 'ESP', 'patched:', 'interrupt', 'port')) or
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
    parser.add_argument('--state', help='EFCAP001 capture whose guest RAM replaces the initial '
                        'image, so that game objects exist')
    parser.add_argument('--vary', help='file of globals to change per scenario: '
                                       'address, struct format, values to choose from')
    parser.add_argument('--addresses', required=True,
                        help='file with one hex address per line')
    parser.add_argument('--cases', type=int, default=40)
    parser.add_argument('--min-cases', type=int, default=3)
    parser.add_argument('--seed', type=int, default=1)
    parser.add_argument('--budget', type=int, default=1000000)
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
                             initargs=(args.executable, args.payload, args.patch, args.state, args.vary)) as pool, \
            open(args.output, 'w') as out:
        for address, status, detail, ran, skipped in pool.map(_run, jobs, chunksize=4):
            counts[status] = counts.get(status, 0) + 1
            out.write(f'0x{address:08x}\t{status}\t{ran}\t{skipped}\t{detail}\n')
            out.flush()
    print(json.dumps(counts))
    return 0


if __name__ == '__main__':
    sys.exit(main())
