#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception

"""Sort the differences of a lockstep run of the original and the hybrid.

``ef2000-unicorn-cpp --lockstep PATCH --lockstep-sync ADDR --lockstep-report
TSV`` runs the original up to a flight, forks, writes the hybrid's EFPATCH1
into one half and compares the whole guest RAM once per frame.  Both sides get
timer ticks and scripted input only when the sync function is entered.  The
rows of the report are the bytes that differ in a frame.

This tool names them after decomp/symbols/globals.tsv and separates

  rounding  doubles or floats that differ in the last digits: OpenWatcom and
            the original's compiler keep other values in the 80-bit registers
  arena     pointers into the hybrid's own code and data
  known     cells that hold a stack pointer or stale register halves and are
            explained in KNOWN
  other     everything else, which needs a look

With --lockstep-resync the hybrid starts every frame from the original's RAM,
so each frame is a test of its own; without it the differences add up.
"""

import argparse
import bisect
import collections
import csv
import math
from pathlib import Path
import struct

ROOT = Path(__file__).resolve().parent.parent


# Differences without a meaning for the game: (first, end, reason).
KNOWN = (
    (0x158f4a, 0x158f4c, 'unused upper half of the page selector, a stale register'),
    (0x159064, 0x159068, 'stack pointer saved by the shape stream'),
    (0x17d624, 0x17e1d4, 'private stack of the sound library timer interrupt'),
)


def known(address, size):
    return any(first <= address and address + size <= end for first, end, _ in KNOWN)


def load_names(path):
    names = []
    with open(path, encoding='utf-8') as stream:
        rows = csv.DictReader((line for line in stream if not line.startswith('#')), delimiter='\t')
        for row in rows:
            if row['name']:
                names.append((int(row['addr'], 16), row['name']))
    names.sort()
    return names


def name_of(names, address, reach=64):
    index = bisect.bisect_right(names, (address, '\xff')) - 1
    if index >= 0 and address - names[index][0] < reach:
        offset = address - names[index][0]
        return names[index][1] + (f'+0x{offset:x}' if offset else '')
    return ''


def rounding(original, hybrid, relative, absolute):
    """Whether all differing bytes belong to doubles or floats that are nearly equal."""
    differ = [i for i in range(len(original)) if original[i] != hybrid[i]]
    for size, code in ((8, '<d'), (4, '<f')):
        # A float has 24 bits, one unit in the last place is 6e-8 of it.
        limit = relative if size == 8 else max(relative, 2.5e-7)
        for phase in range(size):
            good = True
            worst = 0.0
            for start in sorted({(i - phase) // size * size + phase for i in differ}):
                if start < 0 or start + size > len(original):
                    good = False
                    break
                a = struct.unpack_from(code, original, start)[0]
                b = struct.unpack_from(code, hybrid, start)[0]
                if not (math.isfinite(a) and math.isfinite(b)) or max(abs(a), abs(b)) > 1e15:
                    good = False
                    break
                largest = max(abs(a), abs(b))
                if largest < 1e-30:   # an integer or a pointer reads as a tiny number
                    good = False
                    break
                error = abs(a - b)
                if error > absolute and error > limit * largest:
                    good = False
                    break
                worst = max(worst, error / largest if error > absolute else 0.0)
            if good and differ:
                return worst
    return None


def in_arena(original, hybrid, low, high):
    for start in range(0, len(hybrid) - 3):
        value = struct.unpack_from('<I', hybrid, start)[0]
        if low <= value < high and original[start:start + 4] != hybrid[start:start + 4]:
            return True
    return False


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('report', type=Path)
    parser.add_argument('--relative', type=float, default=1e-9,
                        help='largest relative error that counts as rounding (default 1e-9)')
    parser.add_argument('--absolute', type=float, default=1e-12,
                        help='largest absolute error that counts as rounding (default 1e-12)')
    parser.add_argument('--arena', default='0x3000000:0x3200000', help='LOW:HIGH of the hybrid arena')
    parser.add_argument('--globals', type=Path, default=ROOT / 'decomp/symbols/globals.tsv')
    parser.add_argument('--limit', type=int, default=60, help='addresses to list per class')
    parser.add_argument('--rounding', action='store_true', help='list the rounding class too')
    args = parser.parse_args()
    names = load_names(args.globals)
    low, high = (int(part, 0) for part in args.arena.split(':'))
    classes = {'other': {}, 'arena': {}, 'known': {}, 'rounding': {}}
    frames = collections.defaultdict(set)
    worst = 0.0
    with args.report.open(encoding='ascii') as stream:
        for row in csv.DictReader(stream, delimiter='\t'):
            if row['frame'].startswith('#'):
                print(row['frame'][2:] + ': the clocks are apart, later rows are left out')
                break
            if not row['hybrid'] or len(row['hybrid']) != len(row['original']):
                print(f"unfinished row in frame {row['frame']}: the run was stopped")
                break
            original, hybrid = bytes.fromhex(row['original']), bytes.fromhex(row['hybrid'])
            error = rounding(original, hybrid, args.relative, args.absolute)
            if known(int(row['address'], 16), int(row['size'])):
                kind = 'known'
            elif error is not None:
                kind = 'rounding'
                worst = max(worst, error)
            elif in_arena(original, hybrid, low, high):
                kind = 'arena'
            else:
                kind = 'other'
            address = int(row['address'], 16)
            entry = classes[kind].setdefault(address, [int(row['frame']), 0, row])
            entry[1] += 1
            frames[kind].add(int(row['frame']))
    for kind in ('other', 'arena', 'known', 'rounding'):
        print(f'{kind}: {len(classes[kind])} addresses in {len(frames[kind])} frames'
              + (f', largest relative error {worst:.2g}' if kind == 'rounding' else ''))
        if kind == 'rounding' and not args.rounding:
            continue
        for address, (first, count, row) in sorted(classes[kind].items(),
                                                   key=lambda item: item[1][0])[:args.limit]:
            skip = 2 * (address - int(row['context'], 16))
            length = 2 * min(int(row['size']), 16)
            print(f"  0x{address:08x} {row['size']:>4} bytes  first frame {first:<5} {count:>5} times  "
                  f"{row['original'][skip:skip + length]} -> {row['hybrid'][skip:skip + length]}  "
                  f"{name_of(names, address)}")
    return 1 if classes['other'] else 0


if __name__ == '__main__':
    raise SystemExit(main())
