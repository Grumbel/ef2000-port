/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Flight steps of the computer's pilots. */

#include <math.h>
#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x6b620, 196 bytes. Store the result of the flight step in aircraft AX:
 * speed, thrust, the three body rates, the remaining double 0x1f7018 at
 * +0x148, and flag bit 0 of +0x24 while the afterburner is on. The angles are
 * normalised first (0x6bca8). Nothing happens for a missing aircraft. */
void store_ai_state_6b620(uint32_t ax)
{
	uint32_t unit = lookup_filtered_indexed_object((int32_t)(int16_t)ax);

	if (unit == 0u)
		return;
	EF_U32(unit + 0x91u) = EF_U32(0x001f71b0u);
	EF_U32(unit + 0x95u) = EF_U32(0x001f71b4u);
	EF_U32(unit + 0x16fu) = EF_U32(0x0012850cu);
	EF_U32(unit + 0x173u) = EF_U32(0x00128510u);
	normalise_angles_6bca8();
	EF_U32(unit + 0x79u) = EF_U32(0x001284ccu);
	EF_U32(unit + 0x7du) = EF_U32(0x001284d0u);
	EF_U32(unit + 0x81u) = EF_U32(0x001284c4u);
	EF_U32(unit + 0x85u) = EF_U32(0x001284c8u);
	EF_U32(unit + 0x89u) = EF_U32(0x001f71a8u);
	EF_U32(unit + 0x8du) = EF_U32(0x001f71acu);
	if ((EF_U32(0x001f6f54u) & 0x7fffffffu) != 0u || EF_U32(0x001f6f50u) != 0u)
		EF_U8(unit + 0x24u) |= 1u;
	else
		EF_U8(unit + 0x24u) &= 0xfeu;
	EF_U32(unit + 0x148u) = EF_U32(0x001f7018u);
	EF_U32(unit + 0x14cu) = EF_U32(0x001f701cu);
}

/* 0x6bca8, 221 bytes. Normalise the three angle-like doubles of the current object (dword pointer 0x1f71bc; fields +0x69, +0x71, +0x61 = X, Y, Z) into range: if X is above the limit at 0x1863cc it is mirrored (X = k - X, with Y and Z each advanced by k = double 0x1863d4); if X is below 0x1863dc it is mirrored about 0x1863e4 with the same Y/Z advance; then Z and Y are wrapped by the period (0x1863ec / 0x1863f4) when above 0x1863d4 or below 0x1863e4. */
void normalise_angles_6bca8(void)
{
    uint32_t o = g_current_object;
    double *x = (double *)ef_guest_memory_ptr(o + 0x69u);
    double *y = (double *)ef_guest_memory_ptr(o + 0x71u);
    double *z = (double *)ef_guest_memory_ptr(o + 0x61u);
    double k = 3.1415926536;
    double lim_hi = 1.5707963268;
    double lim_lo = -1.5707963268;
    double d = -3.1415926536;
    double wrap_dn = -6.2831853072;
    double wrap_up = 6.2831853072;
    if (*x > lim_hi) {
        *x = k - *x;
        *y = *y + k;
        *z = k + *z;
    }
    if (*x < lim_lo) {
        *x = d - *x;
        *y = *y + k;
        *z = k + *z;
    }
    if (*z > k)
        *z = *z + wrap_dn;
    if (*z < d)
        *z = *z + wrap_up;
    if (*y > k)
        *y = *y + wrap_dn;
    if (*y < d)
        *y = *y + wrap_up;
}

/* 0x6be28, 190 bytes. Aim of an aircraft that attacks a ground target (mode
 * byte +0x16c is 6): look up the scene node named by word +0x16a. When it is
 * missing or destroyed and the aircraft has no grid link, return the aircraft
 * to state 1. If there is a node, pass its position in metres to 0x2461c. */
