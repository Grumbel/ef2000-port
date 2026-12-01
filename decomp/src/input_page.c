/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Debug page 10 of the mission loop: the rudder and throttle readings and
 * the hat (POV) direction of the controller, one line each from y = 30,
 * skipping inputs that are not present. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define TEXT_COLOUR      0x0c
#define TEXT_X           10
#define FIRST_LINE_Y     0x1e
#define LINE_HEIGHT      10

#define STR_RUDDER       0x00183860u /* "RUDDER: %f" */
#define STR_THROTTLE     0x0018386cu /* "THROTTLE: %f" */
#define STR_POV_NORTH    0x0018387cu
#define STR_POV_SOUTH    0x00183888u
#define STR_POV_EAST     0x00183894u
#define STR_POV_WEST     0x001838a0u
#define STR_POV_CENTRED  0x001838acu

/* Hat positions as reported by 0xd6d5c. */
#define HAT_NORTH        1
#define HAT_EAST         2
#define HAT_SOUTH        3
#define HAT_WEST         4

/* 0x3d37c  size 0x132  Draw the controller input debug page. */
void draw_input_page_3d37c(void)
{
	char text[100];
	uint32_t hat;
	float value;
	int32_t y;

	latch_values_ce328(0, g_video_width - 1, 0, g_video_height - 1);
	guest_fn_cdf48(0, g_video_width - 1, 0, g_video_height - 1);

	y = FIRST_LINE_Y;
	if (read_axis_d6b80((ef_addr32)(uintptr_t)&value) != 0) {
		guest_sprintf_a4342((ef_addr32)(uintptr_t)text, STR_RUDDER, (double)value);
		draw_shadowed_text_48c90(TEXT_COLOUR, TEXT_X, (int16_t)y, (ef_addr32)(uintptr_t)text);
		y += LINE_HEIGHT;
	}
	if (store_inverse_ratio_d6cac((uint32_t)(uintptr_t)&value) != 0) {
		guest_sprintf_a4342((ef_addr32)(uintptr_t)text, STR_THROTTLE, (double)value);
		draw_shadowed_text_48c90(TEXT_COLOUR, TEXT_X, (int16_t)y, (ef_addr32)(uintptr_t)text);
		y += LINE_HEIGHT;
	}
	if (store_handle_if_enabled((ef_addr32)(uintptr_t)&hat) != 0) {
		ef_addr32 label;

		/* The original copies the label to the stack buffer first. */
		switch (hat) {
		case HAT_NORTH:
			label = STR_POV_NORTH;
			break;
		case HAT_EAST:
			label = STR_POV_EAST;
			break;
		case HAT_SOUTH:
			label = STR_POV_SOUTH;
			break;
		case HAT_WEST:
			label = STR_POV_WEST;
			break;
		default:
			label = STR_POV_CENTRED;
			break;
		}
		draw_shadowed_text_48c90(TEXT_COLOUR, TEXT_X, (int16_t)y, label);
	}
}
