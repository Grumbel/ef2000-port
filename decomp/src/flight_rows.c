/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Scans over the flights. */

#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_double.h"
#include "ef_mem.h"

/* 0x2b708, 379 bytes. Compact the seven-entry slot list of class row AX (signed 16-bit; rows of 0xca bytes at dword 0x19bb58): words at row+0x50 equal to 0xff are filled by moving up the next used entry, together with its three words at +0x18/+0x1a/+0x1c of the 6-byte records behind dword row+0xb5, then the old entry is set to 0xff. Afterwards every entry's unit (0x7489c) gets its byte +0x2a set to the entry index. The loop test reuses the last search index, as in the original. */
void compact_slot_list_2b708(uint32_t ax)
{
	int32_t row = (int32_t)(int16_t)ax;
	int32_t i = 0, j = 0, k;
	uint32_t ptr, u;
	ef_flight_group *base;

	while (j < 7) {
		base = EF_FLIGHT_GROUP(row);
		if ((uint16_t)base->units[i] == 0xffu) {
			j = i + 1;
			while ((uint16_t)base->units[j] == 0xffu && j * 2 < 0xe)
				j++;
			if (j < 7) {
				base->units[i] = (uint16_t)base->units[j];
				ptr = base->target_points;
				if (ptr != 0u) {
					EF_U16(ptr + (uint32_t)(i * 6) + 0x18u) = EF_U16(ptr + (uint32_t)(j * 6) + 0x18u);
					EF_U16(ptr + (uint32_t)(i * 6) + 0x1au) = EF_U16(ptr + (uint32_t)(j * 6) + 0x1au);
					EF_U16(ptr + (uint32_t)(i * 6) + 0x1cu) = EF_U16(ptr + (uint32_t)(j * 6) + 0x1cu);
				}
				base->units[j] = 0xffu;
			}
		}
		i++;
		if (i >= 7)
			break;
	}
	for (k = 0; k < 7; k++) {
		base = EF_FLIGHT_GROUP(row);
		u = lookup_filtered_indexed_object((int32_t)base->units[k]);
		if (u != 0u)
			EF_U8(u + 0x2au) = (uint8_t)k;
	}
}

/* 0x2bcb8, 448 bytes. Compare class row AX (signed 16-bit) with its neighbour row N (0x2bbd0; 0xff or a row with byte +0x1a zero: result 0). The rows' current entries (byte +0x8e) are compared: if the row's is higher and its byte +0x1b is 2 the grid activity is decremented (0x85358) and 1 is returned; if lower and byte +0x1b is 2 the refresh 0x8516c runs and 0 is returned. With equal entries the distances (0xb415c) of both rows to their table points (dwords +0 and +4 of the 25-byte entries times 2.4384) decide: for byte +0x1b = 2 the result is 1 when the neighbour's distance - 3000.0 exceeds the row's distance, for 0xb when neighbour distance - 9000.0 exceeds it; otherwise 0. */
uint8_t row_wins_over_neighbour_2bcb8(uint32_t ax)
{
	int32_t x = (int32_t)(int16_t)ax;
	int32_t s = (int32_t)(int16_t)find_grid_neighbor_with_detail(x);
	uint32_t tab;
	ef_flight_group *rx;
	ef_flight_group *rs;
	uint8_t cl, ch;
	uint32_t k;
	double pt[3], dx, ds;

	if (s == 0xff)
		return 0u;
	rs = EF_FLIGHT_GROUP(s);
	if (rs->mode == EF_MODE_NONE)
		return 0u;
	rx = EF_FLIGHT_GROUP(x);
	cl = rx->waypoint;
	ch = rs->waypoint;
	if (cl > ch) {
		if (rx->mission == EF_FLIGHT_MISSION_ESCORT)
			step_waypoint_back((int16_t)x);
		return 1u;
	}
	if (cl < ch) {
		if (rx->mission == EF_FLIGHT_MISSION_ESCORT)
			guest_fn_8516c_x(x);
		return 0u;
	}
	k = cl;
	tab = rx->waypoints;
	pt[0] = (double)(int32_t)EF_U32(tab + k * 25u) * 2.4384;
	tab = rx->waypoints;
	pt[1] = (double)(int32_t)EF_U32(tab + k * 25u + 4u) * 2.4384;
	pt[2] = 0.0;
	dx = distance_2d_b415c(ef_guest_address(rx->position), ef_guest_address(pt));
	rs = EF_FLIGHT_GROUP(s);
	k = rs->waypoint;
	tab = rs->waypoints;
	pt[0] = (double)(int32_t)EF_U32(tab + k * 25u) * 2.4384;
	tab = rs->waypoints;
	pt[1] = (double)(int32_t)EF_U32(tab + k * 25u + 4u) * 2.4384;
	pt[2] = 0.0;
	ds = distance_2d_b415c(ef_guest_address(rs->position), ef_guest_address(pt));
	if (EF_FLIGHT_GROUP(x)->mission == EF_FLIGHT_MISSION_ESCORT) {
		if (ds + -3000.0 > dx)
			return 1u;
		return 0u;
	}
	if (EF_FLIGHT_GROUP(x)->mission == EF_FLIGHT_MISSION_WILD_WEASEL) {
		if (ds + -9000.0 > dx)
			return 1u;
	}
	return 0u;
}

