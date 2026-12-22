/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The flight model's ground forces: wheel contacts, thrust held on the
 * ground and the arrestor cable. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#include <math.h>

#define F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* The accumulated body force and moment, three doubles each. */
#define FORCE 0x00432a28u
#define MOMENT 0x004329c0u

#define GROUND_LEVEL 0x00432240u
#define POSITION 0x00432320u     /* world vector */
#define VELOCITY 0x004322a8u     /* world vector */
#define ATTITUDE 0x00464480u     /* matrix, row major */
#define GROUND_SPEED 0x00432218u
#define THROTTLE 0x004327c0u
#define ENGINE_LEFT 0x00432800u
#define ENGINE_RIGHT 0x00432810u
#define TIME_STEP 0x004330d0u
#define TOTAL_MASS 0x00433050u
#define CLEARANCE 4.0
#define HELD_THRUST 500000.0
#define HELD_THROTTLE 0.6

#define SUPPORTED EF_U8(0x0043397cu)
#define GEAR_DOWN EF_U8(0x0043398cu)
#define WHEELS_HELD EF_U8(0x00433988u)
#define THRUST_RELEASED EF_U8(0x0043398bu)

/* The three wheels: 0x119f88 records and 0x11a5c0 contact points. */
#define WHEEL_RECORD(i) (0x00433310u + (uint32_t)(i) * 0x51u)
#define WHEEL_LOAD_NOSE 0x00432460u
#define WHEEL_LOAD_LEFT 0x00432568u
#define WHEEL_LOAD_RIGHT 0x00432590u
#define CONTACT_POINT(i) (0x004325a8u + (uint32_t)(i) * 0x18u)
#define WHEELS 3

/* The arrestor: the hook, where the cable caught it and its pull. */
#define HOOK_DOWN EF_U8(0x00433987u)
#define CABLE_AVAILABLE EF_U8(0x00433986u)
#define CABLE_STATE EF_U8(0x00433989u)
#define CABLE_FREE 0u
#define CABLE_CAUGHT 1u
#define CABLE_BRAKING 2u
#define HOOK_OFFSET 0x00432438u  /* body vector */
#define HOOK_WORLD 0x00432400u   /* world vector */
#define CABLE_ANCHOR 0x004323d8u /* world vector */
#define CABLE_LENGTH 0x004323f0u
#define CABLE_STRETCH 0x00432420u /* x, y; z at CABLE_STRETCH_Z */
#define CABLE_STRETCH_Z 0x00432350u
#define CABLE_STIFFNESS 0x00432480u
#define CABLE_DAMPING 0x00432a78u /* vector */
#define CABLE_PULL 0x004324a0u    /* world vector */
#define CABLE_BODY_PULL 0x004323b8u
#define CABLE_MOMENT 0x00432488u
#define CABLE_LIMIT 600.0
#define CABLE_FAST 200.0
#define CABLE_SLOW_SPEED 4.0

static void zero_double(ef_addr32 a)
{
	EF_U32(a) = 0u;
	EF_U32(a + 4u) = 0u;
}

static void zero_vector(ef_addr32 a)
{
	zero_double(a);
	zero_double(a + 8u);
	zero_double(a + 16u);
}

static double hook_world(int i)
{
	return F64(POSITION + (uint32_t)i * 8u) + F64(HOOK_WORLD + (uint32_t)i * 8u);
}

/* The cable pulls back along its stretch, and harder while the aircraft
 * is fast or far along. */