void follow_target_6be28(void)
{
    ef_addr32 cur = g_current_object;
    ef_addr32 obj;
    int32_t target;
    double vec[3];
    double c1;
    double c2;
    if (EF_U8(cur + 0x16cu) != 6u)
        return;
    obj = lookup_scene_node((int32_t)EF_U32(cur + 0x168u) >> 16);
    target = g_current_unit_index;
    if (obj == 0u) {
        if ((uint8_t)guest_fn_6ae30_x(target) == 0u)
            transition_indexed_object_state(target, 1u);
    } else {
        uint8_t fl = EF_U8(obj + 0x30u);
        if (EF_U32(obj + 0x1cu) != 0u || (fl & 1u) != 0u || (fl & 2u) != 0u) {
            if ((uint8_t)guest_fn_6ae30_x(target) == 0u)
                transition_indexed_object_state(target, 1u);
        }
    }
    if (obj == 0u)
        return;
    c1 = 2.4384;
    c2 = 1.0 / 256.0;
    vec[0] = (double)(int32_t)EF_U32(obj + 8u) * c1 * c2;
    vec[1] = (double)(int32_t)EF_U32(obj) * c1 * c2;
    vec[2] = (double)(int32_t)EF_U32(obj + 4u) * c1 * c2;
    update_indexed_projection_globals((int16_t)target, ef_guest_address(vec));
}

/* 0x6c1f0, 178 bytes. Stack (ret 8): rational estimate of a coefficient from the double X. R = (X + k) / (k - X) * 1.225 with k = double 0x18641c (X is forced to 0 first when it is positive); when X is below the limit 0x186424 the polynomial term u*u*c*0x186444 with u = -X * 0x18642c + 0x186434 and c = 0x18643c is added, and a result below c is replaced by the constant 0.0055. Returns R in ST0. */
double estimate_coefficient_6c1f0(double x)
{
#define EF_D(a) (*(double *)ef_guest_memory_ptr(a))
    double r, u, c;
    if (0.0 < x)
        x = 0.0;
    r = (x + EF_D(0x0018641cu)) / (EF_D(0x0018641cu) - x) * 1.225;
    if (x < EF_D(0x00186424u)) {
        u = -x * EF_D(0x0018642cu) + EF_D(0x00186434u);
        c = EF_D(0x0018643cu);
        r = r + u * (u * c) * EF_D(0x00186444u);
        if (!(r >= c))
            r = 0.0055;
    }
    return r;
#undef EF_D
}

/* 0x6c2a4, 297 bytes. Derive the flight-model drag terms from the player's double at [0x1f71bc]+0x59 (v). g = -v * K(0x18644c) is stored at 0x1f6fc8 and the ratio (K(0x186454) - g) / (K(0x186454) + g) * double 0x1284a4 at 0x12849c; when g exceeds 0x18645c a quadratic correction t * t * 0x18646c * 0x186474 + 0x12849c (t = g + 0x186464) is added there, and the result is reset to the constant 0x3fb6872b020c49ba when it stays below 0x18646c. The lift term 0x1f6f90 is 0x1284ac * 0x1284b4 + 0x1284bc, recomputed with v in place of 0x1284b4 when v exceeds 0x1284b4. Finally 0x1f6fc0 = 0xa4470(max(0, 0x1f6f90 * 0x18647c)) and 0x1f6fb0 = double 0x1f71b0 / 0x1f6fc0. */
void update_drag_terms_6c2a4(void)
{
    double v, g, k1, k2, ratio, a, b;
    double t, c, kq, s;
    double ca, cb, cc, lift, h, r, num;
    ef_addr32 p = g_current_object;
    memcpy(&v, ef_guest_memory_ptr(p + 0x59u), sizeof v);
    k1 = 0.001;
    g = (-v) * k1;
    memcpy(ef_guest_memory_ptr(0x001f6fc8u), &g, sizeof g);
    k2 = 20.0;
    memcpy(&a, ef_guest_memory_ptr(0x001284a4u), sizeof a);
    ratio = ((k2 - g) / (g + k2)) * a;
    g_ai_air_density = ratio;
    b = 10.0;
    if (g > b) {
        t = -10.0;
        t = g + t;
        c = 0.088;
        kq = 0.01;
        s = ((t * c) * t) * kq + ratio;
        g_ai_air_density = s;
        if (!(s >= c)) {
            g_ai_air_density = 0.088;
        }
    }
    memcpy(&cb, ef_guest_memory_ptr(0x001284b4u), sizeof cb);
    memcpy(&ca, ef_guest_memory_ptr(0x001284acu), sizeof ca);
    memcpy(&cc, ef_guest_memory_ptr(0x001284bcu), sizeof cc);
    lift = ca * cb + cc;
    memcpy(ef_guest_memory_ptr(0x001f6f90u), &lift, sizeof lift);
    p = g_current_object;
    memcpy(&v, ef_guest_memory_ptr(p + 0x59u), sizeof v);
    if (v > cb) {
        lift = ca * v + cc;
        memcpy(ef_guest_memory_ptr(0x001f6f90u), &lift, sizeof lift);
    }
    h = 401.8;
    memcpy(&lift, ef_guest_memory_ptr(0x001f6f90u), sizeof lift);
    h = lift * h;
    if (0.0 > h)
        h = 0.0;
    r = guest_fn_a4470(h);
    memcpy(ef_guest_memory_ptr(0x001f6fc0u), &r, sizeof r);
    num = g_ai_speed;
    num = num / r;
    memcpy(ef_guest_memory_ptr(0x001f6fb0u), &num, sizeof num);
}