/* 0x2bfcc, 287 bytes. Scan the six unit entries (signed words at row+0x50) of class row AX (signed 16-bit; 0xff gives 0) and return 1 when any unit: moves faster than 0.045 (double +0x15a), or faster than 0.03 while the row's byte +0x1b is 2, or faster than 0.02 and grid_is_current_or_external(row) holds; has a non-zero dword +0x1c; or has a linked unit (word +0x146) while its double +0x150 exceeds 0.06 and the linked unit belongs to another side (class row word +0x15). */
uint8_t row_has_active_unit_2bfcc(uint32_t ax)
{
	int32_t row = (int32_t)(int16_t)ax;
	uint8_t bl = 0u;
	int32_t k;
	uint32_t u, t;
	ef_flight_group *base;
	double v, c;

	if (row == 0xff)
		return 0u;
	for (k = 0; k < 6; k++) {
		base = EF_FLIGHT_GROUP(row);
		u = lookup_filtered_indexed_object((int32_t)base->units[k]);
		if (u == 0u)
			continue;
		t = lookup_filtered_indexed_object((int32_t)(int16_t)EF_U16(u + 0x146u));
		memcpy(&v, ef_guest_memory_ptr(u + 0x15au), 8);
		c = 0.03;
		if (v > c && EF_FLIGHT_GROUP(row)->mission == EF_FLIGHT_MISSION_ESCORT) {
			bl = 1u;
		} else {
			c = 0.045;
			if (v > c) {
				bl = 1u;
			} else {
				c = 0.02;
				if (v > c && grid_is_current_or_external((int16_t)row) != 0u)
					bl = 1u;
			}
		}
		if (EF_U32(u + 0x1cu) != 0u)
			bl = 1u;
		if (t == 0u)
			continue;
		memcpy(&v, ef_guest_memory_ptr(u + 0x150u), 8);
		c = 0.06;
		if (v <= c)
			continue;
		if ((uint16_t)EF_FLIGHT_GROUP(row)->side != (uint16_t)EF_FLIGHT_GROUP(EF_S16(t + 0x28u))->side)
			bl = 1u;
	}
	return bl;
}

