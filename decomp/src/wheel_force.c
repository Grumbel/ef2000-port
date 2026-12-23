/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The flight model's force of one wheel on the ground: the strut's spring
 * and damper, rolling resistance and the side grip or braking. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))
#define LOCAL(p) (ef_guest_address(p))

#define WET_RUNWAY EF_U8(0x0015fa85u)
#define SKID_LEFT EF_U8(0x0043397au)
#define SKID_RIGHT EF_U8(0x0043397bu)

/* The working state of the current wheel. */

/* Wheel record fields. */
#define WHEEL_COMPRESSION 0x49u /* double */

#define MIN_UPRIGHT 0.2
#define MAX_DEPTH 3.0
#define COMPRESSION_SCALE 0.2857142857142857
#define RISING_DAMPING 0.75
#define FALLING_DAMPING 1.25
#define SOFT_DEPTH 0.6
#define HARD_SPRING 3.0
#define MAX_LOAD -120000.0
#define SLOW_SPEED 2.0
#define TAXI_SPEED 10.0
#define SKID_GRIP 0.02
#define WET_FACTOR 0.75
#define THIRD 0.3333333333333333

/* The strut's force along the up row: negative pushes up. */
static double strut_load(void)
{
	double load;

	if (g_wheel_depth < SOFT_DEPTH)
		load = -g_wheel_depth * g_wheel_spring;
	else
		load = -SOFT_DEPTH * g_wheel_spring - (g_wheel_depth + -SOFT_DEPTH) * g_wheel_spring * HARD_SPRING;
	load = load - g_wheel_sink_speed * g_wheel_damper;
	if (load < MAX_LOAD)
		load = MAX_LOAD;
	return load;
}

/* 0x119f88, 1591 bytes (ret 0x14). The ground force of WHEEL (EAX) with
 * STEER and BRAKE (stack doubles) for wheel INDEX (stack, 0 the nose
 * wheel). A wheel below the ground on an upright aircraft is pressed in
 * up to 3, its strut spring and damper push along the up row, rolling
 * resistance acts along the steered heading and the side grip (or the
 * brake grip, at least the side grip) across it; the nose wheel records
 * its compression and shakes at speed. The force goes through 0x119f10. */