/* 0x6e0b0, 273 bytes. Place a table offset in the frame of unit B (EBX): both units A (EDX) and B must exist. Copy B's dwords +0x71, +0x75, +0x69, +0x6d to 0x1f6fd0, 0x1f6fd4, 0x1f7060, 0x1f7064 and its double +0x61 (heading) to 0x1f6ff0, then take the offset (x, y, z doubles at 0x1252ac, 0x125304, 0x12535c plus 279 * ECX + 8 * S0) and write OUT (EAX) = (cos(h) * x - sin(h) * y + B.x, sin(h) * x + cos(h) * y + B.y, z + B.z) with B's position at +0x49, +0x51, +0x59. Returns 1 on success, 0 when a unit is missing. */
uint8_t offset_in_unit_frame_6e0b0(ef_addr32 out, int32_t a_id, int32_t b_id, uint32_t index, uint32_t sel)
{
    ef_addr32 ua = lookup_filtered_indexed_object((int16_t)a_id);
    ef_addr32 ub = lookup_filtered_indexed_object((int16_t)b_id);
    ef_addr32 row;
    double heading, mx, my, mz, c, s, x, y, z, px, py, pz;
    if (ua == 0u || ub == 0u)
        return 0u;
    EF_U32(0x001f6fd0u) = EF_U32(ub + 0x71u);
    EF_U32(0x001f6fd4u) = EF_U32(ub + 0x75u);
    EF_U32(0x001f7060u) = EF_U32(ub + 0x69u);
    EF_U32(0x001f7064u) = EF_U32(ub + 0x6du);
    row = 0x001252acu + (index & 0xffu) * 279u + (sel & 0xffu) * 8u;
    memcpy(&heading, ef_guest_memory_ptr(ub + 0x61u), sizeof heading);
    memcpy(ef_guest_memory_ptr(0x001f6ff0u), &heading, sizeof heading);
    memcpy(&mx, ef_guest_memory_ptr(row), sizeof mx);
    memcpy(&my, ef_guest_memory_ptr(row + 0x58u), sizeof my);
    memcpy(&mz, ef_guest_memory_ptr(row + 0xb0u), sizeof mz);
    c = cos_b45a2(heading);
    s = sin_b45ac(heading);
    x = c * mx - s * my;
    y = s * mx + c * my;
    z = mz;
    memcpy(&px, ef_guest_memory_ptr(ub + 0x49u), sizeof px);
    memcpy(&py, ef_guest_memory_ptr(ub + 0x51u), sizeof py);
    memcpy(&pz, ef_guest_memory_ptr(ub + 0x59u), sizeof pz);
    x = px + x;
    y = py + y;
    z = pz + z;
    memcpy(ef_guest_memory_ptr(out), &x, sizeof x);
    memcpy(ef_guest_memory_ptr(out + 8u), &y, sizeof y);
    memcpy(ef_guest_memory_ptr(out + 0x10u), &z, sizeof z);
    return 1u;
}

