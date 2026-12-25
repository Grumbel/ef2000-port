/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Boxes and labels of targets and contacts on the head-up display. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Original 0x5a468: draw the target-designator marker (two rotated
 * triangles/boxes and an X) around the projected position of an object. */
#define LW(o) (*(int16_t *)(L + (o)))
#define LD(o) (*(uint32_t *)(L + (o)))
void draw_target_box_5a468(void)
{
	uint8_t L[0x28];
	uint32_t obj, idx, b, k, off, eax, ebx, ecx, esi, edx, edi, col;
	int32_t sh;

	obj = lookup_filtered_indexed_object(g_watched_unit);
	if (obj == 0u)
		return;
	idx = (uint32_t)g_tactical_layout_index;
	b = (uint32_t)g_tactical_display_mode;
	sh = (int32_t)((1u - b) & 31u);
	ebx = (uint32_t)(g_tactical_min_y - ((EF_S32(0x00128172u + idx * 15u) >> 16) >> sh));
	guest_fn_ce328_w(g_tactical_min_x, g_tactical_max_x, (int32_t)ebx, g_tactical_max_y);
	b = (uint32_t)g_tactical_display_mode;
	sh = (int32_t)((1u - b) & 31u);
	ebx = (uint32_t)(g_tactical_min_y - ((EF_S32(0x00128172u + idx * 15u) >> 16) >> sh));
	store_four_dwords_17cf9c((uint32_t)g_tactical_min_x, (uint32_t)g_tactical_max_x, ebx,
		       (uint32_t)g_tactical_max_y);
	guest_fn_84e3c_x((uint32_t)(uintptr_t)(L + 0x18), (uint32_t)g_watched_unit,
			 (uint32_t)EF_FLIGHT_GROUP(g_active_group)->waypoint);
	eax = (uint32_t)EF_UNIT(obj)->selected_store;
	if ((int32_t)eax != 0x14)
		project_preview_record_873a4((int16_t)((int32_t)EF_U32(obj + 0x198u + eax * 3u) >> 24), (uint32_t)(uintptr_t)(L + 0x24));
	load_sincos_dc7bc((uint32_t)EF_UNIT(obj)->roll_word);
	rotate_point_dc7e4((uint32_t)(uintptr_t)(L + 0x10), 0u,
		       (uint32_t)(int32_t)(int16_t)(uint16_t)(g_tactical_min_y - (uint16_t)LW(0x26)));
	rotate_point_dc7e4((uint32_t)(uintptr_t)(L + 0x14), 0u,
		       (uint32_t)(int32_t)(int16_t)(uint16_t)(g_tactical_max_y - (uint16_t)LW(0x26)));
	col = (uint32_t)g_hud_colour;
	guest_fn_c8ccc_x((uint32_t)((int32_t)LW(0x16) + LW(0x26)), (uint32_t)((int32_t)LW(0x24) + LW(0x14)),
			 (uint32_t)((int32_t)LW(0x12) + LW(0x26)), (uint32_t)((int32_t)LW(0x10) + LW(0x24)), col);
	rotate_point_dc7e4((uint32_t)(uintptr_t)(L + 0x10), (uint32_t)(int32_t)(int16_t)(0u - (3u << (b & 31u))), 0u);
	rotate_point_dc7e4((uint32_t)(uintptr_t)(L + 0x14), (uint32_t)(int32_t)(int16_t)(3u << (b & 31u)), 0u);
	col = (uint32_t)g_hud_colour;
	guest_fn_c8ccc_x((uint32_t)((int32_t)LW(0x16) + LW(0x26)), (uint32_t)((int32_t)LW(0x24) + LW(0x14)),
			 (uint32_t)((int32_t)LW(0x12) + LW(0x26)), (uint32_t)((int32_t)LW(0x10) + LW(0x24)), col);
	{
		uint32_t r = guest_fn_7b16c_x(0u, LD(0x18), LD(0x1c));
		if (guest_fn_5cb1c_x((uint32_t)(uintptr_t)(L + 0x20), (int32_t)LD(0x18), (int32_t)(0u - r), (int32_t)LD(0x1c)) == 0u)
			return;
	}
	off = (uint32_t)(EF_UNIT(obj)->roll_word >> 3) * 2u;
	if (EF_U16(0x00142e08u + off) == 0u)
		LW(0x10) = 0;
	else
		LW(0x10) = (int16_t)(((int32_t)LW(0x26) - (int32_t)LW(0x22)) * (int32_t)EF_S16(0x00141e08u + off)
				     / (int32_t)EF_S16(0x00142e08u + off));
	LW(0x00) = (int16_t)g_hud_colour;
	LW(0x02) = 3;
	b = (uint32_t)g_tactical_display_mode;
	rotate_point_dc7e4((uint32_t)(uintptr_t)(L + 4), 0u, (uint32_t)(int32_t)(int16_t)((uint32_t)-8 << (b & 31u)));
	rotate_point_dc7e4((uint32_t)(uintptr_t)(L + 8), (uint32_t)(int32_t)(int16_t)(4u << (b & 31u)), 0u);
	rotate_point_dc7e4((uint32_t)(uintptr_t)(L + 0xc), (uint32_t)(int32_t)(int16_t)((uint32_t)-4 << (b & 31u)), 0u);
	eax = LD(0x24) + LD(0x10);
	ebx = LD(4) + eax;
	ecx = LD(8) + eax;
	esi = LD(0xc) + eax;
	eax = LD(0x22);
	LW(4) = (int16_t)ebx;
	edi = LD(6) + eax;
	edx = LD(0xa) + eax;
	ebx = LD(0xe) + eax;
	col = (uint32_t)g_hud_colour;
	LW(6) = (int16_t)edi;
	LW(8) = (int16_t)ecx;
	LW(0xa) = (int16_t)edx;
	LW(0xc) = (int16_t)esi;
	LW(0xe) = (int16_t)ebx;
	guest_fn_c8ccc_x((uint32_t)(int32_t)LW(0xa), (uint32_t)(int32_t)LW(8), (uint32_t)(int32_t)LW(6),
			 (uint32_t)(int32_t)LW(4), col);
	col = (uint32_t)g_hud_colour;
	guest_fn_c8ccc_x((uint32_t)(int32_t)LW(0xe), (uint32_t)(int32_t)LW(0xc), (uint32_t)(int32_t)LW(0xa),
			 (uint32_t)(int32_t)LW(8), col);
	col = (uint32_t)g_hud_colour;
	guest_fn_c8ccc_x((uint32_t)(int32_t)LW(6), (uint32_t)(int32_t)LW(4), (uint32_t)(int32_t)LW(0xe),
			 (uint32_t)(int32_t)LW(0xc), col);
	b = (uint32_t)g_tactical_display_mode;
	col = (uint32_t)g_hud_colour;
	k = 5u << (b & 31u);
	{
		int32_t x = LW(0x20), y = LW(0x22);
		guest_fn_c8ccc_x((uint32_t)(y + (int32_t)k), (uint32_t)(x + (int32_t)k), (uint32_t)(y - (int32_t)k),
				 (uint32_t)(x - (int32_t)k), col);
		col = (uint32_t)g_hud_colour;
		guest_fn_c8ccc_x((uint32_t)(y + (int32_t)k), (uint32_t)(x - (int32_t)k), (uint32_t)(y - (int32_t)k),
				 (uint32_t)(x + (int32_t)k), col);
	}
}
#undef LW
#undef LD

