/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The ground sites, their mounts and followers. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x26744, 539 bytes. Steer the moving record REC (EAX): turn its heading word +0xe towards the target. The owner is entry (signed word +0x38) of the 69-byte table at dword 0x1a14f8 and the mount record M is found as in 0x26960 (0x8ffe8). The turn gain is the word at 0x123811 + 164 * byte +0x3a. With byte +0x3b zero the bearing (0xb3b1c) goes to the point (dwords 0x19b388 / 0x19b390 minus the record's +0 / +8, >> 8); otherwise the bearing is taken in the mount's frame from the clamped (+-0x3fff) offsets to the target (dwords +0x54 / +0x5c, 0x19b380 / 0x19b384) plus M's heading. The turn is (bearing - heading) * gain / 0x7fff, quartered when the new heading would be farther from M's heading than the current one, and zeroed for a controlled owner (dword owner +0x18 byte +0xc) when byte +0x3a is below 0x1b or both offsets are below 10. Word +0x24 receives the turn and word +0xe grows by turn * ticks (word 0x127d92). */
void steer_record_26744(ef_addr32 rec)
{
	int32_t w = (int32_t)EF_U32(rec + 0x36u) >> 16;
	uint32_t owner = g_ground_sites + (uint32_t)(w * 69);
	uint32_t m = EF_U8(rec + 0x3bu);
	uint32_t n = EF_U8(rec + 0x3au);
	uint32_t fid, t, ctl, idx;
	int32_t dx, dz, gain, turn, a, ang;
	int16_t di;
	uint32_t e1, e2;

	if (EF_U8(0x00125996u + (uint32_t)EF_U8(owner + 0x25u) * 70u + m * 7u) == 0u)
		fid = EF_U32(owner + 0x26u) >> 16;
	else
		fid = EF_U32(owner + m * 2u + 0x24u) >> 16;
	t = lookup_scene_node((int32_t)fid);
	gain = (int16_t)EF_U16(n * 164u + 0x00123811u);
	dx = ((int32_t)EF_U32(0x0019b388u) - (int32_t)EF_U32(rec)) >> 8;
	dz = ((int32_t)EF_U32(0x0019b390u) - (int32_t)EF_U32(rec + 8u)) >> 8;
	if (m == 0u) {
		ang = (int32_t)(int16_t)angle_of_b3b1c((uint32_t)(int32_t)(int16_t)dx, (uint32_t)(int32_t)(int16_t)dz);
		ang = (int16_t)ang;
	} else {
		g_steer_offset_z = EF_U32(rec + 0x5cu) - EF_U32(rec + 8u);
		g_steer_offset_x = EF_U32(rec + 0x54u) - EF_U32(rec);
		if (g_steer_offset_z > 0x3fff)
			g_steer_offset_z = 0x3fffu;
		if (g_steer_offset_z < -0x3fff)
			g_steer_offset_z = (uint32_t)-0x3fff;
		if (g_steer_offset_x > 0x3fff)
			g_steer_offset_x = 0x3fffu;
		if (g_steer_offset_x < -0x3fff)
			g_steer_offset_x = (uint32_t)-0x3fff;
		idx = (uint32_t)EF_U16(t + 0xeu) >> 3;
		a = (((int32_t)(int16_t)EF_U16(0x00142e08u + idx * 2u) * g_steer_offset_x) -
		     ((int32_t)(int16_t)EF_U16(0x00141e08u + idx * 2u) * g_steer_offset_z)) >> 15;
		if (a > 0x3fff)
			a = 0x3fff;
		if (a < -0x3fff)
			a = -0x3fff;
		ang = (int32_t)(uint16_t)((uint16_t)angle_of_b3b1c((uint32_t)a, 0x3fffu) + EF_U16(t + 0xeu));
	}
	di = (int16_t)(uint16_t)((uint16_t)ang - EF_U16(rec + 0xeu));
	turn = ((int32_t)di * gain) / 0x7fff;
	di = (int16_t)(EF_U16(rec + 0xeu) + (uint32_t)turn);
	e1 = abs_a28f2(((int32_t)EF_U32(rec + 0xcu) >> 16) - ((int32_t)EF_U32(t + 0xcu) >> 16));
	e2 = abs_a28f2((int32_t)di - ((int32_t)EF_U32(t + 0xcu) >> 16));
	if ((int32_t)e1 < (int32_t)e2)
		turn = turn / 4;
	ctl = EF_U32(EF_U32(rec + 0x34u) + 0x18u);
	if (EF_U8(ctl + 0xcu) != 0u) {
		if ((int32_t)EF_U8(rec + 0x3au) < 0x1b ||
		    (g_steer_offset_x < 0xa && g_steer_offset_z < 0xa))
			turn = 0;
	}
	EF_U16(rec + 0x24u) = (uint16_t)turn;
	EF_U16(rec + 0xeu) = (uint16_t)(EF_U16(rec + 0xeu) + (uint16_t)(turn * (int32_t)g_simulation_tick_step));
}

/* 0x26960, 483 bytes. Update the speed (dword +0x12) of the moving record REC (EAX) towards its target and advance it. The limit L is the signed word at 0x123813 + 164 * byte +0x3a. Three cases: when the owner's controller (dword owner +0x18, byte +0xc) is set and byte +0x3a is below 0x1b the speed is reduced by ticks * L / 100 (not below 0); when byte +0x3b is zero it grows by ticks * L / 100 up to 3 * L / 5; otherwise the position error to the target (dwords +0x54 - +0, +0x5c - +8, clamped to +-0x3fff) is projected onto the mount record's heading (word +0xe, sine/cosine tables 0x141e08 / 0x142e08), scaled (>> 15, / 64, clamped to +-L) and added to the mount record's speed (dword +0x12) with the result capped at L and floored at 0. Finally the record is advanced by speed * ticks (0xcef3c with +0xc). */
void update_record_speed_26960(ef_addr32 rec)
{
	uint32_t owner = EF_U32(rec + 0x34u);
	uint32_t n = EF_U8(rec + 0x3au);
	uint32_t m = EF_U8(rec + 0x3bu);
	uint32_t t, ctl, idx;
	int32_t lim, q, a, b, x, speed, ticks;
	uint32_t fid;

	if (EF_U8(0x00125996u + (uint32_t)EF_U8(owner + 0x25u) * 70u + m * 7u) == 0u)
		fid = EF_U32(owner + 0x26u) >> 16;
	else
		fid = EF_U32(owner + m * 2u + 0x24u) >> 16;
	t = lookup_scene_node((int32_t)fid);
	lim = (int32_t)EF_U32(n * 164u + 0x00123811u) >> 16;
	ctl = EF_U32(EF_U32(rec + 0x34u) + 0x18u);
	ticks = (int32_t)g_simulation_tick_step;
	if (EF_U8(ctl + 0xcu) != 0u && (int32_t)n < 0x1b) {
		q = (ticks * lim) / 100;
		speed = (int32_t)EF_U32(rec + 0x12u) - q;
		EF_U32(rec + 0x12u) = (uint32_t)speed;
		if (speed < 0)
			EF_U32(rec + 0x12u) = 0u;
	} else if (EF_U8(rec + 0x3bu) == 0u) {
		q = (ticks * lim) / 100;
		speed = (int32_t)EF_U32(rec + 0x12u) + q;
		EF_U32(rec + 0x12u) = (uint32_t)speed;
		if (lim * 3 / 5 < speed)
			EF_U32(rec + 0x12u) = (uint32_t)(lim * 3 / 5);
	} else {
		a = (int32_t)EF_U32(rec + 0x5cu) - (int32_t)EF_U32(rec + 8u);
		b = (int32_t)EF_U32(rec + 0x54u) - (int32_t)EF_U32(rec);
		g_steer_offset_z = (uint32_t)a;
		g_steer_offset_x = (uint32_t)b;
		if (g_steer_offset_z > 0x3fff)
			g_steer_offset_z = 0x3fffu;
		if (g_steer_offset_z < -0x3fff)
			g_steer_offset_z = (uint32_t)-0x3fff;
		if (g_steer_offset_x > 0x3fff)
			g_steer_offset_x = 0x3fffu;
		if (g_steer_offset_x < -0x3fff)
			g_steer_offset_x = (uint32_t)-0x3fff;
		idx = (uint32_t)EF_U16(t + 0xeu) >> 3;
		x = (((int32_t)(int16_t)EF_U16(0x00141e08u + idx * 2u) * g_steer_offset_x) +
		     ((int32_t)(int16_t)EF_U16(0x00142e08u + idx * 2u) * g_steer_offset_z)) >> 15;
		q = x / 64;
		if (q > lim)
			q = lim;
		if (q < -lim)
			q = -lim;
		speed = (int32_t)EF_U32(t + 0x12u) + q;
		EF_U32(rec + 0x12u) = (uint32_t)speed;
		if (lim < speed)
			EF_U32(rec + 0x12u) = (uint32_t)lim;
		if (0 > (int32_t)EF_U32(rec + 0x12u))
			EF_U32(rec + 0x12u) = 0u;
	}
	advance_position_cef3c(rec, rec + 0xcu, (uint32_t)((int32_t)g_simulation_tick_step * (int32_t)EF_U32(rec + 0x12u)));
}

/* 0x3739c, 250 bytes. Compact the nine slot words (+0x28, stride 0x45 per group in the table 0x1a14f8) of the group UNIT: a slot is kept when it names a live record (0x8ffe8) without flag 2; an empty or dead slot is replaced by the next nonempty slot, whose record then gets the new slot index in byte +0x3b. */
void compact_slots_3739c(int32_t unit)
{
    int16_t u = (int16_t)unit;
    uint32_t tbl = g_ground_sites;
    int32_t k;
    for (k = 0; k < 9; k++) {
        uint32_t base = tbl + (uint32_t)((int32_t)u * 0x45);
        uint16_t w = EF_U16(base + (uint32_t)k * 2u + 0x28u);
        uint32_t rec;
        int32_t j;
        if (w != 0u) {
            rec = lookup_scene_node((uint32_t)(int32_t)(int16_t)w);
            if (rec != 0u && (EF_U8(rec + 0x30u) & 2u) == 0u)
                continue;
        }
        j = k + 1;
        while (EF_U16(base + (uint32_t)j * 2u + 0x28u) == 0u && j * 2 < 0x12)
            j++;
        if (j < 9) {
            EF_U16(base + (uint32_t)k * 2u + 0x28u) = EF_U16(base + (uint32_t)j * 2u + 0x28u);
            rec = lookup_scene_node((uint32_t)(int32_t)(int16_t)EF_U16(base + (uint32_t)k * 2u + 0x28u));
            if (rec != 0u)
                EF_U8(rec + 0x3bu) = (uint8_t)k;
            EF_U16(base + (uint32_t)j * 2u + 0x28u) = 0u;
        }
    }
}

/* 0x381a0, 225 bytes. Update the follower record INDEX (AX; 69 byte records at 0x1a14f8): fetch the scene object of the word +0x26 >> 16 (0x8ffe8), copy its position >> 8 into +7, +0xb, +0xf and, if the record has a link (+0x18) with the position at its +0, +4, +8, measure the squared distance (saturated to 0x7fffffff when any axis differs by 0x8000 or more). Within 0x800 the link is refreshed with 0x3856c, except that a link of kind 1 (+0xc) is skipped when its stamp +0xd is -1 or above the clock 0x1a14f0. */
void update_follower_381a0(uint32_t index)
{
    ef_addr32 rec = g_ground_sites + (uint32_t)((int32_t)(int16_t)index * 69);
    ef_addr32 u = guest_lookup_object_8ffe8((int32_t)EF_U32(rec + 0x26u) >> 16);
    ef_addr32 link;
    int32_t dx, dy, dz, d2;
    if (u == 0u)
        return;
    EF_U32(rec + 7u) = (uint32_t)((int32_t)EF_U32(u) >> 8);
    EF_U32(rec + 0xbu) = (uint32_t)((int32_t)EF_U32(u + 4u) >> 8);
    EF_U32(rec + 0xfu) = (uint32_t)((int32_t)EF_U32(u + 8u) >> 8);
    link = EF_U32(rec + 0x18u);
    if (link == 0u)
        return;
    dx = ((int32_t)EF_U32(u) >> 8) - (int32_t)EF_U32(link);
    dy = ((int32_t)EF_U32(u + 4u) >> 8) - (int32_t)EF_U32(link + 4u);
    dz = ((int32_t)EF_U32(u + 8u) >> 8) - (int32_t)EF_U32(link + 8u);
    if ((int32_t)abs_a28f2(dx) < 0x8000 && (int32_t)abs_a28f2(dy) < 0x8000 && (int32_t)abs_a28f2(dz) < 0x8000)
        d2 = dx * dx + dy * dy + dz * dz;
    else
        d2 = 0x7fffffff;
    if (d2 > 0x800)
        return;
    link = EF_U32(rec + 0x18u);
    if (EF_U8(link + 0xcu) == 1u) {
        int32_t stamp = (int32_t)EF_U32(link + 0xdu);
        if (stamp == -1 || stamp > g_follower_clock)
            return;
    }
    refresh_link_pointer(rec);
}

/* 0x385cc, 140 bytes. (ret 8) Append a new 0x19-byte node to the list for slot idx (heads at 0x19f5b0, next at +0x15, previous at +0x11) and fill it from the arguments (+0 ebx, +4 ecx, +0xc byte edx, +8 and +0xd the two stack arguments). Reports an error through 0x132a74 when idx is not below 0x1a1504. */
void append_list_node_385cc(uint32_t idx, uint32_t byte_val, uint32_t val0, uint32_t val4, uint32_t s0, uint32_t s1)
{
    uint32_t node;
    uint32_t slot;
    uint32_t head;
    if ((int16_t)idx >= (int16_t)EF_U16(0x001a1504u)) {
        guest_callptr1_x(g_gui_error_hook, 0x00183464u);
        return;
    }
    node = guest_callptr_eax_ret_x(g_allocation_callback, 0x19u);
    slot = 0x0019f5b0u + (uint32_t)((int32_t)(int16_t)idx) * 4u;
    head = EF_U32(slot);
    if (head != 0u) {
        uint32_t p = head;
        while (EF_U32(p + 0x15u) != 0u)
            p = EF_U32(p + 0x15u);
        EF_U32(p + 0x15u) = node;
        EF_U32(node + 0x11u) = p;
    } else {
        EF_U32(slot) = node;
        EF_U32(node + 0x11u) = head;
    }
    EF_U32(node + 0x15u) = 0u;
    EF_U32(node) = val0;
    EF_U32(node + 4u) = val4;
    EF_U8(node + 0xcu) = (uint8_t)byte_val;
    EF_U32(node + 8u) = s0;
    EF_U32(node + 0xdu) = s1;
}

/* 0x39874, 227 bytes. Proximity level of the point (X = EAX word, Y = EDX word signed, Z = EBX word) to the reference position (dwords 0x19e5b5, 0x19e5b9, 0x19e5bd, each >> 8): take the largest axis distance (capped at 250), turn it into a percentage 100*(250-d)/250 (low byte, capped at 100) and raise the maximum in word 0x12651c to it. */
void update_proximity_39874(uint32_t x, uint32_t y, uint32_t z)
{
    uint32_t rx = (uint32_t)((int32_t)(uint32_t)g_key_view_eye[0] >> 8);
    uint32_t ry = (uint32_t)((int32_t)(uint32_t)g_key_view_eye[1] >> 8);
    uint32_t rz = (uint32_t)((int32_t)(uint32_t)g_key_view_eye[2] >> 8);
    uint32_t best = abs_a28f2((int32_t)((x & 0xffffu) - (rx & 0xffffu)));
    int32_t e, q;
    uint8_t al;
    if ((int32_t)abs_a28f2((int32_t)(int16_t)y - (int32_t)(ry & 0xffffu)) > (int32_t)(int16_t)best)
        best = abs_a28f2((int32_t)(int16_t)y - (int32_t)(ry & 0xffffu));
    if ((int32_t)abs_a28f2((int32_t)((z & 0xffffu) - (rz & 0xffffu))) > (int32_t)(int16_t)best)
        best = abs_a28f2((int32_t)((z & 0xffffu) - (rz & 0xffffu)));
    if ((int32_t)(int16_t)best > 0xfa)
        best = 0xfau;
    e = 0xfa - (int32_t)(int16_t)best;
    q = (e * 100) / 0xfa;
    al = (uint8_t)q;
    if (al > 0x64u)
        al = 0x64u;
    if ((int16_t)al > g_proximity_flash_level)
        g_proximity_flash_level = al;
}

/* 0x39cb4, 238 bytes. Distance between the player unit (word 0x1f71ca) and the unit named by 0x1a823e, from the position longs (+0, +4, +8) scaled by >> 8; any axis difference above 0x444 (or a negative sum) saturates the squared distance at 0x123210. Stores 100 * sqrt / 0x444 as a word at OUT_PCT and asks 0x86968 to fill the two-word result at OUT; when it declines both words become 0xffff. */
void compute_unit_distance_39cb4(uint32_t out, uint32_t out_pct)
{
    uint32_t a = lookup_filtered_indexed_object(g_watched_unit);
    uint32_t b = lookup_filtered_indexed_object(g_target_unit);
    int32_t dx;
    int32_t dy;
    int32_t dz;
    int32_t d2;
    int32_t root;
    if (a == 0u || b == 0u)
        return;
    dx = (int32_t)(EF_U32(a) - EF_U32(b)) >> 8;
    dy = (int32_t)(EF_U32(a + 8u) - EF_U32(b + 8u)) >> 8;
    dz = (int32_t)(EF_U32(a + 4u) - EF_U32(b + 4u)) >> 8;
    if (dx > 0x444 || dy > 0x444 || dz > 0x444)
        d2 = 0x123210;
    else
        d2 = dy * dy + dx * dx + dz * dz;
    if (d2 > 0x123210 || d2 < 0)
        d2 = 0x123210;
    root = (int32_t)(uint16_t)guest_square_root_of(d2);
    EF_U16(out_pct) = (uint16_t)((root * 100) / 0x444);
    if (d2 > 0x123210 || d2 < 0)
        d2 = 0x123210;
    if (project_gun_impact_86968(d2, out) == 0u) {
        EF_U16(out) = 0xffffu;
        EF_U16(out + 2u) = 0xffffu;
    }
}

/* 0x3a148, 288 bytes. Occasionally (1 in 100, or always in mode 3 of 0x125846) advance the follow slot of the unit A's owner target: the target unit (record word +0x50 of the owner record) must exist and 0x1a1506 be nonzero; its counter word in the table 0x1a1860 (indexed by byte +0x187) is incremented and wraps to 0 at the limit 0x1a1506. For an active entry of the table 0x1a14f8 (byte +0x13) that belongs to another owner (word +0x1d against the owner word +0x15), an entry whose byte +1 is 0xff is taken over through 0x39edc when 0x3a268 allows, otherwise 0x3a000 is called. */
void advance_follow_slot_3a148(int32_t a)
{
    int16_t ia = (int16_t)a;
    ef_flight_group *owner = EF_FLIGHT_GROUP(ia);
    uint32_t unit = lookup_filtered_indexed_object(owner->units[0]);
    uint32_t r;
    uint32_t cnt;
    uint32_t e;
    int32_t v;
    if (unit == 0u || (uint16_t)g_map_row_count == 0u)
        return;
    r = half_word_9c960() & 0xffffu;
    if (r % 100u == 0u && g_frontend_connection_mode != 3u)
        return;
    cnt = g_slot_pointer_table + (uint32_t)EF_U8(unit + 0x187u) * 4u;
    EF_U16(cnt)++;
    if (g_map_row_count <= (int16_t)EF_U16(cnt))
        EF_U16(cnt) = 0u;
    v = (int16_t)EF_U16(cnt);
    e = g_ground_sites + (uint32_t)(v * 0x45);
    if (EF_U8(e + 0x13u) == 0u)
        return;
    if ((uint16_t)owner->side == EF_U16(e + 0x1du))
        return;
    if (EF_U8(e + 1u) == 0xffu) {
        if ((guest_fn_3a268_x((uint32_t)v) & 0xffu) != 0u)
            report_nearest_object_39edc((uint32_t)(int32_t)ia, (uint32_t)v);
    } else {
        update_external_track_3a000(ia, (int16_t)v);
    }
}

/* 0x266f8, 74 bytes. */
void clear_part_flags_266f8(ef_addr32 object)
{
    uint8_t i;

    steer_record_26744(object);
    update_record_speed_26960(object);
    for (i = 0; i < EF_U8(0x00123819u + (uint32_t)EF_U8(object + 0x3au) * 0xa4u); i++) {
        EF_U8(EF_U32(object + 0x48u) + (uint32_t)i * 0x44u + 0x16u) &= 0xfbu;
        update_scene_weapon_26b60(EF_S16(object + 0x16u), i);
    }
}

/* 0x37b44, 129 bytes. Index of the last 0x45-byte record whose position cell is (x, y), or 0xff. */
uint32_t find_record_at_cell_37b44(int16_t x, int16_t y)
{
    ef_addr32 table = g_ground_sites;
    uint32_t found = 0xff;
    int16_t i;

    for (i = 0; i < g_map_row_count; i++) {
        ef_addr32 record = table + (uint32_t)((int32_t)i * 0x45);

        if ((int32_t)EF_U32(record + 7u) / 2048 == (int32_t)x && (int32_t)EF_U32(record + 0xbu) / 2048 == (int32_t)y)
            found = (uint32_t)(int32_t)i;
    }
    return found;
}

/* Call the original allocator stored at 0x12dd9c. */
static uint32_t call_allocator_12dd9c(uint32_t bytes, uint32_t flags)
{
    return guest_callptr_eax_ret_x(g_allocation_callback, bytes);
}

/* 0x372d4, 53 bytes. Allocate and zero a table of count+1 records of 0x45 bytes. */
void alloc_record_table_372d4(int16_t count)
{
    int32_t total = (int32_t)count + 1;
    uint32_t bytes = (uint32_t)total * 0x45u;

    EF_U32(0x001a14f4u) = (uint32_t)total;
    g_ground_sites = call_allocator_12dd9c(bytes, 0);
    guest_fn_b3fb0(g_ground_sites, 0, bytes);
    g_map_row_count = 0;
}

/* 0x3730c, 141 bytes. Take the next 69-byte record of the table, linking it to the previous one. */
uint32_t take_table_record_3730c(void)
{
    int32_t index = g_map_row_count;
    ef_addr32 table;
    ef_addr32 record;
    uint16_t counter;

    if (index >= (int32_t)EF_U32(0x001a14f4u))
        return 0;
    if (g_ground_sites == 0)
        ui_report_missing_record(0x00183334u);
    index = g_map_row_count;
    table = g_ground_sites;
    record = table + (uint32_t)(index * 69);
    EF_U32(record + 0x40u) = 0;
    if (g_map_row_count > 0)
        EF_U32(table + (uint32_t)((index - 1) * 69) + 0x40u) = record;
    counter = (uint16_t)g_map_row_count;
    g_map_row_count = (uint16_t)(counter + 1u);
    return counter;
}

/* 0x3a268, 94 bytes. Return 1 when the cell found for the 69-byte record's coordinates (dwords at +7/+0xf divided by 2048) differs from the record's expected cell (word +0x1d). */
uint32_t cell_changed_3a268(uint32_t index)
{
    uint32_t rec = g_ground_sites + (uint32_t)((int32_t)(int16_t)index * 69);
    int16_t pt[2];
    uint32_t cell;
    pt[0] = (int16_t)((int32_t)EF_S32(rec + 0xfu) / 2048);
    pt[1] = (int16_t)((int32_t)EF_S32(rec + 7u) / 2048);
    cell = guest_fn_85bc8_x((uint32_t)(uintptr_t)pt) & 0xffu;
    return cell != EF_U16(rec + 0x1du);
}
