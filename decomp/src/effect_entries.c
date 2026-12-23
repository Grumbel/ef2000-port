/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Effects placed in the world. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x1e28c, 311 bytes. Walk the list at [0x137988] (next link at +4) and set flag byte 0x137a00. For every node read the plane cell for (+0x16, +0x1a) through 0x7b2f4; when 0xcd150 rejects it, report both values through the error hook with format 0x181a18. Then for each of the node's entries (count = high half of +0x28, 0x15-byte records from pointer +0x2c) other than kinds 0xff, 0xfe, 0x38 and 0x37 that the entry boxes test 0x1e214 accepts, compare the value of 0xcd258 with 100 minus the entry's byte +5 (capped at 100); when they differ add the difference to the progress counter (0xcd2e8) and select page layout 0x9dfc0 for the cell. */
void refresh_node_progress_1e28c(void)
{
    uint32_t node, esi, cell;
    int32_t i, count;
    int16_t w, cur, want, cnt;
    uint32_t b;

    node = g_campaign_targets.head;
    g_animation_step_due = 1u;
    while (node != 0u) {
        w = (int16_t)read_plane_cell(0u, (int32_t)EF_U32(node + 0x16u), (int32_t)EF_U32(node + 0x1au));
        if (open_entry_cd150((int32_t)w) == 0u)
            guest_callptr3_x(g_gui_error_hook, 0x00181a18u, EF_U32(node + 0x16u), EF_U32(node + 0x1au));
        esi = EF_U32(node + 0x2cu);
        for (i = 0; ; i++, esi += 0x15u) {
            count = (int32_t)EF_U32(node + 0x28u) >> 16;
            if (i >= count)
                break;
            b = EF_U8(esi);
            if (b == 0xffu || b == 0xfeu || b == 0x38u || b == 0x37u)
                continue;
            cell = (uint32_t)(int32_t)w;
            if (point_in_entry_boxes_1e214((int32_t)cell, (int32_t)EF_U32(esi + 5u) >> 16, (int32_t)EF_U32(esi + 9u) >> 16,
                               (int32_t)EF_U32(esi + 7u) >> 16) == 0u)
                continue;
            cur = (int16_t)cursor_table_word();
            cnt = (int16_t)EF_U8(esi + 5u);
            if (cnt >= 100)
                cnt = 100;
            want = (int16_t)(100 - cnt);
            if (want == cur)
                continue;
            add_progress_cd2e8((int32_t)(int16_t)(want - cur));
            select_page_layout_9dfc0(w, 0u, 0u, 0u);
        }
        node = EF_U32(node + 4u);
    }
}

/* 0x288c8, 225 bytes. Age the list of effect nodes at dword 0x19b8c4 (next link +0xa; position words +0, +2, +4, kind word +6, age word +8). Each node's age is incremented and capped at 7; a node within 10000 (largest axis difference, 0x2888c) of the viewer position (dwords 0x21444c, 0x214448, 0x214450) is published in the effect globals 0x15bde0 (kind), 0x15bde4 (age), 0x15bde8, 0x15bdec, 0x15bdf0 (position), dword 0x15bddc is cleared, 0x15be0c set to 100 and the effect is started (0x15be10). Afterwards nodes at the head of the list whose age is 7 are freed (0x28a34). */
void age_effect_nodes_288c8(void)
{
	uint32_t node, head;

	node = g_effect_node_list;
	if (node == 0u)
		return;
	do {
		EF_U16(node + 8u) = (uint16_t)(EF_U16(node + 8u) + 1u);
		if (((int32_t)EF_U32(node + 6u) >> 16) > 7)
			EF_U16(node + 8u) = 7u;
		if ((int32_t)max_magnitude_2888c((uint32_t)((int32_t)(int16_t)EF_U16(node) - (int32_t)g_camera_ground_position[0]),
		    (uint32_t)((int32_t)(int16_t)EF_U16(node + 2u) - (int32_t)g_camera_height),
		    (uint32_t)((int32_t)(int16_t)EF_U16(node + 4u) - (int32_t)g_camera_ground_position[1])) < 10000) {
			g_sprite_id = (uint32_t)(int32_t)(int16_t)EF_U16(node + 6u);
			g_sprite_frame = (uint32_t)(int32_t)(int16_t)EF_U16(node + 8u);
			g_sprite_x = (uint32_t)(int32_t)(int16_t)EF_U16(node);
			g_sprite_y = (uint32_t)(int32_t)(int16_t)EF_U16(node + 2u);
			g_sprite_z = (uint32_t)(int32_t)(int16_t)EF_U16(node + 4u);
			g_sprite_colour = 0u;
			g_sprite_margin = 100u;
			append_projected_global_record();
		}
		node = EF_U32(node + 0xau);
	} while (node != 0u);
	head = g_effect_node_list;
	if (((int32_t)EF_U32(head + 6u) >> 16) != 7)
		return;
	do {
		free_list_node_28a34();
		head = g_effect_node_list;
	} while (head != 0u && ((int32_t)EF_U32(head + 6u) >> 16) == 7);
}

