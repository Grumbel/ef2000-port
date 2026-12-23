/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Engagements between flights and their states. */

#include <math.h>
#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x168d8, 169 bytes. Try an engagement of record A (EAX) against record B (EDX); SKIP (BL) suppresses the actual attack. Proceeds only when B is within range (0x16b0c) and A's best weapon value (0x16bac) is not below the distance stored by it at 0x197df0. While the word 0x126518 is zero and either record passes 0x17474, byte 0x1f9011 is set instead; otherwise, unless SKIP, a best-weapon type of 1 first runs 0x16c7c and 0x173a4 on B, then 0x16e60 is called for the pair. */
void try_engagement_168d8(uint32_t a, uint32_t b, uint32_t skip)
{
    uint32_t kind[2];
    uint16_t id[2];
    uint8_t b_kind;
    double value;
    if (!within_range_16b0c(a, b))
        return;
    b_kind = EF_FLIGHT_GROUP(b)->mission;
    value = pick_best_weapon_16bac((int32_t)a, ef_guest_address(kind), ef_guest_address(id));
    if (value < (double)*(float *)ef_guest_memory_ptr(0x00197df0u))
        return;
    if (g_flight_finished == 0u && ((uint16_t)call_2dba4_17474((int16_t)a) != 0u || (uint16_t)call_2dba4_17474((int16_t)b) != 0u)) {
        g_time_skip_blocked = 1u;
        return;
    }
    if ((uint8_t)skip == 0u) {
        if (b_kind == EF_FLIGHT_MISSION_STRIKE) {
            clear_missile_slots_16c7c(b);
            go_to_last_waypoint_wide((int32_t)b);
        }
        guest_fn_16e60_x(a, b);
    }
}

/* 0x16b0c, 159 bytes. Range test between table entries A (EAX) and B (EDX) of the 0xca-byte records at [0x19bb58]: the type byte at +0x19 selects a 0xe5-byte class record; the threshold is pow(double at class(B)+0x128637, 0.25) * 1000 * dword at class(A)+0x12863f, stored as a float. The grid distance 0x2bb3c(A, B) is saved in the float 0x197df0 and the result is 1 when it does not exceed the threshold. */
uint32_t within_range_16b0c(uint32_t a, uint32_t b)
{
    uint32_t ca = (uint32_t)EF_FLIGHT_GROUP(a)->aircraft * 0xe5u;
    uint32_t cb = (uint32_t)EF_FLIGHT_GROUP(b)->aircraft * 0xe5u;
    double base;
    float thr;
    double dist;
    int32_t scaled = (int32_t)(EF_U32(ca + 0x0012863fu) * 1000u);
    memcpy(&base, ef_guest_memory_ptr(cb + 0x00128637u), sizeof base);
    thr = (float)(pow_b3fec(base, 0.25) * (double)scaled);
    dist = grid_cell_distance((int16_t)a, (int16_t)b);
    *(float *)ef_guest_memory_ptr(0x00197df0u) = (float)dist;
    return dist <= thr ? 1u : 0u;
}

/* 0x16c7c, 226 bytes. Strip the missile-like stores (types 7, 9..0xf, 0x15..0x1c) from record A (EAX) in the table at [0x19bb58]: for each of its seven object words at +0x50 (0xff skips), walk the 20 three-byte slots at obj+0x19b; a matching slot gets its count word cleared, after first calling 0x8f22c (and 0x56f0c when byte 0x127da9 is set) with the owner (obj+0x14 high word) and the running slot counter, unless byte 0x125847 is clear or the type is 9. The slot counter is not reset between objects (original behaviour). */
void clear_missile_slots_16c7c(uint32_t a)
{
    ef_flight_group *rec = EF_FLIGHT_GROUP(a);
    uint16_t counter = 0u;
    uint32_t k;
    for (k = 0u; k < 7u; k++) {
        uint32_t wid = (uint16_t)rec->units[k];
        ef_addr32 obj;
        ef_addr32 p;
        uint32_t i;
        if (wid == 0xffu)
            continue;
        obj = lookup_filtered_indexed_object((int32_t)(int16_t)wid);
        if (obj == 0u)
            continue;
        p = obj + 0x19bu;
        for (i = 0u; i < 0x14u; i++, p += 3u, counter++) {
            int32_t t = (int32_t)(int8_t)EF_U8(p);
            if ((uint32_t)t < 7u)
                continue;
            if ((uint32_t)t != 7u) {
                if ((uint32_t)t < 9u)
                    continue;
                if ((uint32_t)t > 0xfu && ((uint32_t)t < 0x15u || (uint32_t)t > 0x1cu))
                    continue;
            }
            if (g_flight_world_active != 0u && t != 9 && t != 0x14) {
                update_station_part_8f22c((int16_t)((int32_t)EF_U32(obj + 0x14u) >> 16), (uint8_t)counter);
                if (g_network_game != 0u)
                    guest_fn_56f0c_x((int32_t)EF_U32(obj + 0x14u) >> 16, (uint32_t)(uint8_t)counter);
            }
            EF_U16(p + 1u) = 0u;
        }
    }
}

