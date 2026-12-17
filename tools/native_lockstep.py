#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception

"""Compare the native C build against the original on real game states.

Each EFCAP snapshot, taken by the Unicorn runner at a function's entry
(``--capture-calls ADDR[:N[@SKIP]] --capture-dir DIR``), is run twice:
once through the original code in Unicorn up to its return, once through
the native ef2000-decomp's C for the same function (``--replay-call``).
The tool then lists every guest RAM range where the two results differ,
named after decomp/symbols/globals.tsv, plus the EAX result. The guest
stack frame of the call is ignored: the native C keeps its locals on the
host stack.

A difference means the native build (gcc, the runtime glue, or the
C itself) leaves another state than the original from the same input.
Dwords holding a saved stack address on both sides (a guest ESP the
original stores, the host stack natively) are counted separately as
saved_stack_addresses, not as differences.
Snapshots contain original game code and data: keep them under local/.

Example, per-frame roots in flight (inputs for Quick Combat in --*-event
form; the frame functions run once per frame, so skip into the flight):

    ef2000-unicorn-cpp ... --capture-after-tick 15000 \\
        --capture-calls 0x601c:1@300 --capture-calls 0x95e58:1@300 \\
        --capture-dir local/lockstep/fl1
    tools/native_lockstep.py 0x601c local/lockstep/fl1/0x000601c-*.efcap \\
        --payload local/startup-nosound-02/payload.bin \\
        --native result/bin/ef2000-decomp --data-dir GAME --flat-segments

--spec decomp/tests/0x*.json runs the cases of a func_differential spec
the same way (the image plus the case's memory as guest RAM, register
arguments only). It finds native-only breakage, such as runtime wrappers
that drop a result, without a game run.

--fpu-control defaults to the game's 0x127f (64-bit precision); Unicorn
starts with precision control 0, which rounds every x87 result to float.
"""

import argparse
import bisect
import csv
import os
from pathlib import Path
import subprocess
import sys
import tempfile

try:
    from .call_capture import load as load_capture
    from .efpatch import apply_patches
    from .func_differential import (ROOT, execute, number, read_function_extent,
                                    read_signature, scenarios_from_capture, validate_spec,
                                    INITIAL_REGS)
    from .highscores_differential import load_image
except ImportError:
    from call_capture import load as load_capture
    from efpatch import apply_patches
    from func_differential import (ROOT, execute, number, read_function_extent,
                                   read_signature, scenarios_from_capture, validate_spec,
                                   INITIAL_REGS)
    from highscores_differential import load_image


GUEST_SIZE = 0x4000000
SENTINEL = 0x3ffe000
STACK_SCRATCH = 0x10000
PAGE = 0x1000
# runtime/decomp_files.h EF_DECOMP_DID_BASE up to the end of guest RAM: the
# native build keeps its DID directory and the guest-visible frames of C
# locals there (the original has its stack in the same range).
NATIVE_SCRATCH = (GUEST_SIZE - 0x50000, GUEST_SIZE)
NATIVE_STACK = (0x70000000, 0x70800000)


def load_names(path):
    """Sorted (address, size, name) rows of the named globals."""
    rows = []
    with Path(path).open(newline='') as stream:
        for row in csv.DictReader(stream, delimiter='\t'):
            try:
                rows.append((int(row['addr'], 16), max(1, int(row['size'] or 1, 0)),
                             row['name']))
            except ValueError:
                continue
    rows.sort()
    return rows


def describe(names, address):
    starts = [row[0] for row in names]
    i = bisect.bisect_right(starts, address) - 1
    if i >= 0:
        start, size, name = names[i]
        if address < start + size:
            return f'{name}+0x{address - start:x}' if address != start else name
    return f'0x{address:08x}'


def changed_ranges(before, after, skip):
    """Byte ranges where AFTER differs from BEFORE, outside the SKIP range."""
    ranges = []
    for page in range(0, GUEST_SIZE, PAGE):
        if after[page:page + PAGE] == before[page:page + PAGE]:
            continue
        for offset in range(page, page + PAGE):
            if before[offset] != after[offset] and not skip[0] <= offset < skip[1]:
                if ranges and ranges[-1][1] >= offset - 8:
                    ranges[-1][1] = offset + 1
                else:
                    ranges.append([offset, offset + 1])
    return ranges


def merge(ranges):
    merged = []
    for begin, end in sorted(ranges):
        if merged and begin <= merged[-1][1]:
            merged[-1][1] = max(merged[-1][1], end)
        else:
            merged.append([begin, end])
    return merged


def native_scratch_only(before, expected, begin, end):
    """True when the range lies in the native scratch and the original left it alone."""
    low, high = NATIVE_SCRATCH
    return low <= begin and end <= high and expected[begin:end] == before[begin:end]


