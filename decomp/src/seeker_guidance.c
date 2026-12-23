/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Guidance of missiles. */

#include <math.h>
#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_double.h"
#include "ef_mem.h"

/* 0x89060, 221 bytes. Test whether the unit record R (EAX) can reach the point: store the target dword T (EDX, when nonzero and R's class byte +0x18 is 6) at +0x30, fetch three vectors of R (0x88c54, 0x88c80, 0x88d4c), build the direction 0x88fb4 from two of them against 0x1fcf58/0x1fcf88, subtract (0x88d30), normalise (0xb4424) and return 1 when the distance 0x88ff8 is below the class limit: the double at class*0x91+0x12bcd5 times 0x18a4d0 times 0x18a4d8. */
uint8_t can_reach_target_89060(ef_addr32 rec, uint32_t target)
{
    double v48[3];
    double v60[3];
    double v78[3];
    double v80[3];
    double v2c[6];
    double v18[3];
    double v00[3];
    double v30[3];
    double c1;
    double c2;
    double limit;
    uint32_t cls;
    if (target != 0u && EF_U8(rec + 0x18u) == 6u)
        EF_U32(rec + 0x30u) = target;
    convert_scene_vector(rec, ef_guest_address(v48));
    transform_child_coordinates(rec, ef_guest_address(v60));
    transform_signed_angle_pair(rec, ef_guest_address(v78), ef_guest_address(v80));
    direction_vector_88fb4(ef_guest_address(v2c), v80[0], v78[0]);
    subtract_scene_vectors(ef_guest_address(v18), 0x001fcf58u, 0x001fcf88u);
    if (normalize_vector_b4424(ef_guest_address(v00), ef_guest_address(v18)) == 0u)
        return 0u;
    cls = EF_U8(rec + 0x18u);
    memcpy(&limit, ef_guest_memory_ptr(cls * 0x91u + 0x0012bcd5u), sizeof limit);
    c1 = 3.1415926536;
    c2 = 0.005555555555555555;
    limit = limit * c1 * c2;
    return angle_between_88ff8(ef_guest_address(v30), ef_guest_address(v00)) < limit ? 1u : 0u;
}

/* 0x89478, 321 bytes. Per-frame damping of the heading double at 0x1fd020 (X) by mode byte 0x12d7b2 (1..4; the mode is rewritten unchanged). Mode 1: X above -0.7453981634000001 or below -0.8253981634 becomes X - (X + 0.7853981634) * 0.16 * 0.3183098861827565. Mode 2: the double 0x1fcf98 gets -2200.0 added and, when X < -0.1745329252, X becomes X - X * 0.135 * 0.3183098861827565. Mode 3: like mode 1 with the bounds -0.2455993321454546 / -0.3255993321454546 and the offset 0.2855993321454546. Mode 4: 0x1fcf98 gets -10.0 added and, when X < -0.1745329252, X becomes X - X * 0.225 * 0.3183098861827565. */
void damp_heading_89478(void)
{
	uint8_t mode = EF_U8(0x0012d7b2u);
	double x, y;

	x = g_flight_pitch;
	if (mode == 1u) {
		if (x > -0.7453981634000001 || x < -0.8253981634)
			x = x - (x + 0.7853981634) * 0.16 * 0.3183098861827565;
	}
	if (mode == 2u) {
		y = g_flight_target_position[2];
		y = y + -2200.0;
		g_flight_target_position[2] = y;
		if (x < -0.1745329252)
			x = x - x * 0.135 * 0.3183098861827565;
	}
	if (mode == 3u) {
		if (x > -0.2455993321454546 || x < -0.3255993321454546)
			x = x - (x + 0.2855993321454546) * 0.16 * 0.3183098861827565;
	}
	if (mode == 4u) {
		y = g_flight_target_position[2];
		y = y + -10.0;
		g_flight_target_position[2] = y;
		if (x < -0.1745329252)
			x = x - x * 0.225 * 0.3183098861827565;
	}
	g_flight_pitch = x;
	EF_U8(0x0012d7b2u) = mode;
}