/* 0x172b4, 211 bytes. Release one pending item of record ID (EAX; 0xca byte table at [0x19bb58]): needs a nonzero count byte +0x4f and flag byte +0x1a, otherwise (and when the item word at +0x50 is 0xff, or its object is gone) returns 0xff. The item word is cleared; its object (0x7489c) gets bit 3 of +0x24 set, with 0x6a1d0(item, 0) and 0x741f0, and 0x56444(item, 0x64, -1) when byte 0x127da9 is set. Then the count is decremented, at zero 0x2b0b4(ID, 0) runs and the count byte is cleared; finally 0x2b708(ID). Returns the item word. */
uint32_t release_pending_item_172b4(uint32_t id)
{
    ef_flight_group *rec = EF_FLIGHT_GROUP(id);
    uint16_t item;
    int32_t sitem;
    ef_addr32 obj;
    uint8_t cnt;
    if (rec->count == 0u || rec->mode == EF_MODE_NONE)
        return 0xffu;
    item = (uint16_t)rec->units[0];
    if (item == 0xffu)
        return 0xffu;
    sitem = (int16_t)item;
    rec->units[0] = 0xffu;
    obj = lookup_filtered_indexed_object(sitem);
    if (obj == 0u)
        return 0xffu;
    if ((EF_U8(obj + 0x24u) & 8u) == 0u) {
        EF_U8(obj + 0x24u) = (uint8_t)(EF_U8(obj + 0x24u) | 8u);
        transition_indexed_object_state(sitem, 0u);
        guest_fn_741f0(obj);
        if (g_network_game != 0u)
            send_unit_options_56444((int16_t)sitem, 0x64u, 0xffffu);
    }
    rec = EF_FLIGHT_GROUP(id);
    cnt = (uint8_t)(rec->count - 1u);
    rec->count = cnt;
    if (cnt == 0u) {
        set_record_state_2b0b4((int16_t)id, EF_MODE_NONE);
        EF_FLIGHT_GROUP(id)->count = 0u;
    }
    compact_slot_list_2b708((int16_t)id);
    return item;
}

/* 0x2aa34, 285 bytes. Populate the slots of class AX (signed). Clears byte +0x4f of the class record (0xca-byte rows at [0x19bb58]) and, for each of DL slots, builds a name in a 40-byte buffer initialised from the data at 0x2a9e0 (for DL > 1: slot 0 gets the text 0x12f44d, the others the string at [0x12684c + 4 * slot]), upper-cases it and looks the slot value up as the word at [STACK + 2 * slot] (the slot number itself without a table). With a record array ECX the slot is passed to 0x8c49c with the record's fields (dword +0, high halves of +0xe and +0x10); otherwise two random values reduced modulo 5 are passed instead, together with the name buffer. BL is the byte passed on to every call. */
void populate_slots_2aa34(uint32_t ax, uint32_t dl, uint32_t bl, ef_addr32 recs, ef_addr32 table)
{
	uint32_t buf_u[10];
	uint8_t *buf = (uint8_t *)buf_u;
	int16_t idx = (int16_t)ax;
	int16_t si;
	int16_t w;
	uint32_t row, t, rem1, rem2;

	memcpy(buf_u, ef_guest_memory_ptr(0x0002a9e0u), sizeof buf_u);
	EF_FLIGHT_GROUP(idx)->count = 0u;
	for (si = 0; si < (int16_t)(dl & 0xffu); si++) {
		if ((dl & 0xffu) > 1u) {
			if (si == 0)
				guest_sprintf_a4342(ef_guest_address(buf), 0x0012f44du);
			else
				copy_string_9d749(ef_guest_address(buf), EF_U32(0x0012684cu + (uint32_t)si * 4u));
		}
		uppercase_string(ef_guest_address(buf));
		w = table != 0u ? (int16_t)EF_U16(table + (uint32_t)(int32_t)si * 2u) : si;
		if (recs != 0u) {
			row = recs + (uint32_t)((int32_t)si * 0x16);
			create_unit_8c49c(idx, EF_U32(row), (uint8_t)bl,
				(uint32_t)((int32_t)EF_U32(row + 0x10u) >> 16), (uint16_t)w);
		} else {
			t = guest_random_word();
			rem1 = (uint32_t)(int32_t)(int16_t)(t % 5u);
			t = guest_random_word();
			rem2 = (uint32_t)(int32_t)(int16_t)(t % 5u);
			create_unit_8c49c(idx, ef_guest_address(buf), (uint8_t)bl, rem1, (uint16_t)w);
		}
	}
}

