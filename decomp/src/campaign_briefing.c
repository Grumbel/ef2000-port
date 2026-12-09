/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The campaign briefing card: dialog fields and the campbrf.brf file. */

#include "ef_abi.h"
#include "ef_mem.h"

#define GROUP_LIST 0x00137960u      /* first group node, next at +4 */
#define MISSION_NAME 0x00125828u
#define SELECTED_GROUP 0x00125835u  /* int16 */
#define SELECTED_FLIGHT 0x00125837u /* byte, flight record in the group */
#define SELECTED_TARGET 0x00125838u /* byte, target in the flight */
#define BRIEFING_MODE 0x00125849u   /* byte */
#define REMOTE_PLAYER 0x001357c8u   /* byte */
#define FLIGHT_SIZE 0x7cu
#define TARGET_SIZE 21u

#define TYPE_NAMES 0x00132ee4u   /* string table, by group byte +0xa */
#define TARGET_NAMES 0x0013315cu /* string table, by target byte */
#define ROLE_NAMES 0x00133338u   /* string table, by flight byte +2 */

/* 0x357ec, 715 bytes. Fill in the type, target, location and role fields
 * of the briefing dialog ROOT for the selected flight and write the same
 * lines (plus the time over target) to campbrf.brf. Unless a remote
 * player is connected, the mission file is loaded into the group list
 * first. Ends with a frame and a 50-tick pause. */
void show_campaign_briefing_357ec(ef_addr32 root)
{
    uint32_t loaded[5];
    int16_t flight;
    int16_t target;
    int16_t i = 0;
    int16_t hours;
    int16_t minutes;
    int16_t seconds;
    ef_addr32 group;
    ef_addr32 file;
    ef_addr32 widget;
    ef_addr32 record;
    ef_addr32 text;

    if (EF_U8(BRIEFING_MODE) == 1u)
        mirror_reference_state();
    if (EF_U8(REMOTE_PLAYER) == 0u) {
        load_data_file_f6a8(0x001a53c2u, GROUP_LIST, (ef_addr32)(uintptr_t)&loaded[0], 0x00137958u,
                            (ef_addr32)(uintptr_t)&loaded[1], (ef_addr32)(uintptr_t)&loaded[2],
                            (ef_addr32)(uintptr_t)&loaded[3], (ef_addr32)(uintptr_t)&loaded[4], MISSION_NAME);
        if (EF_U8(BRIEFING_MODE) == 0u)
            seek_segment_49d2c(EF_U32(GROUP_LIST));
    }
    flight = (int16_t)EF_U8(SELECTED_FLIGHT);
    target = (int16_t)EF_U8(SELECTED_TARGET);
    for (group = EF_U32(GROUP_LIST); group != 0u && i < (int16_t)EF_U16(SELECTED_GROUP); ++i)
        group = EF_U32(group + 4u);
    if (group == 0u)
        return;

    file = run_if_available_bc36a(0x00182fe4u /* "campbrf.brf" */, 0x00182fe0u /* "w" */);
    widget = find_widget_checked_a78bc(root, 0x00182ff0u /* "type" */);
    show_widget_a7588(widget, EF_U32(TYPE_NAMES + EF_U8(group + 0xau) * 4u));
    if (file != 0u)
        stream_printf_bc400(file, 0x00182ff8u /* "TYPE:>%s#" */, EF_U32(TYPE_NAMES + EF_U8(group + 0xau) * 4u));

    widget = find_widget_checked_a78bc(root, 0x00183004u /* "target" */);
    record = EF_U32(group + 0x13u) + (uint32_t)(int32_t)flight * FLIGHT_SIZE;
    if (EF_U32(record + 0x51u) != 0u) {
        text = EF_U32(TARGET_NAMES + EF_U8(EF_U32(record + 0x51u) + (uint32_t)(int32_t)target * TARGET_SIZE) * 4u);
        show_widget_a7588(widget, text);
        if (file != 0u)
            stream_printf_bc400(file, 0x0018300cu /* "TARGET:>%s#" */,
                                EF_U32(TARGET_NAMES + EF_U8(EF_U32(EF_U32(group + 0x13u) +
                                                                  (uint32_t)(int32_t)flight * FLIGHT_SIZE + 0x51u) +
                                                            (uint32_t)(int32_t)target * TARGET_SIZE) * 4u));
    } else {
        show_widget_a7588(widget, 0x0012f6abu /* "Null" */);
        if (file != 0u)
            stream_printf_bc400(file, 0x00183018u /* "TARGET:>NONE#" */);
    }
    if (file != 0u && find_kind8_entry_9e38(group, (ef_addr32)(uintptr_t)&hours, (ef_addr32)(uintptr_t)&minutes,
                                             (ef_addr32)(uintptr_t)&seconds) != 0u)
        stream_printf_bc400(file, 0x00183028u /* "TOT:>%0.2d:%0.2d:%0.2d#" */,
                            (int32_t)hours, (int32_t)minutes, (int32_t)seconds);

    widget = find_widget_checked_a78bc(root, 0x00183040u /* "location" */);
    if (widget != 0u) {
        record = EF_U32(group + 0x13u) + (uint32_t)(int32_t)flight * FLIGHT_SIZE;
        if (EF_U32(record + 0x3bu) != 0u) {
            show_widget_a7588(widget, EF_U32(record + 0x3bu));
            if (file != 0u)
                stream_printf_bc400(file, 0x0018304cu /* "LOCATION:>%s#" */,
                                    EF_U32(EF_U32(group + 0x13u) + (uint32_t)(int32_t)flight * FLIGHT_SIZE + 0x3bu));
        } else {
            show_widget_a7588(widget, 0x0012f69du /* "Keine Angaben" */);
            if (file != 0u)
                stream_printf_bc400(file, 0x0018305cu /* "LOCATION:>N/A#" */);
        }
    }

    widget = find_widget_checked_a78bc(root, 0x0018306cu /* "role" */);
    show_widget_a7588(widget, EF_U32(ROLE_NAMES + EF_U8(EF_U32(group + 0x13u) +
                                                        (uint32_t)(int32_t)flight * FLIGHT_SIZE + 2u) * 4u));
    if (file != 0u)
        stream_printf_bc400(file, 0x00183074u /* "ROLE:>%s#" */,
                            EF_U32(ROLE_NAMES + EF_U8(EF_U32(group + 0x13u) +
                                                      (uint32_t)(int32_t)flight * FLIGHT_SIZE + 2u) * 4u));
    if (file != 0u)
        open_list_node_bc421(file);
    present_frame_c9fc4();
    wait_for_counter_15f748(0x32);
}

