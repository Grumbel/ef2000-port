#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception
"""Generate the native indirect-call fallback table (decomp_callbacks.c).

The native runtime dispatches guest function pointers (window callbacks,
key handlers, script hooks) by address.  Addresses without a hand-written
case used to stop the run at a guest boundary.  This table covers every
recovered function whose signature is plain Watcom register arguments
(EAX, EDX, EBX, ECX in order, integer types, no stack bytes) and whose C
definition takes those registers or a leading part of them, so the
dispatchers can call it with the register values they already have.

The table keeps its functions alive under --gc-sections, so the build
writes it twice: empty for a baseline link, then restricted to the
functions whose call closure in the linked objects resolves (--baseline).
References are weak as well: a function outside the link resolves to
NULL and keeps stopping at the boundary.
"""
import argparse
import csv
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
REGISTERS = (('EAX', 'AX', 'AL'), ('EDX', 'DX', 'DL'),
             ('EBX', 'BX', 'BL'), ('ECX', 'CX', 'CL'))
INTEGER_TYPES = {'void', 'ef_addr32', 'uint8_t', 'uint16_t', 'uint32_t',
                 'int8_t', 'int16_t', 'int32_t', 'int', 'unsigned',
                 'unsigned int'}
DEFINITION = re.compile(
    r'^(?P<ret>[A-Za-z_][\w ]*?)\s+(?P<name>[A-Za-z_]\w*)\s*\((?P<params>[^)]*)\)\s*\{',
    re.M)


def read_tsv(path):
    with path.open(newline='') as stream:
        return list(csv.DictReader(stream, delimiter='\t'))


def register_arity(inputs):
    if not inputs:
        return 0
    fields = inputs.split(',')
    if len(fields) > len(REGISTERS):
        return None
    for index, field in enumerate(fields):
        register, _, kind = field.partition(':')
        if register not in REGISTERS[index] or kind not in INTEGER_TYPES:
            return None
    return len(fields)


def parse_params(text):
    text = ' '.join(text.split())
    if text in ('', 'void'):
        return []
    params = []
    for part in text.split(','):
        part = part.strip()
        match = re.fullmatch(r'(?:const\s+)?([A-Za-z_][\w ]*?)\s+[A-Za-z_]\w*', part)
        if not match or match.group(1) not in INTEGER_TYPES:
            return None
        params.append(match.group(1))
    return params


def c_definitions(src, returns=INTEGER_TYPES):
    found = {}
    for path in sorted(src.glob('*.c')):
        text = path.read_text(errors='replace')
        for match in DEFINITION.finditer(text):
            ret = ' '.join(match.group('ret').split())
            if ret.startswith('static') or ret.startswith('EF_'):
                continue
            ret = ret.replace('extern ', '')
            if ret not in returns:
                continue
            params = parse_params(match.group('params'))
            if params is None:
                continue
            name = match.group('name')
            # A name defined twice (static helpers aside) is ambiguous.
            found[name] = None if name in found else (ret, params)
    return {name: value for name, value in found.items() if value}


def plain_register_pragma(body):
    """True for a pragma that only restates the default register order:
    parm [eax] [edx] [ebx] [ecx] (a prefix) and an EAX result."""
    if re.search(r'\b(caller|routine|8087|reverse)\b', body):
        return False
    parm = re.search(r'\bparm\s+((?:\[[^\]]*\]\s*)*)', body)
    if parm:
        registers = [r.strip() for r in re.findall(r'\[([^\]]*)\]', parm.group(1))
                     if r.strip()]
        if len(registers) > 4 or any(r != ('eax', 'edx', 'ebx', 'ecx')[i]
                                     for i, r in enumerate(registers)):
            return False
    value = re.search(r'\bvalue\s+\[([^\]]*)\]', body)
    return not value or value.group(1).strip() in ('eax', 'ax', 'al')


def pragma_names(abi):
    """Names with a pragma the register dispatch cannot follow."""
    names = set()
    for match in re.finditer(r'#pragma\s+aux\s+(\w+)\s+([^\n]*)', abi.read_text()):
        body = match.group(2)
        if ('parm' in body or 'value' in body) and not plain_register_pragma(body):
            names.add(match.group(1))
    return names


