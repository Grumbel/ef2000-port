/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Boxes through projected corners on the head-up display. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Original 0x5e664 (535 bytes): when the unit counter at 0x12814e is set,
 * draw the polyline/box from the 0x1a666a corner table (like 0x5e87c) and
 * advance the animation counters at 0x1a6cd0/0x1a6cd4. */
void animate_corner_table_5e664(void)
{
	int16_t i, n, a, b;
	uint32_t sh, x0, y0, color, idx;

	if (g_unit_counter == 0u)
		return;
#define HI(a) (((int32_t)EF_U32(a)) >> 16)
	latch_values_ce328((uint32_t)HI(0x001a6cf0u), (uint32_t)HI(0x001a6cf6u),
	                   (uint32_t)HI(0x001a6ceeu), (uint32_t)HI(0x001a6cf4u));
	store_four_dwords_17cf9c((uint32_t)HI(0x001a6cf0u), (uint32_t)HI(0x001a6cf6u),
	               (uint32_t)HI(0x001a6ceeu), (uint32_t)HI(0x001a6cf4u));
	for (i = 1; i < (int16_t)g_menu_ring_shown; i++) {
		color = g_hud_colour;
		idx = (uint32_t)(int32_t)i * 4u;
		sh = g_tactical_display_mode & 31u;
		x0 = (uint32_t)HI(0x001a6cfau);
		y0 = (uint32_t)HI(0x001a6cf8u);
		guest_fn_c8ccc_x(((uint32_t)HI(0x001a6670u + idx) << sh) + y0,
		                 ((uint32_t)HI(0x001a666eu + idx) << sh) + x0,
		                 ((uint32_t)HI(0x001a666cu + idx) << sh) + y0,
		                 ((uint32_t)HI(0x001a666au + idx) << sh) + x0,
		                 color);
	}
	n = (int16_t)g_menu_ring_shown;
	idx = (uint32_t)(int32_t)n * 4u;
	color = g_hud_colour;
	sh = g_tactical_display_mode & 31u;
	x0 = (uint32_t)HI(0x001a6cfau);
	y0 = (uint32_t)HI(0x001a6cf8u);
	guest_fn_c8ccc_x(((uint32_t)HI(0x001a689cu + idx) << sh) + y0,
	                 ((uint32_t)HI(0x001a689au + idx) << sh) + x0,
	                 ((uint32_t)HI(0x001a6784u + idx) << sh) + y0,
	                 ((uint32_t)HI(0x001a6782u + idx) << sh) + x0,
	                 color);
	color = g_hud_colour;
	sh = g_tactical_display_mode & 31u;
	x0 = (uint32_t)HI(0x001a6cfau);
	y0 = (uint32_t)HI(0x001a6cf8u);
	guest_fn_c8ccc_x(((uint32_t)HI(0x001a68a0u) << sh) + y0,
	                 ((uint32_t)HI(0x001a689eu) << sh) + x0,
	                 ((uint32_t)HI(0x001a6788u) << sh) + y0,
	                 ((uint32_t)HI(0x001a6786u) << sh) + x0,
	                 color);
#undef HI
	a = (int16_t)(g_menu_ring_cursor + g_simulation_tick_step);
	b = (int16_t)g_menu_ring_style;
	g_menu_ring_cursor = (uint16_t)a;
	if (a > b) {
		g_menu_ring_cursor = (uint16_t)(a - b);
		g_menu_ring_shown = (uint16_t)(g_menu_ring_shown - 1u);
		if (g_menu_ring_shown == 0u)
			reset_unit_counter();
	}
}

/* Original 0x5e87c (485 bytes): draw the clipped polyline/box from the
 * 0x1a666a corner table, then the closing segments for entry n. */