/* Original 0x5c354 (449 bytes): like 0x5c7dc, refresh the map label of the
 * selected object (word 0x1a823e) while the range 0x197220 is within 0x2800:
 * latch the view, project the object, update it, draw the tactical cross when
 * the object has a link at +0x1c, print the 0x185fac label centred below the
 * point and, in multiplayer, bracket it with two crossing lines when flag
 * 0x40 of +0x26 is set. */
void refresh_selected_label_5c354(void)
{
	uint32_t a = (uint32_t)g_tactical_min_x;
	uint32_t b = (uint32_t)g_tactical_max_x;
	uint32_t c = (uint32_t)g_tactical_min_y;
	uint32_t d = (uint32_t)g_tactical_max_y;
	uint32_t obj;
	char text[12];
	int16_t pt[2];
	ef_addr32 textp = ef_guest_address(text);
	int32_t half;
	uint32_t shift;
	int32_t k;

	store_four_dwords_17cf9c(a, b, c, d);
	latch_values_ce328(a, b, c, d);
	if (g_info_range > 0x2800)
		return;
	if (g_target_unit < 0)
		return;
	obj = lookup_filtered_indexed_object((int16_t)g_target_unit);
	if (obj == 0)
		return;
	if ((uint8_t)guest_fn_5ca88_ret_x(obj, ef_guest_address(pt)) == 0)
		return;
	draw_object_marker_5d520(pt[0], pt[1], obj);
	if (EF_UNIT(obj)->missile != 0)
		draw_tactical_cross(pt[0], pt[1]);
	guest_sprintf_a4342(textp, 0x00185facu, g_info_speed);
	half = (int16_t)formatted_width_48da0(textp) >> 1;
	shift = g_tactical_display_mode;
	draw_formatted_text_mode_48bb0(g_hud_colour, (1u - shift) & 0xffu,
	                               (int16_t)((int32_t)pt[0] - half),
	                               (int16_t)((((uint32_t)g_tactical_cross_radius + 2u) << shift) + (uint32_t)(int32_t)pt[1]),
	                               textp);
	if (g_linked_session == 0)
		return;
	if ((EF_UNIT(obj)->flags3 & 0x40u) == 0)
		return;
	k = (int32_t)(0xau << g_tactical_display_mode);
	guest_fn_c8ccc_x((uint32_t)(pt[1] + k), (uint32_t)(pt[0] + k), (uint32_t)(pt[1] - k),
	                 (uint32_t)(pt[0] - k), g_hud_colour);
	k = (int32_t)(0xau << g_tactical_display_mode);
	guest_fn_c8ccc_x((uint32_t)(pt[1] + k), (uint32_t)(pt[0] - k), (uint32_t)(pt[1] - k),
	                 (uint32_t)(pt[0] + k), g_hud_colour);
}

