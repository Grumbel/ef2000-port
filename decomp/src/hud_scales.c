/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Heading tape, flight path frame and rolling digits of the head-up display. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Original 0x5b080 (519 bytes): project the viewpoint offset, clamp it to the
 * latched clip box and draw the segment pairs of the 0x1281ae vertex table. */
void draw_offset_frame_5b080(void)
{
	int16_t buf[8];
	uint8_t mode;
	int16_t i;
	uint32_t sh, color, e1, e2, w0, w2;
	int16_t t;

#define HI(a) (((int32_t)EF_U32(a)) >> 16)
	offset_project_86e44(ef_guest_address(buf));
	latch_values_ce328((uint32_t)HI(0x001a6cf0u), (uint32_t)HI(0x001a6cf6u),
	                   (uint32_t)HI(0x001a6ceeu), (uint32_t)HI(0x001a6cf4u));
	store_four_dwords_17cf9c((uint32_t)HI(0x001a6cf0u), (uint32_t)HI(0x001a6cf6u),
	               (uint32_t)HI(0x001a6ceeu), (uint32_t)HI(0x001a6cf4u));
	mode = 0u;
	t = (int16_t)g_tactical_max_y;
	if (t < buf[1]) {
		buf[1] = (int16_t)((uint32_t)t - (3u << (g_tactical_display_mode & 31u)));
		mode = 2u;
	}
	if (HI(0x00128148u) < 0x1e && g_player_airbrake_out != 0u)
		mode = 6u;
	t = (int16_t)g_tactical_min_y;
	if (buf[1] < t) {
		buf[1] = (int16_t)((uint32_t)t + (5u << (g_tactical_display_mode & 31u)));
		mode = 2u;
	}
	for (i = 0; i < (int32_t)mode + 0xe; i = (int16_t)(i + 2)) {
		uint32_t pa, pb, pc, pd;
		color = g_hud_colour;
		e1 = EF_U8(0x001281e0u + (uint32_t)(int32_t)i);
		sh = g_tactical_display_mode & 31u;
		w0 = (uint32_t)(int32_t)buf[0];
		w2 = (uint32_t)(int32_t)buf[1];
		e2 = EF_U8(0x001281e1u + (uint32_t)(int32_t)i);
		pa = ((uint32_t)HI(0x001281aeu + e1 * 4u) << sh) + w0;
		pb = ((uint32_t)HI(0x001281b0u + e1 * 4u) << sh) + w2;
		pc = ((uint32_t)HI(0x001281aeu + e2 * 4u) << sh) + w0;
		pd = ((uint32_t)HI(0x001281b0u + e2 * 4u) << sh) + w2;
		guest_fn_c8ccc_x(pd, pc, pb, pa, color);
		color = g_hud_colour;
		e1 = EF_U8(0x001281e0u + (uint32_t)(int32_t)i);
		e2 = EF_U8(0x001281e1u + (uint32_t)(int32_t)i);
		sh = g_tactical_display_mode & 31u;
		pa = ((uint32_t)(-HI(0x001281aeu + e1 * 4u)) << sh) + w0;
		pb = ((uint32_t)HI(0x001281b0u + e1 * 4u) << sh) + w2;
		pc = ((uint32_t)(-HI(0x001281aeu + e2 * 4u)) << sh) + w0;
		pd = ((uint32_t)HI(0x001281b0u + e2 * 4u) << sh) + w2;
		guest_fn_c8ccc_x(pd, pc, pb, pa, color);
	}
#undef HI
}

