/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define LEADER_FLAGS(i) EF_U8(0x001a5520u + (uint32_t)(i))
#define GROUP_SIZE(i) EF_U8(0x001a5536u + (uint32_t)(i))
#define MEMBER_GROUP(i) EF_U8(0x001a57a1u + (uint32_t)(i))
#define MEMBER_POSITION(i) EF_U8(0x001a5791u + (uint32_t)(i))
#define GROUP_TYPE(i) EF_U8(0x001a57b1u + (uint32_t)(i))
#define GROUP_ROWS(g, i) EF_U8(0x001a57b5u + 4u * (uint32_t)(g) + (uint32_t)(i))
#define GROUP_FLIGHT(i) EF_S16(0x001a5712u + 2u * (uint32_t)(i))
#define TAKEOFF_SLOT(i) EF_S16(0x001a571au + 2u * (uint32_t)(i))
#define WAYPOINT_ALTITUDE(i) EF_S32(0x001a560au + 4u * (uint32_t)(i))
#define CAMPAIGN_WEATHER(i) EF_U8(0x001a570au + (uint32_t)(i))

static int validate_campaign_launch(void)
{
    uint8_t leader_count = EF_U8(0x001a5534u);
    uint8_t group_count = g_campaign_launch_group_count;
    int i;

    if (g_atc_selected_slot == 20u) {
        update_dialog_bindings(EF_LOCALIZED(0x00132476u), EF_LOCALIZED(0x0013248eu));
        return 0;
    }
    if (leader_count != group_count) {
        update_dialog_bindings(EF_LOCALIZED(0x001324bbu), EF_LOCALIZED(0x001324e4u));
        return 0;
    }
    if (group_count == 0u) {
        update_dialog_bindings(EF_LOCALIZED(0x0013251bu), EF_LOCALIZED(0x00132535u));
        return 0;
    }
    for (i = 0; i < g_tactical_lookup_count; ++i) {
        if (g_tactical_lookup_codes[i] == 0u) {
            update_dialog_bindings(EF_LOCALIZED(0x0013255cu), EF_LOCALIZED(0x00132588u));
            return 0;
        }
    }
    if (g_assignment_entry_count < g_tactical_lookup_count) {
        update_dialog_bindings(EF_LOCALIZED(0x001325b1u), EF_LOCALIZED(0x001325d7u));
        return 0;
    }
    for (i = 0; i < 4; ++i) {
        if (GROUP_SIZE(i) > 4u) {
            update_dialog_bindings(EF_LOCALIZED(0x00132604u), EF_LOCALIZED(0x00132628u));
            return 0;
        }
    }
    for (i = 1; i < 25; ++i) {
        if (g_waypoint_types[i] == 8u && g_waypoint_types[i - 1] != 18u) {
            update_dialog_bindings(EF_LOCALIZED(0x00132655u), EF_LOCALIZED(0x00132669u));
            return 0;
        }
    }
    if (g_tactical_status_changed == 0u) {
        update_dialog_bindings(EF_LOCALIZED(0x001328d3u), EF_LOCALIZED(0x001328eeu));
        return 0;
    }
    for (i = 0; i < g_assignment_entry_count; ++i) {
        uint8_t group = g_tactical_lookup_codes[i];
        if ((group == 3u || group == 4u) && g_tactical_slots[i] == 255u) {
            update_dialog_bindings(EF_LOCALIZED(0x00132692u), EF_LOCALIZED(0x001326c5u));
            return 0;
        }
    }
    return 1;
}

static void prepare_campaign_waypoints(void)
{
    int i;
    g_route_point_count = 0u;
    for (i = 0; i < 25; ++i) {
        g_route_point_count++;
        WAYPOINT_ALTITUDE(i) /= 100;
        g_route_slot_y[i] = (int16_t)(400 - g_route_slot_y[i]);
        if (g_waypoint_types[i] == 8u)
            EF_U8(0x001a5671u + (uint32_t)i) = 3u;
        if (g_waypoint_types[i] == 17u) {
            g_waypoint_types[i] = g_waypoint_types[25];
            g_route_slot_x[i] = g_route_slot_x[25];
            g_route_slot_y[i] = (int16_t)(400 - g_route_slot_y[25]);
            WAYPOINT_ALTITUDE(i) = EF_S32(0x001a566eu) / 100;
            break;
        }
        if (g_waypoint_types[i] == 18u)
            g_waypoint_types[i] = 0u;
    }
}

