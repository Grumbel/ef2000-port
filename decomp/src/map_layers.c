/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Layers, nodes and routes of the mission map. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x4bf1c, 516 bytes. Redraw the map layers: for the current map mode (word at 0x1a54f4) run the matching marker/hotspot drawers, then the group markers and the two sprite passes. `a` is the map record, `b` the node list head and `c` the group list. */
void draw_map_layers_4bf1c(uint32_t a, uint32_t b, uint32_t c)
{
	g_map_show_nato = 1u;
	g_map_show_neutral = 1u;
	g_map_show_russian = 1u;
	guest_fn_4c120_x(a, c);
	draw_map_nodes_4c3bc(a, b);
	g_map_show_neutral = 1u;
	g_map_show_russian = 1u;
	g_map_show_nato = 0u;
	if (g_target_type == EF_TARGET_POLITICAL_INDUSTRIAL)
		draw_hotspots_447ec(a, b);
	if (g_target_type == EF_TARGET_DAM)
		draw_hotspots_453f4(a, b);
	if ((uint16_t)g_target_type == EF_TARGET_EWR_SITE)
		draw_node_markers_44aec(a, b);
	if (g_target_type == EF_TARGET_CHOKE_POINT)
		draw_hotspots_4496c(a, b);
	if (g_target_type == EF_TARGET_POL_TYPE)
		draw_hotspots_44de8(a, b);
	if (g_target_type == EF_TARGET_PORT)
		draw_hotspots_45274(a, b);
	if (g_target_type == EF_MISSION_AWACS_PATROL)
		draw_extent_markers_43c84(a, c);
	if (g_target_type == EF_MISSION_JSTARS_PATROL)
		draw_group_markers_43df4(a, c);
	if (g_target_type == EF_TARGET_AIRFIELD)
		draw_group_markers3_441fc(a, b);
	if (g_target_type == EF_TARGET_AIR_DEFENSE)
		draw_map_markers_4357c(a, c);
	if (g_target_type == EF_MISSION_SEA_SUPPLY)
		draw_extent_markers_43834(a, c);
	if (g_target_type == EF_MISSION_SEA_KILL)
		draw_extent_markers_439a4(a, c);
	if (g_target_type == EF_MISSION_CARRIER)
		draw_group_markers4_43b14(a, c);
	if (g_target_type == EF_MISSION_REFUELLER_PATROL)
		draw_group_icons_433fc(a, c);
	g_map_show_neutral = 0u;
	g_map_show_nato = 1u;
	g_map_show_russian = 0u;
	draw_group_markers3_441fc(a, b);
	if (g_planner_tasks_shown != 0u)
		draw_group_icons_433fc(a, c);
	if (g_planner_mode == 4u) {
		g_map_show_neutral = 0u;
		g_map_show_nato = 1u;
		g_map_show_russian = 0u;
		draw_group_markers3_441fc(a, b);
		if (g_planner_tasks_shown != 0u)
			draw_group_icons_433fc(a, c);
	}
	draw_sprite_4d114();
	draw_sprite_4d180();
}