/* 0x89698, 300 bytes. Pick the closest enemy for the unit OBJ: for every group of the table 0x1a14f8 (0x45-byte entries, 0x1a1506 of them) whose squared distance (position longs at +7, +0xb, +0xf scaled by >> 8 against the unit's position words) is inside the squared range taken from the unit-type table 0x12bca3[type * 0x91], test its ten member slots (words at +0x28): a live record (0x8ffe8) accepted by 0x906b4 that is not flagged 2 and closer than the current best (+0x63) and approved by 0x89060 becomes the new target (+0x5b) with its distance (+0x63). Returns whether a target was found. */
uint8_t find_nearest_target_89698(uint32_t obj)
{
    int16_t g;
    int16_t s;
    EF_U32(obj + 0x5bu) = 0u;
    for (g = 0; g < g_map_row_count; g++) {
        uint32_t grp = g_ground_sites + (uint32_t)((int32_t)g * 0x45);
        int32_t dx = (int32_t)(int16_t)EF_U16(obj + 2u) - (EF_S32(grp + 7u) >> 8);
        int32_t dy = (int32_t)(int16_t)EF_U16(obj + 6u) - (EF_S32(grp + 0xbu) >> 8);
        int32_t dz = (int32_t)(int16_t)EF_U16(obj + 0xau) - (EF_S32(grp + 0xfu) >> 8);
        int32_t d2 = dx * dx + dy * dy + dz * dz;
        int32_t range = EF_S32(0x0012bca3u + (uint32_t)EF_U8(obj + 0x18u) * 0x91u) >> 8;
        if (g == 0xff)
            continue;
        if (d2 >= range * range)
            continue;
        for (s = 0; s < 10; s++) {
            uint32_t slot = grp + (uint32_t)(int32_t)s * 2u;
            uint32_t unit;
            if (EF_U16(slot + 0x28u) == 0u)
                continue;
            unit = guest_lookup_object_8ffe8((int32_t)(int16_t)EF_U16(slot + 0x28u));
            if (unit == 0u)
                continue;
            if ((guest_fn_906b4_x((uint32_t)(int32_t)(int16_t)EF_U16(unit + 0x16u)) & 0xffu) == 0u)
                continue;
            if ((EF_U8(unit + 0x30u) & 2u) != 0u)
                continue;
            if (d2 >= EF_S32(obj + 0x63u))
                continue;
            if ((can_reach_target_89060(obj, unit) & 0xffu) == 0u)
                continue;
            EF_U32(obj + 0x5bu) = unit;
            EF_U32(obj + 0x63u) = (uint32_t)d2;
        }
    }
    return EF_U32(obj + 0x5bu) != 0u ? 1u : 0u;
}

/* 0x897c4, 270 bytes. Per-frame step of the approach controller of unit U (EAX) driven by the phase byte 0x20f22f. Phase 1: while the double 0x1fcf68 exceeds the double 0x18a580 integrate d = ((0x1fcf08 * 0x1fcf10) / ((0x18a588 - 0x1fd020) * 0x1fcf48, a zero divisor replaced by 1.0) * 0x18a590), store it in 0x1fcef0 and add d * 0x1fcca0 to 0x1fd020; otherwise finish with 0x87970(U). Phase 2: raise 0x1fcf48 by the double 0x18a5a0 while it is above 0x18a598 and, once 0x1fd020 drops below 0x18a5a8 and 0x89698(U) succeeds, jump to the unit's alternate target (+0x5b into +0x30, clearing +0x5a, then 0x87970) or, without one, mark it unreachable (+0x63 = 0x7fffffff, +0x5f = 0). */
void step_approach_897c4(ef_addr32 u)
{
    double a, b, c, d, e, f, g, h;
    if (g_preview_approach_phase == 1u) {
        a = g_flight_world_position[2];
        b = -12000.0;
        if (a > b) {
            double t;
            c = 1.5707963268;
            d = g_flight_pitch;
            e = g_flight_speed;
            t = (c - d) * e;
            if (t == 0.0)
                t = 1.0;
            f = g_flight_load_limit;
            g = g_flight_gravity;
            h = 0.3183098861827565;
            f = ((f * g) / t) * h;
            g_flight_turn_rate = f;
            g = g_flight_frame_time;
            d = f * g + d;
            g_flight_pitch = d;
        } else {
            refresh_record_selection(u);
        }
    }
    if (g_preview_approach_phase == 2u) {
        double e2, lim, inc, z, zl;
        e2 = g_flight_speed;
        lim = 10.1;
        if (e2 > lim) {
            inc = -10.0;
            e2 = e2 + inc;
            g_flight_speed = e2;
        }
        z = g_flight_pitch;
        zl = -1.4835298642;
        if (z < zl && find_nearest_target_89698(u) != 0u) {
            ef_addr32 alt = EF_U32(u + 0x5bu);
            if (alt != 0u) {
                EF_U8(u + 0x5au) = 0u;
                EF_U32(u + 0x30u) = alt;
                refresh_record_selection(u);
            } else {
                EF_U32(u + 0x63u) = 0x7fffffffu;
                EF_U32(u + 0x5fu) = alt;
            }
        }
    }
}

