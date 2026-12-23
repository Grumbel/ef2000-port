/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The map cursor and its window. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x5a220, 176 bytes. Refresh the map cursor: latch (0xce328) and apply (0xcdf48) the four signed high words 0x1a6cf0, 0x1a6cee, 0x1a6cf6 and 0x1a6cf4. When the selected node [0x1a821c] exists and projects (0x5ca88) to a point (two signed words), update it with 0x5d520 and, if it is also the current node [0x1a8210], run 0x5dbc8 on the point and 0x5df08. */
void refresh_map_cursor_5a220(void)
{
    uint32_t a = (uint32_t)g_tactical_min_x;
    uint32_t b = (uint32_t)g_tactical_max_x;
    uint32_t c = (uint32_t)g_tactical_min_y;
    uint32_t d = (uint32_t)g_tactical_max_y;
    ef_addr32 node;
    int16_t pt[2];
    latch_values_ce328(a, b, c, d);
    store_four_dwords_17cf9c(a, b, c, d);
    node = g_tactical_selected_object;
    if (node == 0u)
        return;
    if ((uint8_t)guest_fn_5ca88_ret_x(node, ef_guest_address(pt)) == 0u)
        return;
    draw_object_marker_5d520(pt[0], pt[1], node);
    if (g_tactical_cursor_lock == g_tactical_selected_object) {
        guest_fn_5dbc8_x(pt[0], pt[1]);
        draw_range_marker_5df08();
    }
}

/* 0x5a2d0, 405 bytes. Redraw the map cursor for the player unit (word 0x1f71c8): latch the camera (dwords 0x1a6cee.. as high words, the first minus half of the tile size word 0x128172 + 15 * byte 0x1a6d1b, shifted by 1 - byte 0x12b369) with 0xce328 and 0xcdf48, look up the player's map position (0x84e3c with the owner's byte +0x8e of the record 0x19bb5c), find the ground height (0x7b16c) and project it (0x5cb1c). When the point is visible draw a cross of half-size 5 << byte 0x12b369 in colour byte 0x128148 with two 0xc8ccc lines. */
void draw_map_cursor_5a2d0(void)
{
    uint32_t pos[2];
    uint16_t pr[2];
    ef_addr32 u;
    uint32_t idx;
    uint32_t sh;
    int32_t half;
    uint32_t d;
    uint32_t owner;
    int32_t px, py, m;
    u = lookup_filtered_indexed_object(g_watched_unit);
    if (u == 0u)
        return;
    idx = g_tactical_layout_index;
    sh = 1u - g_tactical_display_mode;
    half = ((int32_t)EF_U32(0x00128172u + idx * 15u) >> 16) >> sh;
    latch_values_ce328((uint32_t)g_tactical_min_x, (uint32_t)g_tactical_max_x,
                       (uint32_t)(g_tactical_min_y - half), (uint32_t)g_tactical_max_y);
    idx = g_tactical_layout_index;
    sh = 1u - g_tactical_display_mode;
    half = ((int32_t)EF_U32(0x00128172u + idx * 15u) >> 16) >> sh;
    store_four_dwords_17cf9c((uint32_t)g_tactical_min_x, (uint32_t)g_tactical_max_x,
                   (uint32_t)(g_tactical_min_y - half), (uint32_t)g_tactical_max_y);
    owner = EF_FLIGHT_GROUP(g_active_group)->waypoint;
    waypoint_position_84e3c(ef_guest_address(pos), (uint32_t)g_watched_unit, owner);
    d = cell_distance_at_7b16c(0u, (int32_t)pos[0], (int32_t)pos[1]);
    if (guest_fn_5cb1c_x((uint32_t)(uintptr_t)pr, (int32_t)pos[0], (int32_t)(0u - d), (int32_t)pos[1]) == 0u)
        return;
    px = (int16_t)pr[0];
    py = (int16_t)pr[1];
    m = 5 << g_tactical_display_mode;
    draw_tactical_line((uint32_t)(py + m), (uint32_t)(px + m), (uint32_t)(py - m), (uint32_t)(px - m), g_hud_colour);
    draw_tactical_line((uint32_t)(py + m), (uint32_t)(px - m), (uint32_t)(py - m), (uint32_t)(px + m), g_hud_colour);
}