#define HI(a) (((int32_t)EF_U32(a)) >> 16)

/* 0x5c518: tactical label/marker for the selected or tracked object. */
void draw_tactical_marker_5c518(void)
{
	uint8_t L[0x18];
	uint32_t lp = (uint32_t)(uintptr_t)L;
	ef_addr32 obj = 0;
	uint8_t mode;
	int32_t cl, k, t;
#define LS(o) (*(int16_t *)(L + (o)))
	store_four_dwords_17cf9c((uint32_t)HI(0x001a6cf0u), (uint32_t)HI(0x001a6cf6u),
	               (uint32_t)HI(0x001a6ceeu), (uint32_t)HI(0x001a6cf4u));
	guest_fn_ce328_w(HI(0x001a6cf0u), HI(0x001a6cf6u), HI(0x001a6ceeu), HI(0x001a6cf4u));
	mode = g_cockpit_mode;
	if (mode < 3u)
		return;
	if (mode == 4u) {
		int32_t r = guest_fn_86f7c_b(1, lp + 0xcu, 4);
		LS(0x14) = (int16_t)r;
		if ((int16_t)r < 0)
			return;
		draw_cursor_ticks_5c9d4(lp + 0xcu, (uint32_t)(int32_t)(int16_t)r);
		return;
	}
	if (mode != 3u)
		return;
	if (g_info_range > 0x2800)
		return;
	if (g_target_unit < 0)
		return;
	obj = lookup_filtered_indexed_object(HI(0x001a823cu));
	if (obj == 0)
		return;
	compute_unit_distance_39cb4(lp + 0xcu, lp + 0x14u);
	if ((uint8_t)draw_trail_5c8e0(lp + 0xcu) == 0)
		return;
	draw_percent_ring_39a0c(lp + 0xcu, LS(0x14));
	if (guest_fn_5ca88_ret_x(obj, lp + 0x10u) == 0)
		return;
	draw_object_marker_5d520(LS(0x10), LS(0x12), obj);
	if (EF_UNIT(obj)->missile != 0)
		guest_fn_5dbc8_x(LS(0x10), LS(0x12));
	guest_fn_a4342_va(lp, 0x00185facu, g_info_speed);
	{
		int32_t half = ((int16_t)guest_fn_48da0(lp)) >> 1;
		uint32_t shl;
		cl = g_tactical_display_mode & 31;
		shl = ((uint32_t)g_tactical_cross_radius + 2u) << cl;
		t = (int16_t)(shl + (uint32_t)(int32_t)LS(0x12));
		guest_fn_48bb0(g_hud_colour, (uint32_t)((1 - cl) & 0xff),
		               (int16_t)((int32_t)LS(0x10) - half), t, lp);
	}
	if (g_linked_session != 0 && (EF_UNIT(obj)->flags3 & 0x40u) != 0) {
		int32_t X = LS(0x10), Y = LS(0x12);
		uint32_t color = g_hud_colour;
		cl = g_tactical_display_mode & 31;
		k = 0xa << cl;
		guest_fn_c8ccc_x((uint32_t)(Y + k), (uint32_t)(X + k), (uint32_t)(Y - k),
		                 (uint32_t)(X - k), color);
		color = g_hud_colour;
		cl = g_tactical_display_mode & 31;
		k = 0xa << cl;
		guest_fn_c8ccc_x((uint32_t)(Y + k), (uint32_t)(X - k), (uint32_t)(Y - k),
		                 (uint32_t)(X + k), color);
	}
	if (LS(0x14) >= 0x64)
		return;
	{
		int32_t d = (int32_t)LS(0xc) - (int32_t)LS(0x10);
		if (d < 0)
			d = -d;
		if ((d >> (g_tactical_display_mode & 31)) >= 5)
			return;
		d = (int32_t)LS(0xe) - (int32_t)LS(0x12);
		if (d < 0)
			d = -d;
		if ((d >> (g_tactical_display_mode & 31)) >= 5)
			return;
	}
	{
		ef_flight_group *rec = EF_FLIGHT_GROUP(EF_UNIT(obj)->flight);
		if (g_watched_side == (uint16_t)rec->side)
			return;
		if (EF_U8(0x001a6d1du) == 0)
			return;
		update_trigger_hold();
	}
#undef LS
}