/* 0x2a7f8, 178 bytes. When the larger of the two coordinate distances between (0x125250, 0x125254) and (0x1a5bec, 0x1a5be8) is at most 0x7fff, run 0x9e0c4 for every node of the list at 0x19bb3c (next pointer at +0x12) with the node's four words (the first three scaled by 65536), add the step [0x127d92] to the counter word 0x125258 and recycle the oldest grid node when it exceeds 1000. */
void update_grid_nodes_2a7f8(void)
{
    uint32_t dx = abs_cf94a((int32_t)((uint32_t)g_burst_origin_x - (uint32_t)g_player_x));
    uint32_t dy = abs_cf94a((int32_t)((uint32_t)g_burst_origin_y - (uint32_t)g_player_y));
    uint32_t d = ((int32_t)dx > (int32_t)dy) ? abs_cf94a((int32_t)((uint32_t)g_burst_origin_x - (uint32_t)g_player_x)) : abs_cf94a((int32_t)((uint32_t)g_burst_origin_y - (uint32_t)g_player_y));
    uint32_t p;
    if ((int32_t)d > 0x7fff || g_grid_node_head == 0u)
        return;
    for (p = g_grid_node_head; p != 0u; p = EF_U32(p + 0x12u)) {
        render_page_9e0c4((int16_t)EF_U16(p + 6u), (uint32_t)(int32_t)(int16_t)EF_U16(p) << 16, (uint32_t)(int32_t)(int16_t)EF_U16(p + 2u) << 16, (uint32_t)(int32_t)(int16_t)EF_U16(p + 4u) << 16);
    }
    EF_U16(0x00125258u) = (uint16_t)(EF_U16(0x00125258u) + g_simulation_tick_step);
    if ((int16_t)EF_U16(0x00125258u) > 0x3e8) {
        recycle_oldest_grid_node();
        EF_U16(0x00125258u) = 0u;
    }
}

/* 0x2a8ac, 136 bytes. Take a node from the free list at dword 0x19bb40 (refilled by recycling the oldest, 0x2a934) and queue it at the tail of the list headed by 0x19bb38/0x19bb3c: its words +0, +2, +4 come from the words +0, +4, +8 of the record at S1, word +6 from its own word table (+8, index S0 signed 16 bits), and with byte 0x125847 set the value at +6 is announced with 0x9e508. EBX is left clobbered by the original. */
void queue_grid_node_2a8ac(uint32_t s0, ef_addr32 s1)
{
    ef_addr32 node;
    ef_addr32 tail;
    if (g_grid_node_free == 0u)
        recycle_oldest_grid_node();
    node = g_grid_node_free;
    g_grid_node_free = EF_U32(node + 0x12u);
    EF_U32(node + 0x12u) = 0u;
    EF_U16(node) = EF_U16(s1);
    EF_U16(node + 2u) = EF_U16(s1 + 4u);
    EF_U16(node + 4u) = EF_U16(s1 + 8u);
    EF_U16(node + 6u) = EF_U16(node + (uint32_t)((int32_t)(int16_t)s0 * 2) + 8u);
    if (g_flight_world_active != 0u)
        run_page_text_9e508((int16_t)EF_U16(node + 6u), 0u);
    tail = g_grid_node_tail;
    if (tail != 0u) {
        g_grid_node_tail = node;
        EF_U32(tail + 0x12u) = node;
    } else {
        g_grid_node_tail = node;
        g_grid_node_head = node;
    }
}