def entries(root):
    functions = {row['addr']: row for row in read_tsv(root / 'decomp/symbols/functions.tsv')}
    definitions = c_definitions(root / 'decomp/src')
    pragmas = pragma_names(root / 'decomp/include/ef_abi.h')
    result = []
    for row in read_tsv(root / 'decomp/symbols/signatures.tsv'):
        function = functions.get(row['addr'])
        if function is None or function['name'] != row['name']:
            continue
        if row['stack_bytes'] not in ('', '0') or row['name'] in pragmas:
            continue
        arity = register_arity(row['inputs'])
        definition = definitions.get(row['name'])
        # A body may drop trailing registers it never reads (EAX, EDX
        # used, EBX ignored); it then takes a prefix of the signature.
        if arity is None or definition is None or len(definition[1]) > arity:
            continue
        result.append((int(row["addr"], 16), row["name"], (definition[0], tuple(definition[1]))))
    return sorted(set(result))


def render(items, stubs=None, direct=None):
    out = ['/* SPDX' '-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */',
           '/* SPDX' '-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */',
           '',
           '/* Generated by tools/gen_native_callbacks.py; do not edit. */',
           '',
           '#include "decomp_callbacks.h"',
           '',
           '#include <stddef.h>',
           '#include <stdint.h>',
           '']
    if stubs:
        out += ['#include "ef_abi.h"', '',
                '/* ABI stubs the linked modules need but nothing defines. */', '']
        out += render_stubs(stubs, direct)
    else:
        out += ['typedef uint32_t ef_addr32;', '']
    for _, name, (ret, params) in items:
        args = ', '.join(f'{kind} a{i}' for i, kind in enumerate(params)) or 'void'
        out.append(f'extern {ret} {name}({args}) __attribute__((weak));')
    out.append('')
    for address, name, (ret, params) in items:
        call = f'{name}({", ".join(f"({kind})r[{i}]" for i, kind in enumerate(params))})'
        out.append(f'static uint32_t cb_{address:x}(const uint32_t *r)')
        if not params:
            out.append('{ (void)r; ' + (f'{call}; return 0u; }}' if ret == 'void'
                                         else f'return (uint32_t){call}; }}'))
        else:
            out.append('{ ' + (f'{call}; return 0u; }}' if ret == 'void'
                               else f'return (uint32_t){call}; }}'))
    out.append('')
    out.append('static const struct {')
    out.append('    uint32_t address;')
    out.append('    uint8_t arity;')
    out.append('    uint32_t (*call)(const uint32_t *r);')
    out.append('    const void *target;')
    out.append('} table[] = {')
    for address, name, (_, params) in items:
        out.append(f'    {{ 0x{address:08x}u, {len(params)}u, cb_{address:x}, (const void *)&{name} }},')
    if not items:
        out.append('    { 0u, 0u, NULL, NULL },')
    out.append('};')
    out.append('''
int ef_native_callback(uint32_t address, unsigned available, const uint32_t *registers,
                       uint32_t *result)
{
    size_t low = 0, high = sizeof(table) / sizeof(table[0]);
    while (low < high) {
        size_t mid = low + (high - low) / 2u;
        if (table[mid].address < address)
            low = mid + 1u;
        else
            high = mid;
    }
    if (low == sizeof(table) / sizeof(table[0]) || table[low].address != address ||
        table[low].target == NULL || table[low].arity > available)
        return 0;
    *result = table[low].call(registers);
    return 1;
}''')
    return '\n'.join(out) + '\n'


STUB_DECLARATION = re.compile(
    r'^(?P<ret>[A-Za-z_][\w ]*?[\w*])\s*\b(?P<name>[A-Za-z_]\w*)\s*\((?P<params>[^)]*)\)\s*;'
    r'[^\n]*?/\*\s*(?P<addr>0x[0-9a-fA-F]+)', re.M)
WATCALL = ('eax', 'edx', 'ebx', 'ecx')