/* 0x5c7dc, 258 bytes. Like 0x5a220 (apply 0xcdf48 then latch 0xce328 with the four signed high words at 0x1a6cf4/0x1a6cee/0x1a6cf6/0x1a6cf0; project the selected node [0x1a821c] with 0x5ca88 and update it with 0x5d520) but then draw the label: format 0x185fac with dword 0x1971b0 and print it with 0x48bb0 (colour byte 0x128148, mode (1 - shift) & 0xff), centred on the projected x (half the text width, 0x48da0) and placed above the projected y by (word 0x1a6ce2 + 7) << shift, shift being the byte 0x12b369. */
void refresh_map_label_5c7dc(void)
{
    uint32_t a = (uint32_t)g_tactical_min_x;
    uint32_t b = (uint32_t)g_tactical_max_x;
    uint32_t c = (uint32_t)g_tactical_min_y;
    uint32_t d = (uint32_t)g_tactical_max_y;
    ef_addr32 node;
    char text[16];
    int16_t pt[2];
    ef_addr32 textp = ef_guest_address(text);
    int32_t half;
    uint32_t shift;
    int32_t y;
    int32_t x;
    store_four_dwords_17cf9c(a, b, c, d);
    latch_values_ce328(a, b, c, d);
    node = g_tactical_selected_object;
    if (node == 0u)
        return;
    if ((uint8_t)guest_fn_5ca88_ret_x(node, ef_guest_address(pt)) == 0u)
        return;
    draw_object_marker_5d520(pt[0], pt[1], node);
    guest_sprintf_a4342(textp, 0x00185facu, g_info_speed);
    half = (int16_t)formatted_width_48da0(textp) >> 1;
    shift = g_tactical_display_mode;
    y = (int16_t)((int32_t)pt[1] - (int32_t)((g_tactical_cross_radius + 7u) << shift));
    x = (int16_t)((int32_t)pt[0] - half);
    draw_formatted_text_mode_48bb0(g_hud_colour, (1u - shift) & 0xffu, x, y, textp);
}

/* 0x5c9d4, 140 bytes. Draw the horizontal tick marks of a cursor at the point stored in OBJ (x word, y word): refresh through 0x39a0c, plot the centre via 0xdec18, then two short lines left and right of it (gaps 2 and 6, scaled by the shift byte 0x12b369) with 0xc8ccc in the colour byte 0x128148. */
void draw_cursor_ticks_5c9d4(uint32_t obj, uint32_t arg)
{
    int32_t x;
    int32_t y;
    uint32_t color = g_hud_colour;
    uint32_t s;
    draw_percent_ring_39a0c(obj, (int16_t)arg);
    x = (int16_t)EF_U16(obj);
    y = (int16_t)EF_U16(obj + 2u);
    plot_byte_clipped(color, (uint32_t)x, (uint32_t)y);
    s = g_tactical_display_mode;
    draw_tactical_line((uint32_t)y, (uint32_t)(x - (int32_t)(2u << s)), (uint32_t)y, (uint32_t)(x - (int32_t)(6u << s)), color);
    s = g_tactical_display_mode;
    draw_tactical_line((uint32_t)y, (uint32_t)(x + (int32_t)(2u << s)), (uint32_t)y, (uint32_t)(x + (int32_t)(6u << s)), color);
}

