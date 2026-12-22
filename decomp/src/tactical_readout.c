/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The time, heading and waypoint readout of the tactical display. */

#include "ef_abi.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define VIEW_INDEX EF_U8(0x001a6d1bu)
#define VIEW_Y(row) EF_S16(0x00128176u + (row)) /* word +6 of the 15-byte view entry */
#define SCREEN_HEIGHT EF_S32(0x0015b748u)

#define DISPLAY_SCALE EF_U8(0x0012b369u) /* g_tactical_display_mode: shift of the coordinates */
#define TEXT_COLOUR EF_U8(0x00128148u)
#define ORIGIN_Y EF_S16(0x001a6cfau)
#define ORIGIN_X EF_S16(0x001a6cfcu)

#define MISSION_TIME 0x0019721cu        /* dword, seconds; shown when positive */
#define WAYPOINT_DISTANCE EF_U32(0x0019722cu)
#define WAYPOINT_LABEL EF_U32(0x00197230u)
#define HEADING EF_U16(0x0019724au)     /* in 1/182 degrees */
#define WAYPOINT_INDEX EF_S16(0x0019724cu)
#define COCKPIT_MODE EF_U8(0x0012814cu)
#define COCKPIT_ATTACK 6u
#define SELECTED_OBJECT EF_U32(0x001a821cu)

#define FLIGHTS EF_U32(0x0019bb58u)
#define PLAYER_FLIGHT EF_S16(0x0019bb5eu)
#define FLIGHT_SIZE 0xcau
#define FLIGHT_HAS_ROUTE 0x89u /* byte */
#define FLIGHT_ROUTE 0x8au     /* dword, 25-byte route points */
#define FLIGHT_POINT 0x8eu     /* byte, current route point */
#define POINT_SIZE 25u
#define POINT_TIME 0x10u

#define ROUTE_ORIGIN 0x001a3020u
#define ROUTE_SPEED EF_F64(0x001a3078u)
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
	return (x << DISPLAY_SCALE) + ORIGIN_X;
}

static int32_t sy(int32_t y)
{
	return (y << DISPLAY_SCALE) + ORIGIN_Y;
}

static void draw_line(int32_t y1, int32_t x1, int32_t y2, int32_t x2)
{
	renderer_viewport_five_c8ccc((uint16_t)sy(y1), (uint16_t)sx(x1), (uint16_t)sy(y2), (uint16_t)sx(x2), TEXT_COLOUR);
}

static void draw_letter(int32_t x, int16_t y, ef_addr32 text)
{
	draw_formatted_text_mode_48bb0(TEXT_COLOUR, (uint8_t)(1u - DISPLAY_SCALE), (int16_t)sx(x), (int16_t)sy(y), text);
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
	ef_addr32 flight;
	ef_addr32 entry;
	int32_t y;
	int16_t row_y;
	int16_t late;
	int32_t caret;
	int32_t half;
	int16_t seconds;

	y = VIEW_Y((uint32_t)VIEW_INDEX * 15u) * 3 / 6;
	if (EF_S32(MISSION_TIME) > 0) {
		seconds = EF_S16(MISSION_TIME);
		guest_fn_a4342_va(buf, FORMAT_TIME, seconds / 60, seconds % 60);
		draw_centred(buf, (int16_t)y);
	}
	guest_fn_a4342_va(buf, FORMAT_COURSE, WAYPOINT_DISTANCE, (int32_t)HEADING / 0xb6);
	y -= LINE;
	draw_centred(buf, (int16_t)y);
	row_y = (int16_t)(y - LINE);

	if (COCKPIT_MODE == COCKPIT_ATTACK) {
		if (SELECTED_OBJECT == 0u)
			return;
		guest_fn_a4342_va(buf, FORMAT_ALTITUDE, -(EF_S32(SELECTED_OBJECT + 4u) / 0xc80) * 100);
		draw_centred(buf, row_y);
		return;
	}

	guest_fn_a4342_va(buf, FORMAT_WAYPOINT, WAYPOINT_INDEX + 1);
	if (WAYPOINT_LABEL != 0u) {
		strcat_9ca57(buf, TEXT_SPACE);
		strcat_9ca57(buf, WAYPOINT_LABEL);
	}
	draw_centred(buf, row_y);

	flight = FLIGHTS + (uint32_t)(PLAYER_FLIGHT * (int32_t)FLIGHT_SIZE);
	if (EF_U8(flight + FLIGHT_HAS_ROUTE) == 0u)
		return;
	half = SCALE_HALF << DISPLAY_SCALE;
	store_four_dwords_17cf9c((uint32_t)(CENTRE - half), (uint32_t)(half + CENTRE), 0u, (uint32_t)(SCREEN_HEIGHT - 1));
	half = SCALE_HALF << DISPLAY_SCALE;
	latch_values_ce328((uint32_t)(CENTRE - half), (uint32_t)(CENTRE + half), 0u, (uint32_t)(SCREEN_HEIGHT - 1));

	flight = FLIGHTS + (uint32_t)(PLAYER_FLIGHT * (int32_t)FLIGHT_SIZE);
	entry = EF_U32(flight + FLIGHT_ROUTE) + (uint32_t)EF_U8(flight + FLIGHT_POINT) * POINT_SIZE;
	point[0] = (double)EF_S32(entry) * GRID_TO_METRES;
	entry = EF_U32(flight + FLIGHT_ROUTE) + (uint32_t)EF_U8(flight + FLIGHT_POINT) * POINT_SIZE;
	point[1] = GRID_TO_METRES * (double)EF_S32(entry + 4u);
	point[2] = 0.0;
	entry = EF_U32(flight + FLIGHT_ROUTE) + (uint32_t)EF_U8(flight + FLIGHT_POINT) * POINT_SIZE;
	late = (int16_t)(int32_t)truncate_9d72c(clock_rate_difference_40870(entry + POINT_TIME, ROUTE_ORIGIN,
	                                                                     (uint32_t)(uintptr_t)point, ROUTE_SPEED));

	row_y = (int16_t)(row_y - LINE);
	draw_letter(CENTRE - SCALE_HALF, row_y, TEXT_EARLY);
	draw_line(row_y + 3, CENTRE, row_y, CENTRE);
	draw_letter(CENTRE + LINE, row_y, TEXT_LATE);

	caret = (int16_t)(((late * 10) / 100 << DISPLAY_SCALE) + CENTRE);
	draw_line(row_y - 1, caret, row_y - 3, caret - 2);
	draw_line(row_y - 1, caret, row_y - 3, caret + 2);
}