/* 0x899d8, 231 bytes. Let the unit record R (EAX) lock on to its target T (+0x30) when T is valid (0x8c09c) and has neither bit 2 nor bit 3 of +0x24 set: fetch T's vectors (0x8fa58) and R's (0x88d4c), build the direction 0x88fb4 against 0x1fcf58 into 0x1fcfd8, subtract, normalise (0xb4424) and, when the distance 0x88ff8 is at least the class limit (double at class*0x91+0x12bcd5 times 0x18a5b0 times 0x18a5b8), clear the word R+0x56 to 0xff, set byte R+0x5a and call 0x8be54(T, R). */
void lock_on_target_899d8(ef_addr32 rec)
{
    ef_addr32 t = EF_U32(rec + 0x30u);
    double v00[3];
    double v50[1];
    double v48[1];
    double v30[3];
    double v18[3];
    double limit;
    double c1;
    double c2;
    if ((uint8_t)indexed_object_is_canonical(t) == 0u)
        return;
    if ((EF_U8(t + 0x24u) & 4u) != 0u || (EF_U8(t + 0x24u) & 8u) != 0u)
        return;
    convert_navigation_vector(t, ef_guest_address(v00));
    transform_signed_angle_pair(rec, ef_guest_address(v48), ef_guest_address(v50));
    direction_vector_88fb4(0x001fcfd8u, v50[0], v48[0]);
    subtract_scene_vectors(ef_guest_address(v30), 0x001fcf58u, ef_guest_address(v00));
    if (normalize_vector_b4424(ef_guest_address(v18), ef_guest_address(v30)) == 0u)
        return;
    memcpy(&limit, ef_guest_memory_ptr((uint32_t)EF_U8(rec + 0x18u) * 0x91u + 0x0012bcd5u), sizeof limit);
    c1 = 3.1415926536;
    c2 = 0.005555555555555555;
    limit = limit * c1 * c2;
    if (angle_between_88ff8(0x001fcfd8u, ef_guest_address(v18)) < limit)
        return;
    EF_U16(rec + 0x56u) = 0xffu;
    EF_U8(rec + 0x5au) = 1u;
    update_object_with_link(t, rec);
}