/* 0x69374, 458 bytes. Variant of 0x69540 that acts on the selection: latches the same two position triples into the cursor state (the latch is unconditional here), and when 0xd0470 for the unit in the high half of dword 0x1282da returns 1 and the selection index from 0xcd24c (dword 0x1282e0) is valid and 0x68ccc accepts (high halves of 0x1f6f48 and 0x1282de): with word 0x1282d8 set and the first slot equal to 0x1d (and 0x1e accepted too) run 0x68a60 on the target with word 0x1f6f4a temporarily set to 0x1e and the high half of dword 0x12cd86, otherwise on the target with the dword at 0x12bc88 + 145 * slot (high half) and return; with word 0x1282d8 clear, or when 0x68ccc rejected, clear the paired object marks (0x68c18) of the target if word 0x1282da is nonzero. Dword 0x1282e0 is reset to -1. */
void apply_selection_69374(ef_addr32 first, ef_addr32 second)
{
	int32_t a0, a1, a2, b0, b1, b2, idx, slot, tgt;

	a0 = (int16_t)EF_U16(first);
	a1 = (int16_t)EF_U16(first + 2u);
	a2 = (int16_t)EF_U16(first + 4u);
	b0 = (int16_t)EF_U16(second);
	b1 = (int16_t)EF_U16(second + 2u);
	b2 = (int16_t)EF_U16(second + 4u);
	g_projectile_new_x = (uint32_t)a0;
	g_projectile_new_z = (uint32_t)a2;
	g_projectile_old_x = (uint32_t)b0;
	g_projectile_old_y = (uint32_t)b1;
	g_projectile_old_z = (uint32_t)b2;
	g_projectile_segment[0] = (uint16_t)a0;
	g_projectile_segment[1] = (uint16_t)a1;
	g_projectile_segment[2] = (uint16_t)a2;
	g_projectile_segment[3] = (uint16_t)b0;
	g_projectile_segment[4] = (uint16_t)b1;
	g_projectile_segment[5] = (uint16_t)b2;
	g_projectile_new_y = (uint32_t)a1;
	if (segment_hits_object_d0470((int32_t)g_object_pair_root_packed >> 16, 0, 0, 0) != 1u)
		return;
	idx = (int16_t)cursor_word_at_2();
	g_hit_component_index = (int32_t)idx;
	if (idx == -1)
		return;
	slot = g_current_weapon;
	tgt = EF_S16(0x001282e0u);
	if ((test_indexed_object_bit((int16_t)slot, (uint16_t)tgt) & 0xffu) != 0u) {
		if ((uint16_t)g_weapon_page_flag != 0u) {
			if (slot == 0x1d && (test_indexed_object_bit(0x1e, (uint16_t)tgt) & 0xffu) != 0u) {
				g_current_weapon = 0x1eu;
				assign_slot_68a60(tgt, EF_S16(0x0012cd88u));
				g_current_weapon = 0x1du;
			} else {
				assign_slot_68a60(tgt, (int32_t)EF_U32((uint32_t)slot * 145u + 0x0012bc88u) >> 16);
				g_hit_component_index = 0xffffffffu;
				return;
			}
		} else if (EF_U16(0x001282dau) != 0u) {
			clear_paired_object_marks((int16_t)tgt);
		}
	} else if (EF_U16(0x001282dau) != 0u) {
		clear_paired_object_marks((int16_t)tgt);
	}
	g_hit_component_index = 0xffffffffu;
}

/* 0x69540, 317 bytes. Latch a box defined by two position triples (EAX: three words, EDX: three words) into the cursor state when word 0x1f6f4a is set: dwords 0x420910, 0x420918, 0x420914, 0x420908, 0x42091c and 0x420904 and words 0x420930..0x42093a. Then, when 0xd0470 for the unit in the high half of dword 0x1282da (all other arguments zero) returns 1, take the selection index from 0xcd24c into dword 0x1282e0; if it is valid, 0x68ccc accepts the pair (high half of dwords 0x1f6f48 and 0x1282de) and the slot word at 0x1f6ef5 + 3 * index is zero, clear the object pair reference (0xe7c50 with the unit, the high half of dword 0x1f6f40 and of 0x1282de). Dword 0x1282e0 is reset to -1. */
void latch_box_69540(ef_addr32 first, ef_addr32 second)
{
	int32_t a0, a1, a2, b0, b1, b2, idx;

	if ((uint16_t)g_current_weapon == 0u)
		return;
	a0 = (int16_t)EF_U16(first);
	a1 = (int16_t)EF_U16(first + 2u);
	a2 = (int16_t)EF_U16(first + 4u);
	b0 = (int16_t)EF_U16(second);
	b1 = (int16_t)EF_U16(second + 2u);
	b2 = (int16_t)EF_U16(second + 4u);
	g_projectile_new_x = (uint32_t)a0;
	g_projectile_new_z = (uint32_t)a2;
	g_projectile_old_x = (uint32_t)b0;
	g_projectile_old_y = (uint32_t)b1;
	g_projectile_old_z = (uint32_t)b2;
	g_projectile_segment[0] = (uint16_t)a0;
	g_projectile_segment[1] = (uint16_t)a1;
	g_projectile_segment[2] = (uint16_t)a2;
	g_projectile_segment[3] = (uint16_t)b0;
	g_projectile_segment[4] = (uint16_t)b1;
	g_projectile_segment[5] = (uint16_t)b2;
	g_projectile_new_y = (uint32_t)a1;
	if (segment_hits_object_d0470((int32_t)g_object_pair_root_packed >> 16, 0, 0, 0) != 1u)
		return;
	idx = (int16_t)cursor_word_at_2();
	g_hit_component_index = (int32_t)idx;
	if (idx != -1
	    && (test_indexed_object_bit((int16_t)g_current_weapon, (uint16_t)EF_S16(0x001282e0u)) & 0xffu) != 0u
	    && EF_U16(0x001f6ef5u + (uint32_t)(idx * 3)) == 0u)
		set_page_word_e7c50((int32_t)g_object_pair_root_packed >> 16, EF_S16(0x001f6f42u), (uint32_t)EF_S16(0x001282e0u));
	g_hit_component_index = 0xffffffffu;
}

