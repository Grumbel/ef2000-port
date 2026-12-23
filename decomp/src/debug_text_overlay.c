/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The debug grid and the view of the selected unit. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x3d904, 73 bytes. Draw the 16x16 grid of 10x10 cells. */
void draw_grid_3d904(void)
{
    int16_t i;

    for (i = 0; i < 0x100; i++) {
        int16_t x = (int16_t)((i & 0xf) * 10);
        int16_t y = (int16_t)((i >> 4) * 10);

        fill_rect_ceccc(i, x, y, x + 9, y + 9);
    }
}

/* 0x40428, 145 bytes. Clear the 320x200 view and refresh the unit selected by the current key. */
void refresh_selected_unit_40428(void)
{
    ef_addr32 unit;

    latch_values_ce328(0, 0x13f, 0, 0xc7);
    store_four_dwords_17cf9c(0, 0x13f, 0, 0xc7);
    unit = lookup_filtered_indexed_object(g_watched_unit);
    if (g_view_mode == 0x3e)
        unit = lookup_filtered_indexed_object(g_view_target_unit);
    if (g_view_mode == 0x2d)
        unit = lookup_filtered_indexed_object(g_shown_target_unit);
    if (g_view_mode == 0x2b && unit != 0)
        unit = lookup_filtered_indexed_object((int16_t)EF_U16(unit + 0x43u));
    if (unit != 0)
        draw_flight_diagnostics_401ac((int16_t)EF_U16(unit + 0x28u), 0, 0);
}
