<!-- SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> -->
<!-- SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception -->

# Original and hybrid in lockstep

`ef2000-unicorn-cpp --lockstep` plays the original up to a chosen frame, forks,
writes a hybrid EFPATCH1 image into one half and goes on with both. Once per
frame the whole guest RAM and DOS memory of the two are compared.

~~~sh
ef2000-unicorn-cpp GAME --headless --controls keyboard --joystick off \
  --sound off --dos-clock guest --vga-clock guest \
  --instruction-limit 6000000000 --overlay-dir DIR \
  --mouse-event ... --key-event ... \
  --lockstep hybrid.efpatch --lockstep-sync 0x1cde8 --lockstep-skip 5 \
  --lockstep-frames 300 --lockstep-resync --lockstep-report report.tsv
python3 tools/lockstep.py report.tsv
~~~

- The sync function must be entered once per frame. `simulation_frame`
  (0x1cde8) serves in flight, `draw_options_pointer` (0x6718c) on the tactical
  map page, `update_pointer` (0xacfb8) in the menus.
- Timer ticks, and with them scripted input and the clocks, arrive only at the
  sync function, `--lockstep-ticks` per frame. Both sides so see them at the
  same place however many instructions a frame takes.
- A game that waits for the clock inside a frame gets a spare tick after
  `--lockstep-blocks` translated blocks. When the summary counts
  `unequal_spare_ticks`, as while a mission loads, the two sides saw the clock
  at different places and the differences mean nothing; the report marks the
  frame and `tools/lockstep.py` stops there. Do not lower the limit much: a
  busy frame alone takes over two million blocks.
- With `--lockstep-resync` the hybrid starts every frame from the original's
  RAM, so a frame shows only its own mistakes. Without it they add up, which
  also finds slow drift.
- "the sync function is not entered any more" means that the game went to
  another loop, or hangs. The stack in the message names the callers.

`tools/lockstep.py` names the addresses and sorts them. *Rounding*, *arena* and
*known* are harmless; the reasons are in the tool. *Other* needs a look. Runs
are repeatable byte for byte, and the original against itself shows no
difference.

What it can not show: code that a run does not reach, differences that vanish
within one frame, sound output, network games, and functions that
`hybrid-exclude.tsv` keeps out of the image.