/* 0x69740, 466 bytes. Per-frame update of the tactical cursor window. Updates the view scale (0xdc314), calls 0xdc334(2, 2) and resets the view (0xc4105). Moves the window corner words 0x1f6f46, 0x1f6f44 and 0x1f6f3a one eighth of the way (signed, truncating) towards their targets (words 0x1f6f3c, 0x1f6f3e and 0x1f6f48), rotates the offset (0xc8d30 with the new corners), sets the scene angles (0xc4654), calls 0x9e0c4 for the unit in the high half of dword 0x1282da, transforms the cursor point (0x69680, from words 0x41eefc/0x41eefe minus 0x15bdbc/0x15bdb8), clears the pair references of the thirteen slots (0xe7c50 with -1), reassigns the page words (0x68e84), re-attaches every active slot (byte 0x1f6ef4 + 3 * slot set and word 0x1f6ef5 nonzero) through 0xe7c50 and finally runs 0x69374 (word 0x12830e set) or 0x69540 on the transformed point. Clears word 0x12830e after 0xc4167. */
void update_cursor_window_69740(void)
{
	uint8_t pt[16];
	int16_t t3c, t3e, t3a, t44, t46, t48, r1, r2, r3, x, y;
	int32_t i, slot;
	uint32_t unit;

	update_view_scale_dc314();
	guest_mode_36_hook(2u, 2u);
	reset_view_c4105();
	t3c = (int16_t)EF_U16(0x001f6f3cu);
	t46 = (int16_t)EF_U16(0x001f6f46u);
	r1 = (int16_t)(t46 + (int16_t)(t3c - t46) / 8);
	t3e = (int16_t)EF_U16(0x001f6f3eu);
	t44 = (int16_t)EF_U16(0x001f6f44u);
	r2 = (int16_t)(t44 + (int16_t)(t3e - t44) / 8);
	EF_U16(0x001f6f46u) = (uint16_t)r1;
	t48 = (int16_t)EF_U16(0x001f6f48u);
	t3a = (int16_t)EF_U16(0x001f6f3au);
	r3 = (int16_t)(t3a + (int16_t)(t48 - t3a) / 8);
	EF_U16(0x001f6f44u) = (uint16_t)r2;
	EF_U16(0x001f6f3au) = (uint16_t)r3;
	rotate_offset_c8d30(0u, 0u, 0u, (uint32_t)(int32_t)r1, (uint32_t)(int32_t)r2, (uint32_t)(int32_t)r3);
	set_params_and_run_c4654(0u, (uint32_t)(int32_t)r2, (uint32_t)(int32_t)r1);
	unit = (uint32_t)((int32_t)g_object_pair_root_packed >> 16);
	render_page_9e0c4((int32_t)unit, 0u, 0u, 0u);
	x = (int16_t)((uint16_t)g_pointer_y - EF_U16(0x0015bdbcu));
	y = (int16_t)((uint16_t)g_pointer_x - EF_U16(0x0015bdb8u));
	transform_point_69680(ef_guest_address(pt), ef_guest_address(pt + 8), (int16_t)y, (int16_t)x);
	for (i = 0; i < 13; i++)
		set_page_word_e7c50((int32_t)unit, -1, (uint32_t)i);
	assign_page_words_68e84((uint32_t)g_current_weapon);
	for (i = 0; i < 13; i++) {
		if (EF_U8(0x001f6ef4u + (uint32_t)(i * 3)) == 0u || EF_U16(0x001f6ef5u + (uint32_t)(i * 3)) == 0u)
			continue;
		slot = (int32_t)EF_U32(0x001f6ef1u + (uint32_t)(i * 3)) >> 24;
		set_page_word_e7c50((int32_t)unit, (int32_t)EF_U32(0x0012bc88u + (uint32_t)(slot * 0x91)) >> 16, (uint32_t)i);
	}
	if (EF_U16(0x0012830eu) != 0u)
		apply_selection_69374(ef_guest_address(pt), ef_guest_address(pt + 8));
	else
		latch_box_69540(ef_guest_address(pt), ef_guest_address(pt + 8));
	guest_fn_c4167_x();
	EF_U16(0x0012830eu) = 0u;
}

