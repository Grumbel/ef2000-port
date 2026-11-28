/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Filling the flight information window with the current unit type's
 * group number, class, placement, role, size and start time (0x421c0). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define UNIT_TYPES           EF_U32(0x0019bb58u)
#define UNIT_TYPE_SIZE       0xca
#define CURRENT_TYPE         EF_S16(0x00126574u)
#define TYPE_CLASS           0x19u   /* byte */
#define TYPE_PLACEMENT       0x1au   /* byte */
#define TYPE_ROLE            0x1bu   /* byte */
#define TYPE_GROUP           0x1cu   /* int16, shown from 1 */
#define TYPE_WING            0x1eu   /* int16, shown from 1 */
#define TYPE_UNIT_COUNT      0x4fu   /* byte */
#define TYPE_SCHEDULE        0x8au   /* pointer, 0 when unscheduled */
#define SCHEDULE_HOUR        0x10u   /* int16 */
#define SCHEDULE_MINUTE      0x12u   /* int16 */
#define CLASS_NAMES          0x00132dd0u  /* string pointer per class */

#define WINDOW_NAME          0x001844a4u  /* "flightinfo" */
#define FIELD_GROUP          0x001844b0u  /* "1" */
#define FIELD_CLASS          0x001844b8u  /* "2" */
#define FIELD_PLACEMENT      0x001844c0u  /* "3" */
#define FIELD_ROLE           0x001844c4u  /* "4" */
#define FIELD_WING           0x001844c8u  /* "5" */
#define FIELD_COUNT          0x001844ccu  /* "6" */
#define FIELD_TIME           0x001844d0u  /* "7" */
#define FMT_NUMBER           0x001844b4u  /* "%d" */
#define FMT_STRING           0x001844bcu  /* "%s" */
#define FMT_TIME             0x001844d4u  /* "%0.2d:%0.2d:00" */
#define TEXT_NO_TIME         0x001844e4u  /* "00:00:00" */

#define PLACEMENT_UNKNOWN    0x0012f6b8u
#define ROLE_UNKNOWN         0x0013049du

static const ef_addr32 placement_names[18] = {
	PLACEMENT_UNKNOWN, 0x0012f6bcu, 0x0012f6c9u, 0x0012f6d3u, 0x0012f6dcu, 0x0012f6e4u,
	0x0012f6eeu, 0x0012f704u, 0x0012f70cu, 0x0012f71fu, 0x0012f728u, 0x0012f73eu,
	0x0012f745u, 0x0012f756u, 0x0012f771u, 0x0012f77bu, 0x0012f78cu, 0x0012f797u
};

static const ef_addr32 role_names[13] = {
	ROLE_UNKNOWN, 0x0012f7b3u, 0x0012f7bdu, 0x0012f7c9u, 0x0013058du, 0x0013059eu, 0x001304bcu,
	0x0013053cu, 0x001305bdu, 0x0013051fu, 0x0012f7d8u, 0x00130513u, 0x0012f7f0u
};

static ef_addr32 current_type(void)
{
	return UNIT_TYPES + (uint32_t)((int32_t)CURRENT_TYPE * UNIT_TYPE_SIZE);
}

/* 0x421c0, 904 bytes. Each field gets its text through a 32-byte
 * buffer. Role 7's 42-character name overruns it; in the original the overrun
 * lands in the saved ESI/EDX/ECX/EBX, so callers get text in those registers.
 * With no schedule, "00:00:00" goes to the previous field (the unit count)
 * rather than field 7. */
void show_flight_info_421c0(void)
{
	char text[32];
	ef_addr32 buf = (ef_addr32)(uintptr_t)text;
	ef_addr32 window = find_named_or_abort_a46cc(WINDOW_NAME);
	ef_addr32 field, schedule;
	uint8_t kind;

	field = find_widget_checked_a78bc(window, FIELD_GROUP);
	guest_sprintf_a4342(buf, FMT_NUMBER, (int32_t)EF_S16(current_type() + TYPE_GROUP) + 1);
	show_widget_a7588(field, buf);

	field = find_widget_checked_a78bc(window, FIELD_CLASS);
	guest_sprintf_a4342(buf, FMT_STRING, EF_U32(CLASS_NAMES + 4u * EF_U8(current_type() + TYPE_CLASS)));
	show_widget_a7588(field, buf);

	field = find_widget_checked_a78bc(window, FIELD_PLACEMENT);
	kind = EF_U8(current_type() + TYPE_PLACEMENT);
	guest_sprintf_a4342(buf, FMT_STRING, kind < 18u ? placement_names[kind] : PLACEMENT_UNKNOWN);
	show_widget_a7588(field, buf);

	field = find_widget_checked_a78bc(window, FIELD_ROLE);
	kind = EF_U8(current_type() + TYPE_ROLE);
	guest_sprintf_a4342(buf, FMT_STRING, kind < 13u ? role_names[kind] : ROLE_UNKNOWN);
	show_widget_a7588(field, buf);

	field = find_widget_checked_a78bc(window, FIELD_WING);
	guest_sprintf_a4342(buf, FMT_NUMBER, (int32_t)EF_S16(current_type() + TYPE_WING) + 1);
	show_widget_a7588(field, buf);

	field = find_widget_checked_a78bc(window, FIELD_COUNT);
	guest_sprintf_a4342(buf, FMT_NUMBER, (uint32_t)EF_U8(current_type() + TYPE_UNIT_COUNT));
	show_widget_a7588(field, buf);

	if (EF_U32(current_type() + TYPE_SCHEDULE) != 0u) {
		field = find_widget_checked_a78bc(window, FIELD_TIME);
		schedule = EF_U32(current_type() + TYPE_SCHEDULE);
		guest_sprintf_a4342(buf, FMT_TIME, (int32_t)EF_S16(schedule + SCHEDULE_HOUR),
		                    (int32_t)EF_S16(schedule + SCHEDULE_MINUTE));
	} else {
		guest_sprintf_a4342(buf, TEXT_NO_TIME); /* the previous field is shown again */
	}
	show_widget_a7588(field, buf);
}