/* 0x5d1c4: tactical labels (letters) for tracked contacts plus the selected one. */
void draw_contact_labels_5d1c4(void)
{
	uint8_t L[0x24];
	uint32_t lp = (uint32_t)(uintptr_t)L;
	int16_t i;
	int16_t n;
	ef_addr32 obj;
#define LS(o) (*(int16_t *)(L + (o)))
	*(uint16_t *)(L + 0x18) = EF_U16(0x00058cb0u);
	store_four_dwords_17cf9c((uint32_t)HI(0x001a6cf0u), (uint32_t)HI(0x001a6cf6u),
	               (uint32_t)HI(0x001a6ceeu), (uint32_t)HI(0x001a6cf4u));
	guest_fn_ce328_w(HI(0x001a6cf0u), HI(0x001a6cf6u), HI(0x001a6ceeu), HI(0x001a6cf4u));
	n = g_ranked_contact_count;
	if (n != 0) {
		for (i = 0; i < n;) {
			ef_addr32 ent = 0x001a7c00u + (uint32_t)((int32_t)i << 3);
			if (EF_U8(ent) == 1u) {
				obj = lookup_filtered_indexed_object(HI(ent));
				if (obj != 0 && guest_fn_5ca88_ret_x(obj, lp) != 0) {
					int32_t x, y, ex, half, ys, sh;
					int16_t xs;
					x = LS(0);
					y = LS(2);
					LS(0x14) = (int16_t)x;
					draw_dashed_tactical_marker_5d87c((int16_t)x, (int16_t)y, obj);
					ex = (int16_t)(((uint32_t)g_tactical_cross_radius + 2u) << (g_tactical_display_mode & 31));
					*(int32_t *)(L + 4) = x;
					draw_heading_marker_5de14((uint32_t)x, (uint32_t)y, (uint32_t)ex, obj);
					if (EF_UNIT(obj)->missile != 0)
						guest_fn_5dbc8_x(x, y);
					if (obj == g_tactical_cursor_lock && g_tactical_panel_mode == 1u)
						guest_fn_5d48c_w(x, y);
					L[0x18] = (uint8_t)((uint8_t)i + 0x41u);
					half = ((int16_t)guest_fn_48da0(lp + 0x18u)) >> 1;
					xs = (int16_t)(x - half);
					LS(0x14) = xs;
					sh = g_tactical_display_mode & 31;
					ys = (int16_t)y - ((g_tactical_display_mode != 0 ? 9 : 7) +
					                   (((int32_t)HI(0x001a6ce0u)) << sh));
					guest_fn_48bb0(g_hud_colour, (uint32_t)((1 - sh) & 0xff),
					               xs, (int16_t)ys, lp + 0x18u);
				}
			}
			i = (int16_t)(i + 1);
			n = g_ranked_contact_count;
			if (!(i < n))
				break;
		}
	}
	if (HI(0x001a8236u) == -1)
		return;
	obj = lookup_filtered_indexed_object(HI(0x001a8236u));
	if (obj == 0)
		return;
	if (guest_fn_5ca88_ret_x(obj, lp) == 0)
		return;
	{
		int32_t x = LS(0), y = LS(2);
		draw_object_marker_5d520(x, y, obj);
		draw_heading_marker_5de14((uint32_t)x, (uint32_t)y,
		               (uint32_t)(int16_t)(((uint32_t)g_tactical_cross_radius + 2u) << (g_tactical_display_mode & 31)),
		               obj);
		if (EF_UNIT(obj)->missile != 0)
			guest_fn_5dbc8_x(x, y);
		if (active_unit_record_contains(HI(0x001a8236u)) == 0)
			return;
		if (obj != g_tactical_cursor_lock)
			return;
		if (g_tactical_panel_mode != 1u)
			return;
		guest_fn_5d48c_w(x, y);
	}
#undef LS
}

