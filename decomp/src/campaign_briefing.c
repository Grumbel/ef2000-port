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
