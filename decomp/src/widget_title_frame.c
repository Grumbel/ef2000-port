/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0xa713c, 199 bytes. EAX widget, all six other GPRs preserved.
 * Sole direct caller a70be retains ESI widget. The checked lookup finds
 * the title control, whose selected state chooses the source bitmap. */
void draw_title_bar_end(ef_addr32 window)
{
    int32_t x, width, y, height, stride;
    int32_t left, extent;
    uint32_t bitmap;
    ef_addr32 icon;

    if ((EF_WINDOW(window)->parts & EF_WINDOW_CLOSE) == 0u)
        return;
    if ((EF_WINDOW(window)->parts & EF_WINDOW_TITLE) == 0u)
        return;
    left = EF_WINDOW(window)->x;
    extent = EF_WINDOW(window)->width;
    if (left + extent > (int32_t)g_video_width)
        return;

    icon = find_gui_icon(window, 0x0018d1ecu);
    x = (uint16_t)EF_WINDOW(window)->x;
    x += EF_ICON(icon)->width;
    width = (uint16_t)EF_WINDOW(window)->width;
    width += (uint16_t)EF_WINDOW(window)->x;
    width -= x;
    if ((EF_ICON(icon)->flags & EF_ICON_SELECTED) != 0u) {
        bitmap = g_selected_title_bitmap;
    } else {
        bitmap = g_unselected_title_bitmap;
        width--;
    }
    y = (int16_t)((uint16_t)EF_WINDOW(window)->y + 1u);
    height = (int16_t)EF_ICON(icon)->height;
    x = (int16_t)x;
    stride = EF_S16(0x0015b744u);
    width = (int16_t)width;
    draw_clipped_c92e4((uint32_t)x, (uint32_t)y, (uint32_t)width,
                      (uint32_t)height, (uint32_t)stride,
                      (uint32_t)x, (uint32_t)y, bitmap);
}