static void assign_campaign_groups(void)
{
    uint8_t group = 255u;
    int i, type;

    for (i = 0; i < 4; ++i) {
        TAKEOFF_SLOT(i) = (int16_t)(g_atc_slot_flights[g_atc_selected_slot] - (4 - i));
        TAKEOFF_SLOT(i) = (int16_t)find_free_slot_run_b58a8(
            g_planner_airbase, TAKEOFF_SLOT(i), 1);
    }
    for (i = g_assignment_entry_count; i < 16; ++i) {
        LEADER_FLAGS(i) = 0u;
        g_tactical_lookup_codes[i] = 0u;
    }
    for (i = 0; i < 4; ++i)
        GROUP_SIZE(i) = 0u;
    for (type = 1; type <= 4; ++type) {
        uint8_t position = 1u;
        for (i = 0; i < g_assignment_entry_count; ++i) {
            if (LEADER_FLAGS(i) == 1u && g_tactical_lookup_codes[i] == type) {
                ++group;
                GROUP_TYPE(group) = (uint8_t)type;
                GROUP_FLIGHT(group) = TAKEOFF_SLOT(type);
                EF_U8(0x001a57c5u + group) = EF_U8(0x001a553bu + (uint32_t)type);
                MEMBER_GROUP(i) = group;
                MEMBER_POSITION(i) = 0u;
                GROUP_ROWS(group, 0) = g_tactical_slots[i];
                GROUP_SIZE(group)++;
                break;
            }
        }
        for (i = 0; i < g_assignment_entry_count; ++i) {
            if (LEADER_FLAGS(i) == 0u && g_tactical_lookup_codes[i] == type) {
                MEMBER_GROUP(i) = group;
                MEMBER_POSITION(i) = position;
                GROUP_ROWS(group, position) = g_tactical_slots[i];
                ++position;
                GROUP_SIZE(group)++;
            }
        }
    }
    for (i = 0; i < 4; ++i) {
        uint8_t kind = GROUP_TYPE(i);
        if (kind == 2u)
            GROUP_TYPE(i) = 0u;
        else if (kind == 3u || kind == 4u)
            GROUP_TYPE(i) = g_assignment_selected_record == 0u ? 11u : 2u;
    }
}

static void translate_campaign_target(void)
{
    switch (g_target_type) {
    case EF_TARGET_EWR_SITE:
    case EF_TARGET_AIR_DEFENSE:
        g_target_type = EF_MISSION_SEAD;
        break;
    case EF_MISSION_SEA_SUPPLY:
    case EF_MISSION_SEA_KILL:
        g_target_type = EF_MISSION_NCONV_KILL;
        break;
    case EF_MISSION_AWACS_PATROL:
        g_target_type = EF_MISSION_AWACS_KILL;
        break;
    case EF_MISSION_REFUELLER_PATROL:
        g_target_type = EF_MISSION_REFUELLER_KILL;
        break;
    case EF_MISSION_JSTARS_PATROL:
        g_target_type = EF_MISSION_JSTARS_KILL;
        break;
    case EF_TARGET_CHOKE_POINT:
    case EF_TARGET_POLITICAL_INDUSTRIAL:
    case EF_TARGET_POL_TYPE:
    case EF_TARGET_PORT:
    case EF_TARGET_DAM:
        g_target_type = EF_MISSION_INTERD;
        break;
    case EF_TARGET_AIRFIELD:
        g_target_type = EF_MISSION_AF_KILL;
        break;
    }
}

void launch_campaign_from_planner_4fe50(void)
{
    uint8_t region, weather;
    ef_addr32 selected_slot;
    int i;

    if (!validate_campaign_launch())
        return;

    g_planner_mode = 7u;
    close_all_gui_windows();
    prepare_campaign_waypoints();
    assign_campaign_groups();
    translate_campaign_target();
    spawn_route_events_e490();
    g_reference_copy_mode = 1u;
    g_last_route_event = (uint16_t)build_group_record_c1438(
        ef_guest_address(&g_campaign_groups), ef_guest_address(&g_campaign_groups.tail),
        ef_guest_address(&g_campaign_mobiles), ef_guest_address(&g_campaign_bases),
        ef_guest_address(&g_campaign_sides), (uint32_t)(int32_t)(int16_t)g_last_route_event);

    selected_slot = 0x001a5737u + (uint32_t)g_atc_selected_slot * 9u;
    region = EF_U8(selected_slot);
    weather = CAMPAIGN_WEATHER((uint8_t)(region - EF_U8(0x001379a0u)));
    g_target_member_index = g_player_mission_flight;
    g_target_group_index = (uint16_t)g_player_mission_group;
    EF_U16(0x00125844u) = weather;
    g_campaign_orientation_kind = weather;
    g_mission_hour = region;
    EF_U16(0x00125842u) = 0u;
    g_mission_minute = EF_U8(selected_slot + 1u);
    g_mission_second = 0u;
    select_mode_byte_9338(region);
    dump_selected_group_a3dc();

    selected_slot = 0x001a5737u + (uint32_t)g_atc_selected_slot * 9u;
    dump_lists_to_file_b3168(0x00184eb8u, ef_guest_address(&g_campaign_groups),
        ef_guest_address(&g_campaign_mobiles), ef_guest_address(&g_campaign_bases),
                             (uint32_t)(int32_t)EF_S16(0x0041f320u),
                             (uint32_t)(int32_t)g_campaign_day,
                             EF_U8(selected_slot), EF_U8(selected_slot + 1u),
                             CAMPAIGN_WEATHER(g_atc_selected_slot));
    g_reference_source_word = (uint16_t)g_player_mission_group;
    for (i = 0; i < g_tactical_lookup_count; ++i) {
        EF_U8(0x0019bbf2u + (uint32_t)i) = MEMBER_GROUP(i);
        EF_U8(0x0019bbfau + (uint32_t)i) = MEMBER_POSITION(i);
    }
    build_marker_rects_f918(ef_guest_address(&g_campaign_groups));
    launch_group_mission_b1e0();
}