/* 0x80c3c, 226 bytes. Reset the 16 twelve-byte slots at 0x1fc8a0 (word +0 = 0xffff), then walk the 256 fifty-six-byte effect records at 0x1f90a0: clear byte +1; for each active record (byte +0) draw it with 0x9e0c4(signed word +2, X, Y, Z) where X, Y, Z are the floats at +0x24, +0x28, +0x2c truncated and shifted left 8. Unless byte 0x122c5c is set, age the record (dword +8) and deactivate it once the age passes 15. */
void draw_effect_records_80c3c(void)
{
    uint32_t i, rec;
    for (i = 0; i < 16u; i++)
        EF_U16(0x001fc8a0u + i * 12u) = 0xffffu;
    for (i = 0; i < 256u; i++) {
        int32_t x, y, z;
        rec = 0x001f90a0u + i * 0x38u;
        EF_U8(rec + 1u) = 0u;
        if (EF_U8(rec) == 0u)
            continue;
        z = (int32_t)truncate_9d72c((double)*(float *)ef_guest_memory_ptr(rec + 0x2cu));
        y = (int32_t)truncate_9d72c((double)*(float *)ef_guest_memory_ptr(rec + 0x28u));
        x = (int32_t)truncate_9d72c((double)*(float *)ef_guest_memory_ptr(rec + 0x24u));
        render_page_9e0c4((int32_t)EF_U32(rec) >> 16, (uint32_t)x << 8, (uint32_t)y << 8, (uint32_t)z << 8);
        if (g_local_paused != 0u)
            continue;
        EF_U32(rec + 8u) = EF_U32(rec + 8u) + 1u;
        if ((int32_t)EF_U32(rec + 8u) > 0xf) {
            EF_U32(rec + 8u) = 0xfu;
            EF_U8(rec) = 0u;
        }
    }
}

/* 0x81680, 273 bytes. Periodic pseudo-random effect update: steps a small word generator and spawns a record at a rotated offset. */
void update_random_effect_81680(void)
{
	int16_t out[2];
	uint32_t old;
	int32_t s;

	if (g_animation_step_due == 0u)
		return;
	EF_U16(0x0012b254u) = (uint16_t)(EF_U16(0x0012b254u) - 1u);
	if (EF_U16(0x0012b254u) != 0u)
		return;
	old = EF_U16(0x0012b250u);
	EF_U16(0x0012b254u) = (uint16_t)(old & 0xfu);
	s = (int32_t)(int16_t)old;
	EF_U16(0x0012b250u) = (uint16_t)(old + EF_U16(0x0012b252u));
	EF_U16(0x0012b252u) = (uint16_t)((s >> 1) + (int32_t)((uint32_t)s << 15) + EF_S16(0x0012b252u));
	load_sincos_dc7bc(old);
	rotate_point_dc7e4(ef_guest_address(out), 0, (int16_t)EF_S16(0x0012b252u));
	EF_U32(0x001fcae0u) = (uint32_t)g_player_x + (uint32_t)((int32_t)out[0] * 4);
	EF_U32(0x001fcae4u) = (uint32_t)g_player_y + (uint32_t)((int32_t)out[1] * 4);
	g_sprite_margin = 0xfa0u;
	g_sprite_colour = 0u;
	g_sprite_id = (uint32_t)EF_S16(0x001fcaecu);
	g_sprite_frame = 0u;
	g_sprite_x = EF_U32(0x001fcae0u);
	g_sprite_y = 0u;
	g_sprite_z = EF_U32(0x001fcae4u);
	append_projected_global_record();
	g_palette_flash_request = 2u;
}

/* 0x882b0, 282 bytes. Fire the placement effects of object OBJ (EAX) with parameter ARG (DX, sign extended). The object position >> 8 is copied to 0x20f16c..0x20f174. For kind 1 (+0x18) the result of 0x39548 (-1 = none) is dispatched through 0x1d5cc. For other kinds the map entry at the object's x/z is looked up (0x82b8) and, if found, its parameters are stored (0x10710) and 0x110ec run; afterwards kinds whose table byte (0x12bc94 + 145*kind) is 1, 2 or 3 dispatch the 0x39548 result for effect 0xf. */
void fire_object_effects_882b0(ef_addr32 obj, int32_t arg)
{
	uint32_t kind = EF_U8(obj + 0x18u);
	ef_addr32 e;
	int32_t r;
	uint32_t k;

	EF_U32(0x0020f16cu) = (uint32_t)((int32_t)EF_U32(obj) >> 8);
	EF_U32(0x0020f170u) = (uint32_t)((int32_t)EF_U32(obj + 4u) >> 8);
	EF_U32(0x0020f174u) = (uint32_t)((int32_t)EF_U32(obj + 8u) >> 8);
	if (kind == 1u) {
		r = (int32_t)(int16_t)guest_fn_39548_x(obj, kind, (int32_t)(int16_t)arg);
		if (r != -1)
			dispatch_two_object_events(0x0020f16cu, r);
		return;
	}
	e = mark_entry_at_point_82b8((int32_t)EF_U32(obj), (int32_t)EF_U32(obj + 8u));
	if (e != 0u) {
		uint32_t b = tfx2_weapon_type_8ac64((int32_t)kind) & 0xffu;
		record_hit((uint16_t)((int32_t)EF_U32(EF_U32(obj + 0x4bu) + 0x14u) >> 16),
		                   (uint16_t)(int16_t)EF_U16(e),
		                   (uint16_t)((int32_t)EF_U32(e + 2u) >> 16),
		                   (uint16_t)((int32_t)EF_U32(e + 6u) >> 16),
		                   (uint16_t)((int32_t)EF_U32(e + 0xau) >> 16), (uint8_t)b);
		record_ground_result_110ec(1u, 0x64u);
	}
	k = EF_U8(0x0012bc94u + kind * 145u);
	if (k == 1u || k == 2u || k == 3u) {
		r = (int32_t)(int16_t)guest_fn_39548_x(obj, 0xfu, (int32_t)(int16_t)arg);
		if (r != -1)
			dispatch_two_object_events(0x0020f16cu, r);
	}
}

