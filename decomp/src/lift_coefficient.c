/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* Lift table doubles (0x432c..). */
#define CL_TERM 0x432cc0u
#define CL_RAW 0x432c70u     /* limited lift coefficient */
#define CL_EXTRA 0x432c78u
#define CL_TOTAL 0x432c18u
#define STALL_RATIO 0x432850u
#define SOFT_STALL 0x433980u /* byte: allow overshoot up to one width */
#define LIMITED 0x433996u    /* byte: the coefficient was limited */
#define LIFT_FORCE 0x432ad0u

/* Build the lift coefficient from the table terms, limit it to the
   maximum (softly, by up to one stall width, when 0x433980 is set) and
   the negative maximum, and derive the lift force
   0.5 * rho * V^2 * area * CL. */
void update_lift_coefficient_1196c8(void)
{
	uint8_t limited = 0;

	EF_F64(CL_TERM) = g_control_filtered_lift * g_control_lift_gain * g_control_lift_gain_scale + g_control_lift_offset;
	g_lift_coefficient_max = g_control_filtered_lift * EF_F64(0x432c88u) * g_control_lift_gain_scale + EF_F64(0x432c20u);
	g_lift_coefficient_min = -g_lift_coefficient_max;
	EF_F64(CL_RAW) = g_control_target_lift * g_angle_of_attack + EF_F64(CL_TERM);

	if (EF_F64(CL_RAW) > g_lift_coefficient_max) {
		if (EF_U8(SOFT_STALL) != 0) {
			double width = g_control_upper_offset * EF_F64(0x4328d0u);
			EF_F64(STALL_RATIO) = (EF_F64(CL_RAW) - g_lift_coefficient_max) / width;
			if (1.0 < EF_F64(STALL_RATIO)) {
				EF_F64(STALL_RATIO) = 1.0;
				limited = 1;
				EF_F64(CL_RAW) = g_lift_coefficient_max + width;
			}
		} else {
			EF_F64(CL_RAW) = g_lift_coefficient_max;
			EF_F64(STALL_RATIO) = 0.0;
			limited = 1;
		}
	}
	if (EF_F64(CL_RAW) < g_lift_coefficient_min)
		EF_F64(CL_RAW) = g_lift_coefficient_min;

	EF_F64(CL_EXTRA) = EF_F64(0x432cd0u) * g_control_pitch_demand * g_control_trim_response;
	EF_F64(CL_TOTAL) = EF_F64(CL_RAW) + EF_F64(CL_EXTRA);
	EF_F64(LIFT_FORCE) = g_air_density * 0.5 * g_airspeed_squared * g_control_reference_area * EF_F64(CL_TOTAL);
	EF_U8(LIMITED) = limited;
}
