/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Guidance of missiles. */

#include <math.h>
#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_double.h"
#include "ef_mem.h"

/* 0x89060, 221 bytes. Test whether the point is inside the seeker cone. */
uint8_t can_reach_target_89060(ef_addr32 rec, uint32_t target)
{
    ef_projectile *round = EF_PROJECTILE(rec);
    double position[3], target_position[3], pitch, heading;
    double forward[3], delta[3], direction[3];
    double limit;

    if (target != 0 && round->type == 6)
        round->target = target;
    /* The original converts both positions here, but subtracts the
     * flight model globals. The target conversion can inhibit steering. */
    convert_scene_vector(rec, ef_guest_address(position));
    transform_child_coordinates(rec, ef_guest_address(target_position));
    transform_signed_angle_pair(rec, ef_guest_address(&pitch), ef_guest_address(&heading));
    direction_vector_88fb4(ef_guest_address(forward), heading, pitch);
    subtract_scene_vectors(ef_guest_address(delta), ef_guest_address(g_flight_world_position),
                           ef_guest_address(g_flight_target_position));
    if (!normalize_vector_b4424(ef_guest_address(direction), ef_guest_address(delta)))
        return 0;
    limit = g_weapon_type_records[round->type].seeker_angle * 3.1415926536 * 0.005555555555555555;
    return angle_between_88ff8(ef_guest_address(forward), ef_guest_address(direction)) < limit;
}

/* 0x89478, 321 bytes. Dampen pitch or lower the aim point for this approach. */
void damp_heading_89478(void)
{
	uint8_t mode = g_projectile_approach_mode;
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
	g_projectile_approach_mode = mode;
}

/* 0x89698, 300 bytes. Choose the nearest visible site member in range and inside the seeker cone. */
uint8_t find_nearest_target_89698(uint32_t obj)
{
    ef_projectile *round = EF_PROJECTILE(obj);
    int16_t g;
    int16_t s;

    round->nearest_target = 0u;
    for (g = 0; g < g_ground_site_count; g++) {
        const ef_ground_site *site = EF_GROUND_SITE(g);
        int32_t dx = (round->x >> 16) - (site->position_y >> 8);
        int32_t dy = (round->y >> 16) - (site->position_height >> 8);
        int32_t dz = (round->z >> 16) - (site->position_x >> 8);
        int32_t d2 = dx * dx + dy * dy + dz * dz;
        int32_t range = g_weapon_type_records[round->type].range >> 8;
        if (g == 0xff)
            continue;
        if (d2 >= range * range)
            continue;
        for (s = 0; s < EF_SITE_UNITS; s++) {
            uint32_t unit;
            if (site->units[s] == 0)
                continue;
            unit = guest_lookup_object_8ffe8(site->units[s]);
            if (unit == 0u)
                continue;
            if (scene_node_has_active_children(EF_SCENE_NODE(unit)->number) == 0u)
                continue;
            if ((EF_SCENE_NODE(unit)->flags & EF_SCENE_NODE_GONE) != 0u)
                continue;
            if (d2 >= round->nearest_distance_sq)
                continue;
            if ((can_reach_target_89060(obj, unit) & 0xffu) == 0u)
                continue;
            round->nearest_target = unit;
            round->nearest_distance_sq = d2;
        }
    }
    return round->nearest_target != 0u ? 1u : 0u;
}

/* 0x897c4, 270 bytes. Steer the approach and switch to the nearest target on the final descent. */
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
            ef_addr32 alt = EF_PROJECTILE(u)->nearest_target;
            if (alt != 0u) {
                EF_PROJECTILE(u)->suppress_steering = 0u;
                EF_PROJECTILE(u)->target = alt;
                refresh_record_selection(u);
            } else {
                EF_PROJECTILE(u)->nearest_distance_sq = 0x7fffffffu;
                EF_PROJECTILE(u)->unknown_5f = alt;
            }
        }
    }
}

/* 0x899d8, 231 bytes. Break lock if the target has left the seeker cone. */
void lock_on_target_899d8(ef_addr32 rec)
{
    ef_addr32 t = EF_PROJECTILE(rec)->target;
    double v00[3];
    double heading, pitch;
    double v30[3];
    double v18[3];
    double limit;
    double c1;
    double c2;
    if ((uint8_t)indexed_object_is_canonical(t) == 0u)
        return;
    if ((EF_UNIT(t)->flags & (EF_UNIT_DYING | EF_UNIT_FREE)) != 0)
        return;
    convert_navigation_vector(t, ef_guest_address(v00));
    transform_signed_angle_pair(rec, ef_guest_address(&pitch), ef_guest_address(&heading));
    direction_vector_88fb4(ef_guest_address(g_flight_forward_direction), heading, pitch);
    subtract_scene_vectors(ef_guest_address(v30), ef_guest_address(g_flight_world_position), ef_guest_address(v00));
    if (normalize_vector_b4424(ef_guest_address(v18), ef_guest_address(v30)) == 0u)
        return;
    limit = g_weapon_type_records[EF_PROJECTILE(rec)->type].seeker_angle;
    c1 = 3.1415926536;
    c2 = 0.005555555555555555;
    limit = limit * c1 * c2;
    if (angle_between_88ff8(ef_guest_address(g_flight_forward_direction), ef_guest_address(v18)) < limit)
        return;
    EF_PROJECTILE(rec)->target_index = 0xffu;
    EF_PROJECTILE(rec)->suppress_steering = 1u;
    update_object_with_link(t, rec);
}

