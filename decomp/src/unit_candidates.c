/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Nearest and next units for a target or a view. */

#include <math.h>
#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x18a68, 222 bytes. Advance the scene-node scan cursor (word 0x211ae2, starting at 0x2001) for the unit whose index is the signed word at 0x1f71ca: step through the nodes (0x8ffe8) until one has its position (three ints scaled by the double at 0x181830, taken from the 0x45-byte records at 0x1a14f8 indexed by the high word of node +0x36) within the distance (double 0x181838) of the unit's position at +0x49, or the node list runs out (cursor reset to 0x2001, at most twice). */
void scan_nodes_near_unit_18a68(void)
{
    uint32_t unit = lookup_filtered_indexed_object((int32_t)g_watched_unit);
    uint8_t left = 2u, found = 0u;
    double pos[3];
    if (unit == 0u)
        return;
    if (g_scene_scan_cursor == 0u)
        g_scene_scan_cursor = 0x2001u;
    else
        g_scene_scan_cursor = (uint16_t)(g_scene_scan_cursor + 1u);
    unit += 0x49u;
    do {
        uint32_t node = lookup_scene_node((int32_t)(int16_t)g_scene_scan_cursor);
        if (node == 0u) {
            left--;
            g_scene_scan_cursor = 0x2001u;
        } else {
            uint32_t base = g_ground_sites;
            uint32_t rec = base + (uint32_t)((int32_t)(int16_t)EF_U16(node + 0x38u) * 0x45);
            double k = 2.4384;
            pos[0] = (double)(int32_t)EF_U32(rec + 0xfu) * k;
            pos[1] = (double)(int32_t)EF_U32(rec + 0x7u) * k;
            pos[2] = (double)(int32_t)EF_U32(rec + 0xbu) * k;
            if (distance_2d_b415c((uint32_t)(uintptr_t)pos, unit) < 140000.0)
                found = 1u;
            else
                g_scene_scan_cursor = (uint16_t)(g_scene_scan_cursor + 1u);
        }
    } while (!found && left != 0u);
}

/* 0x5eaa4, 276 bytes. Advance the nearest-record scan: for the current index compute the squared distance to the view position and, when it beats the best so far, make it current and run the 0x5ebb8 update. */
void scan_nearest_record_5eaa4(void)
{
	int16_t cx = g_feature_scan_index;
	int16_t di = g_nearest_feature_index;
	ef_addr32 base, rec;
	int32_t dx, dy, dist;

	if (cx >= g_table_slot_count)
		cx = 0;
	base = g_route_roster;
	if (base != 0u) {
		if (di >= 0) {
			rec = base + (uint32_t)((int32_t)di * 34);
			dx = EF_S32(rec + 8u) - (g_player_x >> 11);
			dy = EF_S32(rec + 0xcu) - (g_player_y >> 11);
			g_nearest_feature_distance = (int32_t)(dx * dx + dy * dy);
		}
		rec = base + (uint32_t)((int32_t)cx * 34);
		dx = EF_S32(rec + 8u) - (g_player_x >> 11);
		dy = EF_S32(rec + 0xcu) - (g_player_y >> 11);
		dist = dx * dx + dy * dy;
		if (dist < g_nearest_feature_distance && cx != di) {
			g_nearest_feature_distance = (int32_t)dist;
			EF_U16(0x001a6cfeu) = (uint16_t)cx;
			g_feature_scan_index = (int16_t)cx;
			g_nearest_feature_index = (int16_t)cx;
			g_active_coordinate_source = rec;
			g_tactical_feature_source = EF_U32(rec + 0x16u);
			rebuild_tactical_feature_segments_5ebb8();
			di = g_nearest_feature_index;
			cx = g_feature_scan_index;
		}
		cx++;
	}
	g_nearest_feature_index = (int16_t)di;
	g_feature_scan_index = (int16_t)cx;
}