/* 0x2b0b4, 259 bytes. Switch the record ID (AX; 0xca byte table at [0x19bb58]) to the state MODE (DL): run 0x2afcc(ID, MODE) and then by MODE (anything above 0xe does nothing): 0, 10 and 12 clear the dwords +0x71, +0x75, +0x79 and +0x7d; 2 runs 0x2b95c, clears byte +0xc9 and commands the linked units with 0x2b3b0(ID, 2); 3 does 0x2b3b0(ID, 3); 4 runs 0x2b95c; 6 sets byte +0xbb to 1 when the word +0xb9 is not 0xff and falls into the check shared with 5, 7 and 14, which sets byte 0x1f9011 when 0x2dba4(ID) holds. Finally the state byte +0x1a is set to MODE. */
void set_record_state_2b0b4(uint32_t id, uint32_t mode)
{
    int32_t sid = (int16_t)id;
    uint8_t m = (uint8_t)mode;
    ef_flight_group *rec;
    guest_fn_2afcc_x(sid, m);
    rec = EF_FLIGHT_GROUP(sid);
    switch (m) {
    case 0: case 10: case 12:
        rec->speed = 0.0;
        rec->position[2] = 0.0;
        break;
    case 2:
        guest_fn_2b95c_x(sid);
        EF_FLIGHT_GROUP(sid)->unknown_c9 = 0u;
        command_linked_units_2b3b0((int16_t)sid, 2u);
        break;
    case 3:
        command_linked_units_2b3b0((int16_t)sid, 3u);
        break;
    case 4:
        guest_fn_2b95c_x(sid);
        break;
    case 6:
        if ((rec->target) != 0xff)
            rec->target_kind = EF_TARGET_SITE;
        if ((uint8_t)grid_is_current_or_external(sid) != 0u)
            g_time_skip_blocked = 1u;
        break;
    case 5: case 7: case 14:
        if ((uint8_t)grid_is_current_or_external(sid) != 0u)
            g_time_skip_blocked = 1u;
        break;
    default:
        break;
    }
    EF_FLIGHT_GROUP(sid)->mode = m;
}

/* 0x2d9a4, 176 bytes. Check whether the record ID (AX; table 0xca byte records at [0x19bb58]) is in range of its target: skipped for ID 0xff, a target word (+0xb9) of 0xff or a kind byte (+0xbb) of 0xff. The distance comes from 0x37bc8 (kind 1) or 0x2bae0 of the target block at +0x61 (EDX is the target word, left over in the original); when the record's state byte +0x1b is 6 or 7 and the distance is below the double at (+0xbd)->+4, run 0x2b1f4(ID, 6) and, if 0x2dba4 then reports true, set byte 0x1f9011. */
void check_target_range_2d9a4(uint32_t id)
{
    int32_t sid = (int16_t)id;
    ef_flight_group *rec;
    int32_t tw;
    uint32_t kind;
    double d;
    double limit;
    ef_addr32 lim;
    if (sid == 0xff)
        return;
    rec = EF_FLIGHT_GROUP(sid);
    tw = rec->target;
    if (tw == 0xff)
        return;
    kind = rec->target_kind;
    if (kind == 0xffu)
        return;
    if (kind == 1u)
        d = scaled_pair_distance_37bc8(ef_guest_address(rec->position), (int16_t)tw);
    else
        d = guest_fn_2bae0_x(ef_guest_address(rec->position), tw);
    rec = EF_FLIGHT_GROUP(sid);
    if (rec->mission < EF_FLIGHT_MISSION_CLOSE_SUPPORT || rec->mission > EF_FLIGHT_MISSION_BATTLEFIELD)
        return;
    lim = rec->attack_route;
    memcpy(&limit, ef_guest_memory_ptr(lim + 4u), sizeof limit);
    if (d >= limit)
        return;
    set_grid_link_state((int16_t)sid, EF_MODE_ATTACK_SITE);
    if ((uint8_t)grid_is_current_or_external(sid) != 0u)
        g_time_skip_blocked = 1u;
}

