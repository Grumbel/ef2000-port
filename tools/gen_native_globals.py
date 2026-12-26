#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception
"""Generate decomp/include/ef_native_globals_gen.h.

The native build maps named globals onto guest RAM with macros
(ef_native_*.h); the hybrid build binds the same names by link address.
This writes a macro for every extern in ef_globals.h that no hand-written
native header maps yet, at the address its declaration comment or
decomp/symbols/globals.tsv gives.  Scalars and arrays keep their C type
(sizeof included); an array of unknown size becomes a pointer to its
first element.  Names a source file maps itself, or uses inside a static
or file-scope initializer (where a macro is no constant expression), stay
unmapped.
"""
import argparse
import csv
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
INCLUDE = ROOT / 'decomp/include'
OUTPUT = INCLUDE / 'ef_native_globals_gen.h'
EXTERN = re.compile(
    r'^extern\s+(?P<type>[^;()]*?)\s*\b(?P<name>g_\w+)\s*(?P<dims>(?:\[[^\]]*\])*)\s*;'
    r'(?P<rest>[^\n]*)', re.M)
ADDRESS = re.compile(r'/\*\s*(0x[0-9a-fA-F]+)')


def table_addresses():
    with (ROOT / 'decomp/symbols/globals.tsv').open(newline='') as stream:
        rows = csv.reader(stream, delimiter='\t')
        result = {}
        for row in rows:
            if len(row) > 3 and row[0].startswith('0x'):
                result.setdefault(row[3], int(row[0], 16))
        return result


def mapped_names():
    names = set()
    for header in INCLUDE.glob('ef_native_*.h'):
        if header == OUTPUT:
            continue
        names.update(re.findall(r'^\s*#\s*define\s+(g_\w+)', header.read_text(), re.M))
    return names


def statement_start(text, position):
    """Start of the declaration that holds POSITION, skipping balanced
    braces (a struct type), and whether it lies at file scope."""
    depth = 0
    index = position - 1
    while index >= 0:
        char = text[index]
        if char == '}':
            depth += 1
        elif char == '{':
            if depth == 0:
                return index + 1, False
            depth -= 1
        elif char == ';' and depth == 0:
            break
        index -= 1
    start = index + 1
    level = 0
    for char in text[:start]:
        level += {'{': 1, '}': -1}.get(char, 0)
    return start, level == 0


def address_names():
    """Globals whose address a source takes with EF_GLOBAL_ADDRESS."""
    names = set()
    for path in (ROOT / 'decomp/src').glob('*.c'):
        names.update(re.findall(r'\bEF_GLOBAL_ADDRESS\(\s*(g_\w+)\s*\)', path.read_text()))
    return names


def source_names():
    """g_ names that decomp/src maps itself (a local #define) or uses in a
    static or file-scope initializer."""
    names = set()
    for path in (ROOT / 'decomp/src').glob('*.c'):
        text = path.read_text(errors='replace')
        names.update(re.findall(r'^\s*#\s*define\s+(g_\w+)', text, re.M))
        for match in re.finditer(r'=\s*\{', text):
            start, file_scope = statement_start(text, match.start())
            if not file_scope and not re.search(r'\bstatic\b', text[start:match.start()]):
                continue
            depth, end = 0, match.end() - 1
            while end < len(text):
                depth += {'{': 1, '}': -1}.get(text[end], 0)
                if depth == 0:
                    break
                end += 1
            body = re.sub(r'\bEF_GLOBAL_ADDRESS\(\s*g_\w+\s*\)', '', text[match.end():end])
            names.update(re.findall(r'\bg_\w+', body))
    return names


def macro(kind, dims, address):
    location = f'0x{address:08x}u'
    if 0x12ddb5 <= address < 0x1329ec:
        location = f'EF_LOCALIZED({location})'
    pointer = f'ef_guest_memory_ptr({location})'
    if not dims:
        return f'(*({kind} *){pointer})'
    if dims[0] == '':
        rest = ''.join(f'[{dim}]' for dim in dims[1:])
        return f'(({kind} (*){rest}){pointer})' if rest else f'(({kind} *){pointer})'
    return f'(*({kind} (*){"".join(f"[{dim}]" for dim in dims)}){pointer})'


def render():
    addresses = table_addresses()
    skip = mapped_names() | source_names()
    wanted = address_names()
    lines = []
    constants = []
    seen = set()
    constant_seen = set()
    text = (INCLUDE / 'ef_globals.h').read_text()
    for match in EXTERN.finditer(text):
        name = match.group('name')
        kind = ' '.join(match.group('type').split())
        found = ADDRESS.search(match.group('rest'))
        address = int(found.group(1), 16) if found else addresses.get(name)
        if address is None:
            continue
        if name in wanted and name not in constant_seen:
            constant_seen.add(name)
            constants.append(f'#define EF_ADDRESS_{name} 0x{address:08x}u')
        if name in skip or name in seen or '*' in kind:
            continue
        seen.add(name)
        dims = [dim.strip() for dim in re.findall(r'\[([^\]]*)\]', match.group('dims'))]
        lines.append(f'#define {name} {macro(kind, dims, address)}')
    return '\n'.join([
        '/* SPDX' '-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */',
        '/* SPDX' '-License-Identifier: LicenseRef-EF2000-Derived */',
        '',
        '/* Generated by tools/gen_native_globals.py from ef_globals.h; do not edit.',
        ' * Native build only: maps the ef_globals.h externs that no other',
        ' * ef_native_*.h maps onto guest RAM, and the EF_ADDRESS_ constants',
        ' * EF_GLOBAL_ADDRESS needs.  Included by ef_native_globals.h. */',
        '',
        '#ifndef EF_NATIVE_GLOBALS_GEN_H',
        '#define EF_NATIVE_GLOBALS_GEN_H',
        '',
        '#include "ef_mem.h"',
        '',
        *lines,
        '',
        '/* Guest addresses for EF_GLOBAL_ADDRESS (ef_guest_memory.h). */',
        *constants,
        '',
        '#endif',
        ''])


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--check', action='store_true',
                        help='fail if the header is out of date')
    args = parser.parse_args(argv)
    content = render()
    if args.check:
        if not OUTPUT.exists() or OUTPUT.read_text() != content:
            print(f'{OUTPUT} is out of date; run {Path(__file__).name}', file=sys.stderr)
            return 1
        return 0
    OUTPUT.write_text(content)
    print(f'{OUTPUT}: {content.count("#define g_")} globals')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
