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

#define VIEW_OBJECT          EF_U32(0x001a821cu)
#define TARGET_UNIT          EF_S16(0x001a823eu)
#define PLAYER_UNIT          EF_S16(0x001a8238u)
#define NO_UNIT              (-1)

#define INFO_TARGET_RANGE    EF_U32(0x00197218u)
#define INFO_SPEED           EF_U32(0x001971b0u)
#define INFO_RANGE           EF_U32(0x00197220u)
#define INFO_HEIGHT          EF_U32(0x0019723cu)
#define INFO_HEADING         EF_U32(0x00197224u)
#define INFO_CATEGORY        EF_U8(0x00197258u)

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
	if (VIEW_OBJECT != 0)
		return VIEW_OBJECT;
	if (TARGET_UNIT != NO_UNIT)
		return lookup_filtered_indexed_object(TARGET_UNIT);
	if (PLAYER_UNIT != NO_UNIT)
		return lookup_filtered_indexed_object(PLAYER_UNIT);
	return 0;
}

static void update_object_readouts(void)
{
	ef_addr32 object = readout_object();
	int32_t position[3];
	int32_t speed;
	int32_t height;

	if (object == 0) {
		INFO_SPEED = 0;
		INFO_RANGE = 0;
		INFO_HEIGHT = 0;
		INFO_HEADING = 0;
		INFO_CATEGORY = 0;
		return;
	}
	INFO_CATEGORY = object_category(object);
	speed = current_object_metric_66c4();
	object_position(object, position);
	INFO_SPEED = (uint32_t)(int32_t)truncate_9d72c((double)speed * SPEED_SCALE);
	INFO_RANGE = (uint32_t)position_delta_metric((ef_addr32)(uintptr_t)position);
	height = (-EF_S32(object + OBJECT_Y) >> 8)
		- (int32_t)cell_distance_at_7b16c(0, EF_S32(object + OBJECT_X) >> 8, EF_S32(object + OBJECT_Z) >> 8);
	INFO_HEIGHT = (uint32_t)(height * 8 / HEIGHT_STEP * HEIGHT_STEP);
	INFO_HEADING = (uint32_t)((int32_t)((uint32_t)EF_U16(object + OBJECT_HEADING + 2u) * HEADING_SCALE) >> 16);
}

/* 0x6924  size 0x1a7  Update the target readouts for the cockpit mode. */
void update_target_info_6924(void)
{
	INFO_CATEGORY = 0;
	switch (g_cockpit_mode) {
	case 2:
	case 4: {
		ef_addr32 object = VIEW_OBJECT;
		int32_t position[3];

		if (object != 0) {
			object_position(object, position);
			INFO_TARGET_RANGE = (uint32_t)position_delta_metric((ef_addr32)(uintptr_t)position);
			INFO_RANGE = (uint32_t)position_delta_metric((ef_addr32)(uintptr_t)position);
		}
		break;
	}
	case 3:
	case 6:
		update_object_readouts();
		break;
	}
}
