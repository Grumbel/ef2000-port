/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0x42b04, 131 bytes. WarWonLostStartup(EAX = map argument): if the
 * refresh flag 0x12654c or 0x1a559e is set, redraw the active marker and
 * update the map with the argument, then clear 0x12654c. Afterwards either
 * reset the counter at 0x12661c (when the signed high word of 0x12661a
 * exceeds 12, or the two word pairs at 0x1a4b9e..0x1a4ba4 match; the
 * 0x121e8c flag then triggers the 0x456e8 refresh) or increment it. */
void WarWonLostStartup(uint32_t arg)
{
    if (g_map_markers_changed != 0u || g_planner_flags_mode != 0u) {
        redraw_active_window_background();
        gpwUpdateMap(arg);
        g_map_markers_changed = 0u;
    }
    if (EF_S16(0x0012661cu) > 12 ||
        ((uint16_t)g_war_hour == (uint16_t)g_war_end_hour &&
         (uint16_t)g_war_minute == (uint16_t)g_war_end_minute)) {
        EF_U16(0x0012661cu) = 0u;
        if (g_runtime_input_byte_c != 0u)
            draw_war_replay_456e8();
    } else {
        EF_U16(0x0012661cu) = (uint16_t)(EF_U16(0x0012661cu) + 1u);
    }
}