/* 0x4c3bc, 593 bytes. Draw the position markers of the map nodes in the list at `list` (node +4 = next, +9 = group, +0xb = type 0 only, +0x16/+0x1a = screen x/y): an arc or circle in the current display mode (byte 0x1a559e) plus a heading line, its mirror, and a small cross. `a` is the map record forwarded to the group-flag tests. */
void draw_map_nodes_4c3bc(uint32_t a, ef_addr32 list)
{
	ef_addr32 node;
	uint8_t mode, code;
	int16_t w8, w10;
	uint16_t v;
	uint32_t i;
	int32_t t1, t2;

	mode = g_planner_flags_mode;
	node = EF_U32(list);
	if (mode == 0u)
		return;
	for (; node != 0u; node = EF_AREA(node)->next) {
		if (EF_AREA(node)->type != EF_TARGET_EWR_SITE)
			continue;
		code = 0u;
		if (guest_fn_bc7ec(node) != 0u)
			continue;
		if ((uint16_t)group_flag_positive_cc22c(0u, EF_AREA(node)->side, a) != 0u && (uint16_t)g_map_show_nato != 0u)
			code = 3u;
		else if ((uint16_t)group_flag_negative_cc1ac(0u, EF_AREA(node)->side, a) != 0u && (uint16_t)g_map_show_russian != 0u)
			code = 1u;
		else if ((uint16_t)group_flag_zero_cc1ec(0u, EF_AREA(node)->side, a) != 0u && (uint16_t)g_map_show_neutral != 0u)
			code = 4u;
		if (code == 0u)
			continue;
		w8 = (int16_t)EF_AREA(node)->position.x;
		w10 = (int16_t)(0x190u - (uint32_t)(uint16_t)EF_AREA(node)->position.y);
		v = (uint16_t)((uint32_t)EF_U16(0x00127b30u) + 0x32u + (uint32_t)((int32_t)w8 * (int32_t)w10));
		EF_U16(0x00127b30u) = (uint16_t)((uint32_t)EF_U16(0x00127b30u) + 0x32u);
		if (mode == 2u)
			draw_arc_scaled_c98f8(code, (uint32_t)(int32_t)w8, (uint32_t)(int32_t)w10, v, 0x4000u + v, 0x32u);
		if (mode == 1u)
			draw_circle_scaled_c9680(code, (uint32_t)(int32_t)w8, (uint32_t)(int32_t)w10, 0x32u);
		i = (uint32_t)(v >> 3);
		t1 = ((int32_t)EF_S16(0x00141e08u + i * 2u) * 0x32) >> 15;
		t2 = ((int32_t)EF_S16(0x00142e08u + i * 2u) * 0x32) >> 15;
		draw_scaled_rect_c95ac(code, (uint32_t)(int32_t)w8, (uint32_t)(int32_t)w10,
		                       (uint32_t)(int32_t)(int16_t)(t2 + w8), (uint32_t)(int32_t)(int16_t)(t1 + w10));
		i = (uint32_t)((uint16_t)(v - 0x4000u) >> 3);
		t1 = ((int32_t)EF_S16(0x00141e08u + i * 2u) * 0x32) >> 15;
		t2 = ((int32_t)EF_S16(0x00142e08u + i * 2u) * 0x32) >> 15;
		draw_scaled_rect_c95ac(code, (uint32_t)(int32_t)w8, (uint32_t)(int32_t)w10,
		                       (uint32_t)(int32_t)(int16_t)(t2 + w8), (uint32_t)(int32_t)(int16_t)(t1 + w10));
		draw_scaled_rect_c95ac(code, (uint32_t)(int32_t)(int16_t)(w8 - 5), (uint32_t)(int32_t)w10,
		                       (uint32_t)(int32_t)(int16_t)(w8 + 5), (uint32_t)(int32_t)w10);
		draw_scaled_rect_c95ac(code, (uint32_t)(int32_t)w8, (uint32_t)(int32_t)(int16_t)(w10 - 5),
		                       (uint32_t)(int32_t)w8, (uint32_t)(int32_t)(int16_t)(w10 + 5));
	}
}

/* 0x4e204, 347 bytes. Pick a target at the screen point (X, Y) for the slot byte at 0x1a559f: unless its state byte (0x1a5672 + slot) is 8 (done) or the latch 0x1a5709 is already set, set the state to 0x12 (state 5 first clears the latch) and scan the list at 0x137960 for type-0x10 nodes accepted by 0xcc22c whose box words (+8, 0x190 - +0xc of the record at +0x13) are within 7 of the point; the last match's words and the height at waypoint 3 in feet are stored in the slot's tables (0x1a55a2, 0x1a55d6, 0x1a560a), the state becomes 5 and the latch is set. */
void pick_target_at_4e204(int16_t x, int16_t y)
{
    uint32_t node = g_group_list_head;
    uint32_t slot = g_route_selected_slot;
    int32_t value = 0;
    uint32_t found_x = 0u;
    uint32_t found_y = 0u;

    if (EF_U8(0x001a5672u + slot) == 8u)
        return;
    if (EF_U8(0x001a5672u + slot) == 5u)
        EF_U8(0x001a5709u) = 0u;
    EF_U8(0x001a5672u + g_route_selected_slot) = 0x12u;
    if (EF_U8(0x001a5709u) == 1u)
        return;
    for (; node != 0u; node = EF_MISSION(node)->next) {
        if (EF_MISSION(node)->type == EF_MISSION_REFUELLER_PATROL
            && (uint16_t)group_flag_positive_cc22c(0u, EF_MISSION(node)->side, 0x00137980u) != 0u) {
            const ef_mission_flight *flight = EF_MISSION_FLIGHT(node, 0);
            int16_t bx = (int16_t)flight->start.x;
            int16_t by = (int16_t)(0x190u - (uint16_t)flight->start.y);

            if (x > (int32_t)bx - 7 && x < (int32_t)bx + 7 && y > (int32_t)by - 7 && y < (int32_t)by + 7) {
                value = EF_MISSION_WAYPOINT(flight, 3)->height * 100;
                found_x = (uint16_t)bx;
                found_y = (uint16_t)by;
            }
        }
    }
    if ((uint16_t)found_x == 0u && (uint16_t)found_y == 0u)
        return;
    slot = g_route_selected_slot;
    EF_U16(0x001a55a2u + slot * 2u) = (uint16_t)found_x;
    EF_U16(0x001a55d6u + g_route_selected_slot * 2u) = (uint16_t)found_y;
    EF_U8(0x001a5672u + g_route_selected_slot) = 5u;
    EF_U32(0x001a560au + g_route_selected_slot * 4u) = (uint32_t)value;
    EF_U8(0x001a5709u) = 1u;
}