/* 0x69d10, 524 bytes. Refresh the slot bytes of the list at dword 0x137960 (next link +4) and redraw it through 0xb3168. For every node that is selected (mode byte 0x125846 equal to 1, the first node, or the second node when more than four players are present in the high half of dword 0x1357ae) the twenty bytes at node-data +0x55 (rows of 0x7c bytes, row byte 0x125837, data pointer at node +0x13) are cleared for unused slots (byte 0x1f6ef4 + 3 * slot clear) and otherwise set from the mapping 0x8ac64 of the slot's top byte (dword 0x1f6ef1 + 3 * slot >> 24). Mode 3 only updates the node whose index equals the high half of dword 0x125833. The list is then drawn with 0xb3168 using the table 0x186284 (modes 1 and 2) or 0x186348 (mode 3) and the four window words 0x1f6f32, 0x1f6f2e, 0x1f6f30 and 0x1f6f34 (high halves). */
void refresh_slot_list_69d10(void)
{
	uint32_t mode = g_frontend_connection_mode, p, i, k, row;
	int32_t hi_players;
	uint32_t w34 = (uint32_t)EF_S16(0x001f6f36u);
	uint32_t w30 = (uint32_t)EF_S16(0x001f6f32u);
	uint32_t w2e = (uint32_t)EF_S16(0x001f6f30u);
	uint32_t w32 = (uint32_t)EF_S16(0x001f6f34u);

	if (mode != 3u) {
		i = 0;
		for (p = g_group_list_head; p != 0u; p = EF_U32(p + 4u), i++) {
			hi_players = g_dialog_active_index_count;
			if (!(mode == 1u || i == 0u || (hi_players > 4 && i == 1u)))
				continue;
			row = EF_U32(p + 0x13u) + g_player_mission_flight * 0x7cu;
			for (k = 0; k < 0x14u; k++) {
				if (EF_U8(0x001f6ef4u + k * 3u) == 0u)
					EF_U8(row + k + 0x55u) = 0u;
				else
					EF_U8(row + k + 0x55u) = (uint8_t)tfx2_weapon_type_8ac64((int32_t)EF_U32(0x001f6ef1u + k * 3u) >> 24);
			}
		}
		guest_fn_b3168_x(0x00186284u, 0x00137960u, 0x00137970u, 0x00137958u, mode == 1u ? 2u : 1u, w32, w2e, w30, w34);
		return;
	}
	i = 0;
	p = g_group_list_head;
	while (p != 0u && (int32_t)i < g_player_mission_group) {
		p = EF_U32(p + 4u);
		i++;
	}
	if (p == 0u)
		return;
	row = EF_U32(p + 0x13u) + g_player_mission_flight * 0x7cu;
	for (k = 0; k < 0x14u; k++) {
		if (EF_U8(0x001f6ef4u + k * 3u) == 0u)
			EF_U8(row + k + 0x55u) = 0u;
		else
			EF_U8(row + k + 0x55u) = (uint8_t)tfx2_weapon_type_8ac64((int32_t)EF_U32(0x001f6ef1u + k * 3u) >> 24);
	}
	guest_fn_b3168_x(0x00186348u, 0x00137960u, 0x00137970u, 0x00137958u, (uint32_t)EF_S16(0x0041f320u), w32, w2e, w30, w34);
}