/* 0x5ee80, 198 bytes. Find the entry (0x54-byte records at 0x1a6b3c, count byte at [[0x1a6b08] + 0x13]) whose position is within 0x7fff of the view origin (0x1a5bec, 0x1a5be8) and whose offset, rotated by the record's angle, lies inside the limits at +0x1a6b44/46; returns [0x1a6b08] for the first hit, else 0. Does nothing while [0x1a6b04] is zero. */
ef_addr32 find_entry_in_range_5ee80(void)
{
    int16_t i;
    int16_t n;
    if (g_tactical_feature_source == 0u)
        return 0u;
    n = (int16_t)EF_U8(g_active_coordinate_source + 0x13u);
    for (i = 0; i < n; i++) {
        uint32_t rec = (uint32_t)(int32_t)i * 0x54u;
        int32_t dx = (int32_t)((uint32_t)g_player_x - EF_U32(0x001a6b3cu + rec));
        int32_t dy = (int32_t)((uint32_t)g_player_y - EF_U32(0x001a6b40u + rec));
        uint16_t out[2];
        if (dx >= 0x7fff || dy >= 0x7fff)
            continue;
        load_sincos_dc7bc(EF_U16(0x001a6b48u + rec));
        rotate_point_dc7e4((uint32_t)(uintptr_t)out, (int16_t)dx, (int16_t)dy);
        if ((int32_t)(int16_t)EF_U16(0x001a6b44u + rec) > (int32_t)abs_a28f2((int16_t)out[0])
            && (int32_t)(int16_t)EF_U16(0x001a6b46u + rec) > (int32_t)abs_a28f2((int16_t)out[1]))
            return g_active_coordinate_source;
    }
    return 0u;
}

/* 0x65c1c, 249 bytes. Pick the nearest unit of kind 3 (0x6acc) to the viewpoint (dwords 0x1a5bec, 0x1a5bf0, 0x1a5be8 divided by 256) among the ring of units walked with 0x663a4(.., 1), starting from the first, and store its id in word 0x1a8242 (0xffff when there is none or the selected object, high word of 0x1f71c8, is missing). The squared distance uses the signed high words of the unit's first three dwords. */
void pick_nearest_tanker_65c1c(void)
{
    ef_addr32 sel = lookup_filtered_indexed_object(g_watched_unit);
    int32_t first = -1;
    int32_t best = -1;
    int32_t bestd = 0x7fffffff;
    int32_t id;
    g_nearest_tanker_unit = 0xffffu;
    if (sel == 0u)
        return;
    id = (int16_t)find_next_unit_663a4((uint32_t)-1, 1u);
    while (id != (int16_t)first) {
        ef_addr32 u;
        if (first == -1)
            first = id;
        u = lookup_filtered_indexed_object(id);
        if ((uint8_t)object_category(u) == 3u) {
            int32_t x = (int32_t)EF_U32(u) >> 16;
            int32_t y = (int32_t)EF_U32(u + 4u) >> 16;
            int32_t z = (int32_t)EF_U32(u + 8u) >> 16;
            int32_t dy = y - (g_player_height >> 8);
            int32_t dx = x - (g_player_x >> 8);
            int32_t dz = z - (g_player_y >> 8);
            int32_t d = dx * dx + dy * dy + dz * dz;
            if (d <= bestd) {
                bestd = d;
                best = id;
            }
        }
        id = (int16_t)find_next_unit_663a4((uint32_t)id, 1u);
    }
    g_nearest_tanker_unit = (uint16_t)best;
}