/* 0x2dee4, 239 bytes. Is the record ID (AX; 0xca byte table at [0x19bb58]) clear of its neighbours? ID 0xff gives 1 and a record whose state byte +0x1a is 2 gives 0. Otherwise it fails (0) when its position (+0x61) is within double 0x1252a4 times double 0x1825fd (0xb415c distance) of the point at 0x1a3020 and, with byte 0x127da9 set, of any of the objects whose id words (high word at 0x1a5c2e + 0x1b * i, byte count 0x12583a) resolve with 0x7489c; an id word of 0xff ends the scan with 1. */
uint32_t position_clear_2dee4(uint32_t id)
{
    int32_t sid = (int16_t)id;
    ef_flight_group *rec;
    uint8_t ok = 1u;
    double limit;
    double k;
    int16_t i;
    if (sid == 0xff)
        return 1u;
    rec = EF_FLIGHT_GROUP(sid);
    if (rec->mode == EF_MODE_DOGFIGHT)
        return 0u;
    limit = g_grid_visibility_distance;
    k = 1.2;
    limit *= k;
    if (limit > distance_2d_b415c(ef_guest_address(g_player_position), ef_guest_address(rec->position)))
        ok = 0u;
    if (g_network_game == 0u)
        return ok;
    for (i = 0; i < (int32_t)g_network_player_count; i++) {
        int32_t oid = (int32_t)EF_U32((uint32_t)(int32_t)i * 0x1bu + 0x001a5c2eu) >> 16;
        ef_addr32 obj;
        if (oid == 0xff)
            return 1u;
        obj = lookup_filtered_indexed_object(oid);
        if (obj != 0u) {
            ef_flight_group *r2 = EF_FLIGHT_GROUP(sid);
            if (limit > distance_2d_b415c(ef_guest_address(r2->position), obj + 0x49u))
                ok = 0u;
        }
    }
    return ok;
}

/* 0x85420, 292 bytes. Return 1 when unit row UNIT (AX; rows of 0xca bytes at dword 0x19bb58) is within reach of its target: the flat distance between the row position (+0x61) and the map point taken from the two scaled words of its type (+0x5f indexes 34-byte entries at dword 0x1972e0, words +6/+0xa) divided by the class (+0x19, 0xe5-byte records at 0x128591) value is below half of (+0x99 / the 0x2ccf0 estimate). Rows whose +0x20 is 1 first get their grid limit recomputed (0x2e08c). */
uint8_t row_within_reach_85420(int32_t unit)
{
	int32_t u = (int32_t)(int16_t)unit;
	ef_flight_group *row = EF_FLIGHT_GROUP(u);
	uint32_t t = row->base;
	double vec[3], dist, x, a, b, c99, cls;
	uint32_t cl;

	vec[0] = word_to_scaled_b4230((int16_t)((int32_t)EF_U32(g_route_roster + t * 34u + 0xau) >> 16));
	vec[1] = word_to_scaled_b4230((int16_t)((int32_t)EF_U32(g_route_roster + t * 34u + 6u) >> 16));
	vec[2] = 0.0;
	dist = distance_2d_b415c(ef_guest_address(row->position), ef_guest_address(vec));
	if (row->active == 1u)
		recompute_grid_limit(u);
	row = EF_FLIGHT_GROUP(u);
	cl = row->aircraft;
	memcpy(&a, &row->position[2], 8);
	memcpy(&b, ef_guest_memory_ptr(0x00128591u + cl * 0xe5u), 8);
	memcpy(&c99, &row->fuel, 8);
	x = c99 / record_term_2ccf0((uint32_t)u, cl, a, b);
	cls = b;
	return (x * 0.5 > dist / cls) ? 1u : 0u;
}