/* 0x69fac, 227 bytes. Rebuild the tactical screen state: clear bits 2 and 6 of byte 0x159130, install the handlers (0xd1f10), clear byte 0x1f6f4f, set byte 0x137a00, reset the view (0x6900c) and reload the setup (0x69080, 0x68bf4, 0x68efc, 0x69b70), clear the paired object marks of the twenty slots (0x68c18), notify the tactical action 5 for the unit in the high half of dword 0x1282da (0x9e508), run 0x68fe0(0, 0), build the widget parameters from 0xc3670 (0x186370, stack 0x12c) and the dialog 0x18637c (0xa5b1c with 0x1e0, 0x12c, 0x1e0), clear the twenty three-byte slot records at 0x1f6eac, run 0x69094 on the name 0x125828 and, when byte 0x1f6f4e is set, copy the table (0x689f0). */
void rebuild_tactical_screen_69fac(void)
{
	uint32_t i, r, widget;

	g_campaign_render_flags = (uint8_t)(g_campaign_render_flags & 0xbbu);
	install_handlers_d1f10();
	g_plane_window_redrawn = 0u;
	g_animation_step_due = 1u;
	reset_view_6900c();
	load_word_0x1282dc();
	load_halfword_pair();
	resolve_weapon_names_68efc();
	refresh_weapon_widgets_69b70();
	for (i = 0; i < 0x14u; i++)
		clear_paired_object_marks((int16_t)i);
	notify_tactical_action((int32_t)g_object_pair_root_packed >> 16, 5u);
	guest_fn_68fe0_x(0u, 0u);
	r = alloc_picture_c3670(0x00186370u, 0u, 0u, 0x1e0u, 0x12cu);
	widget = find_named_or_abort_a46cc(0x0018637cu);
	set_widget_params_a5b1c(widget, r, 0x1e0u, 0x12cu, 0x1e0u);
	for (i = 0; i < 0x14u; i++) {
		EF_U16(0x001f6eadu + i * 3u) = 0u;
		EF_U8(0x001f6eacu + i * 3u) = 0u;
	}
	guest_fn_69094_x(0x00125828u);
	if (g_sim_session_active != 0u)
		copy_table_689f0();
}

/* 0x4d1ec, 94 bytes. Blit the cursor image for the current screen (when the page matches key). */
void blit_cursor_4d1ec(int32_t x, int32_t y, uint32_t key)
{
    if (g_planner_mode == 0 || key != g_planner_airbase_node)
        return;
    {
        int32_t row = (int16_t)EF_U16(0x001346cfu);
        int32_t column = (int16_t)EF_U16(0x001346cdu);
        uint32_t source = g_map_sprite_sheet + (uint32_t)(column + row * 640);

        guest_fn_ca620((int32_t)source, (int16_t)(x - 0x16), (int16_t)(y - 0x15), 0x2c, 0x2a, 0x280);
    }
}

/* 0x5ca60, 38 bytes. Read the 9th stream value into a local and apply it when valid. */
void apply_stream_value_5ca60(void)
{
    uint32_t local;
    int32_t r = query_projected_object_position(9, ef_guest_address(&local), 9);

    if (r >= 0)
        guest_fn_5c9d4_x(ef_guest_address(&local), (uint32_t)r);
}

/* 0x4d114, 107 bytes. Draw the sprite described at 0x1a54f6. */
void draw_sprite_4d114(void)
{
    if (g_planner_mode == 0 || g_assignment_selected_record == 0)
        return;
    guest_fn_ca620(EF_S16(0x001346cdu) + EF_S16(0x001346cfu) * 640 + (int32_t)g_map_sprite_sheet,
                   (int16_t)((uint16_t)g_picked_x - 0x16u), (int16_t)((uint16_t)g_picked_y - 0x15u),
                   0x2c, 0x2a, 0x280);
}

/* 0x4d180, 107 bytes. As 0x4d114 for the sprite at 0x1a54fa. */
void draw_sprite_4d180(void)
{
    if (g_planner_mode == 0 || g_assignment_target_record == 0)
        return;
    guest_fn_ca620(EF_S16(0x001346cdu) + EF_S16(0x001346cfu) * 640 + (int32_t)g_map_sprite_sheet,
                   (int16_t)((uint16_t)g_picked_x - 0x16u), (int16_t)((uint16_t)g_picked_y - 0x15u),
                   0x2c, 0x2a, 0x280);
}
