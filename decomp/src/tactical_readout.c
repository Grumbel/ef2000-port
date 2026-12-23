/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The time, heading and waypoint readout of the tactical display. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define VIEW_Y(row) EF_S16(0x00128176u + (row)) /* word +6 of the 15-byte view entry */

#define MISSION_TIME 0x0019721cu        /* dword, seconds; shown when positive */
#define COCKPIT_ATTACK 6u

#define POINT_SIZE 25u
#define POINT_TIME 0x10u

#define GRID_TO_METRES 2.4384

#define FORMAT_TIME 0x00185e94u     /* "%02hd:%02hd" */
#define FORMAT_COURSE 0x00185ea0u   /* "%03hd %03hd" */
#define FORMAT_WAYPOINT 0x00185eacu /* "%02hd" */
#define TEXT_SPACE 0x00185eb4u      /* " " */
#define TEXT_EARLY 0x00185eb8u      /* "E" */
#define TEXT_LATE 0x00185ebcu       /* "L" */
#define FORMAT_ALTITUDE 0x00185ec0u /* "A:%05ld" */

#define CENTRE 50
#define LINE 6
#define SCALE_HALF 10 /* half the width of the early/late scale */

static void draw_centred(ef_addr32 text, int16_t y)
{
	draw_tactical_coordinates((int16_t)(CENTRE - ((int16_t)draw_tactical_item_metric(text) >> 1)), y, text);
}

static int32_t sx(int32_t x)
{
	return (x << g_tactical_display_mode) + g_tactical_coordinate_offset_x;
}

static int32_t sy(int32_t y)
{
	return (y << g_tactical_display_mode) + g_tactical_coordinate_offset_y;
}

static void draw_line(int32_t y1, int32_t x1, int32_t y2, int32_t x2)
{
	renderer_viewport_five_c8ccc((uint16_t)sy(y1), (uint16_t)sx(x1), (uint16_t)sy(y2), (uint16_t)sx(x2), g_hud_colour);
}

static void draw_letter(int32_t x, int16_t y, ef_addr32 text)
{
	draw_formatted_text_mode_48bb0(g_hud_colour, (uint8_t)(1u - g_tactical_display_mode), (int16_t)sx(x), (int16_t)sy(y), text);
}

/* 0x59adc, 1222 bytes. Draw the readout below the selected unit label:
 * the mission time (mm:ss) when positive, the waypoint distance and the
 * heading in degrees, then either (cockpit mode 6) the altitude of the
 * selected object or the waypoint number with its label, and with a route
 * the early/late scale: the arrival time difference at the current route
 * point (0x40870) moves a caret one step per ten seconds between "E" and
 * "L", clipped to the scale (0xcdf48, 0xce328). */
void draw_tactical_readout_59adc(void)
{
	char text[20];
	double point[3];
	ef_addr32 buf = ef_guest_address(text);
	ef_flight_group *flight;
	ef_addr32 entry;
	int32_t y;
	int16_t row_y;
	int16_t late;
	int32_t caret;
	int32_t half;
	int16_t seconds;

	y = VIEW_Y((uint32_t)g_tactical_layout_index * 15u) * 3 / 6;
	if (g_waypoint_time > 0) {
		seconds = EF_S16(MISSION_TIME);
		guest_fn_a4342_va(buf, FORMAT_TIME, seconds / 60, seconds % 60);
		draw_centred(buf, (int16_t)y);
	}
	guest_fn_a4342_va(buf, FORMAT_COURSE, g_waypoint_distance, (int32_t)(uint16_t)g_info_heading / 0xb6);
	y -= LINE;
	draw_centred(buf, (int16_t)y);
	row_y = (int16_t)(y - LINE);

	if (g_cockpit_mode == COCKPIT_ATTACK) {
		if (g_tactical_selected_object == 0u)
			return;
		guest_fn_a4342_va(buf, FORMAT_ALTITUDE, -(EF_S32(g_tactical_selected_object + 4u) / 0xc80) * 100);
		draw_centred(buf, row_y);
		return;
	}

	guest_fn_a4342_va(buf, FORMAT_WAYPOINT, (int16_t)g_info_waypoint_num + 1);
	if (g_info_waypoint_value != 0u) {
		strcat_9ca57(buf, TEXT_SPACE);
		strcat_9ca57(buf, g_info_waypoint_value);
	}
	draw_centred(buf, row_y);

	flight = EF_FLIGHT_GROUP(g_active_group);
	if (flight->keep_schedule == 0u)
		return;
	half = SCALE_HALF << g_tactical_display_mode;
	store_four_dwords_17cf9c((uint32_t)(CENTRE - half), (uint32_t)(half + CENTRE), 0u, (uint32_t)((int32_t)g_video_height - 1));
	half = SCALE_HALF << g_tactical_display_mode;
	latch_values_ce328((uint32_t)(CENTRE - half), (uint32_t)(CENTRE + half), 0u, (uint32_t)((int32_t)g_video_height - 1));

	flight = EF_FLIGHT_GROUP(g_active_group);
	entry = flight->waypoints + (uint32_t)flight->waypoint * POINT_SIZE;
	point[0] = (double)EF_S32(entry) * GRID_TO_METRES;
	entry = flight->waypoints + (uint32_t)flight->waypoint * POINT_SIZE;
	point[1] = GRID_TO_METRES * (double)EF_S32(entry + 4u);
	point[2] = 0.0;
	entry = flight->waypoints + (uint32_t)flight->waypoint * POINT_SIZE;
	late = (int16_t)(int32_t)truncate_9d72c(clock_rate_difference_40870(entry + POINT_TIME, ef_guest_address(g_player_position),
	                                                                     (uint32_t)(uintptr_t)point, g_player_ground_speed));

	row_y = (int16_t)(row_y - LINE);
	draw_letter(CENTRE - SCALE_HALF, row_y, TEXT_EARLY);
	draw_line(row_y + 3, CENTRE, row_y, CENTRE);
	draw_letter(CENTRE + LINE, row_y, TEXT_LATE);

	caret = (int16_t)(((late * 10) / 100 << g_tactical_display_mode) + CENTRE);
	draw_line(row_y - 1, caret, row_y - 3, caret - 2);
	draw_line(row_y - 1, caret, row_y - 3, caret + 2);
}

/* 0x5a998, 117 bytes. Draw the tactical coordinates of the player unit from the current table row. */
void draw_player_coordinates_5a998(void)
{
    ef_addr32 row = 0x00128170u + (uint32_t)g_tactical_layout_index * 15u;
    int16_t x = (int16_t)EF_U16(row);
    int32_t y = ((EF_S32(row + 4u) >> 16) * 3) / 6;
    ef_addr32 obj = lookup_filtered_indexed_object(g_watched_unit);

    if (obj == 0)
        return;
    guest_fn_5c7dc_w(obj);
    draw_tactical_coordinates(x, (int16_t)y, 0x00185ed0u);
    if (g_nearest_tanker_unit != -1)
        guest_fn_59adc_w();
}