/* 0x6eaf4, 200 bytes, ret 8. Limit the bank target to +-g_ai_bank_limit and
 * demand a roll rate: the bank error g_ai_bank_error, wrapped to half a turn,
 * times ARG, a constant and the type's roll rate, stored in 0x1f7080. */
void demand_roll_rate_6eaf4(double arg)
{
#define EF_D(a) (*(double *)ef_guest_memory_ptr(a))
    double t;
    if (EF_D(0x001f7110u) > EF_D(0x001f7098u))
        EF_D(0x001f7110u) = EF_D(0x001f7098u);
    if (!(EF_D(0x001f7110u) >= -EF_D(0x001f7098u)))
        EF_D(0x001f7110u) = -EF_D(0x001f7098u);
    t = EF_D(0x001f7110u) - EF_D(g_current_object + 0x71u);
    EF_D(0x001f7090u) = t;
    if (EF_D(0x001f7090u) > EF_D(0x001866ccu))
        EF_D(0x001f7090u) = EF_D(0x001f7090u) + EF_D(0x001866d4u);
    if (EF_D(0x001f7090u) < EF_D(0x001866dcu))
        EF_D(0x001f7090u) = EF_D(0x001f7090u) + EF_D(0x001866e4u);
    EF_D(0x001f7080u) = EF_D(0x001f7090u) * arg * EF_D(0x001866ecu) * EF_D(0x001f70b8u);
#undef EF_D
}

/* 0x6f2bc, 290 bytes. Fly to the point stored in the group record (doubles
 * +0x27, +0x2f, +0x37) at 304.8 m above it, at top speed; nothing while
 * slower than 1 or while 0x6e390(1, 1) takes over for step levels 1 and 3. */
void fly_to_group_point_6f2bc(void)
{
	uint32_t unit = g_current_object;
	ef_flight_group *row = EF_FLIGHT_GROUP(EF_S16(unit + 0x28u));
	double p[3], lim, v, w, h;

	memcpy(&p[0], &row->intercept_position[0], 8);
	memcpy(&p[1], &row->intercept_position[1], 8);
	memcpy(&p[2], &row->intercept_position[2], 8);
	lim = g_ai_speed;
	if (1.0 > lim)
		return;
	if (EF_U8(unit + 0x2au) == 1u || EF_U8(unit + 0x2au) == 3u) {
		if ((uint8_t)apply_step_6e390(1u, 1u) != 0u)
			return;
	}
	unit = g_current_object;
	memcpy(&v, ef_guest_memory_ptr(unit + 0x49u), 8);
	memcpy(&w, ef_guest_memory_ptr(unit + 0x51u), 8);
	h = atan2_b4620(p[1] - w, p[0] - v);
	g_ai_heading_target = h;
	v = p[2] + -304.8;
	g_ai_height_target = v;
	h = distance_2d_b415c(unit + 0x49u, ef_guest_address(p));
	g_ai_target_range = h;
	EF_U32(0x001f7104u) = 0x40f86a00u;
	EF_U32(0x001f7100u) = 0u;
	guest_fn_6ebe0_x(0u, 0x40080000u, 0xcccccccdu, 0x3ff4ccccu, 0u, 0u, 0u, 0u, 0u, 0x408f4000u);
}

/* 0x6f3e0, 289 bytes. Like 0x6f2bc, but at a fixed height of 5000 m, with the
 * current speed demand and 0x6e390(0, group byte +0x5e) as the check. */