/* 0x65d24, 235 bytes. Advance the target cursor 0x1a820c to the next visible candidate for the selected object (high word of 0x1f71c8, looked up with 0x7489c; when it is missing the cursor is cleared). Step through the ring (0x907f0, wrapping at most once more) until a node passes: 0x2e910(side byte of the owner record, node byte +0x3e) is true, bit 2 of node+0x30 is clear, both |dx| and |dz| to the object are below 0x486c00 and the line of sight request 0x66bf4 is false. If none passes the previous cursor is restored. */
void next_target_65d24(void)
{
    ef_addr32 obj = lookup_filtered_indexed_object(g_watched_unit);
    ef_addr32 saved;
    uint8_t wraps = 0u;
    uint8_t found = 0u;
    if (obj == 0u) {
        g_tactical_target = 0u;
        return;
    }
    saved = g_tactical_target;
    do {
        ef_addr32 cur = next_scene_node_with_active_children(g_tactical_target);
        g_tactical_target = cur;
        if (cur == 0u) {
            cur = next_scene_node_with_active_children(0u);
            g_tactical_target = cur;
            wraps++;
        }
        cur = g_tactical_target;
        if (cur != 0u) {
            uint32_t side = (uint8_t)EF_FLIGHT_GROUP(EF_S16(obj + 0x28u))->side;
            if ((uint8_t)guest_fn_2e910_x(side, EF_U8(cur + 0x3eu)) != 0u && (EF_U8(cur + 0x30u) & 2u) == 0u &&
                (int32_t)abs_a28f2((int32_t)(EF_U32(cur) - EF_U32(obj))) < 0x486c00 &&
                (int32_t)abs_a28f2((int32_t)(EF_U32(cur + 8u) - EF_U32(obj + 8u))) < 0x486c00 &&
                request_los_66bf4(cur) == 0u)
                found = 1u;
        }
    } while (found == 0u && wraps < 2u);
    if (found == 0u)
        g_tactical_target = saved;
}

/* 0x66b74, 126 bytes. Return 1 when the metric distance (0x23760) from the 8.8 fixed-point position at pos to the reference point is below the radius stored in the table at 0x12bca3 (145-byte rows) for the current unit's selected entry. */
uint8_t within_unit_radius_66b74(uint32_t pos)
{
    uint32_t unit = lookup_filtered_indexed_object((int16_t)g_watched_unit);
    uint8_t vec[12];
    ef_addr32 v = (uint32_t)(uintptr_t)vec;
    int32_t sel;
    int32_t slot;
    int32_t radius;
    if (unit == 0u)
        return 0u;
    sel = EF_S32(unit + 0x1d4u) >> 24;
    slot = EF_S32(unit + (uint32_t)(sel * 3) + 0x198u) >> 24;
    radius = EF_S32(0x0012bca3u + (uint32_t)(slot * 145));
    EF_S32(v) = EF_S32(pos) >> 8;
    EF_S32(v + 4u) = EF_S32(pos + 4u) >> 8;
    EF_S32(v + 8u) = EF_S32(pos + 8u) >> 8;
    return position_delta_metric(v) < radius ? 1u : 0u;
}

/* 0x6a3e4, 223 bytes. Bearing of unit B (EDX, signed id) as seen from unit A (EAX, signed id), returned in ST0; 0.0 when either unit is missing. When B's word +0x146 equals A's id the result is the wrapped angle pi - double +0x148 of B (0xb42f0). Otherwise the vector from A to B (doubles +0x49, +0x51, +0x59) is converted with 0x6a538 and the result is atan2(sqrt(y*y + z*z), x) (0xb4620, with squares from 0xb3fd0 and the root 0xa4470). */
double unit_bearing_6a3e4(uint32_t a, uint32_t b)
{
	int32_t ia = (int32_t)(int16_t)a;
	int32_t ib = (int32_t)(int16_t)b;
	uint32_t ua = lookup_filtered_indexed_object(ia);
	uint32_t ub = lookup_filtered_indexed_object(ib);
	double d[3], o[3], v, w, r;

	if (ua == 0u || ub == 0u)
		return 0.0;
	if (EF_U16(ub + 0x146u) == (uint32_t)ia) {
		memcpy(&v, ef_guest_memory_ptr(ub + 0x148u), 8);
		return wrap_angle_b42f0(3.1415926536 - v);
	}
	memcpy(&v, ef_guest_memory_ptr(ub + 0x49u), 8);
	memcpy(&w, ef_guest_memory_ptr(ua + 0x49u), 8);
	d[0] = v - w;
	memcpy(&v, ef_guest_memory_ptr(ub + 0x51u), 8);
	memcpy(&w, ef_guest_memory_ptr(ua + 0x51u), 8);
	d[1] = v - w;
	memcpy(&v, ef_guest_memory_ptr(ub + 0x59u), 8);
	memcpy(&w, ef_guest_memory_ptr(ua + 0x59u), 8);
	d[2] = v - w;
	guest_fn_6a538_x(ef_guest_address(d), ef_guest_address(o), ib);
	v = square_double_b3fd0(o[1]);
	r = guest_fn_a4470(square_double_b3fd0(o[2]) + v);
	return atan2_b4620(r, o[0]);
}

