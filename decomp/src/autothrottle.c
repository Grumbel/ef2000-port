/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* The autothrottle: hold the target speed with throttle, reheat and
 * airbrake. */

#define REHEAT_SPEED_STEP 30.0

#define AIRBRAKE_CONTROL 0x2d

/* The original tests the bits of the double, so -0.0 counts as zero and
   a NaN as non-zero. */
static int is_nonzero(const double *value)
{
	ef_addr32 address = ef_guest_address(value);
	return (EF_U32(address + 4u) & 0x7fffffffu) != 0 || EF_U32(address) != 0;
}

/* 0x10958c. Slow down: with an engine running, reduce the throttle by the
   speed difference and the acceleration, not below 0.6; with reheat lit
   keep full throttle and drop a reheat stage. The airbrake, where fitted,
   is out while the aircraft is more than 5 too fast. */
void autothrottle_slow_down_10958c(void)
{
	if (is_nonzero(&g_left_engine_output) || is_nonzero(&g_right_engine_output)) {
		if (!is_nonzero(&g_reheat_level)) {
			g_throttle_demand = (g_target_speed - g_ground_speed) * 0.01 + g_throttle_demand;
			g_throttle_demand = g_throttle_demand - g_body_force[0] / (g_total_mass * 25.0);
		}
		if (g_throttle_demand < 0.6)
			g_throttle_demand = 0.6;
		if (is_nonzero(&g_reheat_level)) {
			g_throttle_demand = 1.0;
			if (g_target_speed - g_ground_speed < -5.0)
				g_reheat_level = g_reheat_level + -1.0;
		}
	}

	if (g_target_speed - g_ground_speed < -5.0 && g_airbrake_fitted != 0) {
		if (g_model_airbrake_out != 1)
			claim_ui_slot_801e4(AIRBRAKE_CONTROL, 1, 0);
		g_model_airbrake_out = 1;
	} else {
		if (g_model_airbrake_out != 0)
			claim_ui_slot_801e4(AIRBRAKE_CONTROL, 1, 0);
		g_model_airbrake_out = 0;
	}
}


/* 0x109704. Speed up: with an engine running, open the throttle by the
   speed difference, to at least 0.6, and add or drop a reheat stage for
   every 30 of difference; close the airbrake. */
void autothrottle_speed_up_109704(void)
{
	if (is_nonzero(&g_left_engine_output) || is_nonzero(&g_right_engine_output)) {
		double saved_speed = g_target_speed;

		/* The original x87 comparisons also take these branches for an
		   unordered speed or throttle. */
		if (!(g_target_speed >= g_ground_speed))
			g_target_speed = g_ground_speed * 2.0;

		if (!is_nonzero(&g_reheat_level)) {
			g_throttle_demand = (g_target_speed - g_ground_speed) *
				0.01 + g_throttle_demand;
			g_throttle_demand = g_throttle_demand -
				g_body_force[0] / (g_total_mass * 25.0);
		}
		if (!(g_throttle_demand >= 0.6))
			g_throttle_demand = 0.6;
		if (g_throttle_demand >= 1.0) {
			g_throttle_demand = 1.0;
			if (g_target_speed - g_ground_speed >
			    (1.0 + g_reheat_level) * REHEAT_SPEED_STEP &&
			    !is_nonzero(&g_reheat_level)) {
				g_reheat_level = 1.0 + g_reheat_level;
			} else if (g_target_speed - g_ground_speed <
			           g_reheat_level * REHEAT_SPEED_STEP &&
			           is_nonzero(&g_reheat_level)) {
				g_reheat_level = g_reheat_level + -1.0;
			}
		}

		g_target_speed = saved_speed;
	}

	if (g_model_airbrake_out != 0)
		claim_ui_slot_801e4(AIRBRAKE_CONTROL, 1, 0);
	g_model_airbrake_out = 0;
}