void draw_corner_table_5e87c(int16_t count)
{
	int16_t n = count;
	int16_t i;
	uint32_t sh, x0, y0, color, idx;

	if (n > (int16_t)g_menu_ring_count)
		n = (int16_t)g_menu_ring_count;
	if (n == 0)
		return;
#define HI(a) (((int32_t)EF_U32(a)) >> 16)
	latch_values_ce328((uint32_t)HI(0x001a6cf0u), (uint32_t)HI(0x001a6cf6u),
	                   (uint32_t)HI(0x001a6ceeu), (uint32_t)HI(0x001a6cf4u));
	store_four_dwords_17cf9c((uint32_t)HI(0x001a6cf0u), (uint32_t)HI(0x001a6cf6u),
	               (uint32_t)HI(0x001a6ceeu), (uint32_t)HI(0x001a6cf4u));
	for (i = 1; i < n; i++) {
		x0 = (uint32_t)HI(0x001a6cfau);
		color = g_hud_colour;
		idx = (uint32_t)(int32_t)i * 4u;
		sh = g_tactical_display_mode & 31u;
		guest_fn_c8ccc_x(((uint32_t)HI(0x001a6670u + idx) << sh) + (uint32_t)HI(0x001a6cf8u),
		                 ((uint32_t)HI(0x001a666eu + idx) << sh) + x0,
		                 ((uint32_t)HI(0x001a666cu + idx) << sh) + (uint32_t)HI(0x001a6cf8u),
		                 ((uint32_t)HI(0x001a666au + idx) << sh) + x0,
		                 color);
	}
	idx = (uint32_t)(int32_t)n * 4u;
	color = g_hud_colour;
	sh = g_tactical_display_mode & 31u;
	x0 = (uint32_t)HI(0x001a6cfau);
	y0 = (uint32_t)HI(0x001a6cf8u);
	guest_fn_c8ccc_x(((uint32_t)HI(0x001a689cu + idx) << sh) + y0,
	                 ((uint32_t)HI(0x001a689au + idx) << sh) + x0,
	                 ((uint32_t)HI(0x001a6784u + idx) << sh) + y0,
	                 ((uint32_t)HI(0x001a6782u + idx) << sh) + x0,
	                 color);
	color = g_hud_colour;
	sh = g_tactical_display_mode & 31u;
	x0 = (uint32_t)HI(0x001a6cfau);
	y0 = (uint32_t)HI(0x001a6cf8u);
	guest_fn_c8ccc_x(((uint32_t)HI(0x001a68a0u) << sh) + y0,
	                 ((uint32_t)HI(0x001a689eu) << sh) + x0,
	                 ((uint32_t)HI(0x001a6788u) << sh) + y0,
	                 ((uint32_t)HI(0x001a6786u) << sh) + x0,
	                 color);
#undef HI
}

/* 0x5f220, 871 bytes. Draw the interpolated corner boxes of the active
 * waypoint record when the camera is within ~6 units, then refresh the
 * tactical coordinate display. No arguments. */