/* 0x90f50, 419 bytes. When byte 0x125847 is set, walk the 40 effect entries of 0x30 bytes at 0x211af0 (skipping entries with flag 2 in byte +0x24). An entry whose position dwords (+0, +4, +8; >> 8) are each within 0x1000 of the viewer position (dwords 0x21444c, 0x214448, 0x214450) and whose +4 value passes the scene gate (0x8bf1c) is published as a segment in the globals at 0x420904..0x42091c (viewer and entry positions) and the words 0x420930..0x42093a. If the check 0x7b7d8 then returns zero the entry's three words (+0xa, +0xc, +0xe) are stored with 0xa0ea8 for the record in the high word at +0x1e and the entry position (<< 8) is passed to 0x9e0c4. */
void update_effect_entries_90f50(void)
{
	int32_t i;
	uint32_t e;

	if (g_flight_world_active == 0u)
		return;
	for (i = 0; i < 0x28; i++) {
		e = 0x00211af0u + (uint32_t)(i * 0x30);
		if ((EF_U8(e + 0x24u) & 2u) != 0u)
			continue;
		if ((int32_t)abs_cf94a(((int32_t)EF_U32(e) >> 8) - (int32_t)g_camera_ground_position[0]) > 0x1000)
			continue;
		if ((int32_t)abs_cf94a(((int32_t)EF_U32(e + 4u) >> 8) - (int32_t)g_camera_height) > 0x1000)
			continue;
		if ((int32_t)abs_cf94a(((int32_t)EF_U32(e + 8u) >> 8) - (int32_t)g_camera_ground_position[1]) > 0x1000)
			continue;
		if (scene_gate_allows((int32_t)EF_U32(e + 4u)) == 0u)
			continue;
		g_projectile_new_x = g_camera_ground_position[0];
		g_projectile_new_y = g_camera_height;
		g_projectile_new_z = g_camera_ground_position[1];
		g_projectile_old_x = (uint32_t)((int32_t)EF_U32(e) >> 8);
		g_projectile_old_y = (uint32_t)((int32_t)EF_U32(e + 4u) >> 8);
		g_projectile_old_z = (uint32_t)((int32_t)EF_U32(e + 8u) >> 8);
		g_projectile_segment[0] = (uint16_t)g_camera_ground_position[0];
		g_projectile_segment[1] = (uint16_t)g_camera_height;
		g_projectile_segment[2] = (uint16_t)g_camera_ground_position[1];
		g_projectile_segment[3] = (uint16_t)(uint32_t)g_projectile_old_x;
		g_projectile_segment[4] = (uint16_t)(uint32_t)g_projectile_old_y;
		g_projectile_segment[5] = (uint16_t)(uint32_t)g_projectile_old_z;
		if (draw_marker_line_7b7d8() != 0u)
			continue;
		set_record_words((int32_t)EF_U32(e + 0x1eu) >> 16, (uint32_t)((int32_t)EF_U32(e + 0xau) >> 16),
		    (int32_t)EF_U32(e + 0xcu) >> 16, (uint32_t)((int32_t)EF_U32(e + 0xeu) >> 16));
		render_page_9e0c4((int32_t)EF_U32(e + 0x1eu) >> 16, EF_U32(e) << 8, EF_U32(e + 4u) << 8, EF_U32(e + 8u) << 8);
	}
}