def stack_addresses_only(stack, expected, actual, begin, end):
    """True when every differing aligned dword holds a stack address on both sides.

    The original saves guest ESP values (e.g. g_renderer_stream_stack) or
    addresses of its stack locals; the native build has its stack at
    EF_DECOMP_STACK_BASE (runtime/decomp_image.h) and C frames of a different
    depth. Such values cannot match.
    """
    for offset in range(begin & ~3, end, 4):
        a = int.from_bytes(expected[offset:offset + 4], 'little')
        b = int.from_bytes(actual[offset:offset + 4], 'little')
        if a == b:
            continue
        guest_stack = range(stack - STACK_SCRATCH, GUEST_SIZE)
        if a not in guest_stack or not (b in guest_stack or
                                        NATIVE_STACK[0] <= b < NATIVE_STACK[1]):
            return False
    return True


def run_native(native, address, registers, ram, data_dir):
    with tempfile.TemporaryDirectory(prefix='ef-lockstep-') as work:
        ram_path = Path(work) / 'in.bin'
        out_path = Path(work) / 'out.bin'
        ram_path.write_bytes(ram)
        command = [str(native), '--replay-call', f'0x{address:x}',
                   '--replay-regs', ','.join(f'{registers[r]:x}'
                                             for r in ('eax', 'edx', 'ebx', 'ecx')),
                   '--replay-ram', str(ram_path), '--replay-out', str(out_path)]
        if data_dir:
            command += ['--data-dir', str(data_dir)]
        done = subprocess.run(command, capture_output=True, text=True, timeout=120)
        line = next((l for l in done.stdout.splitlines() if l.startswith('replay: ')), None)
        if done.returncode != 0 or line is None or not out_path.exists():
            tail = (done.stderr.strip().splitlines() or ['no output'])[-1]
            raise RuntimeError(f'native replay failed (exit {done.returncode}): {tail}')
        fields = dict(part.split('=') for part in line.split()[1:])
        return int(fields['result'], 16), int(fields['stop'], 16), out_path.read_bytes()


def capture_state(path, original, address):
    """(label, scenario, guest RAM, stack) of an EFCAP snapshot."""
    captured = load_capture(path, original, address)
    if len(captured.guest_ram) != GUEST_SIZE:
        raise ValueError('lockstep needs the complete 64 MiB guest RAM')
    left, _ = scenarios_from_capture(captured, [])
    return (f'{Path(path).name} (call {captured.sequence})', left, captured.guest_ram,
            captured.registers['esp'])


def code_ranges(functions):
    """Sorted (start, end) of the tracked function bodies."""
    rows = []
    with Path(functions).open(newline='') as stream:
        for row in csv.reader(stream, delimiter='\t'):
            try:
                start, size = int(row[0], 16), int(row[1], 0)
            except (IndexError, ValueError):
                continue
            rows.append((start, start + size))
    rows.sort()
    return rows


def patches_code(code, memory):
    starts = [row[0] for row in code]
    for address, data in memory:
        i = bisect.bisect_right(starts, address + len(data) - 1) - 1
        if i >= 0 and code[i][1] > address:
            return True
    return False


def spec_states(path, original, signature, code):
    """(label, scenario, guest RAM, stack) of each case of a func_differential spec.

    The guest RAM is the image plus the case's memory and stack words, as
    func_differential lays them out; stack arguments are not supported
    natively (--replay-call passes EAX/EDX/EBX/ECX only). Cases that
    replace callee code with recording stubs, feed x87, port or keyboard
    input, or use an x87 precision other than the game's 53 bits cannot run
    natively and are skipped (state None).
    """
    import json
    import struct
    spec = json.loads(Path(path).read_text())
    guest_size, stack, sentinel, _, _, _, cases = validate_spec(spec, signature, len(original))
    if guest_size != GUEST_SIZE or sentinel != SENTINEL:
        raise ValueError('lockstep needs the default 64 MiB guest size and sentinel')
    if signature.stack_args_bytes:
        raise ValueError('native replay passes register arguments only')
    for scenario in cases:
        label = f'{Path(path).name}:{scenario[0]}'
        inputs = scenario[1]
        if (patches_code(code, scenario[3]) or len(scenario) > 4 and scenario[4] or
                any(key in inputs for key in ('x87_input', 'port_reads')) or
                # Native doubles only reproduce the game's 53-bit precision.
                inputs.get('fpu_control', 0x127f) & 0x300 != 0x200):
            yield label, None, None, None
            continue
        ram = bytearray(GUEST_SIZE)
        ram[:len(original)] = original
        for address, data in scenario[3]:
            ram[address:address + len(data)] = data
        ram[stack:stack + 4] = struct.pack('<I', SENTINEL)
        yield label, scenario, bytes(ram), stack


