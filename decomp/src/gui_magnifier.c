/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Magnifier widget drawing. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include <string.h>

/* 0xab95c, 404 bytes (tracker name guiUpdateMemoryUse), draw callback
 * of a magnifier widget. The source area is the widget's size (+0x75,
 * +0x77) divided by the zoom factor, centred on the pointer and kept
 * inside the screen. Each source pixel of the framebuffer is drawn as a
 * ZOOM x ZOOM block into the active widget area, for as many whole
 * blocks as fit. */
void guiUpdateMemoryUse(ef_addr32 window)
{
    int32_t zoom = (int32_t)g_magnifier_zoom;
    int32_t view_w = (int32_t)EF_WINDOW(window)->view_width / zoom;
    int32_t view_h = (int32_t)EF_WINDOW(window)->view_height / zoom;
    int16_t src_x = (int16_t)(g_pointer_x - EF_WINDOW(window)->view_width / (2 * zoom));
    int16_t src_y = (int16_t)(g_pointer_y - EF_WINDOW(window)->view_height / (2 * zoom));
    ef_addr32 src_row;
    uint16_t dest_y = (uint16_t)g_window_area_y;
    int16_t row;

    if (src_x < 0)
        src_x = 0;
    if (src_y < 0)
        src_y = 0;
    if ((int32_t)src_x + view_w > (int32_t)g_video_width)
        src_x = (int16_t)((int32_t)g_video_width - view_w);
    if ((int32_t)src_y + view_h > (int32_t)g_video_height)
        src_y = (int16_t)((int32_t)g_video_height - view_h);
    src_row = g_raster_framebuffer + (uint32_t)((int32_t)src_y * (int32_t)g_video_width) + (uint32_t)(int32_t)src_x;

    for (row = 0; ((int32_t)row + 1) * zoom < (int32_t)g_window_area_height; ++row) {
        ef_addr32 src = src_row;
        uint16_t dest_x = (uint16_t)g_window_area_x;
        int16_t column;

        for (column = 0; ((int32_t)column + 1) * zoom < (int32_t)g_window_area_width; ++column) {
            fill_rect_ceccc(EF_U8(src), dest_x, dest_y, (int32_t)dest_x + zoom, (int32_t)dest_y + zoom);
            ++src;
            dest_x = (uint16_t)(dest_x + zoom);
        }
        dest_y = (uint16_t)(dest_y + zoom);
        src_row += g_video_width;
    }
}

/* 0xabb00, 294 bytes. Compute a clipped view window from record p into the word block at 0x41eee2..0x41ef00 and scale two of its extents by 1/(double at p+0x9f), truncated toward zero. Registers are preserved. */
void set_active_window_area(ef_addr32 window)
{
	int16_t si, cx, dx;
	int32_t i1, i2;
	uint32_t t;
	double inv;

	g_window_area_x = (uint16_t)g_element_clip_x;
	g_window_area_y = (uint16_t)g_element_clip_y;
	g_window_area_width = (uint16_t)g_element_clip_w;
	g_window_area_height = (uint16_t)g_element_clip_h;
	si = (int16_t)((uint16_t)EF_WINDOW(window)->x + (uint16_t)EF_WINDOW(window)->view_x);
	cx = (int16_t)((uint16_t)EF_WINDOW(window)->view_y + (uint16_t)EF_WINDOW(window)->y);
	EF_U16(0x0041eeeau) = (uint16_t)EF_WINDOW(window)->view_width;
	EF_U16(0x0041eeecu) = (uint16_t)EF_WINDOW(window)->view_height;
	dx = (int16_t)(si - EF_WINDOW(window)->scroll_x);
	g_map_marker_y_offset = (uint16_t)dx;
	dx = (int16_t)(cx - EF_WINDOW(window)->scroll_y);
	g_map_marker_x_offset = (uint16_t)dx;
	EF_U16(0x0041eee4u) = EF_WINDOW(window)->work_width;
	EF_U16(0x0041eee2u) = EF_WINDOW(window)->work_height;
	i1 = g_pointer_x - (int32_t)si + EF_WINDOW(window)->scroll_x;
	double d;
	memcpy(&d, ef_guest_memory_ptr(window + 0x9fu), sizeof d);
	inv = 1.0 / d;
	t = EF_U32(0x0041eefau);
	g_gui_cursor_x = (uint16_t)(int32_t)truncate_9d72c((double)i1 * inv);
	i2 = ((int32_t)t >> 16) - (int32_t)cx + EF_WINDOW(window)->scroll_y;
	EF_U16(0x0041eef0u) = (uint16_t)si;
	g_gui_cursor_y = (uint16_t)(int32_t)truncate_9d72c(inv * (double)i2);
	EF_U16(0x0041eeeeu) = (uint16_t)cx;
}

/* 0xab908, 54 bytes. gnInitSettingsWindow: format the dword at 0x137278 with "%d" (0x18da74) into a 0x18-byte stack buffer and apply it to the "number" widget (0x18da78) under the root in EAX. */
void gnInitSettingsWindow(ef_addr32 root)
{
	char buf[0x18];

	guest_sprintf_a4342(ef_guest_address(buf), 0x0018da74u, EF_U32(0x00137278u));
	set_named_icon_text(root, 0x0018da78u, (uint32_t)(uintptr_t)buf);
}

/* 0xabc34, 98 bytes. Show the help text of the icon or window under the
 * pointer. */
void update_help_window(void)
{
    ef_addr32 owner = ef_guest_address(&g_gui_pointer);
    ef_addr32 window;

    if (g_gui_pointer.icon_number != 0 && EF_ICON(g_gui_pointer.icon)->help != 0) {
        owner = EF_ICON(g_gui_pointer.icon)->help;
    } else if (EF_U16(owner) != 0) {
        owner = EF_U32(EF_U32(owner + 4u) + 0xccu);
    } else {
        owner = 0;
    }
    if (owner == g_help_shown)
        return;
    g_help_shown = owner;
    window = find_gui_window(0x0018da8cu);
    if (window != 0)
        guest_fn_e1e6c_3(window, owner, 4);
}

/* 0xabc98, 78 bytes. Open the window "Help". */
void open_help_window(void)
{
    ef_addr32 window = find_gui_window(0x0018da8cu);

    if (window == 0) {
        g_help_window_open = 0;
        return;
    }
    g_help_window_open = 1;
    guest_fn_e1e6c_3(window, 0, (uint32_t)((uint8_t)(EF_WINDOW(window)->text_font << 3) >> 4));
    open_gui_window(EF_WINDOW(window)->number);
}

/* 0xabce8, 66 bytes. Close the window "Help". */
void close_help_window(void)
{
    ef_addr32 window = find_gui_window(0x0018da8cu);

    if (window == 0)
        return;
    g_help_window_open = 0;
    close_gui_window(EF_WINDOW(window)->number);
    guest_fn_e1e6c_3(window, 0, (uint32_t)((uint8_t)(EF_WINDOW(window)->text_font << 3) >> 4));
}
