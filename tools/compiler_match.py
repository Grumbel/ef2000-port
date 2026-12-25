#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception

"""Count the recovered functions that compile to the original's bytes.

Compiles all of decomp/src with the given wcc386 switches and compares each
function with the original payload. Relocated fields are compared by the
address they refer to; the padding behind a function is ignored. Use it to
compare compilers and switches, see docs/compiler-abi.md. This says nothing
about behaviour: most functions that differ are correct.

Example: compiler_match.py --payload payload.bin -- -ms -5r -fp3 -oelrt
"""

import argparse
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from tools.ef2000_wcc import FLAGS, confirmed_abi_pragmas  # noqa: E402
from tools.omf_splice import read_module  # noqa: E402

COMMON = ('-zq', '-bt=dos', '-zp1', '-fpi87', '-s', '-wx', '-za99')
WIDE_LOCATIONS = (5, 9, 13)
MAX_PADDING = 16


def read_symbols(root):
    functions, addresses = {}, {}
    for line in (root / 'decomp/symbols/functions.tsv').read_text().splitlines():
        row = line.split('\t')
        if row[0].startswith('0x') and row[2]:
            functions[row[2]] = (int(row[0], 16), int(row[1]))
    for line in (root / 'decomp/symbols/globals.tsv').read_text().splitlines():
        row = line.split('\t')
        if row[0].startswith('0x'):
            addresses[row[3]] = int(row[0], 16)
    addresses.update((name, row[0]) for name, row in functions.items())
    return functions, addresses


def spellings(symbol):
    """C names that a decorated OMF symbol may stand for."""
    return (symbol, symbol[:-1], symbol[1:], symbol.strip('_'))


def symbol_address(symbol, addresses):
    for name in spellings(symbol):
        if name in addresses:
            return addresses[name]
    alias = re.match(r'_?guest_fn_([0-9a-f]+)', symbol)
    return int(alias[1], 16) if alias else None


def is_relative(code, offset):
    """Whether the dword at OFFSET is the operand of a near call or jump."""
    if offset and code[offset - 1] in (0xe8, 0xe9):
        return True
    return offset > 1 and code[offset - 2] == 0x0f and code[offset - 1] & 0xf0 == 0x80


def compare(body, original, address, fixups, start, externs, addresses):
    """Return 'same', 'unresolved', 'target' or 'different'."""
    size = len(original)
    if not size <= len(body) < size + MAX_PADDING:
        return 'different'
    ours, theirs, result = bytearray(body[:size]), bytearray(original), 'same'
    for fixup in fixups:
        at = fixup.offset - start
        if fixup.location not in WIDE_LOCATIONS or not 0 <= at <= size - 4:
            continue
        value = struct.unpack_from('<i', body, at)[0] + fixup.displacement
        target = struct.unpack_from('<i', original, at)[0]
        if is_relative(original, at):
            target += address + at + 4
        expected = None
        if fixup.target_method % 4 == 2:
            expected = symbol_address(externs[fixup.target_index], addresses)
        if expected is None:
            result = 'unresolved' if result == 'same' else result
        elif (expected + value - target) & 0xffffffff:
            result = 'target'
        ours[at:at + 4] = theirs[at:at + 4] = bytes(4)
    return result if ours == theirs else 'different'


def compare_module(blob, image, functions, addresses):
    module, publics, results = read_module(blob), {}, {}
    for public in module.publics:
        publics.setdefault(public.segment, []).append((public.offset, public.symbol))
    for segment, symbols in publics.items():
        if not module.segments[segment]:
            continue
        data = bytes(module.segments[segment].data)
        fixups = [f for f in module.fixups if f.segment == segment]
        symbols.sort()
        ends = [offset for offset, _ in symbols[1:]] + [len(data)]
        for (start, symbol), end in zip(symbols, ends):
            name = next((n for n in spellings(symbol) if n in functions), None)
            if name:
                address, size = functions[name]
                results[name] = compare(data[start:end], image[address:address + size],
                                        address, fixups, start, module.externs, addresses)
    return results


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--payload', type=Path, required=True, help='extracted payload.bin')
    parser.add_argument('--compiler', default='wcc386')
    parser.add_argument('--jobs', type=int, default=os.cpu_count())
    parser.add_argument('--list', action='store_true', help='also print the matching functions')
    parser.add_argument('flags', nargs='*', help='wcc386 switches (default: those of ef2000-wcc)')
    args = parser.parse_args(argv)
    image = args.payload.read_bytes()
    functions, addresses = read_symbols(ROOT)
    flags = [*COMMON, *(args.flags or [f for f in FLAGS if f not in COMMON])]
    results, failed = {}, []
    with tempfile.TemporaryDirectory() as directory:
        header = Path(directory) / 'abi.h'
        header.write_text(confirmed_abi_pragmas())

        def build(source):
            target = Path(directory) / (source.stem + '.obj')
            done = subprocess.run([args.compiler, *flags, f'-i={ROOT / "decomp/include"}', f'-fi={header}',
                                   f'-fo={target}', str(source)], capture_output=True, check=False)
            return source.stem, target.read_bytes() if done.returncode == 0 and target.exists() else None

        with ThreadPoolExecutor(args.jobs) as pool:
            for stem, blob in pool.map(build, sorted((ROOT / 'decomp/src').glob('*.c'))):
                if blob is None:
                    failed.append(stem)
                else:
                    results.update(compare_module(blob, image, functions, addresses))
    if failed:
        print(f'{len(failed)} modules do not compile: {" ".join(failed[:8])}', file=sys.stderr)
    for kind, text in (('same', 'identical'), ('unresolved', 'identical but for unresolved names'),
                       ('target', 'identical code, other address'), ('different', 'different')):
        names = sorted(n for n, r in results.items() if r == kind)
        print(f'{len(names):5} functions {sum(functions[n][1] for n in names):8} bytes  {text}')
        if args.list and kind != 'different':
            print(''.join(f'        0x{functions[n][0]:06x} {functions[n][1]:5} {n}\n' for n in names), end='')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
