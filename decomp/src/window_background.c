/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The bitmap background of a UI window, scrolled and zoomed. */

#include <stddef.h>

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* The two shared widget bitmaps; they are drawn unscaled and clipped. */

/* The textured quad stream of a zoomed background: a corner count, four
 * source corners, then four screen corners. */
#define STREAM 0x0015fa8cu
#define STREAM_WORD(i) EF_U16(STREAM + (uint32_t)(i) * 2u)

/* Window fields. */

static int32_t chop(double value)
{
	return (int32_t)truncate_9d72c(value);
}

/* 0xe4c9c, 1002 bytes. Draw the background bitmap of window WIN (EAX)
 * into its client area. The shared widget bitmaps go unscaled through
 * 0xc92e4. Other bitmaps are clipped to their zoomed size from the scroll
 * position, then to the screen; a zoom of exactly 1.0 copies the rows
 * (0xeb0b0), any other zoom fills the texture stream at 0x15fa8c and
 * renders it (0xc4aeb). */
void draw_window_background(ef_addr32 window)
{
	ef_addr32 bitmap;
	ef_addr32 src;
	uint32_t stride;
	double limit;
	double inv;
	int16_t width;
	int16_t height;
	int16_t x;
	int16_t y;
	int16_t cols;
	int16_t rows;
	int direct;

	bitmap = EF_WINDOW(window)->background_bitmap;
	direct = bitmap == g_selected_title_bitmap || bitmap == g_unselected_title_bitmap;
	width = EF_WINDOW(window)->view_width;
	height = EF_WINDOW(window)->view_height;
	x = (int16_t)((uint16_t)EF_WINDOW(window)->x + (uint16_t)EF_WINDOW(window)->view_x);
	y = (int16_t)((uint16_t)EF_WINDOW(window)->y + (uint16_t)EF_WINDOW(window)->view_y);
	stride = EF_WINDOW(window)->background_stride;
	src = 0;

	if (!direct) {
		limit = (double)EF_WINDOW(window)->background_width * EF_WINDOW(window)->scale;
		if ((double)(EF_WINDOW(window)->scroll_x + width) > limit) {
			width = (int16_t)chop(limit - (double)EF_WINDOW(window)->scroll_x);
			if (width <= 0)
				return;
		}
		limit = (double)EF_WINDOW(window)->background_height * EF_WINDOW(window)->scale;
		if ((double)(EF_WINDOW(window)->scroll_y + EF_WINDOW(window)->view_height) > limit) {
			height = (int16_t)chop(limit - (double)EF_WINDOW(window)->scroll_y);
			if (height <= 0)
				return;
		}
		inv = 1.0 / EF_WINDOW(window)->scale;
		src = bitmap + (uint32_t)chop((double)EF_WINDOW(window)->scroll_x * inv) +
		      stride * (uint32_t)chop((double)EF_WINDOW(window)->scroll_y * inv);
	}

	if (EF_WINDOW(window)->x + EF_WINDOW(window)->view_x + width > (int32_t)g_video_width)
		width = (int16_t)((uint16_t)(int32_t)g_video_width - (uint16_t)((uint16_t)EF_WINDOW(window)->x + (uint16_t)EF_WINDOW(window)->view_x));
	if (EF_WINDOW(window)->y + EF_WINDOW(window)->view_y + height > (int32_t)g_video_height)
		height = (int16_t)((uint16_t)(int32_t)g_video_height - (uint16_t)((uint16_t)EF_WINDOW(window)->y + (uint16_t)EF_WINDOW(window)->view_y));

	if (x < 0) {
		width = (int16_t)(width + x);
		if (width <= 0)
			return;
		src -= (uint32_t)chop((double)x / EF_WINDOW(window)->scale);
		x = 0;
	}
	if (y < 0) {
		height = (int16_t)(height + y);
		if (height <= 0)
			return;
		src -= stride * (uint32_t)chop((double)y / EF_WINDOW(window)->scale);
		y = 0;
	}

	if (direct) {
		draw_clipped_c92e4((uint32_t)(int32_t)x, (uint32_t)(int32_t)y, (uint32_t)(int32_t)width,
		                   (uint32_t)(int32_t)height, (uint32_t)(int32_t)(int16_t)EF_WINDOW(window)->background_stride,
		                   (uint32_t)(int32_t)x, (uint32_t)(int32_t)y, bitmap);
		return;
	}
	if (EF_U32(window + offsetof(ef_gui_window, scale) + 4u) == 0x3ff00000u && EF_U32(window + offsetof(ef_gui_window, scale)) == 0u) {
		copy_rows_to_screen_eb0b0((uint16_t)x, (uint16_t)y, (uint16_t)width,
		                          (uint16_t)height, stride, src);
		return;
	}

	inv = 1.0 / EF_WINDOW(window)->scale;
	rows = (int16_t)chop((double)height * inv);
	cols = (int16_t)chop((double)width * inv);
	STREAM_WORD(0) = 4u;
	STREAM_WORD(1) = 0u;
	STREAM_WORD(2) = 0u;
	STREAM_WORD(3) = (uint16_t)cols;
	STREAM_WORD(4) = 0u;
	STREAM_WORD(5) = (uint16_t)cols;
	STREAM_WORD(6) = (uint16_t)rows;
	STREAM_WORD(7) = 0u;
	STREAM_WORD(8) = (uint16_t)rows;
	STREAM_WORD(9) = (uint16_t)x;
	STREAM_WORD(10) = (uint16_t)y;
	STREAM_WORD(11) = (uint16_t)(x + width);
	STREAM_WORD(12) = (uint16_t)y;
	STREAM_WORD(13) = (uint16_t)(x + width);
	STREAM_WORD(14) = (uint16_t)(y + height);
	STREAM_WORD(15) = (uint16_t)x;
	STREAM_WORD(16) = (uint16_t)(y + height);
	g_renderer_texture_source = src;
	render_texture_stream_c4aeb(STREAM);
}