def stub_declarations(root):
    """ABI stub prototypes from ef_abi.h with their original addresses and
    the register slot of each parameter (None: stop without forwarding)."""
    abi = (root / 'decomp/include/ef_abi.h').read_text()
    pragmas = {}
    for match in re.finditer(r'#pragma\s+aux\s+(\w+)\s+([^\n]*)', abi):
        pragmas.setdefault(match.group(1), []).append(match.group(2))
    result = {}
    for match in STUB_DECLARATION.finditer(abi):
        name = match.group('name')
        ret = ' '.join(match.group('ret').split())
        text = ' '.join(match.group('params').split())
        if 'EF_' in ret or '...' in text or name in result:
            continue
        params = [] if text in ('', 'void') else [part.strip() for part in text.split(',')]
        slots = None
        kinds = []
        for part in params:
            kind = re.fullmatch(r'(?:const\s+)?([A-Za-z_][\w ]*?)\s*\**\s*[A-Za-z_]\w*', part)
            kinds.append(kind.group(1) if kind and '*' not in part else None)
        order = list(WATCALL[:len(params)])
        for pragma in pragmas.get(name, ()):
            if 'parm' in pragma:
                registers = re.findall(r'parm\s+((?:\[\s*\w*\s*\]\s*)+)', pragma)
                order = re.findall(r'\[\s*(\w*)\s*\]', registers[0]) if registers else None
        if (order is not None and len(params) <= len(WATCALL) and len(order) == len(params)
                and all(kind in INTEGER_TYPES for kind in kinds)
                and all(register in WATCALL for register in order)):
            slots = [WATCALL.index(register) for register in order]
        result[name] = (ret, params, int(match.group('addr'), 16), slots)
    return result


def render_stubs(stubs, direct=None):
    out = []
    direct = direct or {}
    for target, (ret, params) in sorted(set(direct.values())):
        args = ', '.join(f'{kind} a{i}' for i, kind in enumerate(params)) or 'void'
        out.append(f'extern {ret} {target}({args});')
    if direct:
        out.append('')
    for name, (ret, params, address, slots) in sorted(stubs.items()):
        args = ', '.join(params) or 'void'
        names = [re.findall(r'\w+', part)[-1] for part in params]
        body = []
        if name in direct:
            call = f'{direct[name][0]}({", ".join(names)})'
            body.append(f'    (void){call};' if ret == 'void' else f'    return ({ret}){call};')
            out.append(f'{ret} {name}({args})\n{{\n' + '\n'.join(body) + '\n}\n')
            continue
        if slots is not None:
            body.append('    uint32_t r[4] = { 0u, 0u, 0u, 0u }, result;')
            for slot, arg in zip(slots, names):
                body.append(f'    r[{slot}] = (uint32_t){arg};')
            body.append(f'    if (ef_native_callback(0x{address:08x}u, {max(slots, default=-1) + 1}u, r, &result))')
            body.append('        return' + ('' if ret == 'void' else f' ({ret})result') + ';')
        else:
            for arg in names:
                body.append(f'    (void){arg};')
        body.append(f'    ef_native_boundary_stop(0x{address:08x}u);')
        if ret != 'void':
            body.append(f'    return ({ret})0;')
        out.append(f'{ret} {name}({args})\n{{\n' + '\n'.join(body) + '\n}\n')
    return out


def read_elf(path):
    """Return (sections by index, symbols, relocations by section) of an object."""
    sections = {}
    for line in subprocess.check_output(['readelf', '-SW', str(path)], text=True).splitlines():
        match = re.match(r'\s*\[\s*(\d+)\]\s+(\S+)', line)
        if match:
            sections[match.group(1)] = match.group(2)
    symbols = []
    for line in subprocess.check_output(['readelf', '-sW', str(path)], text=True).splitlines():
        fields = line.split()
        if len(fields) == 8 and fields[0].endswith(':'):
            symbols.append((fields[7], fields[3], fields[4], fields[6]))
    relocations = {}
    current = None
    for line in subprocess.check_output(['readelf', '-rW', str(path)], text=True).splitlines():
        match = re.match(r"Relocation section '\.rela?(\S+)'", line)
        if match:
            current = relocations.setdefault(match.group(1), [])
            continue
        fields = line.split()
        if current is not None and len(fields) >= 5 and re.fullmatch(r'[0-9a-f]+', fields[0]):
            current.append(fields[4])
    return sections, symbols, relocations


