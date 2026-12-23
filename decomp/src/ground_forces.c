/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The flight model's ground forces: wheel contacts, thrust held on the
 * ground and the arrestor cable. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#include <math.h>

#define F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define CLEARANCE 4.0
#define HELD_THRUST 500000.0
#define HELD_THROTTLE 0.6

#define WHEELS_HELD EF_U8(0x00433988u)
#define THRUST_RELEASED EF_U8(0x0043398bu)

#define WHEELS 3

/* The arrestor: the hook, where the cable caught it and its pull. */
#define CABLE_FREE 0u
#define CABLE_CAUGHT 1u
#define CABLE_BRAKING 2u
#define CABLE_LIMIT 600.0
#define CABLE_FAST 200.0
#define CABLE_SLOW_SPEED 4.0

static void zero_vector(double *vector)
{
	vector[0] = 0.0;
	vector[1] = 0.0;
	vector[2] = 0.0;
}

static double hook_world(int i)
{
	return g_flight_position[i] + g_hook_world_offset[i];
}

/* The cable pulls back along its stretch, and harder while the aircraft
 * is fast or far along. */
static void pull_cable(void)
{
	double inv;
	double scale;
	double stiffness;

	g_cable_stretch[0] = hook_world(0) - g_cable_anchor[0];
	g_cable_stretch[1] = hook_world(1) - g_cable_anchor[1];
	g_cable_stretch_z = hook_world(2) - g_cable_anchor[2];
	g_cable_length = guest_fn_a4470(g_cable_stretch[0] * g_cable_stretch[0] +
	                                   g_cable_stretch[1] * g_cable_stretch[1] +
	                                   g_cable_stretch_z * g_cable_stretch_z);
	inv = 1.0 / g_cable_length;
	stiffness = g_cable_stiffness;
	g_cable_pull[0] = -(g_cable_stretch[0] * inv * g_flight_velocity[0] * stiffness);
	g_cable_pull[1] = -(g_cable_stretch[1] * inv * g_flight_velocity[1] * stiffness);
	g_cable_pull[2] = -(g_cable_stretch_z * inv * g_flight_velocity[2] * stiffness);

	if (g_cable_length > CABLE_FAST || !(fabs(g_ground_speed) >= CABLE_SLOW_SPEED)) {
		scale = 1.0 / g_flight_control_time_step;
		inv = 1.0 / g_cable_length;
		g_cable_pull[0] -= (g_flight_velocity[0] * scale * g_total_mass + g_world_force[0]) *
		                   (g_cable_stretch[0] * inv);
		g_cable_pull[1] -= (g_flight_velocity[1] * scale * g_total_mass + g_world_force[1]) *
		                        (g_cable_stretch[1] * inv);
		g_arrestor_state = CABLE_BRAKING;
		g_cable_pull[2] -= (g_flight_velocity[2] * scale * g_total_mass + g_world_force[2]) *
		                         (g_cable_stretch_z * inv);
	}

	matrix_transpose_mul_vector_b4508(ef_guest_address(g_cable_body_pull), ef_guest_address(g_cable_pull), ef_guest_address(g_attitude_matrix));
	g_ground_force[0] = g_cable_body_pull[0] + g_ground_force[0];
	g_ground_force[1] = g_cable_body_pull[1] + g_ground_force[1];
	g_ground_force[2] = g_cable_body_pull[2] + g_ground_force[2];
	g_cable_moment[0] = g_hook_position[1] * g_cable_body_pull[2] -
	                    g_hook_position[2] * g_cable_body_pull[1];
	g_cable_moment[1] = g_hook_position[2] * g_cable_body_pull[0] -
	                         g_hook_position[0] * g_cable_body_pull[2];
	g_cable_moment[2] = g_hook_position[0] * g_cable_body_pull[1] -
	                          g_hook_position[1] * g_cable_body_pull[0];
	g_ground_moment[0] = g_cable_moment[0] + g_ground_moment[0];
	g_ground_moment[1] = g_cable_moment[1] + g_ground_moment[1];
	g_ground_moment[2] = g_cable_moment[2] + g_ground_moment[2];
}

static void update_cable(void)
{
	if (g_arrestor_hook_down != 0u && g_arrestor_state == CABLE_FREE && g_arrestor_cable_present == 1u) {
		/* Catch the cable where the hook is now, at ground level. */
		matrix_mul_vector_b4550(ef_guest_address(g_hook_world_offset), ef_guest_address(g_hook_position), ef_guest_address(g_attitude_matrix));
		g_cable_length = 0.0;
		g_cable_anchor[0] = hook_world(0);
		g_cable_anchor[1] = hook_world(1);
		g_arrestor_state = CABLE_CAUGHT;
		g_cable_anchor[2] = g_ground_height;
		return;
	}
	if (g_arrestor_state == CABLE_FREE)
		return;
	if (g_cable_length > CABLE_LIMIT || g_model_gear_down == 0u || g_arrestor_cable_present == 0u) {
		g_arrestor_state = CABLE_FREE;
		return;
	}
	pull_cable();
}

/* 0x11a6e4, 1337 bytes. Gather the ground forces into the body force and
 * moment, both cleared first. While the position's z is above
 * the ground height - 4 the wheels with the gear down (0x119f88) and the three
 * contact points (0x11a5c0) push; held wheels with both engines running
 * and the throttle at 0.6 or more push along the attitude's first row
 * (x and z, 500000 strong) unless released (0x43398b); and the arrestor
 * hook catches, pulls or drops the cable. A body force that does
 * not push down leaves the aircraft unsupported and the wheels unheld; a
 * frozen flight model has no force or moment. */
void apply_ground_forces_11a6e4(void)
{
	int i;

	zero_vector(g_ground_moment);
	zero_vector(g_ground_force);
	if (g_ground_height + -CLEARANCE < g_flight_position[2]) {
		if (g_model_gear_down != 0u) {
			guest_fn_119f88_x(ef_guest_address(g_nose_wheel_position), g_nose_wheel_angle, 0.0, 0);
			guest_fn_119f88_x(ef_guest_address(g_left_wheel_position), 0.0, g_model_left_brake, 1);
			guest_fn_119f88_x(ef_guest_address(g_right_wheel_position), 0.0, g_model_right_brake, 2);
		}
		for (i = 0; i < WHEELS; i++)
			accum_depth_force_11a5c0(ef_guest_address(g_body_contact_points[i]));
		if (WHEELS_HELD != 0u && g_left_engine_output != 0.0 && g_right_engine_output != 0.0 &&
		    g_throttle_demand >= HELD_THROTTLE && THRUST_RELEASED == 0u) {
			g_ground_force[0] = g_attitude_matrix[0][0] * HELD_THRUST + g_ground_force[0];
			g_ground_force[2] = HELD_THRUST * g_attitude_matrix[0][2] + g_ground_force[2];
		}
		update_cable();
	}

	if (0.0 > g_ground_force[2]) {
		g_model_on_ground = 1;
	} else {
		WHEELS_HELD = 0;
		g_model_on_ground = 0;
	}
	if (g_flight_model_frozen != 0u) {
		zero_vector(g_ground_force);
		zero_vector(g_ground_moment);
	}
}