/* 0x6a760, 202 bytes. Signed distance of unit B (EDX) along the axis from unit A (EAX): look both up (0x6a1b4); when either is missing or they are the same unit the result is 0.0; otherwise take the position difference (B - A, doubles at +0x49/+0x51/+0x59), the axis vector (0x6a6e8) and the separation (0x6a66c), and return -(dot product of difference and axis) / separation, or 0.0 when the separation is not positive. */
double axis_offset_6a760(uint32_t a, uint32_t b)
{
    int16_t ia = (int16_t)a;
    int16_t ib = (int16_t)b;
    ef_addr32 pa = lookup_indexed_object(ia);
    ef_addr32 pb = lookup_indexed_object(ib);
    double axis[3];
    double diff[3];
    double len;
    double xa, xb;
    int i;
    if (pa == 0u || pb == 0u || pa == pb)
        return 0.0;
    for (i = 0; i < 3; i++) {
        memcpy(&xb, ef_guest_memory_ptr(pb + 0x49u + (uint32_t)i * 8u), sizeof xb);
        memcpy(&xa, ef_guest_memory_ptr(pa + 0x49u + (uint32_t)i * 8u), sizeof xa);
        diff[i] = xb - xa;
    }
    unit_axis_difference_6a6e8(ef_guest_address(axis), ia, ib);
    len = unit_distance_6a66c(ia, ib);
    if (0.0 >= len)
        return 0.0;
    return ((-diff[1]) * axis[1] + (-diff[0]) * axis[0] + (-diff[2]) * axis[2]) / len;
}

/* 0x6a8fc, 369 bytes. Choose the nearest valid candidate in the eight-entry candidate list (words at +0x12b, 2 bytes apart; 0xff means empty) of unit AX (signed). A candidate counts when 0x6a82c accepts the pair, the candidate unit exists, has no target (+0x1c) and bit 1 of byte +0x24 clear, each coordinate difference (doubles at +0x49, +0x51, +0x59; truncated by 0x9d72c and made absolute by 0xa28f2) is below the best distance so far and the indexed distance 0x6a5f0 is below it too. The best distance starts at 100000.0; the closest candidate's word is stored in word +0x146 of the unit. Returns 1 when any candidate was chosen, otherwise 0 (also for a missing unit). */
uint32_t pick_nearest_candidate_6a8fc(uint32_t ax)
{
	uint32_t unit, p, other_u;
	int32_t j, other, diff;
	double best = 100000.0, d;
	int found = 0;
	static const uint32_t axis[3] = { 0x49u, 0x51u, 0x59u };
	double a, b;
	int k, skip;

	unit = lookup_filtered_indexed_object((int32_t)(int16_t)ax);
	if (unit == 0u)
		return 0u;
	for (j = 0; j < 8; j++) {
		p = unit + (uint32_t)(j * 2);
		other = (int32_t)EF_U32(p + 0x129u) >> 16;
		if (other == 0xff)
			continue;
		if (is_valid_target_6a82c((int16_t)ax, (int16_t)other) == 0u)
			continue;
		other_u = lookup_filtered_indexed_object(other);
		if (EF_U32(other_u + 0x1cu) != 0u || (EF_U8(other_u + 0x24u) & 2u) != 0u)
			continue;
		skip = 0;
		for (k = 0; k < 3 && !skip; k++) {
			memcpy(&a, ef_guest_memory_ptr(unit + axis[k]), sizeof a);
			memcpy(&b, ef_guest_memory_ptr(other_u + axis[k]), sizeof b);
			diff = (int32_t)truncate_9d72c(a - b);
			diff = (int32_t)abs_a28f2(diff);
			if (!((double)diff < best))
				skip = 1;
		}
		if (skip)
			continue;
		d = indexed_object_distance((int16_t)ax, (int16_t)other);
		if (!(d < best))
			continue;
		EF_U16(unit + 0x146u) = EF_U16(p + 0x12bu);
		best = d;
		found = 1;
	}
	return found ? 1u : 0u;
}