static void pull_cable(void)
{
	double inv;
	double scale;
	double stiffness;

	F64(CABLE_STRETCH) = hook_world(0) - F64(CABLE_ANCHOR);
	F64(CABLE_STRETCH + 8u) = hook_world(1) - F64(CABLE_ANCHOR + 8u);
	F64(CABLE_STRETCH_Z) = hook_world(2) - F64(CABLE_ANCHOR + 16u);
	F64(CABLE_LENGTH) = guest_fn_a4470(F64(CABLE_STRETCH) * F64(CABLE_STRETCH) +
	                                   F64(CABLE_STRETCH + 8u) * F64(CABLE_STRETCH + 8u) +
	                                   F64(CABLE_STRETCH_Z) * F64(CABLE_STRETCH_Z));
	inv = 1.0 / F64(CABLE_LENGTH);
	stiffness = F64(CABLE_STIFFNESS);
	F64(CABLE_PULL) = -(F64(CABLE_STRETCH) * inv * F64(VELOCITY) * stiffness);
	F64(CABLE_PULL + 8u) = -(F64(CABLE_STRETCH + 8u) * inv * F64(VELOCITY + 8u) * stiffness);
	F64(CABLE_PULL + 16u) = -(F64(CABLE_STRETCH_Z) * inv * F64(VELOCITY + 16u) * stiffness);

	if (F64(CABLE_LENGTH) > CABLE_FAST || !(fabs(F64(GROUND_SPEED)) >= CABLE_SLOW_SPEED)) {
		scale = 1.0 / F64(TIME_STEP);
		inv = 1.0 / F64(CABLE_LENGTH);
		F64(CABLE_PULL) -= (F64(VELOCITY) * scale * F64(TOTAL_MASS) + F64(CABLE_DAMPING)) *
		                   (F64(CABLE_STRETCH) * inv);
		F64(CABLE_PULL + 8u) -= (F64(VELOCITY + 8u) * scale * F64(TOTAL_MASS) + F64(CABLE_DAMPING + 8u)) *
		                        (F64(CABLE_STRETCH + 8u) * inv);
		CABLE_STATE = CABLE_BRAKING;
		F64(CABLE_PULL + 16u) -= (F64(VELOCITY + 16u) * scale * F64(TOTAL_MASS) + F64(CABLE_DAMPING + 16u)) *
		                         (F64(CABLE_STRETCH_Z) * inv);
	}

	matrix_transpose_mul_vector_b4508(CABLE_BODY_PULL, CABLE_PULL, ATTITUDE);
	F64(FORCE) = F64(CABLE_BODY_PULL) + F64(FORCE);
	F64(FORCE + 8u) = F64(CABLE_BODY_PULL + 8u) + F64(FORCE + 8u);
	F64(FORCE + 16u) = F64(CABLE_BODY_PULL + 16u) + F64(FORCE + 16u);
	F64(CABLE_MOMENT) = F64(HOOK_OFFSET + 8u) * F64(CABLE_BODY_PULL + 16u) -
	                    F64(HOOK_OFFSET + 16u) * F64(CABLE_BODY_PULL + 8u);
	F64(CABLE_MOMENT + 8u) = F64(HOOK_OFFSET + 16u) * F64(CABLE_BODY_PULL) -
	                         F64(HOOK_OFFSET) * F64(CABLE_BODY_PULL + 16u);
	F64(CABLE_MOMENT + 16u) = F64(HOOK_OFFSET) * F64(CABLE_BODY_PULL + 8u) -
	                          F64(HOOK_OFFSET + 8u) * F64(CABLE_BODY_PULL);
	F64(MOMENT) = F64(CABLE_MOMENT) + F64(MOMENT);
	F64(MOMENT + 8u) = F64(CABLE_MOMENT + 8u) + F64(MOMENT + 8u);
	F64(MOMENT + 16u) = F64(CABLE_MOMENT + 16u) + F64(MOMENT + 16u);
}

static void update_cable(void)
{
	if (HOOK_DOWN != 0u && CABLE_STATE == CABLE_FREE && CABLE_AVAILABLE == 1u) {
		/* Catch the cable where the hook is now, at ground level. */
		matrix_mul_vector_b4550(HOOK_WORLD, HOOK_OFFSET, ATTITUDE);
		zero_double(CABLE_LENGTH);
		F64(CABLE_ANCHOR) = hook_world(0);
		F64(CABLE_ANCHOR + 8u) = hook_world(1);
		CABLE_STATE = CABLE_CAUGHT;
		F64(CABLE_ANCHOR + 16u) = F64(GROUND_LEVEL);
		return;
	}
	if (CABLE_STATE == CABLE_FREE)
		return;
	if (F64(CABLE_LENGTH) > CABLE_LIMIT || GEAR_DOWN == 0u || CABLE_AVAILABLE == 0u) {
		CABLE_STATE = CABLE_FREE;
		return;
	}
	pull_cable();
}

/* 0x11a6e4, 1337 bytes. Gather the ground forces into the body force and
 * moment, both cleared first. While the position's z is above
 * GROUND_LEVEL - 4 the wheels with the gear down (0x119f88) and the three
 * contact points (0x11a5c0) push; held wheels with both engines running
 * and the throttle at 0.6 or more push along the attitude's first row
 * (x and z, 500000 strong) unless released (0x43398b); and the arrestor
 * hook catches, pulls or drops the cable. A body force that does
 * not push down leaves the aircraft unsupported and the wheels unheld; a
 * frozen flight model has no force or moment. */
void apply_ground_forces_11a6e4(void)
{
	int i;

	zero_vector(MOMENT);
	zero_vector(FORCE);
	if (F64(GROUND_LEVEL) + -CLEARANCE < F64(POSITION + 16u)) {
		if (GEAR_DOWN != 0u) {
			guest_fn_119f88_x(WHEEL_RECORD(0), F64(WHEEL_LOAD_NOSE), 0.0, 0);
			guest_fn_119f88_x(WHEEL_RECORD(1), 0.0, F64(WHEEL_LOAD_LEFT), 1);
			guest_fn_119f88_x(WHEEL_RECORD(2), 0.0, F64(WHEEL_LOAD_RIGHT), 2);
		}
		for (i = 0; i < WHEELS; i++)
			accum_depth_force_11a5c0(CONTACT_POINT(i));
		if (WHEELS_HELD != 0u && F64(ENGINE_LEFT) != 0.0 && F64(ENGINE_RIGHT) != 0.0 &&
		    F64(THROTTLE) >= HELD_THROTTLE && THRUST_RELEASED == 0u) {
			F64(FORCE) = F64(ATTITUDE) * HELD_THRUST + F64(FORCE);
			F64(FORCE + 16u) = HELD_THRUST * F64(ATTITUDE + 16u) + F64(FORCE + 16u);
		}
		update_cable();
	}

	if (0.0 > F64(FORCE + 16u)) {
		SUPPORTED = 1;
	} else {
		WHEELS_HELD = 0;
		SUPPORTED = 0;
	}
	if (g_flight_model_frozen != 0u) {
		zero_vector(FORCE);
		zero_vector(MOMENT);
	}
}