/* The mission picked on the campaign map. */
#define PICKED_VALID 0x0019769au  /* word, nonzero once a flight is picked */
#define PICKED_FLIGHT 0x0019769cu /* int16, flight record in the group */
#define PICKED_GROUP 0x001976a0u  /* int16, -1 none */

#define WAYPOINTS 0x20u      /* flight record: waypoint array, 25 bytes each */
#define WAYPOINT_COUNT 0x1cu /* flight record: int16 */
#define FLIGHT_PLANES 0x01u  /* flight record: byte */
#define FLIGHT_TARGET 0x51u  /* flight record: target pointer */
#define WAYPOINT_SIZE 25u
#define WAYPOINT_KIND 0x18u
#define WAYPOINT_HOURS 0x10u
#define WAYPOINT_MINUTES 0x12u
#define WAYPOINT_SECONDS 0x14u
#define KIND_REFUEL 5u
#define GROUP_AWACS 0x17u /* group: word, nonzero with AWACS support */

#define NO_DATA 0x0012f69du /* "Keine Angaben" */
#define TEXT_YES 0x0012f6b0u /* "JA" */
#define TEXT_NO 0x0012f6b3u  /* "NEIN" */

static ef_addr32 picked_flight(ef_addr32 group)
{
	return EF_U32(group + 0x13u) + (uint32_t)((int32_t)EF_S16(PICKED_FLIGHT) * FLIGHT_SIZE);
}

