/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Lift demand, turn limits and drag of the current (AI) aircraft. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define GRAVITY 9.81

#define LIFT_DEMAND EF_F64(0x00128494u)
#define PARASITE_DRAG EF_F64(0x00128484u)
#define TOTAL_DRAG EF_F64(0x0012848cu)
#define TURN_LIMIT EF_F64(0x001f7138u)       /* upper pitch-rate limit */
#define TURN_LIMIT_LOW EF_F64(0x001f70c8u)   /* lower pitch-rate limit */
#define DRAG_COEFFICIENT EF_F64(0x001f7168u)
#define AIRBRAKE EF_F64(0x001f6fb0u)          /* above 1: extra drag */
#define STORES_DRAG EF_F64(0x001f6fb8u)       /* with flag 0x40 */
#define INDUCED_DRAG EF_F64(0x001f7190u)

/* Object record fields. */
#define OBJECT_FLAGS 0x24u    /* byte, 0x40: external stores */
#define OBJECT_ALTITUDE 0x59u /* double */
#define OBJECT_LOAD 0xe1u     /* double, load factor in g */

/* The dynamic pressure 0.5 * rho * v^2, times the mass scale. */
static double pressure(void)
{
	return g_chase_air_density * 0.5 * g_chase_forward_speed * g_chase_forward_speed * g_chase_mass_scale;
}

/* The lift needed at pitch rate RATE. */
static double lift_at(double rate)
{
	return (rate * g_chase_forward_speed + EF_F64(g_current_object + OBJECT_LOAD) * GRAVITY) * g_chase_lift;
}

/* The pitch rate that needs lift LIFT; 0 when slower than 1. */
static double rate_for(double lift, double load)
{
	if (!(1.0 >= g_chase_forward_speed))
		return (lift / g_chase_lift - load) / g_chase_forward_speed;
	return 0.0;
}

/* 0x6c92c, 814 bytes. Set the current aircraft's lift demand 0x128494
 * from its load (+0xe1) and the attitude, clamped to the available lift
 * (dynamic pressure times 0x1f7158) and a third of it negative; limit the
 * upward pitch rate 0x1f7138 (at least one degree) and the downward one
 * 0x1f70c8 (a third of it) to what that lift allows. Near the ground below
 * the minimum speed no lift is demanded. Faster than 1 the drag is the
 * parasite drag 0x128484 (0x1f7168, plus 0.025 with the airbrake, plus the
 * stores' drag) and the induced drag L^2 * 0x1f7190 / q, else both are 0;
 * the total drag 0x12848c is never negative. */
void update_lift_and_drag_6c92c(void)
{
	double max_lift;
	double min_lift;
	double load;
	double q;

	LIFT_DEMAND = (EF_F64(g_current_object + OBJECT_LOAD) * GRAVITY + g_chase_attitude_bias * g_chase_forward_speed) *
	              g_chase_lift;
	max_lift = pressure() * g_chase_area_scale;
	if (LIFT_DEMAND > max_lift)
		LIFT_DEMAND = max_lift;
	min_lift = -max_lift * 0.3333333333333333;
	if (!(LIFT_DEMAND >= min_lift))
		LIFT_DEMAND = min_lift;

	load = EF_F64(g_current_object + OBJECT_LOAD) * GRAVITY;
	if (lift_at(TURN_LIMIT) > max_lift) {
		TURN_LIMIT = rate_for(max_lift, load);
		if (!(TURN_LIMIT >= 0.01745329252)) {
			EF_U32(0x001f7138u) = 0xa252dd11u; /* 0.01745329252 */
			EF_U32(0x001f713cu) = 0x3f91df46u;
		}
		TURN_LIMIT_LOW = -TURN_LIMIT * 0.3333333333333333;
	}
	load = EF_F64(g_current_object + OBJECT_LOAD) * GRAVITY;
	min_lift = -max_lift * 0.3333333333333333;
	if (!(lift_at(TURN_LIMIT) >= min_lift)) {
		TURN_LIMIT_LOW = rate_for(min_lift, load);
		TURN_LIMIT = -TURN_LIMIT_LOW * 3.0;
	}

	if (EF_F64(g_current_object + OBJECT_ALTITUDE) >= g_player_departure_reference_height &&
	    !(g_chase_forward_speed >= g_player_minimum_ground_speed_demand))
		LIFT_DEMAND = 0.0;

	if (!(1.0 >= g_chase_forward_speed)) {
		q = pressure();
		PARASITE_DRAG = DRAG_COEFFICIENT * q;
		if (!(1.0 >= AIRBRAKE))
			PARASITE_DRAG = (DRAG_COEFFICIENT + 0.025) * q;
		if ((EF_U8(g_current_object + OBJECT_FLAGS) & 0x40u) != 0u)
			PARASITE_DRAG = pressure() * STORES_DRAG + PARASITE_DRAG;
		TOTAL_DRAG = INDUCED_DRAG * LIFT_DEMAND * LIFT_DEMAND / pressure() + PARASITE_DRAG;
	} else {
		TOTAL_DRAG = 0.0;
		PARASITE_DRAG = 0.0;
	}
	if (0.0 > TOTAL_DRAG)
		TOTAL_DRAG = 0.0;
}
