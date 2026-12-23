/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Engine spool-up and thrust of the player's flight model. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))


/* 0x119be0, 813 bytes. Spool the engine towards the throttle at 1.6 per
 * second and derive the thrust: in engine mode 1 the dry thrust grows with
 * the square of the spool between 0.6 and 0.9 and linearly above it, plus
 * the reheat thrust when reheat is on, reduced towards the
 * ceiling; in mode 2, a propeller, the power follows the spool above 0.6
 * and the air density, divided by 1 + speed (a fortieth below speed
 * 39). The thrust (never negative) is scaled by the two engines' output
 * and, vectored by the two nozzle angles or straight ahead,
 * becomes the force and the moments about the engine position. */
void update_engine_thrust_119be0(void)
{
	double ratio;
	double thrust;
	double output;
	double sin_a;
	double sin_b;
	double side;

	g_engine_spool = (g_throttle_demand - g_engine_spool) * (g_flight_control_time_step * 1.6) + g_engine_spool;
	if (g_engine_type == 1u) {
		if (g_engine_spool >= 0.6 && !(g_engine_spool > 0.9))
			g_thrust =
			    square_double_b3fd0((g_engine_spool + -0.6) * 3.333333333333333) * (g_dry_thrust * 0.5);
		else if (g_engine_spool > 0.9)
			g_thrust = ((g_engine_spool + -0.9) * 10.0 + 1.0) * (g_dry_thrust * 0.5);
		else
			g_thrust = 0.0;
		if (g_reheat_available != 0u)
			g_thrust = g_reheat_thrust * g_reheat_level + g_thrust;
		g_thrust =
		    (1.0 - pow_b3fec(g_altitude_km / g_thrust_ceiling_km, g_thrust_altitude_exponent)) *
		    g_thrust;
	}
	if (g_engine_type == 2u) {
		if (g_engine_spool >= 0.6) {
			ratio = g_air_density / g_sea_level_density;
			g_propeller_power = (ratio - (1.0 - ratio) * 0.13245033112582782) *
			                     ((g_engine_spool + -0.6) * 2.5 * g_propeller_power_max);
		} else {
			g_propeller_power = 0.0;
		}
		thrust = g_propeller_power * 2.0 * g_propeller_efficiency;
		g_thrust = thrust / (1.0 + g_airspeed);
		if (!(g_airspeed >= 39.0))
			g_thrust = thrust * 0.025;
	}
	if (0.0 > g_thrust)
		g_thrust = 0.0;

	output = g_left_engine_output + g_right_engine_output;
	g_thrust = g_thrust * output * 0.5;
	thrust = g_thrust;
	if (g_thrust_vectoring != 0u) {
		sin_a = sin_b45ac(g_left_nozzle_angle);
		sin_b = sin_b45ac(g_right_nozzle_angle);
		g_thrust_force[0] =
		    (cos_b45a2(g_left_nozzle_angle) + cos_b45a2(g_right_nozzle_angle)) * thrust * 0.5;
		side = (sin_a + sin_b) * -thrust;
		g_thrust_force[2] = side * 0.5;
		g_thrust_moment[0] = thrust * (sin_a - sin_b) * g_engine_position[1] * 0.5;
		g_thrust_moment[1] = side * g_engine_position[0] * 0.5;
	} else {
		g_thrust_force[0] = thrust;
		thrust = thrust * 0.5;
		g_thrust_moment[1] = thrust * g_engine_position[2] * output;
		g_thrust_moment[2] = thrust * g_engine_position[1] * (g_left_engine_output - g_right_engine_output);
	}
}