static void show_yes_no(ef_addr32 widget, ef_addr32 file, int yes)
{
	if (yes) {
		show_widget_a7588(widget, TEXT_YES);
		if (file != 0u)
			stream_printf_bc400(file, 0x00180714u /* "YES#" */);
	} else {
		show_widget_a7588(widget, TEXT_NO);
		if (file != 0u)
			stream_printf_bc400(file, 0x0018071cu /* "NO#" */);
	}
}

/* 0x9ea0, 1337 bytes. Fill in the mission briefing dialog for the flight
 * picked on the campaign map and write the same lines to campbrf.brf:
 * mission and flight numbers, take-off time (whose hour also picks the
 * lighting mode, 0x9338), type, target, time over target (file only),
 * planes and whether the flight refuels or has AWACS support. Without a
 * picked flight every field reads "Keine Angaben". Returns without closing
 * the file when the picked group does not exist. */
void fill_mission_brief_9ea0(void)
{
	char text[0x28];
	int16_t hours;
	int16_t minutes;
	int16_t seconds;
	int16_t i;
	int16_t refuels;
	ef_addr32 dialog;
	ef_addr32 file;
	ef_addr32 group;
	ef_addr32 widget;
	ef_addr32 flight;
	ef_addr32 target;
	ef_addr32 name;

	i = 0;
	refuels = 0;
	if (EF_S16(PICKED_GROUP) == -1 || EF_U16(PICKED_VALID) == 0u) {
		static const ef_addr32 fields[] = {
			0x0018061cu /* "missionnum" */, 0x00180628u /* "time" */, 0x00180630u /* "type" */,
			0x00180638u /* "flightnum" */, 0x00180644u /* "target" */, 0x001805ccu /* "planes" */,
			0x0018064cu /* "refuel" */, 0x00180654u /* "awacs" */,
		};
		unsigned k;

		dialog = find_named_or_abort_a46cc(0x0018060cu /* "missionbrief" */);
		for (k = 0; k < sizeof fields / sizeof fields[0]; k++)
			show_widget_a7588(find_widget_checked_a78bc(dialog, fields[k]), NO_DATA);
		return;
	}

	dialog = find_named_or_abort_a46cc(0x0018060cu /* "missionbrief" */);
	file = run_if_available_bc36a(0x00180660u /* "campbrf.brf" */, 0x0018065cu /* "w" */);
	for (group = EF_U32(GROUP_LIST); group != 0u && i < EF_S16(PICKED_GROUP); i++)
		group = EF_U32(group + 4u);
	if (group == 0u)
		return;

	widget = find_widget_checked_a78bc(dialog, 0x0018061cu /* "missionnum" */);
	guest_sprintf_a4342((ef_addr32)(uintptr_t)text, 0x00180608u /* "%d" */, EF_S16(PICKED_GROUP) + 1);
	if (file != 0u)
		stream_printf_bc400(file, 0x0018066cu /* "MISSION:>%d#" */, EF_S16(PICKED_GROUP) + 1);
	show_widget_a7588(widget, (ef_addr32)(uintptr_t)text);

	flight = picked_flight(group);
	hours = EF_S16(EF_U32(flight + WAYPOINTS) + WAYPOINT_HOURS);
	minutes = EF_S16(EF_U32(flight + WAYPOINTS) + WAYPOINT_MINUTES);
	seconds = EF_S16(EF_U32(flight + WAYPOINTS) + WAYPOINT_SECONDS);
	widget = find_widget_checked_a78bc(dialog, 0x00180628u /* "time" */);
	guest_sprintf_a4342((ef_addr32)(uintptr_t)text, 0x0018067cu /* "%0.2d:%0.2d:%0.2d" */, (int32_t)hours,
	                    (int32_t)minutes, (int32_t)seconds);
	if (file != 0u)
		stream_printf_bc400(file, 0x00180690u /* "TIME:>%0.2d:%0.2d:%0.2d#" */, (int32_t)hours,
		                    (int32_t)minutes, (int32_t)seconds);
	select_mode_byte_9338((uint32_t)(int32_t)hours);
	show_widget_a7588(widget, (ef_addr32)(uintptr_t)text);

	widget = find_widget_checked_a78bc(dialog, 0x00180630u /* "type" */);
	show_widget_a7588(widget, EF_U32(TYPE_NAMES + EF_U8(group + 0xau) * 4u));
	if (file != 0u)
		stream_printf_bc400(file, 0x001806acu /* "TYPE:>%s#" */, EF_U32(TYPE_NAMES + EF_U8(group + 0xau) * 4u));

	widget = find_widget_checked_a78bc(dialog, 0x00180638u /* "flightnum" */);
	guest_sprintf_a4342((ef_addr32)(uintptr_t)text, 0x00180608u /* "%d" */, EF_S16(PICKED_FLIGHT) + 1);
	if (file != 0u)
		stream_printf_bc400(file, 0x001806b8u /* "FLIGHT:>%d#" */, EF_S16(PICKED_FLIGHT) + 1);
	show_widget_a7588(widget, (ef_addr32)(uintptr_t)text);

	widget = find_widget_checked_a78bc(dialog, 0x00180644u /* "target" */);
	target = EF_U32(picked_flight(group) + FLIGHT_TARGET);
	if (target != 0u) {
		show_widget_a7588(widget, EF_U32(TARGET_NAMES + EF_U8(target) * 4u));
		if (file != 0u) {
			name = EF_U32(TARGET_NAMES + EF_U8(EF_U32(picked_flight(group) + FLIGHT_TARGET)) * 4u);
			stream_printf_bc400(file, 0x001806c4u /* "TARGET:>%s#" */, name);
		}
	} else {
		show_widget_a7588(widget, 0x0012f6abu /* "Null" */);
		if (file != 0u)
			stream_printf_bc400(file, 0x001806d0u /* "TARGET:>NONE#" */);
	}
	if (file != 0u && find_kind8_entry_9e38(group, (ef_addr32)(uintptr_t)&hours, (ef_addr32)(uintptr_t)&minutes,
	                                         (ef_addr32)(uintptr_t)&seconds) != 0u)
		stream_printf_bc400(file, 0x001806e0u /* "TOT:>%0.2d:%0.2d:%0.2d#" */, (int32_t)hours,
		                    (int32_t)minutes, (int32_t)seconds);

	widget = find_widget_checked_a78bc(dialog, 0x001805ccu /* "planes" */);
	guest_sprintf_a4342((ef_addr32)(uintptr_t)text, 0x00180608u /* "%d" */,
	                    (int32_t)EF_U8(picked_flight(group) + FLIGHT_PLANES));
	if (file != 0u)
		stream_printf_bc400(file, 0x001806f8u /* "NUM PLANES>%d#" */,
		                    (int32_t)EF_U8(picked_flight(group) + FLIGHT_PLANES));
	show_widget_a7588(widget, (ef_addr32)(uintptr_t)text);

	for (i = 0; i < EF_S16(picked_flight(group) + WAYPOINT_COUNT); i++)
		if (EF_U8(EF_U32(picked_flight(group) + WAYPOINTS) + (uint32_t)((int32_t)i * WAYPOINT_SIZE) +
		          WAYPOINT_KIND) == KIND_REFUEL)
			refuels++;

	widget = find_widget_checked_a78bc(dialog, 0x0018064cu /* "refuel" */);
	if (file != 0u)
		stream_printf_bc400(file, 0x00180708u /* "REFUEL:>" */);
	show_yes_no(widget, file, refuels != 0);

	widget = find_widget_checked_a78bc(dialog, 0x00180654u /* "awacs" */);
	if (file != 0u)
		stream_printf_bc400(file, 0x00180720u /* "AWACS:>" */);
	show_yes_no(widget, file, EF_U16(group + GROUP_AWACS) != 0u);

	if (file != 0u)
		open_list_node_bc421(file);
}

