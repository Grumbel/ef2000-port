/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Buttons, frames and text windows of the cockpit displays. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x11e7c, 706 bytes. Draw button INDEX (29-byte records at 0x121fb4): unless its flag byte +0x0e bit 0 is set, look up the two text slots, enter scroll mode, blit the masked frame cell chosen by the record, clip the view to the screen and draw the label centred in the box (colour 0xe when the record's state byte is set, else 2 when the label flag +0x0d is set, else 1; the label is the shared string 0x12288c when 0x122888>>16 == 1, otherwise the pointer at +0x14), then leave scroll mode. */
void draw_button_11e7c(int16_t index)
{
    uint32_t rec = (uint32_t)((int32_t)index * 29);
    uint32_t state;
    uint32_t cell;
    ef_addr32 src;
    ef_addr32 fmt;
    int32_t width;
    int32_t x;
    int32_t y;
    uint32_t colour;

    if (EF_U8(0x00121fc2u + rec) & 1u)
        return;
    state = EF_U8(0x00121fb4u + rec);
    src = get_text_slot_cd7f0((int16_t)EF_U8(0x00121ed5u + state * 29u));
    if (src == 0u)
        return;
    {
        uint32_t second = get_text_slot_cd7f0((int16_t)EF_U8(0x00121fb5u + rec));

        if (second == 0u)
            return;
        enter_scroll_mode_c39f0(second, 0x100u, 0xc0u);
    }
    cell = ((state + EF_U8(0x00121fb6u + rec)) & 0xffu) * 29u;
    blit_masked_cd82c(EF_U16(0x00121fbau + rec), EF_U16(0x00121fb8u + rec),
                      EF_U16(0x00121edeu + cell), EF_U16(0x00121edcu + cell),
                      EF_U16(0x00121edau + cell), EF_U16(0x00121ed8u + cell), src);
    if ((int16_t)g_runtime_slot_generation == 1) {
        fmt = 0x0012288cu;
    } else {
        fmt = EF_U32(0x00121fc8u + rec);
        if (fmt == 0u) {
            leave_scroll_mode_c39ac();
            return;
        }
    }
    store_four_dwords_17cf9c(0u, g_video_width - 1u, 0u, g_video_height - 1u);
    width = formatted_text_width_48c34(1u, fmt);
    y = (int16_t)((EF_S32(0x00121fbcu + rec) >> 17) + (EF_S32(0x00121fb8u + rec) >> 16) - 2);
    x = (int16_t)((((EF_S32(0x00121fbau + rec) >> 16) - (int16_t)width) >> 1) + (EF_S32(0x00121fb6u + rec) >> 16));
    if (state != 0u)
        colour = 0x0eu;
    else if (EF_U8(0x00121fc1u + rec) != 0u)
        colour = 2u;
    else
        colour = 1u;
    draw_formatted_text_mode_48bb0(colour, 1u, x, y, fmt);
    leave_scroll_mode_c39ac();
}

/* 0x14d58, 409 bytes. Draw the framed box described by record INDEX of the 19-byte table at 0x1225d4 (byte +1 text slot, +2 x, +4 y, +6 width, +8 height, byte +0 colour pair index into the 3-byte table at 0x12285a): when 0xcd7f0 accepts the slot, enter scroll mode with its result, fill the interior with the first colour and draw the four edges with the second colour through the 0x4208e4.. line record (0xcf78c), then leave scroll mode. */
void draw_framed_box_14d58(int16_t index)
{
    uint32_t rec = 0x001225d4u + (uint32_t)((int32_t)index * 19);
    int32_t x = EF_S16(rec + 2u);
    int32_t w = EF_S16(rec + 6u);
    int32_t h = EF_S16(rec + 8u);
    int32_t y = EF_S16(rec + 4u);
    uint32_t colours;
    uint32_t slot;
    int32_t right;
    int32_t bottom;

    (void)y;
    slot = get_text_slot_cd7f0((int16_t)EF_U8(rec + 1u));
    if (slot == 0u)
        return;
    enter_scroll_mode_c39f0(slot, 0x100u, 0xc0u);
    colours = 0x0012285au + (uint32_t)EF_U8(rec) * 3u;
    y = (int16_t)EF_U16(rec + 4u);
    fill_rect_ceccc(EF_U8(colours), x + 1, y + 1, x + w - 2, y + h - 2);
    right = x + w - 1;
    bottom = y + h - 1;
    g_line_request.color = EF_U8(colours + 1u);
    g_line_request.x0 = (uint16_t)x;
    g_line_request.y0 = (uint16_t)y;
    g_line_request.x1 = (uint16_t)right;
    g_line_request.y1 = (uint16_t)y;
    forward_record_cf78c();
    g_line_request.color = EF_U8(colours + 1u);
    g_line_request.x0 = (uint16_t)x;
    g_line_request.x1 = (uint16_t)x;
    g_line_request.y0 = (uint16_t)y;
    g_line_request.y1 = (uint16_t)bottom;
    forward_record_cf78c();
    g_line_request.color = EF_U8(colours + 1u);
    g_line_request.x0 = (uint16_t)right;
    g_line_request.x1 = (uint16_t)right;
    g_line_request.y0 = (uint16_t)y;
    g_line_request.y1 = (uint16_t)bottom;
    forward_record_cf78c();
    g_line_request.color = EF_U8(colours + 1u);
    g_line_request.x0 = (uint16_t)x;
    g_line_request.y0 = (uint16_t)bottom;
    g_line_request.x1 = (uint16_t)right;
    g_line_request.y1 = (uint16_t)bottom;
    forward_record_cf78c();
    leave_scroll_mode_c39ac();
}

/* 0x1f994, 1011 bytes. Advance the scrolling text box INDEX (10-byte records at 0x127a98: centre x, centre y, width, height, slot byte): when the record names a text slot, enter scroll mode on it, otherwise draw into FALLBACKBITMAP (the caller's EDI). Latch the box as the clip rectangle, then consume one character of the current text (0x1237f0, filled from the queue when empty) at the cursor (column 0x1237ec, row 0x1237ee): CR/# and end of text start a new line, LF only ends the character, '>' jumps to the next 70-pixel stop, TAB to the next 16-pixel stop, a space wraps the line when the following word would not fit, and any other glyph is drawn upper-cased in colour 0xf. When the cursor passes the bottom the bitmap is scrolled up by one 8-pixel row and the freed rows are filled with colour 3. */
void draw_text_box_1f994(int16_t index, ef_addr32 fallbackBitmap)
{
    uint32_t rec = 0x00127a98u + (uint32_t)((int32_t)index * 10);
    int16_t cx = (int16_t)EF_U16(rec);
    int16_t yc = (int16_t)EF_U16(rec + 2u);
    int16_t width = (int16_t)EF_U16(rec + 4u);
    uint16_t heightWord = EF_U16(rec + 6u);
    int8_t slotByte = (int8_t)EF_U8(rec + 8u);
    int16_t left = (int16_t)(cx - (width >> 1));
    int16_t top = (int16_t)(yc - ((int16_t)heightWord >> 1));
    uint16_t strWord = EF_U16(0x0001e680u);
    ef_addr32 dst = fallbackBitmap;
    uint8_t glyph[4];
    uint8_t wordBuf[0x60];
    ef_addr32 text;
    int32_t advance = 0;
    int32_t x1;
    int32_t x2;
    int32_t y1;
    int32_t y2;

    if (slotByte != -1) {
        uint32_t slot = get_text_slot_cd7f0((int16_t)slotByte);

        if (slot == 0u)
            return;
        dst = slot;
        enter_scroll_mode_c39f0(slot, 0x100u, 0xc0u);
    }
    dst += (uint32_t)(((int32_t)top << 8) + (int32_t)left);
    y1 = (int32_t)yc - ((int16_t)heightWord >> 1);
    y2 = (int32_t)yc + ((int16_t)heightWord >> 1);
    x1 = (int32_t)cx - (width >> 1);
    x2 = (int32_t)cx + (width >> 1);
    latch_values_ce328((uint32_t)x1, (uint32_t)x2, (uint32_t)y1, (uint32_t)y2);
    store_four_dwords_17cf9c((uint32_t)x1, (uint32_t)x2, (uint32_t)y1, (uint32_t)y2);
    left = (int16_t)(left + 4);

    text = g_scroll_text_cursor;
    if (text == 0u) {
        g_scroll_text_cursor = queue_pop_1f8c4();
        return;
    }
    {
        uint8_t c = EF_U8(text);

        if (c == 0u) {
            g_scroll_text_cursor = 0u;
            g_scroll_text_column = 0u;
            g_scroll_text_row = (uint16_t)(g_scroll_text_row + 8u);
            goto after_char;
        }
        if (c == 0x0du || c == 0x23u) {
            g_scroll_text_column = 0u;
            g_scroll_text_row = (uint16_t)(g_scroll_text_row + 8u);
            advance = 0;
        } else if (c == 0x3eu) {
            int32_t col = (int16_t)g_scroll_text_column;

            g_scroll_text_column = (uint16_t)(col - col % 0x46 + 0x46);
            advance = 0;
        } else if (c == 0x09u) {
            int32_t col = (int16_t)g_scroll_text_column;

            g_scroll_text_column = (uint16_t)(0x10 - col % 0x10 + col);
            advance = 0;
        } else if (c == 0x0au) {
            advance = 0;
        } else {
            int draw = 1;

            if (c == 0x20u) {
                int16_t n = 1;
                int16_t len;

                for (;;) {
                    uint8_t ch = EF_U8(g_scroll_text_cursor + (uint32_t)(int32_t)n);

                    if (ch == 0u || ch == 0x20u || ch == 0x23u || ch == 0x0du)
                        break;
                    n++;
                }
                len = (int16_t)(n - 1);
                if (len != 0) {
                    int32_t w;
                    int32_t pos;

                    (void)memcpy_dc832(ef_guest_address(wordBuf), g_scroll_text_cursor, (uint32_t)(int32_t)len);
                    wordBuf[len] = 0u;
                    w = formatted_text_width_48c34(1u, ef_guest_address(wordBuf));
                    pos = (int32_t)(int16_t)w + (int32_t)left + (int16_t)g_scroll_text_column;
                    if (pos > (int32_t)width - 5) {
                        g_scroll_text_column = 0u;
                        g_scroll_text_row = (uint16_t)(g_scroll_text_row + 8u);
                        advance = 0;
                        draw = 0;
                    }
                }
            }
            if (draw) {
                uint8_t ch = EF_U8(g_scroll_text_cursor);

                glyph[0] = ch;
                glyph[1] = (uint8_t)(strWord >> 8);
                glyph[2] = 0u;
                glyph[3] = 0u;
                if (ch >= 0x61u && ch <= 0x7au)
                    glyph[0] = (uint8_t)(ch - 0x20u);
                advance = formatted_text_width_48c34(1u, ef_guest_address(glyph));
                draw_formatted_text_mode_48bb0(0x0fu, 1u,
                                               (int16_t)((uint16_t)left + g_scroll_text_column),
                                               (int16_t)((uint16_t)top + g_scroll_text_row),
                                               ef_guest_address(glyph));
            }
        }
        g_scroll_text_cursor = g_scroll_text_cursor + 1u;
        g_scroll_text_column = (uint16_t)(g_scroll_text_column + (uint16_t)advance);
    }
after_char:
    if ((int16_t)g_scroll_text_column > (int32_t)width - 5) {
        g_scroll_text_column = 0u;
        g_scroll_text_row = (uint16_t)(g_scroll_text_row + 8u);
    }
    if ((int16_t)g_scroll_text_row <= (int32_t)(int16_t)heightWord - 10)
        return;
    {
        int32_t row;
        int32_t dx;

        g_scroll_text_row = (uint16_t)(g_scroll_text_row - 8u);
        for (row = 0; row < (int32_t)(int16_t)heightWord - 8; row++) {
            ef_addr32 d = dst + ((uint32_t)row << 8);
            ef_addr32 s = d + 0x800u;
            int16_t i;

            if (width > 0) {
                for (i = 0; i < width; i++)
                    EF_U8(d + (uint32_t)i) = EF_U8(s + (uint32_t)i);
            }
        }
        for (dx = (int32_t)(int16_t)heightWord - 8; (int16_t)dx < (int16_t)heightWord; dx++) {
            ef_addr32 d = dst + ((uint32_t)(int32_t)(int16_t)dx << 8);
            int16_t i;

            for (i = 0; i < width; i++)
                EF_U8(d + (uint32_t)i) = 3u;
        }
    }
}

#ifndef EF_F64
#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))
#endif

/* Original 0x21e04: draw the marker box and its two labels for entry n of
 * the 10-byte table at 0x127a98. */
void draw_marker_box_21e04(int16_t n)
{
	uint32_t b = (uint32_t)((int32_t)n * 10);
	uint16_t w20 = EF_U16(0x00127a98u + b);
	int16_t w28 = (int16_t)EF_U16(0x00127a9cu + b);
	int16_t w2c, w1c, X1, d3v;
	int32_t c, d, e, h, d3, top, bottom;
	uint8_t t;

	w2c = (int16_t)(int32_t)guest_fn_9d72c_x((double)g_left_engine_running * (g_engine_power * 100.0));
	w1c = (int16_t)(int32_t)guest_fn_9d72c_x((double)g_right_engine_running * (g_engine_power * 100.0));
	d = (int16_t)EF_U16(0x00127a9au + b);
	c = (int16_t)EF_U16(0x00127a9eu + b);
	if ((int8_t)EF_U8(0x00127aa0u + b) != -1) {
		uint32_t r = get_text_slot_cd7f0((int32_t)(int8_t)EF_U8(0x00127aa0u + b));

		if (r == 0u)
			return;
		enter_scroll_mode_c39f0(r, 0x100u, 0xc0u);
	}
	e = (int16_t)w20;
	h = (int32_t)w28 >> 1;
	top = d - (c >> 1);
	bottom = d + (c >> 1);
	fill_rect_ceccc(3u, e - h, top, e + h, bottom);
	guest_fn_ce328_w(e - h, e + h, top, bottom);
	store_four_dwords_17cf9c((uint32_t)(e - h), (uint32_t)(e + h), (uint32_t)top, (uint32_t)bottom);
	d3 = d - (c >> 3);
	X1 = EF_S16(0x001237fau);
	d3v = (int16_t)(d3 - X1);
	draw_formatted_text_mode_48bb0(7u, 1u, (int32_t)(int16_t)((int32_t)w20 - 0x23 - (int32_t)EF_U16(0x001237fau)),
	                               (int32_t)d3v, 0x00181ba8u);
	t = (uint8_t)(int32_t)guest_fn_9d72c_x(g_player_afterburner);
	guest_fn_2065c_x((int32_t)w2c, (int32_t)t, (int32_t)(int16_t)((int32_t)w20 - 0x23), (int32_t)(int16_t)d3,
	                 (uint32_t)EF_U8(0x00127aa1u + b));
	X1 = EF_S16(0x001237fau);
	d3v = (int16_t)(d3 - X1);
	draw_formatted_text_mode_48bb0(7u, 1u, (int32_t)(int16_t)((int32_t)w20 + 0x23 - (int32_t)EF_U16(0x001237fau)),
	                               (int32_t)d3v, 0x00181bb0u);
	t = (uint8_t)(int32_t)guest_fn_9d72c_x(g_player_afterburner);
	guest_fn_2065c_x((int32_t)w1c, (int32_t)t, (int32_t)(int16_t)((int32_t)w20 + 0x23), (int32_t)(int16_t)d3,
	                 (uint32_t)EF_U8(0x00127aa1u + b));
	guest_fn_1ff0c_x((int32_t)EF_U8(0x00127aa1u + b), (int32_t)(int16_t)((int32_t)w20 - 0x28),
	                 (int32_t)(int16_t)((c >> 2) + d + 10));
	if (EF_U8(0x00127aa1u + b) != 0u)
		label_box_5fc80((uint32_t)(int32_t)n);
}

/* 0x63d5c, 820 bytes. Render one entry of the 10-byte table at 0x127a98
 * (centre X/Y, half-extents Z/W, kind): clear the clip box, scan-convert
 * it with the saved camera (list head 0x20f15c or the defaults), then
 * restore the view; entries of kind 2 also call 0x5fc80. */
void render_table_entry_63d5c(uint32_t ax)
{
	int32_t idx = (int16_t)ax;
	uint32_t t = 0x00127a98u + (uint32_t)(idx * 10);
	int32_t x, y, hz, hw, loc0, loc4, loc8, head;
	int32_t zv = (int16_t)EF_U16(t + 4u);
	x = (int16_t)EF_U16(t);
	y = (int16_t)EF_U16(t + 2u);
	hz = zv >> 1;
	hw = ((int32_t)(int16_t)EF_U16(t + 6u)) >> 1;
	{
		uint32_t r = get_text_slot_cd7f0((int32_t)(int8_t)EF_U8(t + 8u));
		if (r == 0u)
			return;
		enter_scroll_mode_c39f0(r, 0x100u, 0xc0u);
	}
	fill_rect_ceccc(3u, (uint32_t)(x - hz), (uint32_t)(y - hw), (uint32_t)(x + hz), (uint32_t)(y + hw));
	guest_fn_ce328_w((uint32_t)(x - hz), (uint32_t)(x + hz), (uint32_t)(y - hw), (uint32_t)(y + hw));
	store_four_dwords_17cf9c((uint32_t)(x - hz), (uint32_t)(x + hz), (uint32_t)(y - hw), (uint32_t)(y + hw));
	fill_rect_ceccc(3u, (uint32_t)(x - hz), (uint32_t)(y - hw), (uint32_t)(x + hz), (uint32_t)(y + hw));
	if (EF_U8(t + 9u) != 0u) {
		head = (int32_t)g_follow_target;
		if (head != 0) {
			loc0 = (int32_t)EF_U32((uint32_t)head);
			loc4 = (int32_t)EF_U32((uint32_t)head + 4u);
			loc8 = (int32_t)EF_U32((uint32_t)head + 8u);
		} else {
			loc0 = g_player_x;
			loc4 = g_player_height;
			loc8 = g_player_y;
		}
		reset_view_c4105();
		set_view_origin_dc21c((uint32_t)(y + hw), (uint32_t)(x + hz), (uint32_t)y, (uint32_t)x);
		guest_fn_dc71b_x((uint32_t)y, (uint32_t)(y + hw), (uint32_t)(y - hw), (uint32_t)(x + hz), (uint32_t)(x - hz));
		head = (int32_t)g_follow_target;
		if (head != 0) {
			uint32_t h = (uint32_t)head;
			g_scene_input_triplet.x = (uint32_t)loc0 << 8;
			g_scene_input_triplet.y = (uint32_t)loc4 << 8;
			g_scene_input_triplet.z = (uint32_t)loc8 << 8;
			g_scene_input_high.x = (uint16_t)(((int32_t)(uint32_t)g_scene_input_triplet.x) >> 16);
			g_horizon_height = (uint16_t)(((int32_t)(uint32_t)g_scene_input_triplet.y) >> 16);
			g_scene_input_high.z = (uint16_t)(((int32_t)(uint32_t)g_scene_input_triplet.z) >> 16);
			set_params_and_run_c4654((uint32_t)(-(int32_t)(int16_t)EF_U16(h + 0x10u)),
				       (uint32_t)(-(int32_t)(int16_t)EF_U16(h + 0xeu)),
				       (uint32_t)(-(int32_t)(int16_t)EF_U16(h + 0xcu)));
		} else {
			g_scene_input_triplet.x = (uint32_t)loc0 << 16;
			g_scene_input_triplet.y = (uint32_t)loc4 << 16;
			g_scene_input_triplet.z = (uint32_t)loc8 << 16;
			g_scene_input_high.x = (uint16_t)(((int32_t)(uint32_t)g_scene_input_triplet.x) >> 16);
			g_horizon_height = (uint16_t)(((int32_t)(uint32_t)g_scene_input_triplet.y) >> 16);
			g_scene_input_high.z = (uint16_t)(((int32_t)(uint32_t)g_scene_input_triplet.z) >> 16);
			set_params_and_run_c4654((uint32_t)(-(int32_t)g_view_roll),
				       (uint32_t)(-(int32_t)g_view_heading),
				       (uint32_t)(-(int32_t)g_view_pitch));
		}
		guest_fn_dc334_s((uint32_t)-2, (uint32_t)-2);
		head = (int32_t)g_follow_target;
		if (head != 0) {
			uint32_t h = (uint32_t)head;
			guest_fn_d86e0_w((uint16_t)(-(int32_t)EF_U16(h + 0xcu)), (uint16_t)(-(int32_t)EF_U16(h + 0x10u)),
					 (uint32_t)loc4, (uint32_t)loc8);
			guest_fn_7ac74_w((uint32_t)(((int32_t)g_scene_metric_ref_packed) >> 16), (uint32_t)(loc0 >> 8),
					 (uint32_t)(loc4 >> 8), (uint32_t)(loc8 >> 8), 0u);
		} else {
			guest_fn_d86e0_w((uint16_t)(-(int32_t)(uint16_t)g_view_pitch), (uint16_t)(-(int32_t)(uint16_t)g_view_roll),
					 (uint32_t)loc4, (uint32_t)loc8);
			guest_fn_7ac74_w((uint32_t)(((int32_t)g_scene_metric_ref_packed) >> 16), (uint32_t)loc0,
					 (uint32_t)loc4, (uint32_t)loc8, 0u);
		}
		draw_nearby_entries_87fe4();
		guest_fn_c4167_x();
		update_view_scale_dc314();
	}
	if (EF_U8(t + 9u) == 2u)
		label_box_5fc80((uint32_t)idx);
	leave_scroll_mode_c39ac();
}

/* 0x1f7d4, 102 bytes. Draw a rectangle outline with four tactical lines of marker a; x spans b..d, y spans c..e (e on the stack). */
void draw_tactical_rect_1f7d4(int16_t a, int16_t b, int16_t c, int16_t d, int16_t e)
{
    draw_tactical_line(c, d, c, b, a);
    draw_tactical_line(e, d, c, d, a);
    draw_tactical_line(e, b, e, d, a);
    draw_tactical_line(c, b, e, b, a);
}

/* 0x22e98, 142 bytes. Highlight widget record idx: when its slot byte is set, look the text slot up and enter scroll mode, then draw the rectangle and leave scroll mode. */
void highlight_widget_22e98(int16_t idx)
{
    ef_addr32 rec = 0x00127a98u + (uint32_t)(int32_t)idx * 10u;
    int8_t slot = (int8_t)EF_U8(rec + 8u);
    int32_t x;
    int32_t y;
    int32_t half_w;
    int32_t half_h;

    if (slot != -1) {
        uint32_t r = get_text_slot_cd7f0((int16_t)slot);

        if (r == 0)
            return;
        enter_scroll_mode_c39f0(r, 0x100u, 0xc0u);
    }
    x = EF_S16(rec);
    y = EF_S16(rec + 2u);
    half_w = EF_S16(rec + 4u) >> 1;
    half_h = EF_S16(rec + 6u) >> 1;
    fill_rect_ceccc(3, x - half_w, y - half_h, x + half_w, y + half_h);
    leave_scroll_mode_c39ac();
}

/* 0x49144, 156 bytes. Draw the outline of widget record idx: its centre (x,y) and size (w,h) become a rectangle; mode 0 when the record's kind byte is 3, else 3. */
void draw_widget_rect_49144(int16_t idx)
{
    ef_addr32 rec = 0x00127a98u + (uint32_t)(int32_t)idx * 10u;
    int32_t x = EF_S16(rec);
    int32_t y = EF_S16(rec + 2u);
    int32_t half_w = EF_S16(rec + 4u) >> 1;
    int32_t half_h = EF_S16(rec + 6u) >> 1;
    int32_t mode = (EF_U8(rec + 9u) == 3) ? 0 : 3;

    fill_rect_ceccc(mode, x - half_w, y - half_h, x + half_w, y + half_h);
}

/* 0x11d20, 35 bytes. Slot flag byte (29-byte rows at 0x121fb4) = DL, refresh. */
void set_runtime_slot_flag(int16_t index, uint8_t value)
{
    EF_U8(0x00121fb4u + (uint32_t)((int32_t)index * 29)) = value;
    guest_refresh_runtime_slot(index);
}

/* 0x12140, 29 bytes. Refresh all 54 runtime slots in order. */
void refresh_all_runtime_slots(void)
{
    int16_t i = 0;
    while (i < 54) {
        guest_refresh_runtime_slot(i);
        ++i;
    }
}

/* 0x1f960, 50 bytes. Reset the scroll state. */
void reset_scroll_state_1f960(void)
{
    highlight_widget_22e98(2);
    g_scroll_text_cursor = 0;
    g_scroll_last_text = 0;
    g_scroll_text_row = 0;
    g_scroll_text_column = 0;
    g_scroll_text_queue_count = 0;
}

/* 0x1f878, 74 bytes. Push an entry onto the ten-entry stack at 0x19b0d0 and request an event. */
void push_event_1f878(uint32_t entry)
{
    int32_t index = (int16_t)g_scroll_text_queue_count;
    if (index >= 10)
        return;
    EF_U32(0x0019b0d0u + (uint32_t)index * 4u) = entry;
    g_scroll_text_queue_count = (uint16_t)(g_scroll_text_queue_count + 1u);
    if ((uint8_t)read_runtime_slot_flag(9, 2) == 0)
        toggle_page_button(9, 2);
}
