/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#ifndef EF_DECOMP_NATIVE
extern double g_sink_height_now;
extern double g_ground_speed;
#endif
#ifndef EF_DECOMP_NATIVE
#endif
#ifndef EF_DECOMP_NATIVE
extern double g_throttle_demand;
extern double g_reheat_level;
#endif
#ifndef EF_DECOMP_NATIVE
extern double g_total_mass;
extern double g_body_force;
#endif
#ifndef EF_DECOMP_NATIVE
#endif

#ifndef EF_DECOMP_NATIVE
extern const double g_sink_minimum_height_multiplier;
#endif
#ifndef EF_DECOMP_NATIVE
extern const double g_sink_height_factor_scale;
extern const double g_sink_load_scale;
#endif
#ifndef EF_DECOMP_NATIVE
extern const double g_sink_factor_minimum;
extern const double g_sink_hold_threshold;
extern const double g_sink_hold_step;
#endif

#define WARNING_ENABLED 0x433993u

#define WARNING_CONTROL 0x2d

/* The original tests the bits of the double, so -0.0 counts as zero and
   a NaN as non-zero. */
static int is_nonzero(const double *value)
{
	ef_addr32 address = ef_guest_address(value);
	return (EF_U32(address + 4u) & 0x7fffffffu) != 0 || EF_U32(address) != 0;
}

/* Update the factor from the height change while driven, and switch the
   warning control 0x2d on while the height drops by more than 5 per step
   (when enabled) and off otherwise. */
void update_sink_warning_10958c(void)
{
	if (is_nonzero(&g_left_engine_output) || is_nonzero(&g_right_engine_output)) {
		if (!is_nonzero(&g_reheat_level)) {
			g_throttle_demand = (g_sink_height_now - g_ground_speed) * 0.01 + g_throttle_demand;
			g_throttle_demand = g_throttle_demand - g_body_force / (g_total_mass * 25.0);
		}
		if (g_throttle_demand < 0.6)
			g_throttle_demand = 0.6;
		if (is_nonzero(&g_reheat_level)) {
			g_throttle_demand = 1.0;
			if (g_sink_height_now - g_ground_speed < -5.0)
				g_reheat_level = g_reheat_level + -1.0;
		}
	}

	if (g_sink_height_now - g_ground_speed < -5.0 && EF_U8(WARNING_ENABLED) != 0) {
		if (g_sink_warning_active != 1)
			claim_ui_slot_801e4(WARNING_CONTROL, 1, 0);
		g_sink_warning_active = 1;
	} else {
		if (g_sink_warning_active != 0)
			claim_ui_slot_801e4(WARNING_CONTROL, 1, 0);
		g_sink_warning_active = 0;
	}
}


/* 0x109704. Update the hold state and release the active warning control. */
void release_sink_warning_109704(void)
{
	if (is_nonzero(&g_left_engine_output) || is_nonzero(&g_right_engine_output)) {
		double saved_height = g_sink_height_now;

		/* The original x87 comparisons also take these branches for an
		   unordered height or factor. */
		if (!(g_sink_height_now >= g_ground_speed))
			g_sink_height_now = g_ground_speed * g_sink_minimum_height_multiplier;

		if (!is_nonzero(&g_reheat_level)) {
			g_throttle_demand = (g_sink_height_now - g_ground_speed) *
				g_sink_height_factor_scale + g_throttle_demand;
			g_throttle_demand = g_throttle_demand -
				g_body_force / (g_total_mass * g_sink_load_scale);
		}
		if (!(g_throttle_demand >= g_sink_factor_minimum))
			g_throttle_demand = 0.6;
		if (g_throttle_demand >= 1.0) {
			g_throttle_demand = 1.0;
			if (g_sink_height_now - g_ground_speed >
			    (1.0 + g_reheat_level) * g_sink_hold_threshold &&
			    !is_nonzero(&g_reheat_level)) {
				g_reheat_level = 1.0 + g_reheat_level;
			} else if (g_sink_height_now - g_ground_speed <
			           g_reheat_level * g_sink_hold_threshold &&
			           is_nonzero(&g_reheat_level)) {
				g_reheat_level = g_reheat_level + g_sink_hold_step;
			}
		}

		g_sink_height_now = saved_height;
	}

	if (g_sink_warning_active != 0)
		claim_ui_slot_801e4(WARNING_CONTROL, 1, 0);
	g_sink_warning_active = 0;
}