void draw_waypoint_boxes_5f220(void)
{
	uint32_t k = g_tactical_layout_index;
	uint32_t e = 0x00128170u + k * 15u;
	int16_t w1c = (int16_t)EF_U16(e);
	int32_t m = (int16_t)EF_U16(e + 6u);
	int16_t w20 = (int16_t)((m * 3) / 6);
	int32_t s = g_nearest_feature_index;
	uint32_t p = g_route_roster + (uint32_t)(s * 34);
	uint32_t d1 = EF_U32(p + 8u) - (uint32_t)((g_player_x) >> 11);
	uint32_t d2 = EF_U32(p + 0xcu) - (uint32_t)((g_player_y) >> 11);
	int16_t i, j;
	if ((int32_t)(d1 * d1 + d2 * d2) > 0x24)
		return;
	guest_fn_ce328_w((uint32_t)(int32_t)(int16_t)g_tactical_min_x, (uint32_t)(int32_t)(int16_t)g_tactical_max_x,
			 (uint32_t)(int32_t)(int16_t)g_tactical_min_y, (uint32_t)(int32_t)(int16_t)g_tactical_max_y);
	store_four_dwords_17cf9c((uint32_t)(int32_t)(int16_t)g_tactical_min_x, (uint32_t)(int32_t)(int16_t)g_tactical_max_x,
		       (uint32_t)(int32_t)(int16_t)g_tactical_min_y, (uint32_t)(int32_t)(int16_t)g_tactical_max_y);
	if ((uint16_t)g_tactical_feature_count != 0u) {
		for (i = 0; (int32_t)i < 2 * (int32_t)g_tactical_feature_count; i++) {
			for (j = 0; (int32_t)j < 6; j++) {
				uint32_t bp = 0x001a6b20u + (uint32_t)((int32_t)i * 42);
				int32_t jj = j;
				int32_t a, b, c;
				int16_t Lw[8];
				uint32_t lb = (uint32_t)(uintptr_t)Lw;
				int32_t t0 = (int32_t)EF_U32(bp + 0xcu);
				int32_t t1 = (int32_t)EF_U32(bp + 0x10u);
				int32_t t2 = (int32_t)EF_U32(bp + 0x14u);
				int32_t w18 = (int16_t)EF_U16(bp + 0x18u);
				int32_t w1a = (int16_t)EF_U16(bp + 0x1au);
				a = (int32_t)((uint32_t)(int32_t)(EF_U32(bp) - (uint32_t)t0) * (uint32_t)jj) / 5 + t0;
				b = (int32_t)((uint32_t)(int32_t)(EF_U32(bp + 4u) - (uint32_t)t1) * (uint32_t)jj) / 5 + t1;
				c = (int32_t)((uint32_t)(int32_t)(EF_U32(bp + 8u) - (uint32_t)t2) * (uint32_t)jj) / 5 + t2;
				if (project_fixedpoint_pair_from_stack((uint32_t)(int32_t)(int16_t)(c - w1a), (uint32_t)(int32_t)(int16_t)(b - 10),
						      (uint32_t)(int32_t)(int16_t)(a - w18), lb + 12u) == 0u)
					continue;
				if (project_fixedpoint_pair_from_stack((uint32_t)(int32_t)(int16_t)(c + w1a), (uint32_t)(int32_t)(int16_t)(b - 10),
						      (uint32_t)(int32_t)(int16_t)(a + w18), lb + 8u) == 0u)
					continue;
				if (project_fixedpoint_pair_from_stack((uint32_t)(int32_t)(int16_t)(c - w1a), (uint32_t)(int32_t)(int16_t)(b + 10),
						      (uint32_t)(int32_t)(int16_t)(a - w18), lb + 4u) == 0u)
					continue;
				if (project_fixedpoint_pair_from_stack((uint32_t)(int32_t)(int16_t)(c + w1a), (uint32_t)(int32_t)(int16_t)(b + 10),
						      (uint32_t)(int32_t)(int16_t)(a + w18), lb) == 0u)
					continue;
				if ((int8_t)(uint32_t)turn_direction_5f588(lb + 12u, lb + 8u, lb + 4u) != -1)
					continue;
				guest_fn_c8ccc_x((uint32_t)(int32_t)Lw[5], (uint32_t)(int32_t)Lw[4], (uint32_t)(int32_t)Lw[7],
						 (uint32_t)(int32_t)Lw[6], g_hud_colour);
				guest_fn_c8ccc_x((uint32_t)(int32_t)Lw[1], (uint32_t)(int32_t)Lw[0], (uint32_t)(int32_t)Lw[3],
						 (uint32_t)(int32_t)Lw[2], g_hud_colour);
				guest_fn_c8ccc_x((uint32_t)(int32_t)Lw[3], (uint32_t)(int32_t)Lw[2], (uint32_t)(int32_t)Lw[7],
						 (uint32_t)(int32_t)Lw[6], g_hud_colour);
				guest_fn_c8ccc_x((uint32_t)(int32_t)Lw[1], (uint32_t)(int32_t)Lw[0], (uint32_t)(int32_t)Lw[5],
						 (uint32_t)(int32_t)Lw[4], g_hud_colour);
			}
		}
	}
	guest_fn_59420_w((uint32_t)(int32_t)w1c, (uint32_t)(int32_t)w20, 0x00186014u);
	draw_tactical_gear_indicator_5c0cc();
}