void fly_high_to_group_point_6f3e0(void)
{
	uint32_t unit;
	ef_flight_group *row;
	double p[3], lim, v, w, h;

	lim = g_ai_speed;
	if (1.0 > lim)
		return;
	unit = g_current_object;
	row = EF_FLIGHT_GROUP(EF_S16(unit + 0x28u));
	memcpy(&p[0], &row->intercept_position[0], 8);
	memcpy(&p[1], &row->intercept_position[1], 8);
	p[2] = -5000.0;
	if (EF_U8(unit + 0x2au) == 1u || EF_U8(unit + 0x2au) == 3u) {
		row = EF_FLIGHT_GROUP(EF_S16(g_current_object + 0x28u));
		if ((uint8_t)apply_step_6e390(0u, row->formation) != 0u)
			return;
	}
	unit = g_current_object;
	memcpy(&v, ef_guest_memory_ptr(unit + 0x49u), 8);
	memcpy(&w, ef_guest_memory_ptr(unit + 0x51u), 8);
	h = atan2_b4620(p[1] - w, p[0] - v);
	memcpy(ef_guest_memory_ptr(0x001f7088u), &p[2], 8);
	g_ai_heading_target = h;
	h = distance_2d_b415c(unit + 0x49u, ef_guest_address(p));
	g_ai_target_range = h;
	guest_fn_6ebe0_x(0u, 0x40080000u, 0xcccccccdu, 0x3ff4ccccu, 0u, 0u, 0u, 0u, 0u, 0x408f4000u);
}

/* 0x70278, 416 bytes. Attack a ground target: the scene node named by word
 * +0x16a. When it is destroyed and the aircraft has no grid link, or when an
 * aircraft of role 0xb has no weapon left for it (features group byte +0xbc,
 * 6, 7, 9 and 0xf), return to state 1. Otherwise fly the attack profile
 * 0x6f758 with the position of the node in metres and the group's attack kind
 * +0xbc and heading +0xc1. */
void attack_ground_target_70278(void)
{
	uint32_t unit = g_current_object;
	uint32_t m = lookup_scene_node((int32_t)EF_U32(unit + 0x168u) >> 16);
	ef_flight_group *row;
	double v[3], heading;
	int ok;
	static const uint32_t feats[4] = { 6u, 7u, 9u, 0xfu };
	int i;

	if (m == 0u)
		return;
	if ((EF_U8(m + 0x30u) & 2u) != 0u || EF_U32(m + 0x1cu) != 0u) {
		if (guest_fn_6ae30_x((int32_t)EF_U32(unit + 0x14u) >> 16) == 0u) {
			transition_indexed_object_state(g_current_unit_index, 1u);
			return;
		}
	}
	unit = g_current_object;
	row = EF_FLIGHT_GROUP(EF_S16(unit + 0x28u));
	if (row->mission == EF_FLIGHT_MISSION_WILD_WEASEL) {
		ok = (query_indexed_object_feature((int32_t)EF_U32(unit + 0x14u) >> 16, row->attack_weapon) & 0xffu) == 0x14u;
		for (i = 0; ok && i < 4; i++)
			ok = (query_indexed_object_feature((int32_t)EF_U32(g_current_object + 0x14u) >> 16, feats[i]) & 0xffu) == 0x14u;
		if (ok)
			transition_indexed_object_state(g_current_unit_index, 1u);
	}
	v[0] = (double)(int32_t)EF_U32(m + 8u) * 2.4384 * 0.00390625;
	v[1] = (double)(int32_t)EF_U32(m) * 2.4384 * 0.00390625;
	v[2] = (double)(int32_t)EF_U32(m + 4u) * 2.4384 * 0.00390625;
	row = EF_FLIGHT_GROUP(EF_S16(g_current_object + 0x28u));
	memcpy(&heading, &row->attack_heading, sizeof(heading));
	follow_target_flight_6f758(ef_guest_address(v), row->attack_weapon, heading);
}