/* 0x2c224, 308 bytes. Test whether class row AX (signed 16-bit) needs attention: true when the row's byte +0x1a is 2, 5 or 6; when the entry (byte +0x8e) of its table (dword +0x8a, 25-byte entries) has kind 5 and the distance (0xb415c) from the row position (+0x61) to the point formed by the entry's two dwords scaled by the double at 0x18255a is below 64890.0; when the row's linked row (high word of dword +0x20, if not 0xff and of a different side, word +0x15) is closer than 74160.0 (0x2bb3c); or when 0x2bfcc or grid_has_object_mode(row, 2) report true. */
uint8_t row_needs_attention_2c224(uint32_t ax)
{
	int32_t cx = (int32_t)(int16_t)ax;
	ef_flight_group *r = EF_FLIGHT_GROUP(cx);
	uint8_t bl = 0u;
	uint8_t al = r->mode;
	uint32_t k, tab, other;
	ef_flight_group *r2;
	double pt[3], scale, d;

	if (al == EF_MODE_DOGFIGHT || al == EF_MODE_STRIKE || al == EF_MODE_ATTACK_SITE)
		bl = 1u;
	r = EF_FLIGHT_GROUP(cx);
	k = r->waypoint;
	tab = r->waypoints;
	if (EF_U8(tab + k * 25u + 0x18u) == 5u) {
		scale = 2.4384;
		pt[0] = (double)EF_S32(tab + k * 25u) * scale;
		tab = r->waypoints;
		pt[1] = (double)EF_S32(tab + k * 25u + 4u) * scale;
		pt[2] = 0.0;
		scale = 64890.0;
		d = distance_2d_b415c(ef_guest_address(r->position), ef_guest_address(pt));
		if (d < scale)
			bl = 1u;
	}
	r = EF_FLIGHT_GROUP(cx);
	other = (uint32_t)(r->intercepted_by);
	if ((int32_t)other != 0xff) {
		r2 = EF_FLIGHT_GROUP(other);
		if ((uint16_t)r->side != (uint16_t)r2->side) {
			d = grid_cell_distance((int16_t)cx, (int16_t)other);
			scale = 74160.0;
			if (d < scale)
				bl = 1u;
		}
	}
	if (row_has_active_unit_2bfcc(cx) != 0u || grid_has_object_mode((int16_t)cx, 2u) != 0u)
		bl = 1u;
	return bl;
}

/* 0x2c358, 251 bytes. Is any record near the current one flagged by 0x2c224? Only when byte 0x196fe8 is 1: take the current record P (high word of 0x19bb5c) and scan the records P - 4 .. P + 4 (clamped to 0 and the count at 0x19bb54) whose group word (+0x1c) equals P's, then P itself unless it is 0xff, and with byte 0x127da9 set the owner records (+0x26 high word) of the objects listed at 0x1a5c2e + 0x1b * i (count byte 0x12583a); each is passed to 0x2c224 and a true result makes the function return 1. */
uint32_t any_nearby_flagged_2c358(void)
{
    uint8_t found = 0u;
    int32_t p;
    int32_t start;
    int32_t end;
    int32_t i;
    uint32_t group;
    uint8_t n;
    if (g_aid_active == 1u) {
        p = g_active_group;
        group = (uint16_t)EF_FLIGHT_GROUP(p)->mission_group;
        start = p - 4 > 0 ? p - 4 : 0;
        end = p + 4 < g_unit_capacity ? p + 4 : g_unit_capacity;
        for (i = start; (int16_t)i <= (int16_t)end && (int16_t)start <= (int16_t)end; i++) {
            if ((uint16_t)EF_FLIGHT_GROUP((int16_t)i)->mission_group == (uint16_t)group &&
                (uint8_t)row_needs_attention_2c224((int32_t)(int16_t)i) != 0u)
                found = 1u;
        }
    }
    p = g_active_group;
    if (p != 0xff && (uint8_t)row_needs_attention_2c224(p) != 0u)
        found = 1u;
    if (g_network_game != 0u) {
        for (n = 0u; n < g_network_player_count; n++) {
            ef_addr32 u = lookup_filtered_indexed_object((int32_t)EF_U32((uint32_t)n * 0x1bu + 0x001a5c2eu) >> 16);
            if (u != 0u && (uint8_t)row_needs_attention_2c224(EF_S16(u + 0x28u)) != 0u)
                found = 1u;
        }
    }
    return found;
}

/* 0x2c454, 220 bytes. Search the 0xca-byte object records (count word 0x19bb5c, base dword 0x19bb58) for the match nearest POS (distance from the position at +0x61 via 0xb415c) whose word +0x15 equals ID, byte +0x1b equals SIDE, byte +0x1a equals TYPE (or TYPE is 0) and byte +0x3f is 0. Returns the record index, or 0xff. */
uint32_t find_nearest_object_2c454(uint32_t pos, uint32_t id, uint32_t side, uint32_t type)
{
    double best = 0.0;
    uint32_t result = 0xffu;
    int16_t i;
    for (i = 0; i < g_unit_count; i++) {
        ef_flight_group *obj;
        double d;
        if ((int32_t)i == 0xff)
            continue;
        d = distance_2d_b415c(ef_guest_address(EF_FLIGHT_GROUP(i)->position), pos);
        if (!(d < best) && (int32_t)(int16_t)result != 0xff)
            continue;
        obj = EF_FLIGHT_GROUP(i);
        if ((uint16_t)id != (uint16_t)obj->side)
            continue;
        if (obj->mission != (uint8_t)side)
            continue;
        if (obj->mode != (uint8_t)type && (uint8_t)type != 0u)
            continue;
        if (EF_FLIGHT_GROUP(i)->under_attack != 0u)
            continue;
        best = d;
        result = (uint32_t)(uint16_t)i;
    }
    return result;
}

