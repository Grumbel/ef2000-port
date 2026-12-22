#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception
"""Make recovered functions replaceable at link time without editing them.

For each "module function" line of the hook list, write a copy of the
module's object file in which FUNCTION is weak and ef_original_FUNCTION
names the same code. A strong definition elsewhere then takes over all
calls, including those from the function's own file. The objects must be
built with -ffunction-sections."""

import argparse
import collections
import pathlib
import re
import subprocess
import sys


def read_hooks(path):
    hooks = collections.OrderedDict()
    for number, line in enumerate(path.read_text().splitlines(), 1):
        words = line.split("#")[0].split()
        if not words:
            continue
        if len(words) != 2:
            sys.exit(f"{path}:{number}: expected MODULE FUNCTION")
        hooks.setdefault(words[0], []).append(words[1])
    return hooks


def check_function(objdump, source, function):
    """The function starts its own section and has not been inlined or cloned."""
    symbols = subprocess.run([objdump, "-t", source], check=True,
                             capture_output=True, text=True).stdout
    section = re.escape(f".text.{function}")
    if not re.search(rf"^0+ g +F {section}\s+\S+ {re.escape(function)}$", symbols, re.M):
        sys.exit(f"{source}: no global function {function} at the start of its section")
    clones = re.findall(rf" ({re.escape(function)}\.\S+)$", symbols, re.M)
    if clones:
        sys.exit(f"{source}: the compiler cloned {function}: {', '.join(clones)}")


def inlined_functions(objdump, source):
    """Names of the functions that the compiler inlined somewhere."""
    names, name = set(), None
    dump = subprocess.Popen([objdump, "--dwarf=info", source], stdout=subprocess.PIPE,
                            text=True, errors="replace")
    for line in dump.stdout:
        if "Abbrev Number:" in line:
            name = None
        elif "DW_AT_name" in line:
            name = line.rsplit(": ", 1)[-1].strip()
        elif "DW_AT_inline" in line and name:
            names.add(name)
    if dump.wait() != 0:
        sys.exit(f"{source}: cannot read the debug information")
    return names


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("hooks", type=pathlib.Path)
    parser.add_argument("objects", type=pathlib.Path, help="directory with MODULE.o")
    parser.add_argument("output", type=pathlib.Path)
    parser.add_argument("--objcopy", default="objcopy")
    parser.add_argument("--objdump", default="objdump")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    for module, functions in read_hooks(args.hooks).items():
        source = args.objects / f"{module}.o"
        inlined = sorted(inlined_functions(args.objdump, source) & set(functions))
        if inlined:
            sys.exit(f"{source}: inlined into a caller, a hook would miss it: "
                     + ", ".join(inlined))
        command = [args.objcopy]
        for function in functions:
            check_function(args.objdump, source, function)
            command += [f"--weaken-symbol={function}", "--add-symbol",
                        f"ef_original_{function}=.text.{function}:0,function,global"]
        subprocess.run(command + [source, args.output / f"{module}.o"], check=True)


if __name__ == "__main__":
    main()
