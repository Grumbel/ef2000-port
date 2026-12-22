/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Lift demand, turn limits and drag of the current (AI) aircraft. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define GRAVITY 9.81

#define AIRBRAKE EF_F64(0x001f6fb0u)          /* above 1: extra drag */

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

	g_lift_demand = (EF_F64(g_current_object + OBJECT_LOAD) * GRAVITY + g_body_rate_q * g_chase_forward_speed) *
	              g_chase_lift;
	max_lift = pressure() * g_chase_area_scale;
	if (g_lift_demand > max_lift)
		g_lift_demand = max_lift;
	min_lift = -max_lift * 0.3333333333333333;
	if (!(g_lift_demand >= min_lift))
		g_lift_demand = min_lift;

	load = EF_F64(g_current_object + OBJECT_LOAD) * GRAVITY;
	if (lift_at(g_chase_turn_limit) > max_lift) {
		g_chase_turn_limit = rate_for(max_lift, load);
		if (!(g_chase_turn_limit >= 0.01745329252)) {
			EF_U32(0x001f7138u) = 0xa252dd11u; /* 0.01745329252 */
			EF_U32(0x001f713cu) = 0x3f91df46u;
		}
		g_turn_limit_low = -g_chase_turn_limit * 0.3333333333333333;
	}
	load = EF_F64(g_current_object + OBJECT_LOAD) * GRAVITY;
	min_lift = -max_lift * 0.3333333333333333;
	if (!(lift_at(g_chase_turn_limit) >= min_lift)) {
		g_turn_limit_low = rate_for(min_lift, load);
		g_chase_turn_limit = -g_turn_limit_low * 3.0;
	}

	if (EF_F64(g_current_object + OBJECT_ALTITUDE) >= g_player_departure_reference_height &&
	    !(g_chase_forward_speed >= g_player_minimum_ground_speed_demand))
		g_lift_demand = 0.0;

	if (!(1.0 >= g_chase_forward_speed)) {
		q = pressure();
		g_parasite_drag = g_drag_coefficient * q;
		if (!(1.0 >= AIRBRAKE))
			g_parasite_drag = (g_drag_coefficient + 0.025) * q;
		if ((EF_U8(g_current_object + OBJECT_FLAGS) & 0x40u) != 0u)
			g_parasite_drag = pressure() * g_stores_drag + g_parasite_drag;
		g_total_drag = g_induced_drag * g_lift_demand * g_lift_demand / pressure() + g_parasite_drag;
	} else {
		g_total_drag = 0.0;
		g_parasite_drag = 0.0;
	}
	if (0.0 > g_total_drag)
		g_total_drag = 0.0;
}
