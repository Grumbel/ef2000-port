/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0x4cf4, 86 bytes. EAX widget, EAX scratch; six GPRs preserved, RET. */
void gpwSelectLevel(ef_addr32 widget)
{
    ef_addr32 window;
    uint32_t row;
    int32_t selection;

    g_arcade_mission = (uint16_t)parse_int(EF_ICON_NAME(widget));
    window = find_gui_window(0x0017f7a4u);
    /* Read the overlapping signed high word after the lookup call. */
    selection = g_arcade_mission;
    row = ((uint32_t)selection - 1u) * 76u;
    row += g_difficulty_row_pool;
    set_session_text_7c4fc(row + 0x28u, window);
    /* The session call may change the widget's ID. */
    draw_gui_window(EF_WINDOW(window)->number);
}

/* 0xa974, 49 bytes. EAX widget, EAX scratch; six GPRs preserved, RET. */
void gcChangeMode(ef_addr32 widget)
{
    uint16_t mode = (uint16_t)(1u - g_map_zoom_mode);
    g_map_zoom_mode = mode;
    set_icon_text(widget, mode != 0u ? EF_LOCALIZED(0x00132119u) : EF_LOCALIZED(0x0013211eu));
}