/* 0x6aa70, 316 bytes. Advance the next-object link (word +0x16a, selected through the free-object finder 0x9075c) of unit AX (signed) until an object is found that is close to the unit. Returns 0 for a missing unit. The link is advanced once and the new value remembered; the loop then advances it again and, for a link other than 0xff, looks the object up (0x8ffe8) and, when the class test 0x2e910 (class byte +0x15 of the unit's record, kind byte +0x1d of the object's table row) accepts it and the scaled distance (0x37bc8) is below the double at 0x18638c, sets a found flag. It stops after twice the count in the high half of dword 0x211ade steps (returning 0), when the link wraps back to the remembered value, when the flag is set or when the link reaches 0xff; returns 1 unless the final link is 0xff. */
uint32_t advance_to_nearby_object_6aa70(uint32_t ax)
{
	uint32_t unit, obj, remembered, cls, kind;
	ef_flight_group *rec;
	int32_t steps = 0;
	uint8_t found = 0;
	double d, limit;
	int16_t cur;

	unit = lookup_filtered_indexed_object((int32_t)(int16_t)ax);
	if (unit == 0u)
		return 0u;
	remembered = next_free_object_9075c((uint32_t)((int32_t)EF_U32(unit + 0x168u) >> 16));
	EF_U16(unit + 0x16au) = (uint16_t)remembered;
	for (;;) {
		EF_U16(unit + 0x16au) = (uint16_t)next_free_object_9075c((uint32_t)((int32_t)EF_U32(unit + 0x168u) >> 16));
		cur = (int16_t)((int32_t)EF_U32(unit + 0x168u) >> 16);
		if (cur != 0xff) {
			obj = guest_lookup_object_8ffe8(cur);
			if (obj != 0u) {
				kind = EF_U8(g_ground_sites + (uint32_t)(((int32_t)EF_U32(obj + 0x36u) >> 16) * 0x45) + 0x1du);
				rec = EF_FLIGHT_GROUP(EF_S16(unit + 0x28u));
				cls = (uint8_t)rec->side;
				if ((guest_fn_2e910_x(cls, kind) & 0xffu) != 0u) {
					d = scaled_pair_distance_37bc8(unit + 0x49u, (int16_t)((int32_t)EF_U32(obj + 0x36u) >> 16));
					limit = 36000.0;
					if (d < limit)
						found = 1u;
				}
			}
		}
		steps++;
		if ((int32_t)(int16_t)steps > g_scene_node_count * 2)
			return 0u;
		if ((uint16_t)remembered == EF_U16(unit + 0x16au) || found != 0u
		    || ((int32_t)EF_U32(unit + 0x168u) >> 16) == 0xff)
			break;
	}
	return ((int32_t)EF_U32(unit + 0x168u) >> 16) == 0xff ? 0u : 1u;
}