/* Original 0x5b2f0: heads-up-display heading tape (compass scale). */
void draw_heading_tape_5b2f0(void)
{
    char buf[16];
    int s = g_tactical_display_mode;
    int di = (int16_t)g_tactical_min_y;
    int cx = g_tactical_coordinate_offset_x;
    uint32_t col = g_hud_colour;
    int w32 = 0x20 << s;
    int a = (int)(((int32_t)(uint16_t)g_view_heading * 3600) >> 16);
    int b = (int)(((int32_t)(uint16_t)g_info_heading * 3600) >> 16);
    int off, esi_b, x, i, t, wd, sx, v, found = 0;
    int w, k, X, n;

    store_four_dwords_17cf9c((uint32_t)(cx - w32), (uint32_t)(cx + w32), (uint32_t)di, (uint32_t)(di + 0xf));
    guest_fn_ce328_w(cx - w32, cx + w32, di, di + 0xf);

    off = (int16_t)(-(((a % 100) * 24) / 100));
    a = a / 100 - 2;
    if (a < 0)
        a += 0x24;
    esi_b = ((b % 100) * 24) / 100;
    b = b / 100;
    if (b == 0)
        b = 0x24;

    g_line_request.color = (uint16_t)col;
    g_line_request.x0 = g_tactical_coordinate_offset_x;
    g_line_request.y0 = (uint16_t)((s ? 0xb : 8) + di);
    g_line_request.x1 = g_tactical_coordinate_offset_x;
    g_line_request.y1 = (uint16_t)((s ? 0xf : 0xa) + di);
    draw_current_line();

    x = off + esi_b - 0x30;
    for (i = 0; (int16_t)i < 4; i++) {
        t = a ? (int16_t)a : 0x24;
        guest_fn_a4342_va(ef_guest_address(buf), 0x00185f00u, t);
        v = ((i - 2) * 0x18 + off) << s;
        wd = (int16_t)formatted_text_width_48c34((uint8_t)(1 - s), ef_guest_address(buf));
        sx = (int16_t)(cx - (wd >> 1) + v);
        guest_fn_48bb0(col, (uint8_t)(1 - s), (int16_t)sx, (int16_t)di, ef_guest_address(buf));
        sx = (int16_t)sx + (0x18 >> (1 - s));
        fill_rect_clipped_cec00((int32_t)col, (int16_t)sx, di + 3 + (s != 0), (int16_t)sx + s + 1, di + (s ? 6 : 3));
        sx = (x << s) + g_tactical_coordinate_offset_x;
        if (t == b && i != 0) {
            X = (int16_t)sx;
            w = 2 << s;
            k = s ? 9 : 6;
            guest_fn_c8ccc_x(di + (s ? 14 : 9), X - w, di + k, X - w, col);
            guest_fn_c8ccc_x(di + (s ? 14 : 9), X + w, di + k, X + w, col);
            guest_fn_c8ccc_x(di + k, X + w, di + k, X - w, col);
            found = 1;
        }
        a++;
        if (a > 0x23)
            a = 0;
        x += 0x18;
    }
    if (found)
        return;
    n = s ? 3 : 1;
    if ((uint16_t)((uint16_t)g_view_heading - (uint16_t)g_info_heading) < 0x8000u) {
        X = cx - w32;
        guest_fn_c8ccc_x(di + (s ? 0xb : 7), X, di + (s ? 9 : 6), X + n, col);
        guest_fn_c8ccc_x(di + (s ? 0xb : 7), X, di + (s ? 0xd : 8), X + n, col);
    } else {
        X = cx + w32;
        guest_fn_c8ccc_x(di + (s ? 0xb : 7), X, di + (s ? 9 : 6), X - n, col);
        guest_fn_c8ccc_x(di + (s ? 0xb : 7), X, di + (s ? 0xd : 8), X - n, col);
    }
}

/* Original 0x5e21c (677 bytes). Odometer-style number renderer.  Inputs are
 * EAX=x offset, EDX=y offset (both shifted by the mode byte at 0x12b369) and
 * EBX=string.  The original keeps its locals packed in overlapping stack
 * words; the semantic locals below mirror them, including the stale "mode"
 * dword that the minus branch overwrites with the 16-bit x position.  The
 * string is truncated destructively one character at a time. */