def linkable(items, objects, baseline, declarations):
    """Drop entries whose call closure in OBJECTS reaches a symbol that
    neither the objects nor the libraries of the BASELINE link provide.
    Missing ABI stubs with a known address are generated: they forward to
    the table or stop at the boundary.  Returns (entries, stubs)."""
    provided = set()
    for line in subprocess.check_output(['nm', str(baseline)], text=True).splitlines():
        provided.add(line.split()[-1])
    for line in subprocess.check_output(['nm', '-D', str(baseline)], text=True).splitlines():
        provided.add(line.split()[-1].split('@')[0])
    globals_, nodes, stubs = {}, {}, {}
    parsed = []
    for obj in objects:
        sections, symbols, relocations = read_elf(obj)
        parsed.append((obj, sections, symbols, relocations))
        for name, _kind, bind, index in symbols:
            if bind in ('GLOBAL', 'WEAK') and index not in ('UND', 'ABS') and name:
                target = (obj, sections.get(index, 'COM'))
                if bind == 'GLOBAL' or name not in globals_:
                    globals_[name] = target
    for obj, sections, symbols, relocations in parsed:
        local = {name: (obj, sections.get(index)) for name, _kind, bind, index in symbols
                 if bind == 'LOCAL' and index.isdigit() and name}
        names = set(sections.values())
        for section, targets in relocations.items():
            edges = nodes.setdefault((obj, section), set())
            for target in targets:
                if target in local:
                    edges.add(local[target])
                elif target in names:
                    edges.add((obj, target))
                elif target in globals_:
                    edges.add(globals_[target])
                elif target in declarations:
                    stubs[target] = declarations[target]
                elif target not in provided:
                    edges.add(('missing', target))
    bad = {node for node in nodes if any(edge[0] == 'missing' for edge in nodes[node])}
    callers = {}
    for node, edges in nodes.items():
        for edge in edges:
            callers.setdefault(edge, set()).add(node)
    pending = list(bad)
    while pending:
        for caller in callers.get(pending.pop(), ()):
            if caller not in bad:
                bad.add(caller)
                pending.append(caller)
    good = {name for name, target in globals_.items() if target not in bad}
    return [item for item in items if item[1] in good], stubs, good


def direct_forwards(root, stubs, good):
    """Stubs whose address names a linked C body with the same integer
    parameters (stack arguments included): call it instead of stopping."""
    functions = {int(row['addr'], 16): row['name']
                 for row in read_tsv(root / 'decomp/symbols/functions.tsv')}
    # A void stub may also call a body that returns a register pair
    # (uint64_t): the stub's caller reads no result.
    definitions = c_definitions(root / 'decomp/src', INTEGER_TYPES | {'uint64_t'})
    result = {}
    for name, (ret, params, address, _slots) in stubs.items():
        target = functions.get(address)
        definition = definitions.get(target)
        if target is None or definition is None or target not in good:
            continue
        kinds = [re.fullmatch(r'(?:const\s+)?([A-Za-z_][\w ]*?)\s*[A-Za-z_]\w*', part)
                 for part in params]
        if any(kind is None or kind.group(1) not in INTEGER_TYPES for kind in kinds):
            continue
        if len(definition[1]) != len(params) or (definition[0] == 'void' and ret != 'void'):
            continue
        if definition[0] == 'uint64_t' and ret != 'void':
            continue
        result[name] = (target, (definition[0], tuple(definition[1])))
    return result


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('output', type=Path, help='C file to write')
    parser.add_argument('--empty', action='store_true',
                        help='write an empty table (for the baseline link)')
    parser.add_argument('--baseline', type=Path,
                        help='an executable linked with the empty table')
    parser.add_argument('objects', type=Path, nargs='*',
                        help='objects of the final link (with --baseline)')
    args = parser.parse_args(argv)
    items = [] if args.empty else entries(ROOT)
    stubs, direct = {}, {}
    if args.baseline:
        wanted = items
        items, stubs, good = linkable(items, args.objects, args.baseline,
                                      stub_declarations(ROOT))
        direct = direct_forwards(ROOT, stubs, good)
        # The game stops when it calls one of these through a pointer.
        kept = {item[0] for item in items}
        for address, name, _ in wanted:
            if address not in kept:
                print(f'no native callback for 0x{address:x} {name}: '
                      'something it calls or uses does not link')
    args.output.write_text(render(items, stubs, direct))
    print(f'{args.output}: {len(items)} callbacks, {len(stubs)} stubs, '
          f'{len(direct)} forwarded')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
