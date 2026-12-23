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
void guiUpdateMemoryUse(ef_addr32 widget)
{
    int32_t zoom = (int32_t)g_magnifier_zoom;
    int32_t view_w = (int32_t)(int16_t)EF_U16(widget + 0x75u) / zoom;
    int32_t view_h = (int32_t)(int16_t)EF_U16(widget + 0x77u) / zoom;
    int16_t src_x = (int16_t)(g_pointer_x - (int16_t)EF_U16(widget + 0x75u) / (2 * zoom));
    int16_t src_y = (int16_t)(g_pointer_y - (int16_t)EF_U16(widget + 0x77u) / (2 * zoom));
    ef_addr32 src_row;
    uint16_t dest_y = (uint16_t)g_active_area_y;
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

    for (row = 0; ((int32_t)row + 1) * zoom < (int32_t)g_active_area_height; ++row) {
        ef_addr32 src = src_row;
        uint16_t dest_x = (uint16_t)g_active_area_x;
        int16_t column;

        for (column = 0; ((int32_t)column + 1) * zoom < (int32_t)g_active_area_width; ++column) {
            fill_rect_ceccc(EF_U8(src), dest_x, dest_y, (int32_t)dest_x + zoom, (int32_t)dest_y + zoom);
            ++src;
            dest_x = (uint16_t)(dest_x + zoom);
        }
        dest_y = (uint16_t)(dest_y + zoom);
        src_row += g_video_width;
    }
}

/* 0xabb00, 294 bytes. Compute a clipped view window from record p into the word block at 0x41eee2..0x41ef00 and scale two of its extents by 1/(double at p+0x9f), truncated toward zero. Registers are preserved. */
void compute_view_window_abb00(ef_addr32 p)
{
	int16_t si, cx, dx;
	int32_t i1, i2;
	uint32_t t;
	double inv;

	g_active_area_x = (uint16_t)g_element_clip_x;
	g_active_area_y = (uint16_t)g_element_clip_y;
	g_active_area_width = (uint16_t)g_element_clip_w;
	g_active_area_height = (uint16_t)g_element_clip_h;
	si = (int16_t)(EF_U16(p + 0x41u) + EF_U16(p + 0x71u));
	cx = (int16_t)(EF_U16(p + 0x73u) + EF_U16(p + 0x43u));
	EF_U16(0x0041eeeau) = EF_U16(p + 0x75u);
	EF_U16(0x0041eeecu) = EF_U16(p + 0x77u);
	dx = (int16_t)(si - (int16_t)EF_U16(p + 0x69u));
	g_map_marker_y_offset = (uint16_t)dx;
	dx = (int16_t)(cx - (int16_t)EF_U16(p + 0x6bu));
	g_map_marker_x_offset = (uint16_t)dx;
	EF_U16(0x0041eee4u) = EF_U16(p + 0x65u);
	EF_U16(0x0041eee2u) = EF_U16(p + 0x67u);
	i1 = g_pointer_x - (int32_t)si + ((int32_t)EF_U32(p + 0x67u) >> 16);
	double d;
	memcpy(&d, ef_guest_memory_ptr(p + 0x9fu), sizeof d);
	inv = 1.0 / d;
	t = EF_U32(0x0041eefau);
	g_gui_cursor_x = (uint16_t)(int32_t)truncate_9d72c((double)i1 * inv);
	i2 = ((int32_t)t >> 16) - (int32_t)cx + ((int32_t)EF_U32(p + 0x69u) >> 16);
	EF_U16(0x0041eef0u) = (uint16_t)si;
	g_gui_cursor_y = (uint16_t)(int32_t)truncate_9d72c(inv * (double)i2);
	EF_U16(0x0041eeeeu) = (uint16_t)cx;
}