/* 0x85604, 410 bytes (ret 8). Decide whether the class row ID (EAX, signed word) needs its target refreshed (0x857bc), given the factor SCALE (stack double). A row without a table (dword +0x8a zero) is reported through the error hook (0x189cb0). Nothing happens for the player's own row (word 0x19bb5e) while word 0x126516 and byte 0x132ac2 are clear and byte 0x125847 is set and the current entry (byte +0x8e of 25-byte entries) has kind 5. Otherwise the distance (0xb415c) from the row position (+0x61) to the entry point (dwords +0 and +4 times 2.4384) is compared: the refresh happens when double row+0x79 * SCALE exceeds the distance, or by row kind (byte 0x128568 + 0xe5 * byte row+0x19): 2 below 5000.0, 3 below 10000.0, 4 below 2000.0, otherwise when row+0x79 * 20.0 * 1.5 exceeds the distance. */
void check_row_target_85604(uint32_t id, double scale)
{
	int32_t ib = (int32_t)(int16_t)id;
	ef_flight_group *row = EF_FLIGHT_GROUP(ib);
	uint32_t k, tbl, kind;
	double pt[3], dist, h, hd, c;

	if (row->waypoints == 0u)
		guest_callptr2_x(g_gui_error_hook, 0x00189cb0u, (uint32_t)ib);
	k = EF_FLIGHT_GROUP(ib)->waypoint;
	if ((uint16_t)id == (uint16_t)g_active_group && g_player_lost == 0u && g_campaign_ended == 0u &&
	    g_flight_world_active != 0u) {
		row = EF_FLIGHT_GROUP((int16_t)id);
		if (EF_U8(row->waypoints + k * 25u + 0x18u) == 5u)
			return;
	}
	row = EF_FLIGHT_GROUP(ib);
	tbl = row->waypoints;
	pt[0] = (double)(int32_t)EF_U32(tbl + k * 25u) * 2.4384;
	tbl = row->waypoints;
	pt[1] = (double)(int32_t)EF_U32(tbl + k * 25u + 4u) * 2.4384;
	pt[2] = 0.0;
	dist = distance_2d_b415c(ef_guest_address(row->position), ef_guest_address(pt));
	row = EF_FLIGHT_GROUP(ib);
	memcpy(&hd, &row->speed, 8);
	h = hd * 20.0;
	if (hd * scale > dist) {
		finish_waypoint_857bc((int16_t)ib);
		return;
	}
	kind = EF_U8(0x00128568u + (uint32_t)row->aircraft * 0xe5u);
	if (kind == 3u) {
		c = 10000.0;
		if (dist >= c)
			return;
	} else if (kind == 2u) {
		c = 5000.0;
		if (dist >= c)
			return;
	} else if (kind == 4u) {
		c = 2000.0;
		if (dist >= c)
			return;
	} else {
		if (!(h * 1.5 > dist))
			return;
	}
	finish_waypoint_857bc((int16_t)ib);
}

/* 0x15af0, 140 bytes. Drive the per-owner action chain for a player's slot. */
void run_owner_action_15af0(uint32_t slot, uint8_t arg)
{
    uint32_t extra = arg;

    g_page_relation_hook = 0x0001d470u;
    if (slot == 0xffu)
        return;
    if (g_local_player != 0)
        return;
    resolve_ground_engagement_15b7c(slot, (uint8_t)extra);
    if (EF_FLIGHT_GROUP(slot)->count != 0) {
        if (((uint16_t)unit_in_state_169b4(slot) & 0xffffu) != 0)
            scan_engagements_16034(slot, extra);
        else if (((uint16_t)unit_kind1_with_target_16a04(slot) & 0xffffu) != 0)
            resolve_waypoint_strike_161d4(slot, (uint8_t)extra);
        else if (((uint16_t)unit_kind_6_or_7_16a3c(slot) & 0xffffu) != 0)
            resolve_flight_strike_16588(slot, (uint8_t)extra);
    }
    reset_handler_1d420();
}

/* 0x17388, 25 bytes. Look up an object by signed index through 0x8ffe8;
 * if found set bits 0 and 1 of its byte +0x30 and tail-call 0x3739c with the
 * signed high word of dword +0x36. Not found returns 0. */
uint32_t flag_object_and_forward(int16_t index)
{
    ef_addr32 object = guest_lookup_object_8ffe8((int32_t)index);
    if (object == 0)
        return 0;
    EF_U8(object + 0x30u) |= 3;
    return guest_forward_high_word(EF_S32(object + 0x36u) >> 16);
}