/* 0x89ac0, 151 bytes. When the object's target record (object+0x30 -> +0x4b) is in range (0x89b58), may be swapped in as the object's own target: done when the target's heading object passes 0x7574c and the period check 0x89bf0, or else by a random roll (word from 0x9c960 modulo 0x5c not above the step word 0x127d92 of at most 10). The takeover copies the link, clears +0x59, copies the target word +0x16 to +0x56 and points the target's back-link +0x1c at the object. */
void try_take_target_89ac0(uint32_t obj)
{
    uint32_t cur = EF_U32(obj + 0x30u);
    uint32_t tgt = EF_U32(cur + 0x4bu);
    uint32_t rem;
    uint32_t step;
    if (tgt == 0u)
        return;
    if ((still_aligned_89b58(obj) & 0xffu) == 0u)
        return;
    if ((object_uses_secondary_grid((int32_t)(EF_S32(tgt + 0x14u) >> 16)) & 0xffu) != 0u && (period_elapsed_89bf0() & 0xffu) != 0u) {
        EF_U32(obj + 0x30u) = EF_U32(cur + 0x4bu);
        EF_U8(obj + 0x59u) = 0u;
        EF_U16(obj + 0x56u) = EF_U16(tgt + 0x16u);
        EF_U32(tgt + 0x1cu) = obj;
    }
    rem = (half_word_9c960() & 0xffffu) % 0x5cu;
    step = g_simulation_tick_step;
    if ((int32_t)rem > (int32_t)step || (int32_t)step > 10)
        return;
    EF_U32(obj + 0x30u) = EF_U32(cur + 0x4bu);
    EF_U8(obj + 0x59u) = 0u;
    EF_U16(obj + 0x56u) = EF_U16(tgt + 0x16u);
    EF_U32(tgt + 0x1cu) = obj;
}

/* 0x89b58, 151 bytes. Is the unit U (EAX) still pointing at its target? Take the target word at [[U+0x30]+0x4b] (0 gives 0), convert the navigation vector with 0x8fa58, subtract it from 0x1fcf58, normalise and compare the angle to the aim vector 0x1fcfd8 against the double at 0x12bcd5 + 145 * (byte U+0x18) scaled by 0x18a5c0 and 0x18a5c8. A degenerate vector counts as aligned (1); within the limit returns 1; outside it clears byte U+0x59 and returns 0. */
uint8_t still_aligned_89b58(ef_addr32 u)
{
    uint8_t v0[0x18];
    uint8_t v1[0x18];
    uint8_t v2[0x18];
    ef_addr32 t = EF_U32(EF_U32(u + 0x30u) + 0x4bu);
    double k1, k2, lim;
    if (t == 0u)
        return 0u;
    convert_navigation_vector(t, ef_guest_address(v0));
    subtract_scene_vectors(ef_guest_address(v2), 0x001fcf58u, ef_guest_address(v0));
    if (normalize_vector_b4424(ef_guest_address(v1), ef_guest_address(v2)) == 0u)
        return 1u;
    memcpy(&lim, ef_guest_memory_ptr(0x0012bcd5u + (uint32_t)EF_U8(u + 0x18u) * 145u), sizeof lim);
    k1 = 3.1415926536;
    k2 = 0.005555555555555555;
    lim = lim * k1 * k2;
    if (angle_between_88ff8(0x001fcfd8u, ef_guest_address(v1)) < lim)
        return 1u;
    EF_U8(u + 0x59u) = 0u;
    return 0u;
}

