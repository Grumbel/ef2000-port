/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Keyboard adjustment of the external view while it is under user control. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* Held keys, latched each frame by 0x1c3d0. */

/* View distances (one per view mode) and their shared copy. */
#define DISTANCE_MODE0 0x001237a4u
#define DISTANCE_MODE1 0x001237c4u
#define DISTANCE_MODE2 0x001237ccu
#define DISTANCE_MODE3 0x001237d4u
/* Mode 1 also has its own height and an orbit angle (radians). */
#define HEIGHT_MODE1 0x001237bcu
#define ORBIT_ANGLE 0x001237b4u
#define ORBIT_ANGLE_SHOWN 0x001a3138u

#define HEIGHT_STEP 30.48 /* 100 ft */
#define DISTANCE_STEP 5.15
#define ANGLE_STEP 0.01745329252 /* one degree */

static void copy_f64(ef_addr32 to, ef_addr32 from)
{
	EF_U32(to) = EF_U32(from);
	EF_U32(to + 4u) = EF_U32(from + 4u);
}

/* Raise or lower the height HEIGHT (and the displayed one) by 100 ft
 * within -60.96 .. -18257.52 (heights grow downwards). */
static void adjust_height(ef_addr32 height)
{
	if (g_key_pitch_up != 0u && !(g_grid_displayed_slot_height >= -60.96)) {
		EF_F64(height) = EF_F64(height) + HEIGHT_STEP;
		g_grid_displayed_slot_height = EF_F64(height);
	} else if (g_key_pitch_down != 0u && g_grid_displayed_slot_height > -18257.52) {
		EF_F64(height) = EF_F64(height) + -HEIGHT_STEP;
		g_grid_displayed_slot_height = EF_F64(height);
	}
}

/* Zoom the view distance DISTANCE out (up to 500) or in (down to 52). */
static void adjust_distance(ef_addr32 distance, uint16_t zoom_out, uint16_t zoom_in)
{
	if (zoom_out != 0u) {
		if (!(EF_F64(distance) >= 500.0)) {
			EF_F64(distance) = EF_F64(distance) + DISTANCE_STEP;
			g_autopilot_speed = EF_F64(distance);
		}
	} else if (zoom_in != 0u && EF_F64(distance) > 52.0) {
		EF_F64(distance) = EF_F64(distance) + -DISTANCE_STEP;
		g_autopilot_speed = EF_F64(distance);
	}
}

/* The orbit angle in degrees, multiplied in the original's order. */
static double degrees(void)
{
	return g_autopilot_mode1_heading * 180.0 * 0.3183098861827565;
}

/* 0x1cfd8, 829 bytes. Apply the held view keys to the external view of
 * the current mode (0x1a363c): mode 0 moves its height (0x12379c) or zooms
 * (0x1237a4); mode 1 moves its height (0x1237bc) and then turns the orbit
 * angle a degree at a time, wrapping between -178 and 179 degrees, or
 * zooms (0x1237c4); modes 2 and 3 only zoom (0x1237cc, 0x1237d4). */
void adjust_view_1cfd8(void)
{
	uint8_t mode = g_autopilot_mode;
	uint16_t zoom_in = g_key_throttle_decrease;
	uint16_t zoom_out = g_key_throttle_increase;

	if (mode == 0u) {
		if (g_key_pitch_up != 0u && !(g_grid_displayed_slot_height >= -60.96)) {
			g_grid_remembered_slot_height = g_grid_remembered_slot_height + HEIGHT_STEP;
			g_grid_displayed_slot_height = g_grid_remembered_slot_height;
		} else if (g_key_pitch_down != 0u && g_grid_displayed_slot_height > -18257.52) {
			g_grid_remembered_slot_height = g_grid_remembered_slot_height + -HEIGHT_STEP;
			g_grid_displayed_slot_height = g_grid_remembered_slot_height;
		} else {
			adjust_distance(DISTANCE_MODE0, zoom_out, zoom_in);
		}
	}
	if (mode == 1u) {
		adjust_height(HEIGHT_MODE1);
		if (g_key_roll_left != 0u) {
			if (!(degrees() >= -178.0)) {
				EF_U32(ORBIT_ANGLE) = 0x544486e0u; /* 3.1415926536 */
				EF_U32(ORBIT_ANGLE + 4u) = 0x400921fbu;
			} else {
				g_autopilot_mode1_heading = g_autopilot_mode1_heading + -ANGLE_STEP;
			}
			copy_f64(ORBIT_ANGLE_SHOWN, ORBIT_ANGLE);
		} else if (g_key_roll_right != 0u) {
			if (degrees() > 179.0) {
				EF_U32(ORBIT_ANGLE) = 0xc6ffe126u; /* -3.12413936108 */
				EF_U32(ORBIT_ANGLE + 4u) = 0xc008fe3cu;
			} else {
				g_autopilot_mode1_heading = g_autopilot_mode1_heading + ANGLE_STEP;
			}
			copy_f64(ORBIT_ANGLE_SHOWN, ORBIT_ANGLE);
		} else {
			adjust_distance(DISTANCE_MODE1, zoom_out, zoom_in);
		}
	}
	if (mode == 2u)
		adjust_distance(DISTANCE_MODE2, zoom_out, zoom_in);
	if (mode == 3u)
		adjust_distance(DISTANCE_MODE3, zoom_out, zoom_in);
}