/* 0x5d520, 859 bytes. Draw the target box (and the diagonals when the
 * contact is the tracked one) around (a, b) with half-size from 0x1a6ce2,
 * then print the contact's name/label below it with a shadow. */
void draw_object_marker_5d520(int32_t a0, int32_t b0, ef_addr32 obj)
{
	int32_t a = (int16_t)a0, b = (int16_t)b0, S;
	int32_t xl, xr, yt, yb;
	uint32_t edi = 0u, esi = obj;
	S = (int16_t)(uint16_t)((uint32_t)g_tactical_cross_radius << (g_tactical_display_mode & 31u));
	xl = a - S;
	xr = a + S;
	yt = b - S;
	yb = b + S;
	guest_fn_c8ccc_x((uint32_t)yt, (uint32_t)xr, (uint32_t)yt, (uint32_t)xl, g_hud_colour);
	guest_fn_c8ccc_x((uint32_t)yb, (uint32_t)xr, (uint32_t)yt, (uint32_t)xr, g_hud_colour);
	guest_fn_c8ccc_x((uint32_t)yb, (uint32_t)xl, (uint32_t)yb, (uint32_t)xr, g_hud_colour);
	guest_fn_c8ccc_x((uint32_t)yt, (uint32_t)xl, (uint32_t)yb, (uint32_t)xl, g_hud_colour);
	if (esi != 0u) {
		if (EF_U16(esi + 0x1au) == 1u) {
			uint32_t t = EF_U32(esi + 0x34u);
			if (g_watched_side == EF_U16(t + 0x1du)) {
				guest_fn_c8ccc_x((uint32_t)yb, (uint32_t)xr, (uint32_t)yt, (uint32_t)xl, g_hud_colour);
				guest_fn_c8ccc_x((uint32_t)yt, (uint32_t)xr, (uint32_t)yb, (uint32_t)xl, g_hud_colour);
			}
		} else {
			ef_flight_group *r;
			draw_tactical_bearing_5dc20((int16_t)a, (int16_t)b, (int16_t)S, esi);
			r = EF_FLIGHT_GROUP(EF_S16(esi + 0x28u));
			if (g_watched_side == (uint16_t)r->side) {
				guest_fn_c8ccc_x((uint32_t)yb, (uint32_t)xr, (uint32_t)yt, (uint32_t)xl, g_hud_colour);
				guest_fn_c8ccc_x((uint32_t)yt, (uint32_t)xr, (uint32_t)yb, (uint32_t)xl, g_hud_colour);
			}
		}
	}
	if (g_tactical_labels_enabled == 0u || esi == 0u)
		return;
	{
		int32_t ix = (int32_t)(int16_t)EF_U16(esi + 0x18u);
		int32_t y1 = (int16_t)(2 * S + b + 1);
		int32_t y2 = (int16_t)(2 * S + b);
		int32_t w;
		if (ix < 8 && EF_U16(esi + 0x16u) == EF_U16(0x001a63b0u + (uint32_t)(ix * 2)))
			edi = (uint32_t)(ix * 17) + 0x001a62f0u;
		if (edi != 0u) {
			ef_flight_group *rr;
			w = (int16_t)guest_fn_48da0(edi);
			guest_fn_48bb0(3u, (uint32_t)((1 - g_tactical_display_mode) & 0xff),
				       (int16_t)(a + 1 - (w >> 1)), y1, edi);
			rr = EF_FLIGHT_GROUP(EF_S16(esi + 0x28u));
			if (g_kots_mode == 1u || (uint16_t)rr->side == 0u) {
				w = (int16_t)guest_fn_48da0(edi);
				guest_fn_48bb0(0xcu, (uint32_t)((1 - g_tactical_display_mode) & 0xff),
					       (int16_t)(a - (w >> 1)), y2, edi);
			} else {
				w = (int16_t)guest_fn_48da0(edi);
				guest_fn_48bb0(2u, (uint32_t)((1 - g_tactical_display_mode) & 0xff),
					       (int16_t)(a - (w >> 1)), y2, edi);
			}
			return;
		}
		if ((uint16_t)g_watched_group != EF_U16(esi + 0x28u))
			return;
		if ((EF_U8(esi + 0x24u) & 4u) != 0u)
			return;
		esi += 0x2bu;
		if (esi == 0u)
			return;
		w = (int16_t)guest_fn_48da0(esi);
		guest_fn_48bb0(3u, (uint32_t)((1 - g_tactical_display_mode) & 0xff),
			       (int16_t)(a + 1 - (w >> 1)), y1, esi);
		w = (int16_t)guest_fn_48da0(esi);
		guest_fn_48bb0(2u, (uint32_t)((1 - g_tactical_display_mode) & 0xff),
			       (int16_t)(a - (w >> 1)), y2, esi);
	}
}