static void md_wr_f64(uint32_t addr, double v)
{
	*(double *)ef_guest_memory_ptr((ef_addr32)addr) = v;
}

/* 0x2ccf0, 293 bytes. Record-table term: ax selects, edx indexes 0xe5-byte records. */
double record_term_2ccf0(uint32_t sel, uint32_t idx, double a, double b)
{
	double acc;
	double r;
	double t;
	double v2;
	double d;
	ef_addr32 rec;
	uint64_t k = 0x3e7ad7f29abcaf47ull;
	double kd;

	if ((sel & 0xffffu) != (uint32_t)(uint16_t)g_active_group) {
		memcpy(&kd, &k, sizeof(kd));
		return kd;
	}
	md_wr_f64(0x001a3140u, a);
	r = estimate_coefficient_6c1f0(a);
	md_wr_f64(0x001a3140u, b);
	rec = (idx & 0xffu) * 0xe5u;
	d = md_rd_f64(rec + 0x00128569u);
	if (1.0 >= b) {
		acc = 0.0;
	} else {
		t = r * 0.5;
		acc = square_double_b3fd0(b) * t * md_rd_f64(rec + 0x00128571u) * md_rd_f64(rec + 0x001285adu);
		v2 = square_double_b3fd0(b) * t * md_rd_f64(rec + 0x00128571u);
		acc += (square_double_b3fd0(d) * md_rd_f64(rec + 0x001285b5u)) / v2;
	}
	return acc * 1e-05;
}

/* 0x39edc, 289 bytes. Let class row A (EAX, rows of 0xca bytes at dword 0x19bb58) with object entry B (EDX, 69-byte entries at dword 0x1a14f8) look for the nearest object of side 6 and type 1: the entry position (dwords +7/+0xb/+0xf scaled by 2.4384) is passed to 0x2c454 with the row's id (+0x13 high word). When one is found (not 0xff) the countdown dword 0x126354 is reduced by word 0x127d92 and, once it goes negative, reset to 0x226 and a message with the bearing (0x37c0c -> 0x45fc4) and the scaled distance (0x37bc8, factor 0.00053937) between the two rows is sent through 0x46254. */
void report_nearest_object_39edc(uint32_t a, uint32_t b)
{
	ef_addr32 entry;
	ef_flight_group *row_b;
	ef_flight_group *row_a;
	double pos[3], k = 2.4384, dist;
	uint32_t found, angle;
	int32_t d;
	int32_t ia = (int32_t)(int16_t)a, ib = (int32_t)(int16_t)b;

	entry = g_ground_sites + (uint32_t)(ib * 69);
	pos[0] = (double)(int32_t)EF_U32(entry + 0xfu) * k;
	pos[1] = (double)(int32_t)EF_U32(entry + 7u) * k;
	pos[2] = (double)(int32_t)EF_U32(entry + 0xbu) * k;
	row_a = EF_FLIGHT_GROUP(ia);
	found = (uint32_t)(int32_t)(int16_t)find_nearest_object_2c454((uint32_t)(uintptr_t)pos, (uint32_t)(row_a->side), 6u, 1u);
	if (found == 0xffu)
		return;
	EF_U32(0x00126354u) = EF_U32(0x00126354u) - (uint32_t)g_simulation_tick_step;
	if ((int32_t)EF_U32(0x00126354u) >= 0)
		return;
	row_b = EF_FLIGHT_GROUP(found);
	EF_U32(0x00126354u) = 0x226u;
	angle = (uint32_t)scale_to_angle_45fc4(report_point_offset_37c0c(ef_guest_address(row_b->position), (int16_t)ib));
	dist = scaled_pair_distance_37bc8(ef_guest_address(EF_FLIGHT_GROUP(found)->position), (int16_t)ib);
	d = (int32_t)truncate_9d72c(dist * 0.0005393743257820927);
	dispatch_unit_event_46254((uint32_t)(row_a->units[0]),
	               (int32_t)(EF_FLIGHT_GROUP(found)->units[0]), 0x64u, (uint32_t)ib,
	               (uint32_t)(int32_t)(int16_t)angle, (uint32_t)(int32_t)(int16_t)d);
}