/* Mission overview state shared with the target window. */
#define TARGET_WINDOW EF_U8(0x00121e97u)  /* 1 while the target window is open */
#define TARGET_ZOOMED EF_U8(0x00121e96u)
#define OVERVIEW_ROLE EF_U16(0x00121e90u)
#define OVERVIEW_CODE EF_U16(0x00121e8au)
#define TARGET_X EF_U16(0x0019768cu)
#define TARGET_Z EF_U16(0x0019768eu)
#define STRIKE_X EF_U16(0x00197692u) /* last strike waypoint, 0/0 none */
#define STRIKE_Z EF_U16(0x00197694u)
#define TARGET_PAGE EF_U16(0x00197690u)
#define TARGET_TEXT EF_U16(0x0019768au)

#define STATIC_LIST EF_U32(0x00137988u) /* static objects, next at +4 */
#define STATIC_NAME 0x10u
#define STATIC_X 0x16u
#define STATIC_Z 0x1au
#define BASE_LIST EF_U32(0x00137958u) /* bases, next at +4, name at +0xd */

#define GROUP_WEAPON 0x0bu  /* byte */
#define GROUP_BASE 0x0eu    /* int16 */
#define GROUP_FLIGHTS 0x12u /* byte */
#define FLIGHT_ROLE 0x02u   /* byte */
#define FLIGHT_DIVERSION 0x24u
#define FLIGHT_LOCATION 0x3bu
#define FLIGHT_TARGET_X 0x3fu
#define FLIGHT_TARGET_Z 0x43u
#define FLIGHT_CODE 0x78u
#define KIND_STRIKE 3u

