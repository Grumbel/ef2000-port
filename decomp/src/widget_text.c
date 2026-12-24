/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0xa6c20, 203 bytes. EAX widget, six other GPRs preserved, plain RET.
 * Sole caller a7082 retains ESI widget. The original copies unchecked into
 * a 132-byte stack buffer before drawing; retain that behavior. */
void draw_icon_text(ef_addr32 icon)
{
    uint8_t text[132];
    int32_t start, clip_start, clip_size;
    uint32_t x, y, style;

    start = (int16_t)EF_ICON(icon)->text_y;
    start += g_element_rect_y;
    clip_size = g_element_clip_h;
    clip_start = g_element_clip_y;
    if (start >= clip_start + clip_size)
        return;
    start += EF_ICON(icon)->text_height;
    if (start < clip_start)
        return;
    start = (int16_t)EF_ICON(icon)->text_x;
    start += g_element_rect_x;
    clip_size = g_element_clip_w;
    clip_start = g_element_clip_x;
    if (start >= clip_start + clip_size)
        return;
    start += EF_ICON(icon)->text_width;
    if (start < clip_start)
        return;

    copy_string_9d749(ef_guest_address(text), EF_ICON(icon)->text);
    x = (uint16_t)g_element_rect_x;
    y = (uint16_t)g_element_rect_y;
    x += EF_ICON(icon)->text_x;
    y += EF_ICON(icon)->text_y;
    style = EF_ICON(icon)->task_font >> 4;
    draw_styled_text_e26bc(0, (int16_t)x, (int16_t)y,
                  ef_guest_address(text), style);
}