def compare(state, args, reference, signature, function_size, names):
    label, left, before, stack = state
    registers = dict(INITIAL_REGS, **left[1])
    # EFCAP001 has no x87 state, and Unicorn would start at FPCW 0 (24-bit
    # precision). The game runs with 0x127f (53-bit, round to nearest).
    left[1].setdefault('fpu_control', args.fpu_control)
    cpu, regs, _, _ = execute(reference, signature, left, GUEST_SIZE, stack, SENTINEL,
                              args.max_instructions, function_size,
                              flat_segments=args.flat_segments)
    expected = bytes(cpu.mem_read(0, GUEST_SIZE))
    result, stop, actual = run_native(args.native, args.address, registers,
                                      before, args.data_dir)
    frame = (stack - STACK_SCRATCH, stack + 4 + max(signature.stack_bytes,
                                                    signature.stack_args_bytes))
    ranges = merge(changed_ranges(before, expected, frame) +
                   changed_ranges(before, actual, frame))
    diffs = [(b, e) for b, e in ranges if expected[b:e] != actual[b:e]
             and not native_scratch_only(before, expected, b, e)]
    stack_values = [(b, e) for b, e in diffs
                    if stack_addresses_only(stack, expected, actual, b, e)]
    diffs = [r for r in diffs if r not in stack_values]
    problems = []
    if stop:
        problems.append(f'native stopped at boundary 0x{stop:08x}')
    if not stop and 'EAX' in signature.outputs and regs['eax'] != result:
        problems.append(f'EAX: original 0x{regs["eax"]:08x}, native 0x{result:08x}')
    written = sum(e - b for b, e in ranges)
    status = 'FAIL' if problems or diffs else 'PASS'
    print(f'{label}: {status} compared_ram_bytes={written} differing_ranges={len(diffs)}'
          f' saved_stack_addresses={len(stack_values)}')
    for problem in problems:
        print(f'  {problem}')
    for begin, end in diffs[:args.max_report]:
        a, b = expected[begin:end], actual[begin:end]
        first = next(i for i in range(end - begin) if a[i] != b[i])
        shown = slice(first, min(first + args.show_bytes, end - begin))
        print(f'  {describe(names, begin + first)} (0x{begin + first:08x}, '
              f'{end - begin} bytes): original {a[shown].hex()} native {b[shown].hex()}')
    if len(diffs) > args.max_report:
        print(f'  ... {len(diffs) - args.max_report} more ranges')
    return status == 'PASS'


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('address', help='function entry, e.g. 0x5437c')
    parser.add_argument('captured', type=Path, nargs='*', help='EFCAP snapshots of ADDRESS')
    parser.add_argument('--spec', type=Path, action='append', default=[],
                        help='also run the cases of this func_differential spec')
    payload = parser.add_mutually_exclusive_group(required=True)
    payload.add_argument('--executable', type=Path, help='SHA-pinned _EF2000.EXE')
    payload.add_argument('--payload', type=Path, help='SHA-pinned extracted payload.bin')
    parser.add_argument('--native', type=Path, required=True, help='native ef2000-decomp')
    parser.add_argument('--patch', type=Path, action='append', default=[],
                        help='compare against this hybrid EFPATCH1 instead of the original')
    parser.add_argument('--data-dir', type=Path, help='game data for native file reads')
    parser.add_argument('--max-instructions', type=int, default=20000000)
    parser.add_argument('--fpu-control', type=lambda text: number(text, 'fpu control word'),
                        default=0x127f, help='x87 control word of the original run (default: 0x127f)')
    parser.add_argument('--flat-segments', action='store_true',
                        help='flat GDT descriptors, for originals that push/pop segment registers')
    parser.add_argument('--max-report', type=int, default=20)
    parser.add_argument('--show-bytes', type=int, default=16, help='bytes shown per differing range')
    parser.add_argument('--signatures', type=Path, default=ROOT / 'decomp/symbols/signatures.tsv')
    parser.add_argument('--functions', type=Path, default=ROOT / 'decomp/symbols/functions.tsv')
    parser.add_argument('--globals', type=Path, default=ROOT / 'decomp/symbols/globals.tsv')
    args = parser.parse_args()
    try:
        args.address = number(args.address, 'address')
        signature = read_signature(args.signatures, args.address)
        function_size = read_function_extent(args.functions, args.address)
        original = load_image(executable=args.executable, payload_path=args.payload)
        reference = apply_patches(original, args.patch, GUEST_SIZE)[0] if args.patch else original
        names = load_names(args.globals)
        if not args.captured and not args.spec:
            raise ValueError('give EFCAP snapshots or --spec')

        def states():
            for path in args.captured:
                try:
                    yield capture_state(path, original, args.address)
                except (RuntimeError, ValueError) as error:
                    yield path.name, error
            code = code_ranges(args.functions)
            for path in args.spec:
                yield from spec_states(path, original, signature, code)

        passed = total = skipped = 0
        for state in states():
            if state[1] is None:
                skipped += 1
                continue
            total += 1
            if isinstance(state[1], Exception):
                print(f'{state[0]}: ERROR {state[1]}')
                continue
            try:
                passed += compare(state, args, reference, signature, function_size, names)
            except (RuntimeError, ValueError, subprocess.TimeoutExpired) as error:
                print(f'{state[0]}: ERROR {error}')
        print(f'function 0x{args.address:x} ({signature.name}): '
              f'{passed}/{total} states match natively'
              + (f', {skipped} spec cases skipped (stubbed callees, fed input or x87 precision)' if skipped else ''))
        return 0 if passed == total else 1
    except (OSError, ValueError) as error:
        print(f'native_lockstep: {error}', file=sys.stderr)
        return 2


if __name__ == '__main__':
    sys.exit(main())