/* 0x6abac, 331 bytes. Pick a free object for the unit ID (16-bit) from candidate list K (word index into the 69-byte table at dword 0x1a14f8, ten object IDs at +0x28): the first object that exists, has flags 1 and 2 clear in byte +0x30, no owner (dword +0x1c) is stored in the unit's word +0x16a (the object's word +0x16); in the first pass the choice is undone (word 0xff) when one of the seven peers listed in the 202-byte table at dword 0x19bb58 (indexed by the unit's word +0x28, IDs at +0x50) already uses the same value, and the scan continues; a second pass without the peer check follows when nothing was chosen. Returns 1 when an object was assigned, 0 otherwise (also when the unit does not exist). */
uint32_t assign_unit_object_6abac(uint32_t id, uint32_t k)
{
    uint32_t unit = lookup_filtered_indexed_object((int16_t)id);
    int16_t i, j;
    uint16_t found = 0u;
    if (unit == 0u)
        return 0u;
    for (i = 0; i < 10; i++) {
        uint32_t tbl = g_ground_sites + (uint32_t)((int32_t)(int16_t)k * 0x45);
        uint32_t p = guest_lookup_object_8ffe8((int16_t)EF_U16(tbl + 0x28u + (uint32_t)i * 2u));
        if (p == 0u)
            continue;
        if ((EF_U8(p + 0x30u) & 1u) || (EF_U8(p + 0x30u) & 2u))
            continue;
        if (EF_U32(p + 0x1cu) != 0u || found != 0u)
            continue;
        found = 1u;
        EF_U16(unit + 0x16au) = EF_U16(p + 0x16u);
        for (j = 0; j < 7; j++) {
            ef_flight_group *t2 = EF_FLIGHT_GROUP(EF_S16(unit + 0x28u));
            uint32_t peer = lookup_filtered_indexed_object(t2->units[j]);
            if (peer != 0u && peer != unit && EF_U16(peer + 0x16au) == EF_U16(p + 0x16u)) {
                EF_U16(unit + 0x16au) = 0xffu;
                found = 0u;
            }
        }
    }
    if (found == 0u) {
        for (i = 0; i < 10; i++) {
            uint32_t tbl = g_ground_sites + (uint32_t)((int32_t)(int16_t)k * 0x45);
            uint32_t p = guest_lookup_object_8ffe8((int16_t)EF_U16(tbl + 0x28u + (uint32_t)i * 2u));
            if (p == 0u)
                continue;
            if ((EF_U8(p + 0x30u) & 1u) || (EF_U8(p + 0x30u) & 2u))
                continue;
            if (EF_U32(p + 0x1cu) != 0u || found != 0u)
                continue;
            EF_U16(unit + 0x16au) = EF_U16(p + 0x16u);
            found = 1u;
        }
    }
    return found;
}

/* 0x6b344, 137 bytes. For unit id, look up its object; if the table entry (0xca bytes at 0x19bb58) of the object's owner still points back at the unit, enable the owner's grid link and slot, otherwise call 0x46254 with the current owner's word at +0x50. */
void unit_owner_update_6b344(uint32_t unit)
{
    int32_t id = (int32_t)(int16_t)unit;
    ef_addr32 obj = lookup_filtered_indexed_object((int16_t)id);
    int16_t idx;
    if (obj == 0u)
        return;
    idx = EF_S16(obj + 0x28u);
    if (EF_FLIGHT_MEMBER_IS(EF_FLIGHT_GROUP(idx), 0, id)) {
        set_grid_link_state(idx, EF_MODE_DOGFIGHT);
        enable_grid_slot_state(idx);
        enable_grid_slot_activation(idx);
        return;
    }
    {
        int16_t idx2 = EF_S16(g_current_object + 0x28u);
        int32_t w = (int32_t)EF_FLIGHT_GROUP(idx2)->units[0];
        dispatch_unit_event_46254((uint32_t)id, w, 0x1bu, 0u, 0u, 0u);
    }
}

