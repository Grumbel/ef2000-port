#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception
"""Build and run the host tests of recovered modules.

tests/decomp_host_tests.txt names the modules that each
tests/decomp_NAME_test.c links; the test supplies the other functions that
those modules use. Globals which the test does not define are zero, and a function
that nobody supplies crashes the test only when it is called. This is the only list: the flake check, CTest and the
development shell all call this script.
"""
import argparse
import os
import re
import shlex
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FLAGS = ('-std=c11 -O2 -Wall -Wextra -Werror -Wno-error=int-to-pointer-cast '
         '-Wno-unused-function -Wno-unused-parameter '
         '-DEF_DECOMP_HOST_TEST=1 -ffunction-sections -fdata-sections '
         '-Idecomp/include').split()


def read_list(path):
    """Test name -> modules, and the names marked as out of date."""
    tests, stale = {}, []
    for line in path.read_text().splitlines():
        line = line.partition('#')[0]
        if line.strip():
            name, _, modules = line.partition(':')
            name = name.strip()
            if name.startswith('-'):
                name = name[1:]
                stale.append(name)
            tests[name] = modules.split()
    return tests, stale


def definitions(root):
    """Function name -> module, to point out where a function moved."""
    result = {}
    pattern = re.compile(r'^(?!static)[A-Za-z_][\w \*]*?\b(\w+)\s*\([^;{}]*\)\s*\{', re.M)
    for path in sorted((root / 'decomp/src').glob('*.c')):
        for match in pattern.finditer(path.read_text()):
            result.setdefault(match[1], path.stem)
    return result


def build_globals(compiler, work):
    """An object with a weak zero definition of every ef_globals.h extern."""
    header = (ROOT / 'decomp/include/ef_globals.h').read_text()
    header = re.sub(r'/\*.*?\*/', ' ', header, flags=re.S)
    lines = ['#include "ef_globals.h"', '#pragma GCC diagnostic ignored "-Wpragmas"']
    for match in re.finditer(r'^extern\s+([^;(]+);', header, re.M):
        declaration = match[1].replace('[]', '[256]')
        lines.append(f'__attribute__((weak)) {declaration};')
    source = work / 'globals.c'
    source.write_text('\n'.join(lines) + '\n')
    subprocess.run([*compiler, *FLAGS, '-c', str(source), '-o', str(work / 'globals.o')],
                   cwd=ROOT, check=True)


def run_test(name, modules, compiler, work):
    """An error message, or None if the test passes."""
    sources = [f'tests/decomp_{name}_test.c'] + [f'decomp/src/{m}.c' for m in modules]
    missing = [source for source in sources if not (ROOT / source).exists()]
    if missing:
        return f'no such file: {" ".join(missing)}'
    program = work / name
    built = subprocess.run([*compiler, *FLAGS, *sources, str(work / 'globals.o'), '-Wl,--gc-sections',
                            '-no-pie', '-Wl,--warn-unresolved-symbols', '-lm', '-o', str(program)], cwd=ROOT, capture_output=True, text=True)
    if built.returncode:
        return built.stderr
    try:
        ran = subprocess.run([str(program)], cwd=work, capture_output=True, text=True, timeout=60)
    except subprocess.TimeoutExpired:
        return 'timed out'
    if ran.returncode:
        message = f'exit status {ran.returncode}\n{ran.stdout}{ran.stderr}'
        undefined = sorted(set(re.findall(r"undefined reference to [`'](\w+)'", built.stderr)))
        if undefined and ran.returncode < 0:
            known = definitions(ROOT)
            message += 'functions not supplied: ' + ', '.join(
                f'{symbol} (in {known[symbol]})' if symbol in known else symbol
                for symbol in undefined) + '\n'
        return message
    return None


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('names', nargs='*', metavar='NAME', help='tests to run (default: all that are up to date)')
    parser.add_argument('--jobs', type=int, default=os.cpu_count() or 1)
    args = parser.parse_args(argv)
    tests, stale = read_list(ROOT / 'tests/decomp_host_tests.txt')
    unknown = [name for name in args.names if name not in tests]
    if unknown:
        parser.error(f'not in tests/decomp_host_tests.txt: {" ".join(unknown)}')
    names = args.names or [name for name in tests if name not in stale]
    compiler = shlex.split(os.environ.get('CC', 'cc'))
    failed = 0
    with tempfile.TemporaryDirectory() as directory, ThreadPoolExecutor(args.jobs) as pool:
        work = Path(directory)
        build_globals(compiler, work)
        results = pool.map(lambda name: run_test(name, tests[name], compiler, work), names)
        for name, error in zip(names, results):
            if error:
                failed += 1
                print(f'FAIL {name}: {error}')
    print(f'{len(names) - failed} of {len(names)} host tests passed')
    if stale and not args.names:
        print(f'{len(stale)} out-of-date tests not run, see tests/decomp_host_tests.txt')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
