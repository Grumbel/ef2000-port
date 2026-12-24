#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception
# Golden replays with the C++ Unicorn frontend of the current sources.
set -euo pipefail
: "${EF2000_SOURCE:?EF2000_SOURCE is unset; enter the shell with: nix develop}"
package="$(nix build --no-link --print-out-paths "$EF2000_SOURCE#ef2000")"
exec python3 "$EF2000_SOURCE/tools/replay_suite.py" \
  --runner "$package/bin/ef2000-unicorn-cpp" "$@"