void wheel_force_119f88(ef_addr32 wheel, double steer, double brake, int32_t index)
{
	double up[3];
	double tmp[3];
	double heading[3];
	double roll[3];
	double force[3];
	double side[3];
	double speed;
	double load;
	double scale;
	int32_t shake;
	int16_t n = (int16_t)index;

	force[0] = 0.0;
	force[1] = 0.0;
	force[2] = 0.0;
	g_wheel_ground_height = g_ground_height;
	g_wheel_body_point[0] = F64(wheel);
	g_wheel_body_point[1] = F64(wheel + 8u);
	g_wheel_body_point[2] = F64(wheel + 16u);
	transform_by_global_matrix_ea038(ef_guest_address(g_wheel_world_point), ef_guest_address(g_wheel_body_point));
	g_wheel_world_point[0] = g_flight_position[0] + g_wheel_world_point[0];
	g_wheel_world_point[1] = g_flight_position[1] + g_wheel_world_point[1];
	g_wheel_world_point[2] = g_flight_position[2] + g_wheel_world_point[2];
	cross_product_doubles(ef_guest_address(g_wheel_body_velocity), ef_guest_address(&g_roll_rate), ef_guest_address(g_wheel_body_point));
	g_wheel_body_velocity[0] = g_body_velocity[0] + g_wheel_body_velocity[0];
	g_wheel_body_velocity[1] = g_body_velocity[1] + g_wheel_body_velocity[1];
	g_wheel_body_velocity[2] = g_body_velocity[2] + g_wheel_body_velocity[2];
	transform_by_global_matrix_ea038(ef_guest_address(g_wheel_world_velocity), ef_guest_address(g_wheel_body_velocity));
	if (g_wheel_world_point[2] < g_wheel_ground_height)
		return;
	if (g_attitude_matrix[2][2] < MIN_UPRIGHT)
		return;

	g_wheel_depth = g_wheel_world_point[2] - g_wheel_ground_height;
	if (g_wheel_depth > MAX_DEPTH)
		g_wheel_depth = MAX_DEPTH;
	if (n == 0)
		F64(wheel + WHEEL_COMPRESSION) = g_wheel_depth * COMPRESSION_SCALE;
	else
		F64(wheel + WHEEL_COMPRESSION) = 0.0;
	g_wheel_sink_speed = g_wheel_world_velocity[2];
	g_wheel_spring = g_wheel_springs[n];
	g_wheel_damper = g_wheel_dampers[n];
	if (g_wheel_sink_speed > 0.0)
		g_wheel_damper = g_wheel_damper * RISING_DAMPING;
	else if (g_wheel_sink_speed < 0.0)
		g_wheel_damper = g_wheel_damper * FALLING_DAMPING;

	load = strut_load();
	force[0] = load * g_attitude_matrix[2][0] + force[0];
	force[1] = load * g_attitude_matrix[2][1] + force[1];
	force[2] = load * g_attitude_matrix[2][2] + force[2];

	heading[0] = -sin_b45ac(steer);
	heading[1] = cos_b45a2(steer);
	heading[2] = 0.0;
	up[0] = g_attitude_matrix[2][0];
	up[1] = g_attitude_matrix[2][1];
	up[2] = g_attitude_matrix[2][2];

	/* Rolling resistance along the heading, weaker when slow. */
	reject_vector_b449c(LOCAL(tmp), LOCAL(up), LOCAL(heading));
	if (normalize_vector_b4424(LOCAL(roll), LOCAL(tmp)) != 0u) {
		speed = dot_product_b43dc(LOCAL(roll), ef_guest_address(g_wheel_body_velocity));
		g_wheel_grip = g_wheel_friction;
		if (speed < SLOW_SPEED)
			g_wheel_grip = speed * 0.5 * g_wheel_grip;
		scale = g_wheel_grip * load * 0.5;
		force[0] = scale * roll[0] + force[0];
		force[1] = scale * roll[1] + force[1];
		force[2] = scale * roll[2] + force[2];
	}

	if (SKID_RIGHT != 0u || SKID_LEFT != 0u || g_ground_speed < TAXI_SPEED) {
		g_wheel_side_grip = SKID_GRIP;
	} else {
		g_wheel_side_grip = g_ground_speed * 0.041 - guest_fn_a4470(g_ground_speed) * 0.123;
		if (n == 0) {
			shake = (int32_t)(uint16_t)half_word_9c960() % 80;
			force[2] = force[2] - (double)shake * g_ground_speed * g_ground_speed;
		}
	}
	if (WET_RUNWAY != 0u)
		g_wheel_side_grip = g_wheel_side_grip * WET_FACTOR;

	/* Grip across the heading, or the brakes. */
	cross_product_doubles(LOCAL(tmp), LOCAL(heading), LOCAL(up));
	if (normalize_vector_b4424(LOCAL(side), LOCAL(tmp)) == 0u) {
		accum_cross_119f10(ef_guest_address(g_wheel_body_point), LOCAL(force));
		return;
	}
	g_wheel_side_force = g_wheel_side_grip * load;
	if (brake != 0.0) {
		g_wheel_grip = g_wheel_friction * brake;
		if (WET_RUNWAY != 0u)
			g_wheel_grip = g_wet_friction_factor * g_wheel_grip;
		if (g_wheel_grip < g_wheel_side_grip)
			g_wheel_grip = g_wheel_side_grip;
		if (0.0 > g_wheel_grip)
			g_wheel_grip = 0.0;
		g_wheel_side_force = g_wheel_grip * load;
		if (g_ground_speed < SLOW_SPEED)
			force[0] = force[0] - g_thrust_force[0] * THIRD * side[0];
	}
	force[1] = force[1] - g_aero_force[1] * THIRD;
	/* The grip opposes the sideways velocity. */
	if (!(0.0 >= g_wheel_body_velocity[0] * g_wheel_side_force))
		g_wheel_side_force = -g_wheel_side_force;
	if (g_ground_speed < SLOW_SPEED)
		g_wheel_side_force = g_ground_speed * 0.5 * g_wheel_side_force;
	force[0] = g_wheel_side_force * side[0] + force[0];
	force[2] = g_wheel_side_force * side[2] + force[2];
	accum_cross_119f10(ef_guest_address(g_wheel_body_point), LOCAL(force));
}
