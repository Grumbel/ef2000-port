/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The flight keys while the autopilot flies: they change what it holds. */

#include "ef_abi.h"
#include "ef_autopilot.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Pitch keys: change *HEIGHT, one of the mode heights, by 100 ft.
 * Returns whether a key applied. */
static int adjust_height(double *height)
{
	if (g_key_pitch_up != 0u && !(g_autopilot_height >= AUTOPILOT_LOWEST_HEIGHT)) {
		*height = *height + AUTOPILOT_HEIGHT_STEP;
		g_autopilot_height = *height;
		return 1;
	}
	if (g_key_pitch_down != 0u && g_autopilot_height > AUTOPILOT_HIGHEST_HEIGHT) {
		*height = *height + -AUTOPILOT_HEIGHT_STEP;
		g_autopilot_height = *height;
		return 1;
	}
	return 0;
}

/* Throttle keys: change *SPEED, one of the mode speeds, by 10 knots. */
static void adjust_speed(double *speed, uint16_t faster, uint16_t slower)
{
	if (faster != 0u) {
		if (!(*speed >= AUTOPILOT_FASTEST)) {
			*speed = *speed + AUTOPILOT_SPEED_STEP;
			g_autopilot_speed = *speed;
		}
	} else if (slower != 0u && *speed > AUTOPILOT_SLOWEST) {
		*speed = *speed + -AUTOPILOT_SPEED_STEP;
		g_autopilot_speed = *speed;
	}
}

/* 0x1cfd8, 829 bytes. Apply the held keys to the values of the current mode:
 * height and speed in waypoint mode, height, heading (a degree at a time,
 * from -178 to 180) and speed in heading mode, else only the speed. */
void adjust_autopilot_1cfd8(void)
{
	uint8_t mode = g_autopilot_mode;
	uint16_t slower = g_key_throttle_decrease;
	uint16_t faster = g_key_throttle_increase;

	if (mode == AUTOPILOT_WAYPOINT) {
		if (!adjust_height(&g_autopilot_waypoint_height))
			adjust_speed(&g_autopilot_waypoint_speed, faster, slower);
	}
	if (mode == AUTOPILOT_HEADING) {
		adjust_height(&g_autopilot_selected_height);
		if (g_key_roll_left != 0u) {
			if (!(AUTOPILOT_HEADING_DEGREES >= -178.0))
				g_autopilot_selected_heading = 3.1415926536;
			else
				g_autopilot_selected_heading = g_autopilot_selected_heading + -AUTOPILOT_HEADING_STEP;
			g_autopilot_heading = g_autopilot_selected_heading;
		} else if (g_key_roll_right != 0u) {
			if (AUTOPILOT_HEADING_DEGREES > 179.0)
				g_autopilot_selected_heading = -3.12413936108;
			else
				g_autopilot_selected_heading = g_autopilot_selected_heading + AUTOPILOT_HEADING_STEP;
			g_autopilot_heading = g_autopilot_selected_heading;
		} else {
			adjust_speed(&g_autopilot_heading_speed, faster, slower);
		}
	}
	if (mode == AUTOPILOT_TRACKING)
		adjust_speed(&g_autopilot_tracking_speed, faster, slower);
	if (mode == AUTOPILOT_THROTTLE)
		adjust_speed(&g_autopilot_throttle_speed, faster, slower);
}
