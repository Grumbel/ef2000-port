<!--
SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception
-->

# Windows build of the recovered game

The Windows archives contain `ef2000-decomp.exe`: the recovered C code of
EF2000 compiled for Windows, with SDL3 for the window, keyboard, mouse,
joystick and sound. No emulator is involved, and the original program code is
not executed. **No game files are included**; you need an original EF2000
installation with the German `_EF2000.EXE` listed in `docs/executable.md`.

## Playing

Extract the ZIP anywhere and pass the game directory in PowerShell or
`cmd.exe`:

```powershell
.\ef2000-decomp.exe "C:\Games\EF2000"
```

Alternatively, copy `ef2000-decomp.exe` and the DLLs next to `_EF2000.EXE`
and double-click it: without arguments it plays the game in the current
directory.

The game files are only read. Saved games, settings, custom missions and high
scores go to `%LOCALAPPDATA%\ef2000\saves`; `--state-dir DIR` chooses another
place and `--no-save` keeps them only until the game ends. `--help` lists the
other options, such as `--scale N`, `--joystick` and `--sound off`.

`.\ef2000-decomp.exe --self-test` checks the program without game files.

## Building

Cross-build from x86-64 Linux with MinGW-w64 and the pinned Nix dependencies:

```sh
nix build .#ef2000-decomp-win64-zip
nix build .#ef2000-decomp-win32-zip    # 32-bit Windows
```

`result` then contains the ZIP with a single
`ef2000-decomp-VERSION-win64/` or `-win32/` folder.

`nix/windows.nix` compiles the same recovered modules and runtime as the Linux
build. `runtime/windows/` holds the differences: the POSIX file calls that
MinGW lacks, the fixed low stack of the game code, SHA-256 from the system,
and the manifest that selects UTF-8 file names. The names need Windows 10
version 1903 or later; older versions work with plain ASCII paths.

The `windows-layout` flake check runs the self-test of both programs under
Wine. The game itself is tested under Wine too, but not regularly on real
Windows.
