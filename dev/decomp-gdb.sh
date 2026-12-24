#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception
# Native recovered build under GDB: stop at an unrecovered guest boundary
# (or Ctrl-C on a hang) with a backtrace and keep the prompt.
set -euo pipefail
: "${EF2000_SOURCE:?EF2000_SOURCE is unset; enter the shell with: nix develop}"
game="$(nix build --no-link --print-out-paths "$EF2000_SOURCE#ef2000-decomp")"
exec gdb -q \
  -x "$EF2000_SOURCE/dev/decomp.gdb" \
  -ex "directory $EF2000_SOURCE" \
  -ex "set substitute-path /build/source $EF2000_SOURCE" \
  -ex 'break stop_at_guest_boundary' \
  -ex 'run' \
  -ex 'bt' \
  --args "$game/bin/ef2000-decomp" "$@"