/* 0x89ac0, 151 bytes. A missile following a decoy may reacquire the unit that launched it. The random roll also runs after a successful timed check. */
void try_take_target_89ac0(uint32_t obj)
{
    ef_projectile *round = EF_PROJECTILE(obj);
    ef_addr32 cur = round->target;
    ef_addr32 tgt = EF_PROJECTILE(cur)->owner;
    uint32_t rem;
    uint32_t step;
    if (tgt == 0u)
        return;
    if ((still_aligned_89b58(obj) & 0xffu) == 0u)
        return;
    if ((unit_is_a_players(EF_UNIT(tgt)->id) & 0xffu) != 0u && (period_elapsed_89bf0() & 0xffu) != 0u) {
        round->target = EF_PROJECTILE(cur)->owner;
        round->decoy = 0u;
        round->target_index = EF_UNIT(tgt)->id;
        EF_UNIT(tgt)->missile = obj;
    }
    rem = (half_word_9c960() & 0xffffu) % 0x5cu;
    step = g_simulation_tick_step;
    if ((int32_t)rem > (int32_t)step || (int32_t)step > 10)
        return;
    round->target = EF_PROJECTILE(cur)->owner;
    round->decoy = 0u;
    round->target_index = EF_UNIT(tgt)->id;
    EF_UNIT(tgt)->missile = obj;
}

/* 0x89b58, 151 bytes. Check whether the launcher of the decoy is still inside the seeker cone. */
uint8_t still_aligned_89b58(ef_addr32 u)
{
    uint8_t v0[0x18];
    uint8_t v1[0x18];
    uint8_t v2[0x18];
    ef_addr32 t = EF_PROJECTILE(EF_PROJECTILE(u)->target)->owner;
    double k1, k2, lim;
    if (t == 0u)
        return 0u;
    convert_navigation_vector(t, ef_guest_address(v0));
    subtract_scene_vectors(ef_guest_address(v2), ef_guest_address(g_flight_world_position), ef_guest_address(v0));
    if (normalize_vector_b4424(ef_guest_address(v1), ef_guest_address(v2)) == 0u)
        return 1u;
    lim = g_weapon_type_records[EF_PROJECTILE(u)->type].seeker_angle;
    k1 = 3.1415926536;
    k2 = 0.005555555555555555;
    lim = lim * k1 * k2;
    if (angle_between_88ff8(ef_guest_address(g_flight_forward_direction), ef_guest_address(v1)) < lim)
        return 1u;
    EF_PROJECTILE(u)->decoy = 0u;
    return 0u;
}

/* 0x89c64, 418 bytes. Load the weapon's flight coefficients and
 * convert the projectile and target to the flight model's coordinates. */
void load_flight_model_89c64(ef_addr32 rec)
{
    const ef_weapon_type *weapon = &g_weapon_type_records[EF_PROJECTILE(rec)->type];
    uint8_t t;

    g_flight_frame_time = (double)(uint32_t)g_simulation_tick_step * 0.02;
    memcpy(&g_flight_mass, &weapon->mass, sizeof(double));
    memcpy(&g_flight_thrust, &weapon->thrust, sizeof(double));
    memcpy(&g_flight_drag_coefficient, &weapon->drag_coefficient, sizeof(double));
    if (g_alternate_ballistics != 0)
        memcpy(&g_flight_drag_coefficient, &weapon->alternate_drag, sizeof(double));
    memcpy(&g_flight_load_limit, &weapon->load_limit, sizeof(double));
    memcpy(&g_flight_turn_coefficient, &weapon->turn_coefficient, sizeof(double));
    g_seeker_angle_limit = weapon->seeker_angle * 3.1415926536 * 0.005555555555555555;
    convert_scene_vector(rec, ef_guest_address(g_flight_world_position));
    transform_child_coordinates(rec, ef_guest_address(g_flight_target_position));
    transform_signed_angle_pair(rec, ef_guest_address(&g_flight_pitch), ef_guest_address(&g_flight_heading));
    convert_scene_scalar(rec, ef_guest_address(&g_flight_speed));
    g_flight_density = estimate_coefficient_6c1f0(g_flight_world_position[2]);
    g_flight_turn_limit = 8.72664626e-06;
    g_flight_gravity = 9.81;
    t = EF_PROJECTILE(rec)->type;
    if ((t == EF_ROUND_CANNON || t == 9 || t == 0x14) && !g_alternate_ballistics)
        g_flight_gravity = 0.0;
}

