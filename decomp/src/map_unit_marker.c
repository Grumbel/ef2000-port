/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define HEADING_SCALE    EF_F64(0x0018446au)
#define HEADING_MUL_A    EF_F64(0x00184472u)
#define HEADING_MUL_B    EF_F64(0x0018447au)
#define VISIBLE_MIN      EF_F64(0x00184482u)

#define PREVIEW_NAME     0x001a49d8u  /* current preview picture name */
#define MAP_PICTURE_NAME 0x00184424u

#define MAP_SIZE         400
#define HIGHLIGHT_SIZE   12

static int16_t clamp_map(int16_t value)
{
	if (value < 0)
		value = 0;
	if (value > MAP_SIZE - 1)
		value = MAP_SIZE - 1;
	return value;
}

/* Draw the campaign-map marker for unit UNIT: its symbol shows the side and
 * its colour the unit type, rotated to the unit's heading.  Units below the
 * visibility threshold are only drawn when selected; the selected unit also
 * gets a highlight box. */
void draw_map_unit_41998(int16_t unit)
{
	ef_flight_group *rec = EF_FLIGHT_GROUP(unit);
	int16_t x = clamp_map((int16_t)double_to_scaled_b4250(rec->position[1]));
	int16_t y = clamp_map((int16_t)(MAP_SIZE - double_to_scaled_b4250(rec->position[0])));
	int16_t heading;
	int16_t symbol;
	int32_t color;
	uint8_t type;

	heading = (int16_t)(int32_t)truncate_9d72c(
		(rec->heading * HEADING_SCALE + 1.0)
		* HEADING_MUL_A * HEADING_MUL_B);
	if (heading < 0x7fff)
		heading = (int16_t)(heading + 0x7fff);
	else
		heading = (int16_t)(heading - 0x7fff);

	if (!(rec->speed > VISIBLE_MIN)
	    && unit != g_selected_flight)
		return;

	switch (rec->side) {
	case 1:
		symbol = 3;
		break;
	case 2:
		symbol = 5;
		break;
	default:
		symbol = 1;
		break;
	}

	type = rec->mission;
	if (type == EF_FLIGHT_MISSION_AWACS || type == EF_FLIGHT_MISSION_JSTARS)
		color = 2;
	else if (type == EF_FLIGHT_MISSION_PATROL)
		color = 3;
	else
		color = 1;
	guest_fn_4110c(color, symbol, x, y, (uint32_t)(int32_t)heading);

	if (unit == g_selected_flight) {
		color = guest_strcmp(PREVIEW_NAME, MAP_PICTURE_NAME) != 0 ? 0 : 0xf;
		guest_fn_c9cac(color, x, y, HIGHLIGHT_SIZE, HIGHLIGHT_SIZE);
	}
}

/* 0xe5088, 139 bytes. Draw the active unit's marker, then flag it as refreshed. */
void redraw_active_window_background(void)
{
    ef_addr32 window = g_gui_window;

    if (window == 0)
        return;
    if (EF_WINDOW(window)->background_bitmap != 0) {
        guest_fn_e4c9c_w(window);
    } else if (EF_WINDOW(window)->fill & EF_WINDOW_FILLED) {
        fill_rect_clipped_c91c8(EF_WINDOW(window)->background_colour, (uint16_t)g_window_area_x, (uint16_t)g_window_area_y,
                               (uint16_t)((uint16_t)g_window_area_x + (uint16_t)g_window_area_width),
                               (uint16_t)((uint16_t)g_window_area_y + (uint16_t)g_window_area_height));
    }
    EF_WINDOW(g_gui_window)->background_redrawn = 1;
}

/* 0x4bc80, 82 bytes. */
void update_marker_4bc80(ef_addr32 object)
{
    uint16_t flags = EF_U16(object + 0xa7u);
    if ((flags & 0x1000u) != 0 || (flags & 0x10u) == 0)
        return;
    if (g_target_ship_class == 0)
        guest_fn_4c78c(ef_guest_address(&g_campaign_sides), ef_guest_address(&g_campaign_targets));
    else
        pick_marker_4c900(ef_guest_address(&g_campaign_sides), ef_guest_address(&g_campaign_groups));
}