/* 0x89c64, 418 bytes. Load the flight model of aircraft record REC (EAX; type byte +0x18 selects the 145-byte row at 0x12bc99 + 145 * type): double 0x1fcca0 = frame time word 0x127d92 * 0.02, double 0x1fcf50 = row double +0, the dword pairs 0x1fcef8, 0x1fcc80 (or the row's alternates when byte 0x20f230 is set), 0x1fcf08, 0x1fcc88 are copied from the row, double 0x1fcee8 = row double (+0x3c) * pi * (1/180). The derived blocks are then computed (0x88c54 -> 0x1fcf58, 0x88c80 -> 0x1fcf88/0x1fcfd0, 0x88d4c -> 0x1fd020, 0x88d84 -> 0x1fcf48), the coefficient 0x1fcc90 = 0x6c1f0(double 0x1fcf68), the doubles 0x1fcc98 and 0x1fcf10 are set to constants (the latter 9.81 unless the type is 1, 9 or 0x14 and byte 0x20f230 is clear: then 0.0). */
void load_flight_model_89c64(ef_addr32 rec)
{
	uint32_t t = EF_U8(rec + 0x18u);
	uint32_t row = t * 145u;
	double d, x;

	d = (double)(uint32_t)g_simulation_tick_step * 0.02;
	g_flight_frame_time = d;
	memcpy(ef_guest_memory_ptr(0x001fcf50u), ef_guest_memory_ptr(row + 0x0012bc99u), 8);
	EF_U32(0x001fcef8u) = EF_U32(row + 0x0012bccdu);
	EF_U32(0x001fcefcu) = EF_U32(row + 0x0012bcd1u);
	EF_U32(0x001fcc80u) = EF_U32(row + 0x0012bcbdu);
	EF_U32(0x001fcc84u) = EF_U32(row + 0x0012bcc1u);
	if (EF_U8(0x0020f230u) != 0u) {
		EF_U32(0x001fcc80u) = EF_U32(row + 0x0012bcb5u);
		EF_U32(0x001fcc84u) = EF_U32(row + 0x0012bcb9u);
	}
	EF_U32(0x001fcf08u) = EF_U32(row + 0x0012bcadu);
	EF_U32(0x001fcf0cu) = EF_U32(row + 0x0012bcb1u);
	EF_U32(0x001fcc88u) = EF_U32(row + 0x0012bcc5u);
	EF_U32(0x001fcc8cu) = EF_U32(row + 0x0012bcc9u);
	memcpy(&x, ef_guest_memory_ptr(row + 0x0012bcd5u), 8);
	d = x * 3.1415926536 * 0.005555555555555555;
	memcpy(ef_guest_memory_ptr(0x001fcee8u), &d, 8);
	convert_scene_vector(rec, 0x001fcf58u);
	transform_child_coordinates(rec, 0x001fcf88u);
	transform_signed_angle_pair(rec, 0x001fd020u, 0x001fcfd0u);
	convert_scene_scalar(rec, 0x001fcf48u);
	x = g_flight_world_position[2];
	d = estimate_coefficient_6c1f0(x);
	g_flight_density = d;
	EF_U32(0x001fcc98u) = 0x211975d4u;
	EF_U32(0x001fcf14u) = 0x40239eb8u;
	EF_U32(0x001fcc9cu) = 0x3ee24d15u;
	EF_U32(0x001fcf10u) = 0x51eb851fu;
	t = EF_U8(rec + 0x18u);
	if ((t == 1u || t == 9u || t == 0x14u) && EF_U8(0x0020f230u) == 0u) {
		g_flight_gravity = 0.0;
	}
}

/* 0x89e08, 325 bytes. EAX = object. Advances the object's position by a velocity derived from the elapsed time since obj+0x8b (clamped to 0x96 ticks); once accumulated time at obj+0x8d would reach 0x32 the object is released instead. */
void advance_object_89e08(ef_addr32 obj)
{
	uint8_t tmp[0x54];
	ef_addr32 t = ef_guest_address(tmp);
	uint16_t dt;
	uint32_t sum;
	double d38, a20, a28, v30, c20, s20, c28, s28;
	double *p = (double *)tmp;

	if (obj == 0 || g_local_paused != 0) return;
	dt = (uint16_t)(g_comms_initial_clock_dx - EF_U16(obj + 0x8b));
	EF_U16(obj + 0x8b) = g_comms_initial_clock_dx;
	if (dt & 0x8000) dt = 0;
	if (dt > 0x96) dt = 0x96;
	sum = (uint32_t)dt + EF_U16(obj + 0x8d);
	if (sum >= 0x32) {
		EF_U16(obj + 0x8d) = 0x32;
		release_object_878c8(obj);
		return;
	}
	EF_U16(obj + 0x8d) = (uint16_t)sum;
	d38 = (double)dt * 0.02;
	convert_scene_vector(obj, t);
	convert_scene_scalar(obj, t + 0x30);
	transform_signed_angle_pair(obj, t + 0x20, t + 0x28);
	EF_U32(obj + 0x1a) = EF_U32(obj);
	EF_U32(obj + 0x1e) = EF_U32(obj + 4);
	EF_U32(obj + 0x22) = EF_U32(obj + 8);
	a20 = p[4]; a28 = p[5]; v30 = p[6];
	c20 = cos_b45a2(a20); s20 = sin_b45ac(a20);
	c28 = cos_b45a2(a28); s28 = sin_b45ac(a28);
	p[0] += c28 * v30 * c20 * d38;
	p[1] += c20 * (s28 * v30) * d38;
	p[2] += -s20 * v30 * d38;
	scale_vector_to_ints_88d90(obj, t);
}