/* 0x89e08, 325 bytes. Extrapolate a remote round between packets. Retire it after 50 ticks. */
void advance_object_89e08(ef_addr32 obj)
{
	ef_projectile *round;
	double tmp[7];
	ef_addr32 t = ef_guest_address(tmp);
	uint16_t dt;
	uint32_t sum;
	double d38, a20, a28, v30, c20, s20, c28, s28;
	double *p = tmp;

	if (obj == 0 || g_local_paused != 0) return;
	round = EF_PROJECTILE(obj);
	dt = (uint16_t)(g_comms_initial_clock_dx - round->last_tick);
	round->last_tick = g_comms_initial_clock_dx;
	if (dt & 0x8000) dt = 0;
	if (dt > 0x96) dt = 0x96;
	sum = (uint32_t)dt + round->ticks_since_packet;
	if (sum >= 0x32) {
		round->ticks_since_packet = 0x32;
		release_object_878c8(obj);
		return;
	}
	round->ticks_since_packet = (uint16_t)sum;
	d38 = (double)dt * 0.02;
	convert_scene_vector(obj, t);
	convert_scene_scalar(obj, t + 0x30);
	transform_signed_angle_pair(obj, t + 0x20, t + 0x28);
	round->last_x = round->x;
	round->last_y = round->y;
	round->last_z = round->z;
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

/* 0x8a1dc, 313 bytes. Updates the best (smallest-angle) target direction for
 * an object that has a detail block, using its three detail fields. */
void update_best_direction(ef_addr32 obj)
{
	double d50, d58, d60, limit, c50, len;
	double v0[3], v18[3], v30[3];
	uint64_t bits = 0x3ee24d15211975d4ull;

	if (EF_PROJECTILE(obj)->target == 0)
		return;
	memcpy(&limit, &bits, sizeof limit);
	copy_detail_fields_88cd0(obj, ef_guest_address(&d50), ef_guest_address(&d58), ef_guest_address(&d60));
	c50 = cos_b45a2(d50);
	len = vector_length_b4364(ef_guest_address(g_flight_target_delta)) / g_flight_speed;
	v30[0] = len * d60 * cos_b45a2(d58) * c50 + g_flight_target_position[0];
	len = vector_length_b4364(ef_guest_address(g_flight_target_delta)) / g_flight_speed;
	v30[1] = len * d60 * sin_b45ac(d58) * c50 + g_flight_target_position[1];
	len = vector_length_b4364(ef_guest_address(g_flight_target_delta)) / g_flight_speed;
	v30[2] = len * d60 * (-sin_b45ac(d50)) + g_flight_target_position[2];
	subtract_scene_vectors(ef_guest_address(v0), ef_guest_address(g_flight_world_position), ef_guest_address(v30));
	if (normalize_vector_b4424(ef_guest_address(v18), ef_guest_address(v0)) != 0)
		limit = angle_between_88ff8(ef_guest_address(g_flight_forward_direction), ef_guest_address(v18));
	if (limit < g_seeker_angle_limit) {
		copy_24_bytes(ef_guest_address(g_flight_target_delta), ef_guest_address(v0));
		copy_24_bytes(ef_guest_address(g_flight_target_direction), ef_guest_address(v18));
		g_flight_turn_limit = limit;
	}
}

/* 0x8965c, 59 bytes. */
void activate_8965c(ef_addr32 object)
{
    g_ui_active_record_scan_latch = 1;
    g_preview_approach_phase = 0;
    EF_PROJECTILE(object)->smoke_active = 1;
    if (g_flight_world_active != 0)
        run_page_text_9e508(EF_PROJECTILE(object)->page, 3);
    step_flight_object_8a318(object);
}

/* 0x89990, 69 bytes. */
void activate_89990(ef_addr32 object)
{
    uint32_t kind;

    g_ui_active_record_scan_latch = 1;
    EF_PROJECTILE(object)->smoke_active = 1;
    kind = EF_PROJECTILE(object)->type;
    if (kind == 5 || kind == 8)
        EF_PROJECTILE(object)->smoke_active = 0;
    if (g_flight_world_active != 0)
        run_page_text_9e508(EF_PROJECTILE(object)->page, 3);
    step_flight_object_8a318(object);
}