/* 0x4e360, 602 bytes. Draw the route overlay: the closed polygon through the points stored at 0x1a559e/0x1a55d2 (types at 0x1a5672, terminated by 0x11) with the mode colour, then one 0xca620 stamp per leg endpoint (type 8, 5 or default) and one at each leg midpoint. */
void draw_route_overlay_4e360(void)
{
	int32_t i;
	uint32_t col;
	uint8_t type;
	uint32_t dest;
	int32_t ax, bx, cx, dx, mx, my;

	col = (g_map_mode == 2u || g_map_mode == 3u) ? 0xeu : 0u;
	i = 1;
	while (i < 0x1a) {
		if (EF_U8(0x001a5672u + (uint32_t)i) == 0x11u)
			break;
		draw_scaled_rect_c95ac(col & 0xffu, (uint32_t)(int32_t)EF_S16(0x001a55a0u + (uint32_t)i * 2u),
		                       (uint32_t)(int32_t)EF_S16(0x001a55d4u + (uint32_t)i * 2u),
		                       (uint32_t)(int32_t)EF_S16(0x001a55a2u + (uint32_t)i * 2u),
		                       (uint32_t)(int32_t)EF_S16(0x001a55d6u + (uint32_t)i * 2u));
		i++;
	}
	draw_scaled_rect_c95ac(col & 0xffu, (uint32_t)(int32_t)EF_S16(0x001a55a0u + (uint32_t)(int16_t)i * 2u),
	                       (uint32_t)(int32_t)EF_S16(0x001a55d4u + (uint32_t)(int16_t)i * 2u),
	                       (uint32_t)(int32_t)g_route_slot_x[0],
	                       (uint32_t)(int32_t)g_route_slot_y[0]);
	i = 1;
	while (i < 0x19) {
		type = EF_U8(0x001a5672u + (uint32_t)i);
		if (type == 0x11u)
			break;
		if (type == 8u) {
			dest = g_map_sprite_sheet + (uint32_t)((int32_t)EF_S16(0x0013470eu) * 0x280 + EF_S16(0x0013470cu));
			guest_fn_ca620((int32_t)dest, (int32_t)(int16_t)(EF_S16(0x001a55a2u + (uint32_t)i * 2u) - 0xe),
			               (int32_t)(int16_t)(EF_S16(0x001a55d6u + (uint32_t)i * 2u) - 0xa), 0x1cu, 0x14u, 0x280u);
		} else if (type == 5u) {
			dest = g_map_sprite_sheet + (uint32_t)((int32_t)EF_S16(0x0013473bu) * 0x280 + EF_S16(0x00134739u));
			guest_fn_ca620((int32_t)dest, (int32_t)(int16_t)(EF_S16(0x001a55a2u + (uint32_t)i * 2u) - 0xa),
			               (int32_t)(int16_t)(EF_S16(0x001a55d6u + (uint32_t)i * 2u) - 0xa), 0x15u, 0x15u, 0x280u);
		} else {
			dest = g_map_sprite_sheet + (uint32_t)((int32_t)g_waypoint_digit_sheet_row * 0x280 +
			                                       g_waypoint_digit_sheet_column + i * 0x14);
			guest_fn_ca620((int32_t)dest, (int32_t)(int16_t)(EF_S16(0x001a55a2u + (uint32_t)i * 2u) - 0xa),
			               (int32_t)(int16_t)(EF_S16(0x001a55d6u + (uint32_t)i * 2u) - 7), 0x14u, 0xdu, 0x280u);
		}
		ax = EF_S16(0x001a55a0u + (uint32_t)i * 2u);
		bx = EF_S16(0x001a55a2u + (uint32_t)i * 2u);
		cx = EF_S16(0x001a55d4u + (uint32_t)i * 2u);
		dx = EF_S16(0x001a55d6u + (uint32_t)i * 2u);
		mx = ax + (bx - ax) / 2;
		my = cx + (dx - cx) / 2;
		dest = g_map_sprite_sheet + (uint32_t)((int32_t)EF_S16(0x00134705u) * 0x280 + EF_S16(0x00134703u));
		guest_fn_ca620((int32_t)dest, (int32_t)(int16_t)(mx - 0xa), (int32_t)(int16_t)(my - 7), 0x14u, 0xdu, 0x280u);
		i++;
	}
}
