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