/* 0x711f0, 248 bytes. Vertical take-off of types that climb without pitching.
 * Above the height 0x1868d1 the aircraft leaves its roster slot and goes to
 * state 1. The climb rate demand is (0x1868d9 - height) * 0x1868e1; once
 * higher than its wheels the aircraft no longer counts as on the ground, and
 * at g_ai_takeoff_clearance above that the take-off is reported (event 0x5b)
 * and the take-off flag bit 6 of +0x24 cleared. Speed, pitch and bank demands
 * are zero. */
void lift_off_711f0(void)
{
    ef_addr32 cur = g_current_object;
    double alt;
    double lim;
    double a;
    double b;
    double c;
    int32_t id = g_current_unit_index;
    memcpy(&alt, ef_guest_memory_ptr(cur + 0x59u), sizeof alt);
    lim = -30.0;
    if (alt < lim) {
        assign_roster_slot_740e4(id, 0xffu, 0xffu, 0u, 0xffu);
        transition_indexed_object_state(g_current_unit_index, 1u);
    }
    cur = g_current_object;
    a = -50.0;
    b = 0.1;
    memcpy(&alt, ef_guest_memory_ptr(cur + 0x59u), sizeof alt);
    c = (a - alt) * b;
    g_ai_climb_rate_demand = c;
    lim = g_ai_gear_height;
    memcpy(&alt, ef_guest_memory_ptr(cur + 0x59u), sizeof alt);
    if (alt < lim)
        EF_U8(cur + 0x18du) = 0u;
    cur = g_current_object;
    if ((EF_U8(cur + 0x24u) & 0x40u) != 0u) {
        double l2;
        lim = g_ai_gear_height;
        l2 = g_ai_takeoff_clearance;
        memcpy(&alt, ef_guest_memory_ptr(cur + 0x59u), sizeof alt);
        if (lim - l2 > alt) {
            draw_object_entries_46168((uint32_t)g_current_unit_index, 0x5bu, 0u, 0u, 0u);
            cur = g_current_object;
            EF_U8(cur + 0x24u) = (uint8_t)(EF_U8(cur + 0x24u) & 0xbfu);
        }
    }
    g_speed_demand = 0.0;
    g_ai_bank_target = 0.0;
    g_ai_pitch_target = 0.0;
    demand_roll_rate_6eaf4(1.3);
    guest_fn_6e8d8_x(0u, 0u, 0u, 0u, 2.5);
}

/* 0x6bd88, 157 bytes. Copy the camera position and recompute the closing-speed state. */
void prepare_ai_limits_6bd88(void)
{
    ef_addr32 unit = g_current_object;

    EF_U32(0x001f7130u) = EF_U32(unit + 0x61u);
    EF_U32(0x001f7134u) = EF_U32(unit + 0x65u);
    if (1.0 < g_ai_speed) {
        g_ai_pitch_rate_limit = (g_pursuit_prediction_divisor + g_pursuit_skill_weight) * 9.81 / g_ai_speed;
    } else {
        EF_U32(0x001f7138u) = 0;
        EF_U32(0x001f713cu) = 0;
    }
    EF_U32(0x001f7050u) = 0;
    EF_U32(0x001f7054u) = 0x3ff00000u;
    g_ai_pitch_rate_minimum = -g_ai_pitch_rate_limit * 0.3333333333333333;
    update_drag_terms_6c2a4();
    if (EF_U8(g_current_object + 0x18du) == 0)
        update_ai_target_6bee8();
    follow_target_6be28();
}

/* 0x70418, 31 bytes. Pass (byte +0x18c of the object at 0x1f71bc, plus 2,
 * low byte) and 3 to 0x6e390 and return its EAX. */
uint32_t forward_object_level(void)
{
    uint8_t level = (uint8_t)(EF_U8(g_current_object + 0x18cu) + 2u);
    return (uint32_t)apply_step_6e390(level, 3);
}