/* 0x5df08: tactical range-bar for the tracked object (weapon range indicator). */
void draw_range_marker_5df08(void)
{
	uint32_t row = (uint32_t)g_tactical_layout_index * 15u;
	int32_t cl = g_tactical_display_mode & 31;
	int32_t A, B, di, esi, edi, c, P4, Lc, L8, den, q, num, e;
	ef_addr32 obj;
	int32_t sel, slot;
	A = (int16_t)((((int32_t)HI(0x00128172u + row) << cl) / 3) + HI(0x001a6cf8u));
	B = (int16_t)((((int32_t)HI(0x00128174u + row) << cl) / 3) + HI(0x001a6cf8u));
	di = ((((int32_t)HI(0x0012816eu + row)) / 2 - 10) << cl) + HI(0x001a6cfau);
	obj = lookup_filtered_indexed_object(HI(0x001f71c8u));
	if (obj == 0)
		return;
	sel = ((int32_t)EF_U32(obj + 0x1d4u)) >> 24;
	if (sel == 0x14)
		return;
	EF_U8(0x001a6d20u) = 0;
	slot = ((int32_t)EF_U32(obj + 0x198u + (uint32_t)(sel * 3))) >> 24;
	L8 = (int32_t)EF_U32(0x0012bca3u + (uint32_t)(slot * 145));
	P4 = g_weapon_reach;
	Lc = (int32_t)EF_U32(0x00197240u);
	if (g_tactical_selected_object == 0)
		return;
	guest_fn_ce328_w((int16_t)di - 8, (int16_t)di + 8, A, B);
	if (L8 - Lc <= 0)
		return;
	EF_U32(0x001a6cc4u) = (uint32_t)g_info_range;
	obj = lookup_filtered_indexed_object(HI(0x001a823cu));
	if (obj != 0) {
		ef_flight_group *rec = EF_FLIGHT_GROUP(EF_UNIT(obj)->flight);
		if (g_watched_side != (uint16_t)rec->side && Lc > (int32_t)EF_U32(0x001a6cc4u))
			EF_U8(0x001a6d20u) = 1;
	}
	esi = (int16_t)di;
	c = g_hud_colour;
	guest_fn_c8ccc_x((uint32_t)B, (uint32_t)esi, (uint32_t)A, (uint32_t)esi, (uint32_t)c);
	c = g_hud_colour;
	cl = g_tactical_display_mode & 31;
	e = 2 << cl;
	guest_fn_c8ccc_x((uint32_t)A, (uint32_t)(esi - e), (uint32_t)A, (uint32_t)esi, (uint32_t)c);
	c = g_hud_colour;
	edi = B;
	num = (B - A);
	den = L8 - Lc;
	q = (num * P4) / den;
	cl = g_tactical_display_mode & 31;
	e = 2 << cl;
	guest_fn_c8ccc_x((uint32_t)(edi - q), (uint32_t)(esi - e), (uint32_t)(edi - q),
	                 (uint32_t)esi, (uint32_t)c);
	c = g_hud_colour;
	cl = g_tactical_display_mode & 31;
	e = 2 << cl;
	guest_fn_c8ccc_x((uint32_t)edi, (uint32_t)(esi + e), (uint32_t)edi, (uint32_t)esi, (uint32_t)c);
	q = (num * (int32_t)EF_U32(0x001a6cc4u)) / den;
	edi -= q;
	if ((int16_t)edi < (int16_t)A)
		return;
	if ((int16_t)edi > (int16_t)B)
		return;
	c = g_hud_colour;
	cl = g_tactical_display_mode & 31;
	edi = (int16_t)edi;
	e = 3 << cl;
	guest_fn_c8ccc_x((uint32_t)(edi + e), (uint32_t)(esi - e), (uint32_t)edi, (uint32_t)esi, (uint32_t)c);
	c = g_hud_colour;
	cl = g_tactical_display_mode & 31;
	e = 3 << cl;
	guest_fn_c8ccc_x((uint32_t)(edi - e), (uint32_t)(esi - e), (uint32_t)edi, (uint32_t)esi, (uint32_t)c);
}