/* 0x5414c, 195 bytes. Frame tick of the first cycling list: when the signed count word 0x19bb5c is nonzero, add the step byte 0x127d92 to the accumulator byte 0x127da0; once it exceeds 5 subtract 5 and run up to 1 (5 when byte 0x1a3647 is set) steps, each advancing the cursor word 0x1a5c18 (wrapping to 0 at the count), storing it as a double at 0x1a3148 and calling 0x2e740 with the cursor, count * double 0x185bac and 0. */
void tick_cycle_list_5414c(void)
{
    double scale;
    double c;
    int32_t n;
    int32_t j;
    uint8_t sum;
    int16_t count = g_unit_count;
    c = 0.1;
    scale = (double)count * c;
    if (count == 0)
        return;
    n = g_time_accelerated != 0u ? 5 : 1;
    sum = (uint8_t)(EF_U8(0x00127da0u) + EF_U8(0x00127d92u));
    EF_U8(0x00127da0u) = sum;
    if ((int32_t)sum <= 5)
        return;
    EF_U8(0x00127da0u) = (uint8_t)(sum - 5u);
    for (j = 1; j <= n; j++) {
        double cur;
        uint16_t pos = (uint16_t)(g_tracked_pair_cursor + 1u);
        g_tracked_pair_cursor = pos;
        if ((int16_t)pos >= g_unit_count)
            g_tracked_pair_cursor = 0u;
        cur = (double)(int16_t)g_tracked_pair_cursor;
        memcpy(ef_guest_memory_ptr(0x001a3148u), &cur, sizeof cur);
        step_grid_cell_2e740((int32_t)(int16_t)g_tracked_pair_cursor, scale, 0u);
    }
}

/* 0x54274, 180 bytes. Twin of 0x5414c for the second list: count word 0x1a1506 (double 0x185bb4), accumulator byte 0x127da2 and cursor word 0x1a5c1c, calling 0x37eac with the cursor, count * scale and 0 for each step. */
void tick_cycle_list_54274(void)
{
    double scale;
    double c;
    int32_t n;
    int32_t j;
    uint8_t sum;
    uint16_t pos = g_map_row_refresh_index;
    int16_t count = g_map_row_count;
    c = 0.1;
    scale = (double)count * c;
    if (count == 0)
        return;
    n = g_time_accelerated != 0u ? 5 : 1;
    sum = (uint8_t)(EF_U8(0x00127da2u) + EF_U8(0x00127d92u));
    EF_U8(0x00127da2u) = sum;
    if ((int32_t)sum <= 5)
        return;
    EF_U8(0x00127da2u) = (uint8_t)(sum - 5u);
    for (j = 1; j <= n; j++) {
        pos = (uint16_t)(pos + 1u);
        if ((int16_t)pos >= g_map_row_count)
            pos = 0u;
        g_map_row_refresh_index = pos;
        update_follower_37eac((int16_t)pos, scale, 0u);
        pos = g_map_row_refresh_index;
    }
    g_map_row_refresh_index = pos;
}

/* 0x54110, 58 bytes. Store the scaled frame step and refresh the dependent tables. */
void refresh_frame_tables_54110(void)
{
    g_control_elapsed = (double)g_simulation_tick_step * 0.02;
    tick_cycle_list_5414c();
    cycle_frame_54210();
    tick_cycle_list_54274();
    step_sequence_54328();
    update_reference_records();
}

/* 0x54328, 82 bytes. */
void step_sequence_54328(void)
{
    if (g_tracked_pair_count == 0)
        return;
    if ((int16_t)g_tracked_pair_count <= (int16_t)g_tracked_pair_refresh_index)
        g_tracked_pair_refresh_index = 0;
    update_tracked_pair_759c((int16_t)EF_U16(g_tracked_pairs + (EF_U32(0x001a5c18u) >> 16) * 5u + 1u));
    g_tracked_pair_refresh_index = (uint16_t)(g_tracked_pair_refresh_index + 1u);
}
