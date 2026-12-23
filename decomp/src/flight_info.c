/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Filling the flight information window with the selected flight's
 * mission group, aircraft, mode, mission, size and start time (0x421c0). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define SCHEDULE_HOUR        0x10u   /* int16 */
#define SCHEDULE_MINUTE      0x12u   /* int16 */
#define AIRCRAFT_NAMES          0x00132dd0u  /* string pointer per aircraft type */

#define WINDOW_NAME          0x001844a4u  /* "flightinfo" */
#define FIELD_GROUP          0x001844b0u  /* "1" */
#define FIELD_AIRCRAFT          0x001844b8u  /* "2" */
#define FIELD_MODE      0x001844c0u  /* "3" */
#define FIELD_MISSION           0x001844c4u  /* "4" */
#define FIELD_FLIGHT           0x001844c8u  /* "5" */
#define FIELD_COUNT          0x001844ccu  /* "6" */
#define FIELD_TIME           0x001844d0u  /* "7" */
#define FMT_NUMBER           0x001844b4u  /* "%d" */
#define FMT_STRING           0x001844bcu  /* "%s" */
#define FMT_TIME             0x001844d4u  /* "%0.2d:%0.2d:00" */
#define TEXT_NO_TIME         0x001844e4u  /* "00:00:00" */

#define MODE_NONE_NAME    0x0012f6b8u
#define MISSION_PATROL_NAME         0x0013049du

static const ef_addr32 mode_names[18] = {
	MODE_NONE_NAME, 0x0012f6bcu, 0x0012f6c9u, 0x0012f6d3u, 0x0012f6dcu, 0x0012f6e4u,
	0x0012f6eeu, 0x0012f704u, 0x0012f70cu, 0x0012f71fu, 0x0012f728u, 0x0012f73eu,
	0x0012f745u, 0x0012f756u, 0x0012f771u, 0x0012f77bu, 0x0012f78cu, 0x0012f797u
};

static const ef_addr32 mission_names[13] = {
	MISSION_PATROL_NAME, 0x0012f7b3u, 0x0012f7bdu, 0x0012f7c9u, 0x0013058du, 0x0013059eu, 0x001304bcu,
	0x0013053cu, 0x001305bdu, 0x0013051fu, 0x0012f7d8u, 0x00130513u, 0x0012f7f0u
};

/* 0x421c0, 904 bytes. Each field gets its text through a 32-byte
 * buffer. Role 7's 42-character name overruns it; in the original the overrun
 * lands in the saved ESI/EDX/ECX/EBX, so callers get text in those registers.
 * With no schedule, "00:00:00" goes to the previous field (the unit count)
 * rather than field 7. */
void show_flight_info_421c0(void)
{
	char text[32];
	ef_addr32 buf = ef_guest_address(text);
	ef_addr32 window = find_named_or_abort_a46cc(WINDOW_NAME);
	ef_addr32 field, schedule;
	uint8_t kind;

	field = find_widget_checked_a78bc(window, FIELD_GROUP);
	guest_sprintf_a4342(buf, FMT_NUMBER, (int32_t)EF_FLIGHT_GROUP(g_selected_flight)->mission_group + 1);
	show_widget_a7588(field, buf);

	field = find_widget_checked_a78bc(window, FIELD_AIRCRAFT);
	guest_sprintf_a4342(buf, FMT_STRING, EF_U32(AIRCRAFT_NAMES + 4u * EF_FLIGHT_GROUP(g_selected_flight)->aircraft));
	show_widget_a7588(field, buf);

	field = find_widget_checked_a78bc(window, FIELD_MODE);
	kind = EF_FLIGHT_GROUP(g_selected_flight)->mode;
	guest_sprintf_a4342(buf, FMT_STRING, kind < 18u ? mode_names[kind] : MODE_NONE_NAME);
	show_widget_a7588(field, buf);

	field = find_widget_checked_a78bc(window, FIELD_MISSION);
	kind = EF_FLIGHT_GROUP(g_selected_flight)->mission;
	guest_sprintf_a4342(buf, FMT_STRING, kind < 13u ? mission_names[kind] : MISSION_PATROL_NAME);
	show_widget_a7588(field, buf);

	field = find_widget_checked_a78bc(window, FIELD_FLIGHT);
	guest_sprintf_a4342(buf, FMT_NUMBER, (int32_t)EF_FLIGHT_GROUP(g_selected_flight)->mission_flight + 1);
	show_widget_a7588(field, buf);

	field = find_widget_checked_a78bc(window, FIELD_COUNT);
	guest_sprintf_a4342(buf, FMT_NUMBER, (uint32_t)EF_FLIGHT_GROUP(g_selected_flight)->count);
	show_widget_a7588(field, buf);

	if (EF_FLIGHT_GROUP(g_selected_flight)->waypoints != 0u) {
		field = find_widget_checked_a78bc(window, FIELD_TIME);
		schedule = EF_FLIGHT_GROUP(g_selected_flight)->waypoints;
		guest_sprintf_a4342(buf, FMT_TIME, (int32_t)EF_S16(schedule + SCHEDULE_HOUR),
		                    (int32_t)EF_S16(schedule + SCHEDULE_MINUTE));
	} else {
		guest_sprintf_a4342(buf, TEXT_NO_TIME); /* the previous field is shown again */
	}
	show_widget_a7588(field, buf);
}
