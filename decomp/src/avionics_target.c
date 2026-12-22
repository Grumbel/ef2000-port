/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Target readouts of the standard avionics info (called last by
 * get_standard_info_6460). In cockpit modes 3 and 6 the view object, or
 * else the selected target or player unit, supplies its category, speed,
 * range, height above the ground and heading; modes 2 and 4 only refresh
 * the two range readouts of the view object. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define NO_UNIT              (-1)


#define SPEED_SCALE          EF_F64(0x00180376u)  /* 1.942 */

/* Objects: 24.8 fixed-point x, y (up is negative), z, then the heading
 * in the high word of +0x0c. */
#define OBJECT_X             0x00u
#define OBJECT_Y             0x04u
#define OBJECT_Z             0x08u
#define OBJECT_HEADING       0x0cu

#define HEIGHT_STEP          10
#define HEADING_SCALE        36   /* full circle (0x10000) to 36 steps */

static void object_position(ef_addr32 object, int32_t position[3])
{
	position[0] = EF_S32(object + OBJECT_X) >> 8;
	position[1] = EF_S32(object + OBJECT_Y) >> 8;
	position[2] = EF_S32(object + OBJECT_Z) >> 8;
}

static ef_addr32 readout_object(void)
{
	if (g_tactical_selected_object != 0)
		return g_tactical_selected_object;
	if (g_target_unit != NO_UNIT)
		return lookup_filtered_indexed_object(g_target_unit);
	if (g_target_unit_mirror != NO_UNIT)
		return lookup_filtered_indexed_object(g_target_unit_mirror);
	return 0;
}

static void update_object_readouts(void)
{
	ef_addr32 object = readout_object();
	int32_t position[3];
	int32_t speed;
	int32_t height;

	if (object == 0) {
		g_info_speed = 0;
		g_info_range = 0;
		g_info_height = 0;
		g_info_heading_degrees = 0;
		g_info_category = 0;
		return;
	}
	g_info_category = object_category(object);
	speed = current_object_metric_66c4();
	object_position(object, position);
	g_info_speed = (uint32_t)(int32_t)truncate_9d72c((double)speed * SPEED_SCALE);
	g_info_range = (uint32_t)position_delta_metric(ef_guest_address(position));
	height = (-EF_S32(object + OBJECT_Y) >> 8)
		- (int32_t)cell_distance_at_7b16c(0, EF_S32(object + OBJECT_X) >> 8, EF_S32(object + OBJECT_Z) >> 8);
	g_info_height = (uint32_t)(height * 8 / HEIGHT_STEP * HEIGHT_STEP);
	g_info_heading_degrees = (uint32_t)((int32_t)((uint32_t)EF_U16(object + OBJECT_HEADING + 2u) * HEADING_SCALE) >> 16);
}

/* 0x6924  size 0x1a7  Update the target readouts for the cockpit mode. */
void update_target_info_6924(void)
{
	g_info_category = 0;
	switch (g_cockpit_mode) {
	case 2:
	case 4: {
		ef_addr32 object = g_tactical_selected_object;
		int32_t position[3];

		if (object != 0) {
			object_position(object, position);
			g_target_range = (uint32_t)position_delta_metric(ef_guest_address(position));
			g_info_range = (uint32_t)position_delta_metric(ef_guest_address(position));
		}
		break;
	}
	case 3:
	case 6:
		update_object_readouts();
		break;
	}
}
