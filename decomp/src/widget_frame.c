/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

static uint32_t frame_coordinate(uint32_t value)
{
    return (uint32_t)(int32_t)(int16_t)value;
}

/* 0xa5ca4,596 bytes. EAX widget, six other GPRs preserved, plain RET.
 * EDI is cleared before use; it is not an implicit argument.
 * Sole direct caller a5fd2 retains its widget pointer in EDX. */
void draw_window_frame(ef_addr32 window)
{
    uint32_t x0, y0, x1, y1, index, width_minus_one;

    /* Reload the window fields between calls: drawing can alias guest RAM.
     * Keep even the original rectangle whose Y endpoints are reversed. */
    y1 = frame_coordinate((uint16_t)EF_WINDOW(window)->y + (uint16_t)EF_WINDOW(window)->height - 4u);
    x0 = frame_coordinate((uint16_t)EF_WINDOW(window)->x + 3u);
    y0 = frame_coordinate((uint16_t)EF_WINDOW(window)->y + (uint16_t)EF_WINDOW(window)->view_y);
    x1 = x0;
    set_clip_rect_c94f4(g_window_inner_frame_colour, x0, y0, x1, y1);

    y0 = frame_coordinate((uint16_t)EF_WINDOW(window)->y + (uint16_t)EF_WINDOW(window)->height - 4u);
    x1 = frame_coordinate((uint16_t)EF_WINDOW(window)->x + (uint16_t)EF_WINDOW(window)->width - 2u);
    x0 = frame_coordinate((uint16_t)EF_WINDOW(window)->x + 4u);
    y1 = y0;
    set_clip_rect_c94f4(g_window_inner_frame_colour, x0, y0, x1, y1);

    y1 = frame_coordinate((uint16_t)EF_WINDOW(window)->y + (uint16_t)EF_WINDOW(window)->view_y - 1u);
    x0 = frame_coordinate((uint16_t)EF_WINDOW(window)->x + (uint16_t)EF_WINDOW(window)->width - 2u);
    y0 = frame_coordinate((uint16_t)EF_WINDOW(window)->y + (uint16_t)EF_WINDOW(window)->height - 4u);
    x1 = x0;
    set_clip_rect_c94f4(g_window_inner_frame_colour, x0, y0, x1, y1);

    y0 = frame_coordinate((uint16_t)EF_WINDOW(window)->y + (uint16_t)EF_WINDOW(window)->view_y - 1u);
    x1 = frame_coordinate((uint16_t)EF_WINDOW(window)->x + (uint16_t)EF_WINDOW(window)->width - 2u);
    x0 = frame_coordinate((uint16_t)EF_WINDOW(window)->x + 3u);
    y1 = y0;
    set_clip_rect_c94f4(g_window_inner_frame_colour, x0, y0, x1, y1);

    index = 0u;
    do {
        y1 = frame_coordinate((uint16_t)EF_WINDOW(window)->y + (uint16_t)EF_WINDOW(window)->height - 1u);
        x0 = frame_coordinate((uint16_t)EF_WINDOW(window)->x + index);
        y0 = frame_coordinate((uint16_t)EF_WINDOW(window)->y + 3u);
        x1 = x0;
        set_clip_rect_c94f4(g_window_outer_frame_colour, x0, y0, x1, y1);

        y0 = frame_coordinate((uint16_t)EF_WINDOW(window)->y + (uint16_t)EF_WINDOW(window)->height - 3u + index);
        x1 = frame_coordinate((uint16_t)EF_WINDOW(window)->x + (uint16_t)EF_WINDOW(window)->width - 4u);
        x0 = frame_coordinate((uint16_t)EF_WINDOW(window)->x + 3u);
        y1 = y0;
        ++index;
        set_clip_rect_c94f4(g_window_outer_frame_colour, x0, y0, x1, y1);
    } while (index < 3u);

    if (EF_WINDOW(window)->title_width != 0u) {
        width_minus_one = (uint16_t)EF_WINDOW(window)->width - 1u;
        x1 = frame_coordinate((uint16_t)EF_WINDOW(window)->x + width_minus_one);
        x0 = frame_coordinate((uint16_t)EF_WINDOW(window)->x + 3u);
        y0 = (uint32_t)EF_WINDOW(window)->y;
        y1 = y0;
        set_clip_rect_c94f4(g_window_upper_frame_colour, x0, y0, x1, y1);

        y1 = frame_coordinate((uint16_t)EF_WINDOW(window)->y + 18u);
        x0 = frame_coordinate((uint16_t)EF_WINDOW(window)->x + width_minus_one);
        y0 = (uint32_t)EF_WINDOW(window)->y;
        x1 = x0;
        set_clip_rect_c94f4(g_window_upper_frame_colour, x0, y0, x1, y1);

        y0 = frame_coordinate((uint16_t)EF_WINDOW(window)->y + (uint16_t)EF_WINDOW(window)->view_y - 2u);
        x1 = frame_coordinate((uint16_t)EF_WINDOW(window)->x + (uint16_t)EF_WINDOW(window)->width - 1u);
        x0 = frame_coordinate((uint16_t)EF_WINDOW(window)->x + width_minus_one);
        y1 = y0;
    } else {
        x1 = frame_coordinate((uint16_t)EF_WINDOW(window)->x + (uint16_t)EF_WINDOW(window)->width - 1u);
        x0 = frame_coordinate((uint16_t)EF_WINDOW(window)->x + 3u);
        y0 = (uint32_t)EF_WINDOW(window)->y;
        y1 = y0;
    }
    set_clip_rect_c94f4(g_window_upper_frame_colour, x0, y0, x1, y1);

    y1 = frame_coordinate((uint16_t)EF_WINDOW(window)->y + (uint16_t)EF_WINDOW(window)->height - 4u);
    x0 = frame_coordinate((uint16_t)EF_WINDOW(window)->x + (uint16_t)EF_WINDOW(window)->width - 1u);
    y0 = frame_coordinate((uint16_t)EF_WINDOW(window)->y + (uint16_t)EF_WINDOW(window)->view_y - 2u);
    x1 = x0;
    set_clip_rect_c94f4(g_window_upper_frame_colour, x0, y0, x1, y1);
}
