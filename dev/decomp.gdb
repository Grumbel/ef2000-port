# SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception

# The recovered code runs on a second thread (on the guest stack) while the
# main thread waits in pthread_join; select that thread whenever the program
# stops, so Ctrl-C followed by bt shows it.
set pagination off
set confirm off
python
import gdb
def _ef2000_select_game_thread(event):
    inferior = gdb.selected_inferior()
    threads = sorted(inferior.threads(), key=lambda t: t.num)
    if len(threads) > 1 and gdb.selected_thread().num == threads[0].num:
        threads[1].switch()
gdb.events.stop.connect(_ef2000_select_game_thread)
end
