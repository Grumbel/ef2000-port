/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Small crosses and boxes of the maps. */

#include "ef_abi.h"
#include "ef_globals.h"

/* 0x3bc60, 47 bytes. Draw a small cross of arm length 3 at (x, y). */
void draw_cross_3bc60(uint32_t marker, int32_t x, int32_t y)
{
    draw_tactical_line(y, x + 3, y, x - 3, marker);
    draw_tactical_line(y + 3, x, y - 3, x, marker);
}

/* 0x3bc90, 47 bytes. Draw a small box around (x, y); half-size 2 in mode 3, otherwise 1. */
void draw_box_3bc90(int16_t colour, int32_t x, int32_t y)
{
    int32_t half = (g_tactical_contact_style == 3) ? 2 : 1;

    fill_rect_clipped_cec00((int32_t)colour, x - half, y - half, x + half, y + half);
}