/* 0x910f4, 284 bytes. Try to hit one of the 0x28 map entries (0x30 bytes each at 0x211af0: x dword +0, z +4, y +8, kind word +0x1e, flags byte +0x24) with the point (x = EDX, y = ECX) in play mode (byte 0x125847): entries with flag bits 1, 2 or 4 are skipped, as are those more than 0x80000 away on either axis; an entry accepted by 0xd0470 (its kind word >> 16 and the position >> 8) is consumed: 0xcd150 for the kind, flag 4 set, word +0x22 = 0xffff, 0xcd258 and score 0x64 (0xcd2e8); in play mode a 0x64 notification for its index goes out through 0x575fc. Returns 1 when an entry was hit. S0 only feeds the unused 0x8ac64 lookup of the original (a pure table mapping, not called here). */
uint8_t hit_map_entry_910f4(uint32_t u0, int32_t x, uint32_t u2, int32_t y, uint32_t s0)
{
    int32_t i;
    (void)u0; (void)u2; (void)s0;
    if (g_flight_world_active == 0u)
        return 0u;
    for (i = 0; i < 0x28; i++) {
        ef_addr32 e = 0x00211af0u + (uint32_t)i * 0x30u;
        uint8_t fl = EF_U8(e + 0x24u);
        if ((fl & 2u) != 0u || (fl & 1u) != 0u || (fl & 4u) != 0u)
            continue;
        if ((int32_t)abs_cf94a(EF_U32(e) - (uint32_t)x) > 0x80000)
            continue;
        if ((int32_t)abs_cf94a(EF_U32(e + 8u) - (uint32_t)y) > 0x80000)
            continue;
        if (segment_hits_object_d0470((int32_t)EF_U32(e + 0x1eu) >> 16, (int32_t)EF_U32(e) >> 8, (int32_t)EF_U32(e + 4u) >> 8, (int32_t)EF_U32(e + 8u) >> 8) == 0u)
            continue;
        open_entry_cd150((int32_t)EF_U32(e + 0x1eu) >> 16);
        EF_U8(e + 0x24u) = (uint8_t)(EF_U8(e + 0x24u) | 4u);
        EF_U16(e + 0x22u) = 0xffffu;
        cursor_table_word();
        add_progress_cd2e8(0x64);
        if (g_network_game != 0u)
            send_two_word_packet_40((uint16_t)i, 0x64u);
        return 1u;
    }
    return 0u;
}

/* 0x28a34, 57 bytes. Move the head of the used list to the free list. */
void free_list_node_28a34(void)
{
    ef_addr32 node = g_effect_node_list;
    uint32_t old_free;

    if (node == EF_U32(0x0019b8c8u)) {
        g_effect_node_list = 0;
        EF_U32(0x0019b8c8u) = 0;
    } else {
        g_effect_node_list = EF_U32(node + 0xau);
    }
    old_free = g_chain_free_list;
    g_chain_free_list = node;
    EF_U32(node + 0xau) = old_free;
}

/* 0x1e3c4, 176 bytes. Re-roll the strength of every entry whose spot is occupied, per list node. */
void reroll_list_entries_1e3c4(void)
{
    ef_addr32 node = g_campaign_targets.head;

    while (node != 0) {
        int16_t cell = (int16_t)read_plane_cell(0, (int32_t)EF_U32(node + 0x16u), (int32_t)EF_U32(node + 0x1au));
        ef_addr32 entry;
        int32_t i;

        if ((uint32_t)open_entry_cd150(cell) == 0)
            guest_report_parser_enum_error(0x00181a44u, EF_U32(node + 0x16u), EF_U32(node + 0x1au));
        entry = EF_U32(node + 0x2cu);
        for (i = 0; i < ((int32_t)EF_U32(node + 0x28u) >> 16); i++) {
            if (point_in_entry_boxes_1e214(cell, (int32_t)EF_U32(entry + 5u) >> 16,
                               (int32_t)EF_U32(entry + 9u) >> 16, (int32_t)EF_U32(entry + 7u) >> 16) != 0)
                EF_U8(entry + 5u) = (uint8_t)(100 - (int16_t)cursor_table_word());
            entry += 0x15u;
        }
        node = EF_U32(node + 4u);
    }
}

/* 0x28830, 90 bytes. Load the shapes "explode.3" and "explode2.3" and put
 * the ten 14-byte nodes at 0x19b8d0 on the free list. */
void init_explosion_nodes(void)
{
    uint32_t previous = g_chain_free_list;
    int16_t i;
    EF_U16(0x0019b8c0u) = (uint16_t)load_shape_de864(0x001823ccu);
    EF_U16(0x0019b8c2u) = (uint16_t)load_shape_de864(0x001823d8u);
    previous = 0;
    g_effect_node_list = 0;
    EF_U32(0x0019b8c8u) = 0;
    for (i = 0; i < 10; ++i) {
        uint32_t entry = (uint32_t)(int32_t)i * 14u + 0x0019b8d0u;
        EF_U32(entry + 0xau) = previous;
        previous = entry;
    }
    g_chain_free_list = previous;
}