void odometer_text_5e21c(int32_t xOffset, int32_t yOffset, ef_addr32 text)
{
    uint32_t shift = g_tactical_display_mode & 31u;
    int16_t x = (int16_t)(g_tactical_coordinate_offset_x + ((uint32_t)xOffset << shift));
    int16_t y = (int16_t)(g_tactical_coordinate_offset_y + ((uint32_t)yOffset << shift));
    uint8_t buf[2];
    uint8_t flag = 0u;
    int16_t length, mode, digit, idx, width, firstWidth, X, yy, slot;
    int32_t scaled;
    uint32_t modeSlot;

    buf[0] = (uint8_t)EF_U16(0x00058cb2u);
    buf[1] = (uint8_t)(EF_U16(0x00058cb2u) >> 8);
    if (text == 0u)
        return;
    length = (int16_t)guest_string_length(text);
    if (length <= 1)
        return;
    mode = g_tactical_display_mode ? 8 : 6;
    modeSlot = (uint32_t)(int32_t)mode;
    scaled = ((int32_t)EF_U8(text + (uint32_t)(int32_t)length - 1u) - 0x30) * (int32_t)modeSlot;
    digit = (int16_t)((int16_t)scaled / 10);
    if (digit >= 10 || digit < 0)
        return;
    width = (int16_t)formatted_text_width_48c34(g_tactical_display_mode == 1u ? 0u : 1u, text);
    firstWidth = width;
    store_four_dwords_17cf9c((uint32_t)(int32_t)x, (uint32_t)((int32_t)width + x),
                             (uint32_t)(int32_t)y, (uint32_t)((int32_t)(int16_t)modeSlot + y));
    for (idx = (int16_t)(length - 2); idx >= 0; idx--) {
        uint8_t c;
        uint8_t bl;

        c = EF_U8(text + (uint32_t)(int32_t)idx);
        EF_U8(text + (uint32_t)(int32_t)idx) = 0u;
        width = (int16_t)formatted_text_width_48c34(g_tactical_display_mode == 1u ? 0u : 1u, text);
        X = (int16_t)(width + x);
        bl = (uint8_t)(1u - g_tactical_display_mode);
        buf[0] = c;
        if (c == 0x2eu) {
            draw_formatted_text_mode_48bb0(g_hud_colour, bl, X, y, 0x00185fe4u);
        } else if (c == 0x2bu) {
            draw_formatted_text_mode_48bb0(g_hud_colour, bl, X, y, 0x00185fe8u);
        } else if (c == 0x2du) {
            yy = (int16_t)(y - digit);
            draw_formatted_text_mode_48bb0(g_hud_colour, bl, X, yy,
                                           ef_guest_address(buf));
            modeSlot = (uint32_t)(int32_t)X;
            slot = (int16_t)(yy + (int16_t)(uint16_t)modeSlot);
            draw_formatted_text_mode_48bb0(g_hud_colour,
                                           (uint8_t)(1u - g_tactical_display_mode),
                                           (int32_t)firstWidth,
                                           (int16_t)slot, 0x00185fe8u);
        } else {
            yy = (int16_t)(y - digit);
            draw_formatted_text_mode_48bb0(g_hud_colour,
                                           (uint8_t)(1u - g_tactical_display_mode), X, yy,
                                           ef_guest_address(buf));
            if (digit != 0) {
                buf[0]++;
                if (buf[0] > 0x39u) {
                    buf[0] = 0x30u;
                    flag = 1u;
                } else {
                    flag = 0u;
                }
                draw_formatted_text_mode_48bb0(g_hud_colour,
                                               (uint8_t)(1u - g_tactical_display_mode), X,
                                               (int16_t)(yy + (int16_t)(uint16_t)modeSlot),
                                               ef_guest_address(buf));
            }
            if (flag == 0u)
                digit = 0;
        }
    }
}

/* 0x5b288, 101 bytes. Draw the heading tape (0x5b2f0) with another colour,
 * position and display mode, then restore them. */
void draw_heading_tape_at(uint8_t a, uint16_t b, uint16_t c, uint8_t d)
{
    uint8_t saved_a = g_hud_colour;
    uint16_t saved_b = (uint16_t)g_tactical_coordinate_offset_x;
    uint8_t saved_d = g_tactical_display_mode;
    uint16_t saved_c;

    g_hud_colour = a;
    g_tactical_coordinate_offset_x = b;
    g_tactical_display_mode = d;
    saved_c = (uint16_t)g_tactical_min_y;
    g_tactical_min_y = c;
    draw_heading_tape_5b2f0();
    g_tactical_display_mode = saved_d;
    g_tactical_min_y = saved_c;
    g_tactical_coordinate_offset_x = saved_b;
    g_hud_colour = saved_a;
}
