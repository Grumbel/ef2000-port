/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The flight model's force of one wheel on the ground: the strut's spring
 * and damper, rolling resistance and the side grip or braking. */

#include "ef_abi.h"
#include "ef_mem.h"

#define F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))
#define LOCAL(p) ((ef_addr32)(uintptr_t)(p))

#define GROUND_LEVEL 0x00432240u
#define POSITION 0x00432320u    /* world vector */
#define BODY_VELOCITY 0x004322e8u
#define BODY_RATES 0x00432338u
#define UP_ROW 0x004644b0u      /* the attitude's third row */
#define UP_Z (UP_ROW + 16u)
#define GROUND_SPEED 0x00432218u
#define WET_RUNWAY EF_U8(0x0015fa85u)
#define SKID_LEFT EF_U8(0x0043397au)
#define SKID_RIGHT EF_U8(0x0043397bu)

/* The working state of the current wheel. */
#define WHEEL_GROUND 0x004326e8u
#define WHEEL_POINT 0x00432678u  /* body vector */
#define WHEEL_WORLD 0x00432660u  /* world vector */
#define POINT_VELOCITY 0x00432728u
#define WORLD_VELOCITY 0x00432708u
#define SINK_SPEED (WORLD_VELOCITY + 16u)
#define DEPTH 0x00432748u
#define SINK 0x00432758u
#define SPRING 0x004325a0u
#define DAMPER 0x00432598u
#define SPRINGS 0x004324d0u     /* per wheel */
#define DAMPERS 0x00432530u
#define ROLLING 0x00432760u     /* rolling and brake coefficient */
#define WET_BRAKING 0x00432698u
#define GRIP 0x004326a8u
#define SIDE_GRIP 0x004326d8u
#define SIDE_FORCE 0x004324f8u
#define DRAG_X 0x004329a0u
#define DRAG_Y 0x00432958u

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

	if (F64(DEPTH) < SOFT_DEPTH)
		load = -F64(DEPTH) * F64(SPRING);
	else
		load = -SOFT_DEPTH * F64(SPRING) - (F64(DEPTH) + -SOFT_DEPTH) * F64(SPRING) * HARD_SPRING;
	load = load - F64(SINK) * F64(DAMPER);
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
	F64(WHEEL_GROUND) = F64(GROUND_LEVEL);
	F64(WHEEL_POINT) = F64(wheel);
	EF_U32(WHEEL_POINT + 8u) = EF_U32(wheel + 8u);
	EF_U32(WHEEL_POINT + 12u) = EF_U32(wheel + 12u);
	F64(WHEEL_POINT + 16u) = F64(wheel + 16u);
	transform_by_global_matrix_ea038(WHEEL_WORLD, WHEEL_POINT);
	F64(WHEEL_WORLD) = F64(POSITION) + F64(WHEEL_WORLD);
	F64(WHEEL_WORLD + 8u) = F64(POSITION + 8u) + F64(WHEEL_WORLD + 8u);
	F64(WHEEL_WORLD + 16u) = F64(POSITION + 16u) + F64(WHEEL_WORLD + 16u);
	cross_product_doubles(POINT_VELOCITY, BODY_RATES, WHEEL_POINT);
	F64(POINT_VELOCITY) = F64(BODY_VELOCITY) + F64(POINT_VELOCITY);
	F64(POINT_VELOCITY + 8u) = F64(BODY_VELOCITY + 8u) + F64(POINT_VELOCITY + 8u);
	F64(POINT_VELOCITY + 16u) = F64(BODY_VELOCITY + 16u) + F64(POINT_VELOCITY + 16u);
	transform_by_global_matrix_ea038(WORLD_VELOCITY, POINT_VELOCITY);
	if (F64(WHEEL_WORLD + 16u) < F64(WHEEL_GROUND))
		return;
	if (F64(UP_Z) < MIN_UPRIGHT)
		return;

	F64(DEPTH) = F64(WHEEL_WORLD + 16u) - F64(WHEEL_GROUND);
	if (F64(DEPTH) > MAX_DEPTH)
		F64(DEPTH) = MAX_DEPTH;
	if (n == 0)
		F64(wheel + WHEEL_COMPRESSION) = F64(DEPTH) * COMPRESSION_SCALE;
	else
		F64(wheel + WHEEL_COMPRESSION) = 0.0;
	F64(SINK) = F64(SINK_SPEED);
	EF_U32(SPRING) = EF_U32(SPRINGS + (uint32_t)((int32_t)n * 8));
	EF_U32(SPRING + 4u) = EF_U32(SPRINGS + (uint32_t)((int32_t)n * 8) + 4u);
	EF_U32(DAMPER) = EF_U32(DAMPERS + (uint32_t)((int32_t)n * 8));
	EF_U32(DAMPER + 4u) = EF_U32(DAMPERS + (uint32_t)((int32_t)n * 8) + 4u);
	if (F64(SINK) > 0.0)
		F64(DAMPER) = F64(DAMPER) * RISING_DAMPING;
	else if (F64(SINK) < 0.0)
		F64(DAMPER) = F64(DAMPER) * FALLING_DAMPING;

	load = strut_load();
	force[0] = load * F64(UP_ROW) + force[0];
	force[1] = load * F64(UP_ROW + 8u) + force[1];
	force[2] = load * F64(UP_ROW + 16u) + force[2];

	heading[0] = -guest_fn_b45ac(steer);
	heading[1] = guest_fn_b45a2(steer);
	heading[2] = 0.0;
	up[0] = F64(UP_ROW);
	up[1] = F64(UP_ROW + 8u);
	up[2] = F64(UP_ROW + 16u);

	/* Rolling resistance along the heading, weaker when slow. */
	reject_vector_b449c(LOCAL(tmp), LOCAL(up), LOCAL(heading));
	if (normalize_vector_b4424(LOCAL(roll), LOCAL(tmp)) != 0u) {
		speed = dot_product_b43dc(LOCAL(roll), POINT_VELOCITY);
		F64(GRIP) = F64(ROLLING);
		if (speed < SLOW_SPEED)
			F64(GRIP) = speed * 0.5 * F64(GRIP);
		scale = F64(GRIP) * load * 0.5;
		force[0] = scale * roll[0] + force[0];
		force[1] = scale * roll[1] + force[1];
		force[2] = scale * roll[2] + force[2];
	}

	if (SKID_RIGHT != 0u || SKID_LEFT != 0u || F64(GROUND_SPEED) < TAXI_SPEED) {
		F64(SIDE_GRIP) = SKID_GRIP;
	} else {
		F64(SIDE_GRIP) = F64(GROUND_SPEED) * 0.041 - guest_fn_a4470(F64(GROUND_SPEED)) * 0.123;
		if (n == 0) {
			shake = (int32_t)(uint16_t)half_word_9c960() % 80;
			force[2] = force[2] - (double)shake * F64(GROUND_SPEED) * F64(GROUND_SPEED);
		}
	}
	if (WET_RUNWAY != 0u)
		F64(SIDE_GRIP) = F64(SIDE_GRIP) * WET_FACTOR;

	/* Grip across the heading, or the brakes. */
	cross_product_doubles(LOCAL(tmp), LOCAL(heading), LOCAL(up));
	if (normalize_vector_b4424(LOCAL(side), LOCAL(tmp)) == 0u) {
		accum_cross_119f10(WHEEL_POINT, LOCAL(force));
		return;
	}
	F64(SIDE_FORCE) = F64(SIDE_GRIP) * load;
	if (brake != 0.0) {
		F64(GRIP) = F64(ROLLING) * brake;
		if (WET_RUNWAY != 0u)
			F64(GRIP) = F64(WET_BRAKING) * F64(GRIP);
		if (F64(GRIP) < F64(SIDE_GRIP))
			F64(GRIP) = F64(SIDE_GRIP);
		if (0.0 > F64(GRIP))
			F64(GRIP) = 0.0;
		F64(SIDE_FORCE) = F64(GRIP) * load;
		if (F64(GROUND_SPEED) < SLOW_SPEED)
			force[0] = force[0] - F64(DRAG_X) * THIRD * side[0];
	}
	force[1] = force[1] - F64(DRAG_Y) * THIRD;
	/* The grip opposes the sideways velocity. */
	if (!(0.0 >= F64(POINT_VELOCITY) * F64(SIDE_FORCE)))
		EF_U8(SIDE_FORCE + 7u) ^= 0x80u;
	if (F64(GROUND_SPEED) < SLOW_SPEED)
		F64(SIDE_FORCE) = F64(GROUND_SPEED) * 0.5 * F64(SIDE_FORCE);
	force[0] = F64(SIDE_FORCE) * side[0] + force[0];
	force[2] = F64(SIDE_FORCE) * side[2] + force[2];
	accum_cross_119f10(WHEEL_POINT, LOCAL(force));
}
