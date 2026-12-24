#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception

"""Write a DOS executable that runs the recovered C compiled by OpenWatcom.

The result keeps the FlashTek X-32 loader, the data and the few remaining
routines of the user's own _EF2000.EXE. The compiled C follows the cleared
data in the same flat segment, so the DOS build uses the same link as the
hybrid. The output contains proprietary data: never commit or publish it.
"""

import argparse
import csv
import json
from pathlib import Path
import struct
import sys

try:
    from . import efpatch, extract_image, hybrid_link
    from .flirt_match import OMFError
except ImportError:
    import efpatch
    import extract_image
    import hybrid_link
    from flirt_match import OMFError


ROOT = Path(__file__).resolve().parent.parent
PAGE = 0x1000
# The first loader stage passes the length of the image to the second one.
STAGE1_LENGTH = 0x34
# The loader's own copy of _end, relative to its data segment. Pages above it
# count as illegal addresses.
LOADER_END = 0x13c
# mov ecx,_end and mov edi,_edata of the X-32 startup code clear the BSS.
STARTUP_END = 0x148
STARTUP_EDATA = 0x167
# call that runs the initializers, the first call after the stack is set up
STARTUP_CALL = 0x1bd


def replace_u32(data, offset, old, new):
    if extract_image.u32(data, offset) != old:
        raise ValueError(f'unexpected image boundary at {offset:#x}')
    struct.pack_into('<I', data, offset, new)


def lock_stub(address, start, target):
    """Code that locks [start, address) in memory and continues at target.

    The loader pages the image in from disk. Interrupt handlers must not hit
    a missing page, and the sound library locks only the addresses of its
    original code. X-32 function 252Bh/0501h locks ECX, length EDX.
    """
    code = bytearray(b'\x60')                                    # pushad
    code += b'\xb8' + struct.pack('<I', 0x252b)                  # mov eax
    code += b'\xbb' + struct.pack('<I', 0x501)                   # mov ebx
    code += b'\xb9' + struct.pack('<I', start)                   # mov ecx
    size_at = len(code) + 1
    code += b'\xba' + bytes(4)                                   # mov edx
    code += b'\xcd\x21\x61'                                      # int 21h; popad
    code += b'\xe9' + struct.pack('<i', target - (address + len(code) + 5))
    struct.pack_into('<I', code, size_at, address + len(code) - start)
    return bytes(code)


def add_lock_stub(image, writes, arena_base):
    """Run the lock stub before the initializers; return all writes."""
    if image[STARTUP_CALL] != 0xe8:
        raise ValueError('unexpected startup code')
    after = STARTUP_CALL + 5
    target = after + struct.unpack_from('<i', image, STARTUP_CALL + 1)[0]
    address = max(offset + len(data) for offset, data in writes)
    return writes + [
        (address, lock_stub(address, arena_base, target)),
        (STARTUP_CALL + 1, struct.pack('<i', address - after))]


def grow_executable(executable, layout, writes):
    """Return the executable with all writes applied and its image enlarged.

    The file spells out the BSS as zeros, because the loader knows only one
    initialized range and the compiled code lies behind the BSS.
    """
    old_edata, old_end = layout['initialized_size'], layout['bss_end']
    end = max([old_end] + [offset + len(data) for offset, data in writes])
    end = (end + PAGE - 1) & ~(PAGE - 1)
    start = layout['payload_file_offset']
    head = bytearray(executable[:start])
    image = bytearray(executable[start:start + old_edata]).ljust(end, b'\0')
    for offset, data in writes:
        image[offset:offset + len(data)] = data
    header = layout['stage2_file_offset'] + layout['stage2_data_offset']
    replace_u32(head, STAGE1_LENGTH, old_edata, end)
    replace_u32(head, header + 4, old_edata, end)
    replace_u32(head, header + 8, old_end, end)
    replace_u32(head, header + LOADER_END, old_end, end)
    replace_u32(image, STARTUP_END, old_end, end)
    replace_u32(image, STARTUP_EDATA, old_edata, end)
    return bytes(head + image)


def build(executable, object_dir, keep_original=()):
    """keep_original: addresses of functions that keep the original code."""
    manifest, images = extract_image.extract(executable)
    image, layout = images['payload.bin'], manifest['layout']
    objects = [(path, 'hand') for path in sorted(object_dir.glob('*.obj'))]
    if not objects:
        raise ValueError(f'no recovered OpenWatcom objects in {object_dir}')
    symbols = ROOT / 'decomp/symbols'
    abi_header = ROOT / 'decomp/include/ef_abi.h'
    exclusions = hybrid_link.load_exclusions(symbols / 'hybrid-exclude.tsv', len(image))
    exclusions.update((address, 'kept on request') for address in keep_original)
    arena_base = (layout['bss_end'] + PAGE - 1) & ~(PAGE - 1)
    blob, report = hybrid_link.link(
        objects, hybrid_link.read_tsv(symbols / 'functions.tsv'),
        hybrid_link.read_tsv(symbols / 'globals.tsv'), {}, image,
        hybrid_link.load_abi_aliases(abi_header),
        arena_base=arena_base,
        explicit_excludes=exclusions,
        signatures=hybrid_link.read_tsv(symbols / 'signatures.tsv'),
        variadic_names=hybrid_link.load_variadic_names(abi_header),
        routine_pragmas=hybrid_link.load_routine_pragmas(abi_header),
        explicit_register_results=hybrid_link.load_explicit_register_results(abi_header))
    writes = add_lock_stub(
        image, efpatch.decode(blob, image, hybrid_link.GUEST_SIZE), arena_base)
    return grow_executable(executable, layout, writes), report


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('executable', type=Path, help='original _EF2000.EXE')
    parser.add_argument('--objects', type=Path, required=True,
                        help='directory of compiled OpenWatcom .obj files')
    parser.add_argument('-o', '--output', type=Path, required=True)
    parser.add_argument('--report', type=Path, help='write the link report as JSON')
    args = parser.parse_args(argv)
    try:
        data, report = build(args.executable.read_bytes(), args.objects)
        args.output.write_bytes(data)
        if args.report:
            args.report.write_text(json.dumps(report, indent=2) + '\n')
    except (OSError, ValueError, csv.Error, OMFError) as error:
        parser.exit(1, f'dos_exe: {error}\n')
    print('dos_exe: %d recovered C functions from %d of %d modules, %d bytes' % (
        report['functions_redirected'], report['linked_modules'],
        report['object_modules'], len(data)), file=sys.stderr)


if __name__ == '__main__':
    main()