#define WINDOW_OPEN 0x04u /* dialog byte +0x3b */
#define WINDOW_ID 0x10u   /* dialog byte */
#define WEAPON_NAMES 0x00133634u

static void show_number(ef_addr32 widget, int32_t value)
{
	char text[0x28];

	guest_sprintf_a4342((ef_addr32)(uintptr_t)text, 0x00180608u /* "%d" */, value);
	show_widget_a7588(widget, (ef_addr32)(uintptr_t)text);
}

/* Open the target window and its zoom for the picked flight's target, find
 * the static object at the target position and run its description page. */
static void open_target_window(ef_addr32 group)
{
	ef_addr32 window;
	ef_addr32 flight;
	ef_addr32 node;
	ef_addr32 waypoint;
	int16_t count;
	int16_t i;
	uint8_t found;

	TARGET_WINDOW = 1u;
	window = find_named_or_abort_a46cc(0x001805f0u /* "targetwin" */);
	if ((EF_U8(window + 0x3bu) & WINDOW_OPEN) == 0u) {
		activate_widget_a4cb4(EF_U8(window + WINDOW_ID));
		activate_widget_a4cb4(EF_U8(find_named_or_abort_a46cc(0x001805fcu /* "targetzoom" */) + WINDOW_ID));
	}

	flight = picked_flight(group);
	STRIKE_X = 0;
	TARGET_X = EF_U16(flight + FLIGHT_TARGET_X);
	TARGET_Z = EF_U16(flight + FLIGHT_TARGET_Z);
	STRIKE_Z = 0;
	count = EF_S16(flight + WAYPOINT_COUNT);
	for (i = 0; i < count; i++) {
		waypoint = EF_U32(picked_flight(group) + WAYPOINTS) + (uint32_t)((int32_t)i * WAYPOINT_SIZE);
		if (EF_U8(waypoint + WAYPOINT_KIND) == KIND_STRIKE) {
			STRIKE_X = EF_U16(waypoint);
			STRIKE_Z = EF_U16(waypoint + 4u);
		}
	}
	if (STRIKE_X == 0u && STRIKE_Z == 0u)
		TARGET_WINDOW = 0;

	found = 0;
	for (node = STATIC_LIST; node != 0u; node = EF_U32(node + 4u)) {
		flight = picked_flight(group);
		if (EF_U32(node + STATIC_X) == EF_U32(flight + FLIGHT_TARGET_X) &&
		    EF_U32(node + STATIC_Z) == EF_U32(flight + FLIGHT_TARGET_Z)) {
			found = 1;
			break;
		}
	}
	if (found) {
		TARGET_PAGE = (uint16_t)call_9de08_9ddfc(EF_U32(node + STATIC_NAME));
		TARGET_TEXT = 0;
		run_page_text_9e508((int16_t)TARGET_PAGE, 5u);
		TARGET_ZOOMED = 1u;
	}
}

