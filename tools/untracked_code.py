#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception

"""Find original code that tracked functions call but functions.tsv lacks.

The status percentages divide by the bytes of the functions.tsv rows, so code
without a row is invisible to them (the in-flight options page 0x66e30..0x684d0
was missing for that reason). This scans the direct CALL/JMP rel32 targets of
every tracked row in the initialised image; a target outside every row is an
untracked entry. The result goes to decomp/symbols/untracked-calls.tsv (only
addresses, sizes and caller addresses), which `decomp_status.py status` reads
without needing the image. --check fails when the file is stale or lists any
target, so new gaps show up in review.

This is a decoding inventory: only direct calls from decoded tracked bodies
count. Code reached only through pointers or jump tables is not found.
"""

import argparse
import bisect
import csv
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parent.parent
FUNCTIONS = ROOT / 'decomp/symbols/functions.tsv'
OUTPUT = ROOT / 'decomp/symbols/untracked-calls.tsv'
DEFAULT_IMAGE = ROOT / 'local/startup-nosound-02/payload.bin'
LINE = re.compile(r'^\s*([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)\s*(\S+)\s*(.*)$')
HEADER = ('target', 'gap_start', 'gap_end', 'gap_bytes', 'callers')


def read_rows(path):
    with path.open(newline='') as stream:
        rows = [(int(row['addr'], 16), int(row['size']))
                for row in csv.DictReader(stream, delimiter='\t')]
    return sorted(rows)


def spans(rows, slack=64):
    """Merge rows into decoding spans; objdump re-synchronises over small gaps."""
    merged = []
    for start, size in rows:
        end = start + size
        if merged and start <= merged[-1][1] + slack:
            merged[-1][1] = max(merged[-1][1], end)
        else:
            merged.append([start, end])
    return merged


def scan(image, rows, objdump='objdump'):
    starts = [start for start, _ in rows]

    def inside(address):
        index = bisect.bisect_right(starts, address) - 1
        return index >= 0 and address < rows[index][0] + rows[index][1]

    low, high = rows[0][0], max(start + size for start, size in rows)
    targets = {}
    for start, end in spans(rows):
        output = subprocess.run(
            [objdump, '-D', '-b', 'binary', '-m', 'i386', '-M', 'intel', '-w',
             f'--start-address={start:#x}', f'--stop-address={end:#x}', str(image)],
            capture_output=True, text=True, check=True).stdout
        for line in output.splitlines():
            match = LINE.match(line)
            if not match or match.group(3) not in ('call', 'jmp'):
                continue
            address = int(match.group(1), 16)
            raw = match.group(2).split()
            if raw[0] not in ('e8', 'e9') or len(raw) != 5 or not inside(address):
                continue
            target = (address + 5 + int.from_bytes(bytes.fromhex(''.join(raw[1:])),
                                                    'little', signed=True)) & 0xffffffff
            if low <= target < high and not inside(target):
                targets.setdefault(target, set()).add(address)
    result = []
    for target in sorted(targets):
        index = bisect.bisect_right(starts, target) - 1
        gap_start = rows[index][0] + rows[index][1] if index >= 0 else low
        gap_end = rows[index + 1][0] if index + 1 < len(rows) else high
        result.append((target, gap_start, gap_end, sorted(targets[target])))
    return result


def render(found):
    lines = ['\t'.join(HEADER)]
    for target, gap_start, gap_end, callers in found:
        lines.append('\t'.join((f'0x{target:08x}', f'0x{gap_start:08x}', f'0x{gap_end:08x}',
                                str(gap_end - gap_start),
                                ','.join(f'{caller:x}' for caller in callers))))
    return '\n'.join(lines) + '\n'


def read_inventory(path=OUTPUT):
    """Rows of untracked-calls.tsv, or None when the file does not exist."""
    if not path.exists():
        return None
    with path.open(newline='') as stream:
        return list(csv.DictReader(stream, delimiter='\t'))


def gap_bytes(rows):
    """Bytes between consecutive rows (code, data or padding: not classified)."""
    total = 0
    end = None
    for start, size in rows:
        if end is not None and start > end:
            total += start - end
        end = max(end or 0, start + size)
    return total


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--image', type=Path, default=DEFAULT_IMAGE,
                        help='initialised payload.bin (file offset = guest address)')
    parser.add_argument('--functions', type=Path, default=FUNCTIONS)
    parser.add_argument('--output', type=Path, default=OUTPUT)
    parser.add_argument('--objdump', default='objdump')
    parser.add_argument('--check', action='store_true',
                        help='fail if the inventory is stale or lists untracked targets')
    args = parser.parse_args(argv)
    rows = read_rows(args.functions)
    text = render(scan(args.image, rows, args.objdump))
    count = text.count('\n') - 1
    if args.check:
        current = args.output.read_text() if args.output.exists() else ''
        if current != text:
            print(f'{args.output}: stale; rerun tools/untracked_code.py', file=sys.stderr)
            return 1
        if count:
            print(f'{count} untracked call target(s); see {args.output}', file=sys.stderr)
            return 1
        return 0
    args.output.write_text(text)
    print(f'{args.output}: {count} untracked call target(s)')
    return 0


if __name__ == '__main__':
    sys.exit(main())