/* 0x89f50, 105 bytes. Project the aim vector: with the angles A = double 0x1fd020 and B = double 0x1fcfd0 and the range D = double 0x1fcf48, store D * cos(B) * cos(A) at 0x1fcff0, cos(A) * (sin(B) * D) at 0x1fcff8 and (-sin(A)) * D + double 0x1fcf10 * double 0x1fcca0 at 0x1fd000. */
void project_aim_vector_89f50(void)
{
    double a;
    double b;
    double d;
    double e;
    double f;
    double ca;
    double sa;
    double cb;
    double sb;
    double r;
    a = g_flight_pitch;
    ca = cos_b45a2(a);
    sa = sin_b45ac(a);
    b = g_flight_heading;
    cb = cos_b45a2(b);
    sb = sin_b45ac(b);
    d = g_flight_speed;
    r = (cb * d) * ca;
    g_flight_world_velocity[0] = r;
    r = ca * (sb * d);
    g_flight_world_velocity[1] = r;
    e = g_flight_gravity;
    f = g_flight_frame_time;
    r = d * (-sa) + e * f;
    g_flight_world_velocity[2] = r;
}

static void md_wr_f64(uint32_t addr, double v)
{
	*(double *)ef_guest_memory_ptr((ef_addr32)addr) = v;
}

/* 0x8a1dc, 313 bytes. Updates the best (smallest-angle) target direction for
 * an object that has a detail block, using its three detail fields. */
void update_best_direction_8a1dc(ef_addr32 obj)
{
	double d50, d58, d60, limit, c50, len;
	double v0[3], v18[3], v30[3];
	uint64_t bits = 0x3ee24d15211975d4ull;

	if (EF_U32(obj + 0x30u) == 0)
		return;
	memcpy(&limit, &bits, sizeof limit);
	copy_detail_fields_88cd0(obj, ef_guest_address(&d50), ef_guest_address(&d58), ef_guest_address(&d60));
	c50 = cos_b45a2(d50);
	len = vector_length_b4364(0x1fcfa0u) / g_flight_speed;
	v30[0] = len * d60 * cos_b45a2(d58) * c50 + g_flight_target_position[0];
	len = vector_length_b4364(0x1fcfa0u) / g_flight_speed;
	v30[1] = len * d60 * sin_b45ac(d58) * c50 + g_flight_target_position[1];
	len = vector_length_b4364(0x1fcfa0u) / g_flight_speed;
	v30[2] = len * d60 * (-sin_b45ac(d50)) + g_flight_target_position[2];
	subtract_scene_vectors(ef_guest_address(v0), 0x1fcf58u, ef_guest_address(v30));
	if (normalize_vector_b4424(ef_guest_address(v18), ef_guest_address(v0)) != 0)
		limit = angle_between_88ff8(0x1fcfd8u, ef_guest_address(v18));
	if (limit < md_rd_f64(0x1fcee8u)) {
		copy_24_bytes(0x1fcfa0u, ef_guest_address(v0));
		copy_24_bytes(0x1fcf30u, ef_guest_address(v18));
		md_wr_f64(0x1fcc98u, limit);
	}
}

/* 0x8965c, 59 bytes. */
void activate_8965c(ef_addr32 object)
{
    g_ui_active_record_scan_latch = 1;
    g_preview_approach_phase = 0;
    EF_U8(object + 0x58u) = 1;
    if (g_flight_world_active != 0)
        run_page_text_9e508(EF_S16(object + 0x2eu), 3);
    step_flight_object_8a318(object);
}

/* 0x89990, 69 bytes. */
void activate_89990(ef_addr32 object)
{
    uint32_t kind;

    g_ui_active_record_scan_latch = 1;
    EF_U8(object + 0x58u) = 1;
    kind = EF_U8(object + 0x18u);
    if (kind == 5 || kind == 8)
        EF_U8(object + 0x58u) = 0;
    if (g_flight_world_active != 0)
        run_page_text_9e508(EF_S16(object + 0x2eu), 3);
    step_flight_object_8a318(object);
}
