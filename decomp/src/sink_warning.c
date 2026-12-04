/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

extern double g_sink_height_now, g_sink_height_before;
extern double g_sink_drive_a, g_sink_drive_b;
extern double g_sink_factor, g_sink_hold_counter;
extern double g_sink_factor_load, g_sink_factor_base;
extern uint8_t g_sink_warning_active;

extern const double g_sink_minimum_height_multiplier;
extern const double g_sink_height_factor_scale, g_sink_load_scale;
extern const double g_sink_factor_minimum, g_sink_hold_threshold, g_sink_hold_step;

#define WARNING_ENABLED 0x433993u

#define WARNING_CONTROL 0x2d

/* The original tests the bits of the double, so -0.0 counts as zero and
   a NaN as non-zero. */
static int is_nonzero(const double *value)
{
	ef_addr32 address = (ef_addr32)(uintptr_t)value;
	return (EF_U32(address + 4u) & 0x7fffffffu) != 0 || EF_U32(address) != 0;
}

/* Update the factor from the height change while driven, and switch the
   warning control 0x2d on while the height drops by more than 5 per step
   (when enabled) and off otherwise. */
void update_sink_warning_10958c(void)
{
	if (is_nonzero(&g_sink_drive_a) || is_nonzero(&g_sink_drive_b)) {
		if (!is_nonzero(&g_sink_hold_counter)) {
			g_sink_factor = (g_sink_height_now - g_sink_height_before) * 0.01 + g_sink_factor;
			g_sink_factor = g_sink_factor - g_sink_factor_base / (g_sink_factor_load * 25.0);
		}
		if (g_sink_factor < 0.6)
			g_sink_factor = 0.6;
		if (is_nonzero(&g_sink_hold_counter)) {
			g_sink_factor = 1.0;
			if (g_sink_height_now - g_sink_height_before < -5.0)
				g_sink_hold_counter = g_sink_hold_counter + -1.0;
		}
	}

	if (g_sink_height_now - g_sink_height_before < -5.0 && EF_U8(WARNING_ENABLED) != 0) {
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
	if (is_nonzero(&g_sink_drive_a) || is_nonzero(&g_sink_drive_b)) {
		double saved_height = g_sink_height_now;

		/* The original x87 comparisons also take these branches for an
		   unordered height or factor. */
		if (!(g_sink_height_now >= g_sink_height_before))
			g_sink_height_now = g_sink_height_before * g_sink_minimum_height_multiplier;

		if (!is_nonzero(&g_sink_hold_counter)) {
			g_sink_factor = (g_sink_height_now - g_sink_height_before) *
				g_sink_height_factor_scale + g_sink_factor;
			g_sink_factor = g_sink_factor -
				g_sink_factor_base / (g_sink_factor_load * g_sink_load_scale);
		}
		if (!(g_sink_factor >= g_sink_factor_minimum))
			g_sink_factor = 0.6;
		if (g_sink_factor >= 1.0) {
			g_sink_factor = 1.0;
			if (g_sink_height_now - g_sink_height_before >
			    (1.0 + g_sink_hold_counter) * g_sink_hold_threshold &&
			    !is_nonzero(&g_sink_hold_counter)) {
				g_sink_hold_counter = 1.0 + g_sink_hold_counter;
			} else if (g_sink_height_now - g_sink_height_before <
			           g_sink_hold_counter * g_sink_hold_threshold &&
			           is_nonzero(&g_sink_hold_counter)) {
				g_sink_hold_counter = g_sink_hold_counter + g_sink_hold_step;
			}
		}

		g_sink_height_now = saved_height;
	}

	if (g_sink_warning_active != 0)
		claim_ui_slot_801e4(WARNING_CONTROL, 1, 0);
	g_sink_warning_active = 0;
}
