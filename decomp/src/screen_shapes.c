/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Lines, arcs, discs and rectangles in screen coordinates. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xcec00, 201 bytes. Fill the rectangle (X0, Y0)-(X1, Y1) with the colour byte COLOR, clipped to the rectangle [0x15bdc0..0x15bdc4] x [0x15bdc8..0x15bdcc] (ret 4; Y1 on the stack). The corners may be given in any order; a rectangle entirely outside is ignored. */
void fill_rect_clipped_cec00(uint32_t color, int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{
    int32_t left = (int32_t)g_view_clip_left;
    int32_t right = (int32_t)g_view_clip_right;
    int32_t top = (int32_t)g_view_clip_top;
    int32_t bottom = (int32_t)g_view_clip_bottom;
    uint32_t dst;
    int32_t width;
    int32_t t;
    if (x0 > x1) {
        t = x0;
        x0 = x1;
        x1 = t;
    }
    if (y0 > y1) {
        t = y0;
        y0 = y1;
        y1 = t;
    }
    if (x0 > right || y0 > bottom || x1 < left || y1 < top)
        return;
    if (x0 < left)
        x0 = left;
    if (x1 > right)
        x1 = right;
    if (y0 < top)
        y0 = top;
    if (y1 > bottom)
        y1 = bottom;
    dst = g_raster_framebuffer + EF_U32(0x00163200u + (uint32_t)y0 * 4u) + (uint32_t)x0;
    width = x1 - x0 + 1;
    for (; y0 <= y1; y0++) {
        fill_bytes_b3fb0(dst, (uint8_t)color, (uint32_t)width);
        dst += g_raster_pitch;
    }
}

/* 0xe2ba0, 157 bytes. Fill a diamond of colour COLOR (byte) into the 8-bit frame buffer: top row at Y - SIZE, starting 1 pixel wide at column X and widening by two pixels per row (shifting one column left) until 2 * SIZE, then narrowing again. */
void fill_diamond_e2ba0(uint32_t color, uint32_t x, uint32_t y, uint32_t size)
{
    uint32_t pitch = g_raster_pitch;
    int16_t cx = (int16_t)size;
    int16_t row = (int16_t)(y - (uint32_t)(int32_t)cx);
    uint32_t p = (uint32_t)(int32_t)(int16_t)x + g_raster_framebuffer + EF_U32(0x00163200u + (uint32_t)(int32_t)row * 4u);
    int16_t w = 1;
    int16_t n;
    while ((int32_t)w < (int32_t)cx * 2) {
        for (n = 0; n < w; n++)
            EF_U8(p++) = (uint8_t)color;
        p += pitch - (uint32_t)(int32_t)n - 1u;
        w = (int16_t)(w + 2);
    }
    while (w > 0) {
        for (n = 0; n < w; n++)
            EF_U8(p++) = (uint8_t)color;
        p += pitch - (uint32_t)(int32_t)n + 1u;
        w = (int16_t)(w - 2);
    }
    g_raster_pitch = pitch;
}

/* 0xfde20, 160 bytes. (ret 8) Mirror image of 0xfdec0: x = esi increasing, y = edi decreasing until it reaches the end row ebp. */
void circle_walk_up_fde20(int32_t x, int32_t y, int32_t err, int32_t y_end, uint32_t fn, uint32_t ctx)
{
    while (y > y_end) {
        if (err == 0) {
            uint32_t cx = (uint32_t)x;
            x++;
            y--;
            err = (x - y) * 2;
            guest_callptr_eaxedx_x(fn, ctx, cx);
            err += 2;
        } else if (err < 0) {
            if ((err + y) * 2 - 1 > 0) {
                guest_callptr_eaxedx_x(fn, ctx, (uint32_t)x);
                x++;
                y--;
                err += (x - y) * 2 + 2;
            } else {
                x++;
                err += x * 2 + 1;
            }
        } else {
            if ((err - x) * 2 - 1 > 0) {
                guest_callptr_eaxedx_x(fn, ctx, (uint32_t)x);
                y--;
                err += 1 - y * 2;
            } else {
                guest_callptr_eaxedx_x(fn, ctx, (uint32_t)x);
                x++;
                y--;
                err += (x - y) * 2 + 2;
            }
        }
    }
}

/* 0xfdec0, 160 bytes. (ret 8) Bresenham circle quadrant walk: x = esi decreasing, y = edi increasing until it reaches the end row ebp, err = ebx the decision variable; the callback fn (first stack argument) is called with EAX = ctx (second stack argument) and EDX = x at the points of the walk. */
void circle_walk_down_fdec0(int32_t x, int32_t y, int32_t err, int32_t y_end, uint32_t fn, uint32_t ctx)
{
    while (y < y_end) {
        if (err == 0) {
            y++;
            x--;
            err = (y - x) * 2;
            guest_callptr_eaxedx_x(fn, ctx, (uint32_t)x);
            err += 2;
        } else if (err < 0) {
            if ((err + x) * 2 - 1 > 0) {
                x--;
                guest_callptr_eaxedx_x(fn, ctx, (uint32_t)x);
                y++;
                err += (y - x) * 2 + 2;
            } else {
                guest_callptr_eaxedx_x(fn, ctx, (uint32_t)x);
                y++;
                err += y * 2 + 1;
            }
        } else {
            if ((err - y) * 2 - 1 > 0) {
                x--;
                err += 1 - x * 2;
            } else {
                x--;
                guest_callptr_eaxedx_x(fn, ctx, (uint32_t)x);
                y++;
                err += (y - x) * 2 + 2;
            }
        }
    }
}

/* 0xfdf60, 349 bytes. (ret 12; three stack arguments R, Y, X) Draw a filled disc of radius R-1 centred at (X, Y) (signed words) with colour byte 0x159138, clipped against the window words 0x15bdc0..0x15bdcc (x min/max, y min/max, all exclusive for the single-pixel cases). R <= 0 draws nothing; R == 1 plots one pixel (pointer 0xfc894, 0xfedcc), R == 2 a 2x2 block (pointer 0xfc898, 0xfeddc), larger discs (radius capped at 200) must lie completely inside the window and are filled row by row with the two circle walks 0xfde20/0xfdec0 and the range callback 0xfddf0, whose centre dword lives in the original's stack frame (here the scratch dword 0x485ff4). */
void draw_disc_fdf60(uint32_t r, uint32_t y, uint32_t x)
{
    int32_t s, xs, ys, xl, xr, yt, yb, err;
    if ((int16_t)r < 0)
        return;
    r = (r - 1u) & 0xffffu;
    s = (int16_t)r;
    xs = (int16_t)x;
    ys = (int16_t)y;
    if (s < 2) {
        if (xs <= (int32_t)g_view_clip_left || xs >= (int32_t)g_view_clip_right)
            return;
        if (ys <= (int32_t)g_view_clip_top || ys >= (int32_t)g_view_clip_bottom)
            return;
        if (r == 0u)
            put_pixel_fedcc((uint32_t)ys, (uint32_t)xs, (uint32_t)g_renderer_colour << 8);
        else if (r == 1u)
            put_block2_feddc((uint32_t)ys, (uint32_t)xs, (uint32_t)g_renderer_colour << 8);
        return;
    }
    if (s > 0xc8)
        r = 0xc8u;
    s = (int16_t)r;
    xl = (int16_t)(x - (uint32_t)s);
    xr = (int16_t)(x + (uint32_t)s);
    yt = (int16_t)(y - (uint32_t)s);
    yb = (int16_t)(y + (uint32_t)s);
    if (xr < (int32_t)g_view_clip_left)
        return;
    if (xl > (int32_t)g_view_clip_right)
        return;
    if (yb < (int32_t)g_view_clip_top)
        return;
    if (yt > (int32_t)g_view_clip_bottom)
        return;
    g_texture_left_v = (uint32_t)xs;
    g_polygon_left_y = (uint32_t)yt << 16;
    if (xr > (int32_t)g_view_clip_right)
        return;
    if (xl < (int32_t)g_view_clip_left)
        return;
    if (yb > (int32_t)g_view_clip_bottom)
        return;
    if (yt < (int32_t)g_view_clip_top)
        return;
    err = (1 - s) * 2;
    circle_walk_up_fde20(0, s, err, 0, 0x000fddf0u, 0x00485ff4u);
    circle_walk_down_fdec0(s, 0, err, s, 0x000fddf0u, 0x00485ff4u);
}

/* 0xfe380, 284 bytes. Draw the arc from angle LO (ECX) to angle HI (stack, ret 8) of radius RADIUS (stack) around (CX = EBX added to the cosine term, CY = EDX added to the sine term) in colour COLOUR (EAX). The recursion depth counter dword 0x485fb0 is decremented; while it stays positive the arc is split at the midpoint angle (toward-zero average of HI and LO) and both halves are drawn, otherwise one line segment between the two end points (13-bit angle index into the word tables 0x141e08 and 0x142e08, product with the radius divided by 0x8000 truncating toward zero, cosine term negated) is drawn with 0xc8ccc. The counter is restored on exit. */
void draw_arc_fe380(uint32_t colour, uint32_t cy, uint32_t cx, uint32_t lo, uint32_t hi, uint32_t radius)
{
    uint32_t d;
    g_arc_depth = g_arc_depth - 1u;
    d = (uint32_t)g_arc_depth;
    if ((int32_t)d > 0) {
        int32_t sum = (int32_t)hi + (int32_t)lo;
        uint32_t mid = (uint32_t)((sum - (sum >> 31)) >> 1);
        draw_arc_fe380(colour, cy, cx, lo, mid, radius);
        draw_arc_fe380(colour, cy, cx, mid, hi, radius);
    } else {
        uint32_t i0 = ((uint32_t)(uint16_t)lo >> 3) * 2u;
        uint32_t i1 = ((uint32_t)(uint16_t)hi >> 3) * 2u;
        int32_t s0 = (int16_t)EF_U16(0x00141e08u + i0);
        int32_t c0 = (int16_t)EF_U16(0x00142e08u + i0);
        int32_t s1 = (int16_t)EF_U16(0x00141e08u + i1);
        int32_t c1 = (int16_t)EF_U16(0x00142e08u + i1);
        /* The original multiplies in 32 bits, so a large radius wraps. */
        uint32_t y0 = (uint32_t)((int32_t)((uint32_t)s0 * radius) / 0x8000) + cy;
        uint32_t x0 = (uint32_t)((int32_t)((uint32_t)c0 * radius) / -0x8000) + cx;
        uint32_t y1 = (uint32_t)((int32_t)((uint32_t)s1 * radius) / 0x8000) + cy;
        uint32_t x1 = (uint32_t)((int32_t)((uint32_t)c1 * radius) / -0x8000) + cx;
        draw_tactical_line(x1, y1, x0, y0, colour);
    }
    g_arc_depth = g_arc_depth + 1u;
}

/* 0xfe49c, 165 bytes. Draw an arc from angle LO (ECX) to angle HI (stack, ret 8; both reduced to 16 bits, HI moved a full turn up when it is not above LO) with radius RADIUS (stack) around (CX = EBX, CY = EDX) in colour COLOUR (EAX): pick the subdivision depth for dword 0x485fb0 from the scaled arc length (span * 44 * radius / 0x70000: 5 when negative or above 0xfde8, otherwise 1 plus the number of times it can be shifted right by two before reaching zero) and draw it with 0xfe380. */
void draw_arc_by_length_fe49c(uint32_t colour, uint32_t cy, uint32_t cx, uint32_t lo, uint32_t hi, uint32_t radius)
{
    int32_t l = (int32_t)(lo & 0xffffu);
    int32_t h = (int32_t)(hi & 0xffffu);
    int32_t span;
    int32_t q;
    uint32_t depth = 1u;
    if (l > h)
        h += 0x10000;
    span = h - l;
    q = (int32_t)((int64_t)(int32_t)((uint32_t)span * (radius * 44u)) / 0x70000);
    if (q < 0 || q > 0xfde8) {
        depth = 5u;
    } else {
        while (q != 0) {
            q >>= 2;
            depth++;
        }
    }
    g_arc_depth = depth;
    draw_arc_fe380(colour, cy, cx, (uint32_t)l, (uint32_t)h, radius);
}

/* 0xfedcc, 16 bytes. Plot one pixel with implicit registers (ESI = row, EBX = x offset, CH = colour): address = row table 0x163200[row] + X + frame base 0x15b754. Parameters are given in that register order. */
void put_pixel_fedcc(uint32_t row, uint32_t x, uint32_t colour_ch)
{
    EF_U8(x + EF_U32(0x00163200u + row * 4u) + g_raster_framebuffer) = (uint8_t)(colour_ch >> 8);
}

/* 0xfeddc, 29 bytes. Plot a two-pixel-wide, two-row block with implicit registers (ESI = row, EBX = x offset, CH = colour): both bytes of the word at the row address and at the next row (stride dword 0x1631f4) get the colour. Parameters are given in that register order. */
void put_block2_feddc(uint32_t row, uint32_t x, uint32_t colour_ch)
{
    uint32_t addr = x + EF_U32(0x00163200u + row * 4u) + g_raster_framebuffer;
    uint16_t w = (uint16_t)((colour_ch & 0xff00u) | ((colour_ch >> 8) & 0xffu));
    EF_U16(addr) = w;
    EF_U16(addr + g_raster_pitch) = w;
}

/* 0x10d040, 325 bytes. Register parameters PATTERN (EAX, 32-bit dash mask rotated right one bit per pixel), COLOR (DL) and RECT (EBX, four words x0, y0, x1, y1). Bresenham line from (x0,y0) to (x1,y1) into the frame buffer whose base pointer is at 0x15b754 and whose row offsets are the dwords at 0x163200; a pixel is drawn only when the rotated pattern's low bit is set. */
void draw_patterned_line_10d040(uint32_t pattern, uint8_t color, ef_addr32 rect)
{
	int32_t x = EF_U16(rect + 0u);
	int32_t y = EF_U16(rect + 2u);
	int32_t dx = (int32_t)(EF_U16(rect + 4u) - EF_U16(rect + 0u));
	int32_t dy = (int32_t)(EF_U16(rect + 6u) - EF_U16(rect + 2u));
	int32_t adx2 = 2 * (dx < 0 ? -dx : dx);
	int32_t ady2 = 2 * (dy < 0 ? -dy : dy);
	int32_t sx = (dx < 0) ? -1 : 1;
	int32_t sy = (dy < 0) ? -1 : 1;
	int32_t err;

	if (adx2 > ady2) {
		err = ady2 - (adx2 >> 1);
		for (;;) {
			pattern = (pattern >> 1) | (pattern << 31);
			if (pattern & 1u)
				EF_U8(g_raster_framebuffer + EF_U32(0x163200u + (uint32_t)y * 4u) + (uint32_t)x) = color;
			if ((uint32_t)x == EF_U16(rect + 4u))
				break;
			if (err >= 0) {
				y += sy;
				err -= adx2;
			}
			x += sx;
			err += ady2;
		}
	} else {
		err = adx2 - (ady2 >> 1);
		for (;;) {
			pattern = (pattern >> 1) | (pattern << 31);
			if (pattern & 1u)
				EF_U8(EF_U32(0x163200u + (uint32_t)y * 4u) + (uint32_t)x + g_raster_framebuffer) = color;
			if ((uint32_t)y == EF_U16(rect + 6u))
				break;
			if (err >= 0) {
				x += sx;
				err -= ady2;
			}
			y += sy;
			err += adx2;
		}
	}
}

/* 0x10d188, 45 bytes. Implicit-register fragment (ESI = pointer just past a record whose byte at -4 is a color and byte at -2 is a pattern byte, rect at ESI-? passed in EBX = ESI): draws the line at rect EBX = ESI with pattern = byte[ESI-4] replicated in all four bytes and color = byte[ESI-2]. */
void draw_patterned_line_10d188(ef_addr32 esi)
{
	uint32_t b = EF_U8(esi - 4u);
	uint32_t pat = b | (b << 8) | (b << 16) | (b << 24);
	draw_patterned_line_10d040(pat, EF_U8(esi - 2u), esi);
}
