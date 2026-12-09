/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The bitmap background of a UI window, scrolled and zoomed. */

#include "ef_abi.h"
#include "ef_mem.h"

#define F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* The two shared widget bitmaps; they are drawn unscaled and clipped. */
#define BITMAP_SELECTED EF_U32(0x0041ec1cu)
#define BITMAP_NORMAL EF_U32(0x0041ec24u)

#define SCREEN_WIDTH EF_S32(0x0015b744u)
#define SCREEN_HEIGHT EF_S32(0x0015b748u)

/* The textured quad stream of a zoomed background: a corner count, four
 * source corners, then four screen corners. */
#define TEXTURE_SOURCE EF_U32(0x00159080u)
#define STREAM 0x0015fa8cu
#define STREAM_WORD(i) EF_U16(STREAM + (uint32_t)(i) * 2u)

/* Window fields. */
#define WIN_X 0x41u        /* word */
#define WIN_Y 0x43u        /* word */
#define WIN_SCROLL_X 0x69u /* word, in screen pixels */
#define WIN_SCROLL_Y 0x6bu /* word */
#define WIN_CLIENT_X 0x71u /* word, relative to the window */
#define WIN_CLIENT_Y 0x73u /* word */
#define WIN_CLIENT_W 0x75u /* word */
#define WIN_CLIENT_H 0x77u /* word */
#define WIN_BITMAP 0x95u   /* dword */
#define WIN_BITMAP_W 0x99u /* word */
#define WIN_BITMAP_H 0x9bu /* word */
#define WIN_STRIDE 0x9du   /* word */
#define WIN_ZOOM 0x9fu     /* double, screen pixels per bitmap pixel */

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
void draw_window_background_e4c9c(ef_addr32 win)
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

	bitmap = EF_U32(win + WIN_BITMAP);
	direct = bitmap == BITMAP_SELECTED || bitmap == BITMAP_NORMAL;
	width = EF_S16(win + WIN_CLIENT_W);
	height = EF_S16(win + WIN_CLIENT_H);
	x = (int16_t)(EF_U16(win + WIN_X) + EF_U16(win + WIN_CLIENT_X));
	y = (int16_t)(EF_U16(win + WIN_Y) + EF_U16(win + WIN_CLIENT_Y));
	stride = EF_U16(win + WIN_STRIDE);
	src = 0;

	if (!direct) {
		limit = (double)EF_U16(win + WIN_BITMAP_W) * F64(win + WIN_ZOOM);
		if ((double)(EF_S16(win + WIN_SCROLL_X) + width) > limit) {
			width = (int16_t)chop(limit - (double)EF_S16(win + WIN_SCROLL_X));
			if (width <= 0)
				return;
		}
		limit = (double)EF_U16(win + WIN_BITMAP_H) * F64(win + WIN_ZOOM);
		if ((double)(EF_S16(win + WIN_SCROLL_Y) + EF_S16(win + WIN_CLIENT_H)) > limit) {
			height = (int16_t)chop(limit - (double)EF_S16(win + WIN_SCROLL_Y));
			if (height <= 0)
				return;
		}
		inv = 1.0 / F64(win + WIN_ZOOM);
		src = bitmap + (uint32_t)chop((double)EF_S16(win + WIN_SCROLL_X) * inv) +
		      stride * (uint32_t)chop((double)EF_S16(win + WIN_SCROLL_Y) * inv);
	}

	if (EF_S16(win + WIN_X) + EF_S16(win + WIN_CLIENT_X) + width > SCREEN_WIDTH)
		width = (int16_t)((uint16_t)SCREEN_WIDTH - (uint16_t)(EF_U16(win + WIN_X) + EF_U16(win + WIN_CLIENT_X)));
	if (EF_S16(win + WIN_Y) + EF_S16(win + WIN_CLIENT_Y) + height > SCREEN_HEIGHT)
		height = (int16_t)((uint16_t)SCREEN_HEIGHT - (uint16_t)(EF_U16(win + WIN_Y) + EF_U16(win + WIN_CLIENT_Y)));

	if (x < 0) {
		width = (int16_t)(width + x);
		if (width <= 0)
			return;
		src -= (uint32_t)chop((double)x / F64(win + WIN_ZOOM));
		x = 0;
	}
	if (y < 0) {
		height = (int16_t)(height + y);
		if (height <= 0)
			return;
		src -= stride * (uint32_t)chop((double)y / F64(win + WIN_ZOOM));
		y = 0;
	}

	if (direct) {
		draw_clipped_c92e4((uint32_t)(int32_t)x, (uint32_t)(int32_t)y, (uint32_t)(int32_t)width,
		                   (uint32_t)(int32_t)height, (uint32_t)(int32_t)EF_S16(win + WIN_STRIDE),
		                   (uint32_t)(int32_t)x, (uint32_t)(int32_t)y, bitmap);
		return;
	}
	if (EF_U32(win + WIN_ZOOM + 4u) == 0x3ff00000u && EF_U32(win + WIN_ZOOM) == 0u) {
		copy_rows_to_screen_eb0b0(0u, 0u, 0u, 0u, (uint16_t)x, (uint16_t)y, (uint16_t)width,
		                          (uint16_t)height, stride, src);
		return;
	}

	inv = 1.0 / F64(win + WIN_ZOOM);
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
	TEXTURE_SOURCE = src;
	render_texture_stream_c4aeb(STREAM);
}