#ifndef EF_F32
#define EF_F32(a) (*(float *)ef_guest_memory_ptr((ef_addr32)(a)))
#endif

/* Original 0x5f698 (528 bytes): project the clamped view vector and draw the
 * four edges of a box around it. */
void draw_view_box_5f698(void)
{
	int16_t buf[8];
	double d, k, a, k2;
	int32_t bx, by, bz, x, y, z, e, s, w0, w1;
	uint32_t sh, color;

	sh = g_tactical_display_mode & 31u;
	e = (int32_t)(0xau << sh);
	s = (int32_t)(4u << sh);
	d = g_terrain_pitch_limit;
	if (abs_double_b427c(d) > 1.41371669412)
		d = sign_double_b42b0(d) * 1.41371669412;
	k = 256.0;
	bx = (int32_t)guest_fn_9d72c_x((double)g_player_eye_y * k);
	g_tactical_view_origin[0] = bx;
	by = (int32_t)guest_fn_9d72c_x((double)g_player_eye_z * k);
	g_tactical_view_origin[1] = by;
	bz = (int32_t)guest_fn_9d72c_x((double)g_player_eye_x * k);
	g_tactical_view_origin[2] = bz;
	a = g_player_heading_angle;
	k2 = 10000.0;
	{
		double sn = sin_b45ac(a);
		double cs = cos_b45a2(a);
		x = bx + (int32_t)guest_fn_9d72c_x(sn * k2);
		y = by + (int32_t)guest_fn_9d72c_x(-tan_b45fa(d) * k2);
		z = bz + (int32_t)guest_fn_9d72c_x(cs * k2);
	}
	guest_fn_15c0ea_x((uint32_t)z << 8, (uint32_t)y << 8, (uint32_t)x << 8,
	                  ef_guest_address(buf));
#define HI(a) (((int32_t)EF_U32(a)) >> 16)
	latch_values_ce328((uint32_t)HI(0x001a6cf0u), (uint32_t)HI(0x001a6cf6u),
	                   (uint32_t)HI(0x001a6ceeu), (uint32_t)HI(0x001a6cf4u));
	store_four_dwords_17cf9c((uint32_t)HI(0x001a6cf0u), (uint32_t)HI(0x001a6cf6u),
	               (uint32_t)HI(0x001a6ceeu), (uint32_t)HI(0x001a6cf4u));
#undef HI
	e = (int16_t)e;
	s = (int16_t)s;
	w0 = buf[0];
	w1 = buf[1];
	color = g_hud_colour;
	guest_fn_c8ccc_x((uint32_t)(w1 - s), (uint32_t)(w0 + e), (uint32_t)(w1 - s),
	                 (uint32_t)(w0 - e), color);
	color = g_hud_colour;
	guest_fn_c8ccc_x((uint32_t)(w1 + s), (uint32_t)(w0 + e), (uint32_t)(w1 + s),
	                 (uint32_t)(w0 - e), color);
	color = g_hud_colour;
	guest_fn_c8ccc_x((uint32_t)(w1 + s), (uint32_t)(w0 - e), (uint32_t)(w1 - s),
	                 (uint32_t)(w0 - e), color);
	color = g_hud_colour;
	guest_fn_c8ccc_x((uint32_t)(w1 + s), (uint32_t)(w0 + e), (uint32_t)(w1 - s),
	                 (uint32_t)(w0 + e), color);
}

/* 0x5ea64, 62 bytes. Start the search for the nearest map feature again: no
 * feature found, distance unlimited. */
void reset_nearest_feature_scan(void)
{
    g_feature_scan_index = 0;
    g_tactical_feature_count = 0;
    g_nearest_feature_index = 0xffff;
    g_active_coordinate_source = 0;
    g_tactical_feature_source = 0;
    g_nearest_feature_distance = 0x7fffffffu;
}