/* 0x9820, 1560 bytes. Fill in the mission overview dialog for the flight
 * picked on the campaign map: location, target, weapon, base, diversion,
 * role and planes, and the number of the group's flights flying strike
 * (roles 2, 10, 11), wild weasel (1) and escort (5, 0). With a target the
 * target window and its zoom are opened on it, otherwise both are closed.
 * Without a picked flight every field reads "Keine Angaben". */
void fill_mission_overview_9820(void)
{
	static const ef_addr32 fields[] = {
		0x00180594u /* "location" */, 0x001805a0u /* "target1" */, 0x001805a8u /* "weapon" */,
		0x001805b0u /* "base" */,     0x001805b8u /* "diversion" */, 0x001805c4u /* "role" */,
		0x001805ccu /* "planes" */,   0x001805d4u /* "strike" */, 0x001805dcu /* "wildweasel" */,
		0x001805e8u /* "escort" */,
	};
	ef_addr32 dialog;
	ef_addr32 group;
	ef_addr32 widget;
	ef_addr32 flight;
	ef_addr32 target;
	ef_addr32 base;
	int16_t strike;
	int16_t wild_weasel;
	int16_t escort;
	int16_t i;
	uint8_t role;
	unsigned k;

	i = 0;
	strike = 0;
	wild_weasel = 0;
	escort = 0;
	if (EF_S16(PICKED_GROUP) == -1 || EF_U16(PICKED_VALID) == 0u) {
		dialog = find_named_or_abort_a46cc(0x00180584u /* "missionoverview" */);
		for (k = 0; k < sizeof fields / sizeof fields[0]; k++)
			show_widget_a7588(find_widget_checked_a78bc(dialog, fields[k]), NO_DATA);
		return;
	}

	for (group = EF_U32(GROUP_LIST); group != 0u && i < EF_S16(PICKED_GROUP); i++)
		group = EF_U32(group + 4u);
	if (group == 0u)
		return;

	if (EF_U32(picked_flight(group) + FLIGHT_TARGET) != 0u) {
		open_target_window(group);
	} else {
		close_widget_a4b80(EF_U8(find_named_or_abort_a46cc(0x001805f0u /* "targetwin" */) + WINDOW_ID));
		close_widget_a4b80(EF_U8(find_named_or_abort_a46cc(0x001805fcu /* "targetzoom" */) + WINDOW_ID));
		TARGET_WINDOW = 0;
	}

	dialog = find_named_or_abort_a46cc(0x00180584u /* "missionoverview" */);
	widget = find_widget_checked_a78bc(dialog, 0x00180594u /* "location" */);
	if (widget != 0u) {
		flight = picked_flight(group);
		show_widget_a7588(widget, EF_U32(flight + FLIGHT_LOCATION) != 0u ? EF_U32(flight + FLIGHT_LOCATION) : NO_DATA);
	}
	widget = find_widget_checked_a78bc(dialog, 0x001805a0u /* "target1" */);
	if (widget != 0u) {
		target = EF_U32(picked_flight(group) + FLIGHT_TARGET);
		show_widget_a7588(widget, target != 0u ? EF_U32(TARGET_NAMES + EF_U8(target) * 4u) : 0x0012f6abu /* "Null" */);
	}

	widget = find_widget_checked_a78bc(dialog, 0x001805a8u /* "weapon" */);
	show_widget_a7588(widget, EF_U32(WEAPON_NAMES + class_selector_code_b9e9c(picked_flight(group),
	                                                                          EF_U8(group + GROUP_WEAPON)) * 4u));

	widget = find_widget_checked_a78bc(dialog, 0x001805b0u /* "base" */);
	base = BASE_LIST;
	for (i = 0; i < EF_S16(group + GROUP_BASE); i++)
		base = EF_U32(base + 4u);
	show_widget_a7588(widget, EF_U32(base + 0xdu));

	widget = find_widget_checked_a78bc(dialog, 0x001805b8u /* "diversion" */);
	show_widget_a7588(widget, EF_U32(picked_flight(group) + FLIGHT_DIVERSION));

	widget = find_widget_checked_a78bc(dialog, 0x001805c4u /* "role" */);
	show_widget_a7588(widget, EF_U32(ROLE_NAMES + EF_U8(picked_flight(group) + FLIGHT_ROLE) * 4u));
	flight = picked_flight(group);
	OVERVIEW_ROLE = EF_U8(flight + FLIGHT_ROLE);
	OVERVIEW_CODE = EF_U16(EF_U32(flight + FLIGHT_CODE));

	show_number(find_widget_checked_a78bc(dialog, 0x001805ccu /* "planes" */),
	            (int32_t)EF_U8(picked_flight(group) + FLIGHT_PLANES));

	for (i = 0; i < (int16_t)EF_U8(group + GROUP_FLIGHTS); i++) {
		role = EF_U8(EF_U32(group + 0x13u) + (uint32_t)((int32_t)i * FLIGHT_SIZE) + FLIGHT_ROLE);
		if (role == 2u || role == 10u || role == 11u)
			strike++;
		else if (role == 1u)
			wild_weasel++;
		else if (role == 5u || role == 0u)
			escort++;
	}
	show_number(find_widget_checked_a78bc(dialog, 0x001805d4u /* "strike" */), strike);
	show_number(find_widget_checked_a78bc(dialog, 0x001805dcu /* "wildweasel" */), wild_weasel);
	show_number(find_widget_checked_a78bc(dialog, 0x001805e8u /* "escort" */), escort);
}