/* 0x88574, 239 bytes. Track the closest candidate for the current target link: for the record REC (EAX) of class other than 1, 0x1f or 0x20 whose link +0x30 equals the target 0x20f150, compute the squared distance (positions >> 8) to the target and, when it beats the best so far (0x20f14c) and REC's byte +0x59 is clear, convert REC to a scene vector (0x88c54), build the player's position (doubles +0x49, +0x51 and +0x59 raised by double 0x18a456) and, unless 0x7b08c rejects the line (nonzero result), remember REC in 0x20f154. */
void track_closest_link_88574(ef_addr32 rec)
{
    uint8_t buf[0x30];
    ef_addr32 player = lookup_filtered_indexed_object(g_watched_unit);
    ef_addr32 t = EF_U32(0x0020f150u);
    uint8_t cls;
    int32_t dx, dy, dz, d2;
    double z, add;
    if (t == 0u)
        return;
    cls = EF_U8(rec + 0x18u);
    if (cls == 1u || cls == 0x1fu || cls == 0x20u)
        return;
    t = EF_U32(0x0020f150u);
    if (EF_U32(rec + 0x30u) != t)
        return;
    dx = ((int32_t)EF_U32(rec) >> 8) - ((int32_t)EF_U32(t) >> 8);
    dy = ((int32_t)EF_U32(rec + 4u) >> 8) - ((int32_t)EF_U32(t + 4u) >> 8);
    dz = ((int32_t)EF_U32(rec + 8u) >> 8) - ((int32_t)EF_U32(t + 8u) >> 8);
    d2 = dx * dx + dy * dy + dz * dz;
    if (d2 >= (int32_t)EF_U32(0x0020f14cu))
        return;
    EF_U32(0x0020f14cu) = (uint32_t)d2;
    if (EF_U8(rec + 0x59u) != 0u)
        return;
    convert_scene_vector(rec, ef_guest_address(buf));
    memcpy(buf + 0x18, ef_guest_memory_ptr(player + 0x49u), 16u);
    memcpy(&z, ef_guest_memory_ptr(player + 0x59u), sizeof z);
    add = -3.0;
    z = z + add;
    memcpy(buf + 0x28, &z, sizeof z);
    if ((uint8_t)store_scaled_vectors_7b08c((uint32_t)(uintptr_t)(buf + 0x18), (uint32_t)(uintptr_t)buf) == 0u)
        g_followed_weapon = rec;
}

/* 0x90940, 297 bytes. Find the id of the first object near POS (EAX; three dwords): scan the 0x45-byte records (count word 0x1a1506, table at [0x1a14f8], index 0xff skipped) whose byte +0x1c is at least 0x1b and byte +0 is 1, and for each of their ten 2-byte object ids (words from +0x28) look the object up (0x8ffe8); objects without flag 2 in byte +0x30 and within 0x40000 of POS on every axis (|difference| via 0xa28f2) that pass the visibility test 0xd0470 (hull id = high half of dword +0x1e, position >> 8) return their word +0x16. Returns 0 when none qualifies. */
uint32_t find_object_near_90940(ef_addr32 pos)
{
    int16_t k;
    int16_t j;
    for (k = 0; k < g_map_row_count; k++) {
        ef_addr32 rec;
        if (k == 0xff)
            continue;
        rec = g_ground_sites + (uint32_t)((int32_t)k * 0x45);
        if ((int32_t)EF_U8(rec + 0x1cu) < 0x1b)
            continue;
        if (EF_U8(rec) != 1u)
            continue;
        for (j = 0; j < 10; j++) {
            ef_addr32 ent = g_ground_sites + (uint32_t)((int32_t)k * 0x45) + (uint32_t)((int32_t)j * 2);
            ef_addr32 obj;
            if (EF_U16(ent + 0x28u) == 0u)
                continue;
            obj = lookup_scene_node((int16_t)EF_U16(ent + 0x28u));
            if (obj == 0u)
                continue;
            if ((EF_U8(obj + 0x30u) & 2u) != 0u)
                continue;
            if ((int32_t)abs_a28f2(EF_U32(obj) - EF_U32(pos)) >= 0x40000)
                continue;
            if ((int32_t)abs_a28f2(EF_U32(obj + 4u) - EF_U32(pos + 4u)) >= 0x40000)
                continue;
            if ((int32_t)abs_a28f2(EF_U32(obj + 8u) - EF_U32(pos + 8u)) >= 0x40000)
                continue;
            if (segment_hits_object_d0470((int32_t)EF_U32(obj + 0x1eu) >> 16, (int32_t)EF_U32(obj) >> 8,
                               (int32_t)EF_U32(obj + 4u) >> 8, (int32_t)EF_U32(obj + 8u) >> 8) != 0u)
                return EF_U16(obj + 0x16u);
        }
    }
    return 0u;
}
