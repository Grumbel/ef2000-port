/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* Lift table doubles (0x432c..). */

/* Build the lift coefficient from the table terms, limit it to the
   maximum (softly, by up to the share of the leading edge flap, when it is enabled) and
   the negative maximum, and derive the lift force
   0.5 * rho * V^2 * area * CL. */
void update_lift_coefficient_1196c8(void)
{
	uint8_t limited = 0;

	g_flap_zero_alpha_lift = g_flap * g_lift_per_flap * g_full_flap_angle + g_zero_alpha_lift;
	g_lift_coefficient_max = g_flap * g_lift_max_per_flap * g_full_flap_angle + g_clean_lift_coefficient_max;
	g_lift_coefficient_min = -g_lift_coefficient_max;
	g_wing_lift_coefficient = g_lift_per_alpha * g_angle_of_attack + g_flap_zero_alpha_lift;

	if (g_wing_lift_coefficient > g_lift_coefficient_max) {
		if (g_slats_enabled != 0) {
			double width = g_slat_lift * g_full_slat;
			g_slat_position = (g_wing_lift_coefficient - g_lift_coefficient_max) / width;
			if (1.0 < g_slat_position) {
				g_slat_position = 1.0;
				limited = 1;
				g_wing_lift_coefficient = g_lift_coefficient_max + width;
			}
		} else {
			g_wing_lift_coefficient = g_lift_coefficient_max;
			g_slat_position = 0.0;
			limited = 1;
		}
	}
	if (g_wing_lift_coefficient < g_lift_coefficient_min)
		g_wing_lift_coefficient = g_lift_coefficient_min;

	g_elevator_lift_coefficient = g_lift_per_elevator * g_elevator * g_full_elevator_angle;
	g_lift_coefficient = g_wing_lift_coefficient + g_elevator_lift_coefficient;
	g_lift_force = g_air_density * 0.5 * g_airspeed_squared * g_wing_area * g_lift_coefficient;
	g_lift_limited = limited;
}