/* The target zoom window: the target object rendered at the window's
 * centre, either still with a cross hair or slowly turning with corner
 * brackets. */
#define ZOOM_MODE EF_U8(0x00121e95u) /* 0 still, 1 zoom, 2 turning */
#define ZOOM_TURN 0x00121ea2u        /* int16 turntable angle */
#define ZOOM_ORIGIN_X EF_U16(0x0041eee8u)
#define ZOOM_ORIGIN_Y EF_U16(0x0041eee6u)
#define WIDGET_FLAGS 0x1du
#define WIDGET_SET 0x01u
#define TARGET_OBJECT_X 0x07u /* target record: int16 position and heading */
#define TARGET_OBJECT_Z 0x09u
#define TARGET_OBJECT_Y 0x0bu
#define TARGET_HEADING 0x11u
#define LINE_COLOUR 15u

/* Camera placement for the target render (0xc4654 reads these). */
#define CAMERA_X EF_U32(0x000c4756u)
#define CAMERA_Y EF_U32(0x000c475cu)
#define CAMERA_Z EF_U32(0x000c4762u)
#define CAMERA_Z_WORD EF_U16(0x0015909cu)
#define STILL_CAMERA_Y 0xf8c10000u

static void zoom_line(int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
	renderer_viewport_five_c8ccc((uint16_t)x1, (uint16_t)y1, (uint16_t)x2, (uint16_t)y2, LINE_COLOUR);
}

static void render_target(void)
{
	render_page_9e0c4((uint32_t)(int32_t)(int16_t)TARGET_PAGE, 0u, 0u, 0u);
	renderer_finish_queue_c4167();
}

/* 0xb69c, 959 bytes. Draw the target zoom window for the picked flight's
 * target once its description page is loaded: the "zoom" button gives a
 * close view from the target's own position with a cross hair, "targ"
 * a view that turns the target a little every frame inside corner
 * brackets, otherwise a fixed view from above. The target's heading (90,
 * 180 or 270 degrees) rotates the camera with it. */
void draw_target_zoom_b69c(void)
{
	ef_addr32 group;
	ef_addr32 target;
	int16_t i;
	int16_t x, z, angle;
	int32_t cx, cy;
	uint16_t heading;

	cy = ZOOM_ORIGIN_Y;
	cx = ZOOM_ORIGIN_X;
	reset_view_c4105();
	if ((EF_U8(find_widget_checked_a78bc(find_named_or_abort_a46cc(0x001805fcu /* "targetzoom" */),
	                                     0x00180834u /* "zoom" */) + WIDGET_FLAGS) & WIDGET_SET) != 0u)
		ZOOM_MODE = 1u;
	else if ((EF_U8(find_widget_checked_a78bc(find_named_or_abort_a46cc(0x001805fcu /* "targetzoom" */),
	                                          0x00180848u /* "targ" */) + WIDGET_FLAGS) & WIDGET_SET) != 0u)
		ZOOM_MODE = 2u;
	else
		ZOOM_MODE = 0;

	group = EF_U32(GROUP_LIST);
	if (group == 0u)
		return;
	for (i = 0; group != 0u && i < EF_S16(PICKED_GROUP); i++)
		group = EF_U32(group + 4u);
	if (group == 0u || TARGET_ZOOMED == 0u)
		return;
	if ((int16_t)EF_U8(group + GROUP_FLIGHTS) <= EF_S16(PICKED_FLIGHT))
		return;
	target = EF_U32(picked_flight(group) + FLIGHT_TARGET);
	if (target == 0u)
		return;

	/* Turn the view with the target's heading. */
	x = EF_S16(target + TARGET_OBJECT_X);
	z = EF_S16(target + TARGET_OBJECT_Z);
	heading = EF_U16(target + TARGET_HEADING);
	if (heading == 90u) {
		angle = 0x3fff;
		x = (int16_t)-EF_S16(target + TARGET_OBJECT_Z);
		z = EF_S16(target + TARGET_OBJECT_X);
	} else if (heading == 180u) {
		angle = 0x7fff;
		x = (int16_t)-x;
		z = (int16_t)-z;
	} else if (heading == 270u) {
		angle = (int16_t)0xc001;
		x = EF_S16(target + TARGET_OBJECT_Z);
		z = (int16_t)-EF_S16(target + TARGET_OBJECT_X);
	} else {
		angle = 0;
	}

	if (ZOOM_MODE == 0u) {
		CAMERA_X = 0;
		CAMERA_Y = STILL_CAMERA_Y;
		CAMERA_Z = 0;
		CAMERA_Z_WORD = 0;
		set_params_and_run_c4654(0u, 0u, 0u, 0u, 0u, (uint32_t)(int32_t)angle, 0xbffbu);
		render_target();
		return;
	}

	if (ZOOM_MODE == 1u) {
		CAMERA_X = (uint32_t)(int32_t)x << 16;
		CAMERA_Z = (uint32_t)(int32_t)z << 16;
		CAMERA_Z_WORD = (uint16_t)z;
		CAMERA_Y = (uint32_t)(EF_S16(target + TARGET_OBJECT_Y) - 0x15e) << 16;
		set_params_and_run_c4654(0u, 0u, 0u, 0u, 0u, (uint32_t)(int32_t)angle, 0xbffbu);
		render_target();
		cx = (int16_t)(cx + 0x8a);
		cy = (int16_t)(cy + 0x8d);
		zoom_line(cx + 10, cy, cx - 10, cy);
		zoom_line(cx, cy + 10, cx, cy - 10);
		return;
	}

	rotate_offset_shift_c8d10((uint32_t)(int32_t)x, (uint32_t)(int32_t)EF_S16(target + TARGET_OBJECT_Y),
	                          (uint32_t)(int32_t)z, 0x6804u, (uint32_t)(int32_t)EF_S16(ZOOM_TURN), (uint32_t)-120);
	set_params_and_run_c4654(0u, 0u, 0u, 0u, 0u, (uint32_t)(int32_t)EF_S16(ZOOM_TURN), 0xe802u);
	EF_U8(ZOOM_TURN + 1u) += 2u;
	render_target();
	cx = (int16_t)(cx + 0x84);
	cy = (int16_t)(cy + 0x8d);
	zoom_line(cx - 20, cy - 15, cx - 20, cy - 20);
	zoom_line(cx - 20, cy + 20, cx - 20, cy + 15);
	zoom_line(cx - 15, cy - 20, cx - 20, cy - 20);
	zoom_line(cx - 15, cy + 20, cx - 20, cy + 20);
	zoom_line(cx + 15, cy - 20, cx + 20, cy - 20);
	zoom_line(cx + 15, cy + 20, cx + 20, cy + 20);
	zoom_line(cx + 20, cy - 15, cx + 20, cy - 20);
	zoom_line(cx + 20, cy + 20, cx + 20, cy + 15);
}
