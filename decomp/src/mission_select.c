/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Filling the mission selection list with the flyable groups. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define PAIRS 0x00197370u          /* (group id, flight) word pairs */

/* 0x94fc, 801 bytes. Walk the missions (0xb4aec/0xb4cdc over 0x137958) and,
 * for each, the groups of the same mission number (+0xe) that are not done
 * (+9 == 0) and not of kind 1 (+0xa). Each idle flight (byte 0 and word
 * +0x1e clear) that takes off after the campaign clock's hour (0x1379a0) and
 * lands less than eight hours later is listed as (group id
 * +0x10, flight) at 0x197370; with 0x125839 set only the first flight is
 * listed, and only if the group has enough free pilots (0x1357b0). Kind 2
 * groups are limited to five, from the first two missions. The list widget
 * "missionsel" is sized to the entries, opened or closed and filled with
 * "Einsatz %d, Gruppe# %d" lines after sorting. */
void fill_mission_list_94fc(void)
{
    char line[60];
    ef_addr32 window = find_gui_window(0x00180550u /* "missionsel" */);
    ef_addr32 mission;
    ef_addr32 group;
    const ef_mission_flight *flight;
    ef_addr32 icon;
    int16_t count = 0;
    int16_t kind2 = 0;
    int16_t mission_index = 0;
    int16_t number;
    int16_t limit;
    int16_t start_hour;
    int16_t end_hour;
    int16_t pilots;
    int16_t i;

    if (g_campaign_groups.head == 0u)
        guest_callptr1_x(g_gui_error_hook, 0x0018055cu /* "Null mission window ptr in setmisssel" */);
    mission = find_group_node_b4aec(ef_guest_address(&g_campaign_bases),
        ef_guest_address(&g_campaign_bases.tail), 0u, ef_guest_address(&g_campaign_sides));
    for (i = 0; i < 10; ++i)
        EF_U16(PAIRS + (uint32_t)i * 4u) = 0xffffu;
    for (; mission != 0u; ++mission_index) {
        number = EF_BASE(mission)->number;
        for (group = g_campaign_groups.head; group != 0u; group = EF_MISSION(group)->next) {
            limit = (int16_t)((uint16_t)g_campaign_hour + 8u);
            if (EF_MISSION(group)->kind != EF_MISSION_KIND_PLANE || EF_MISSION(group)->type == EF_MISSION_INTC ||
                EF_MISSION(group)->base != number)
                continue;
            pilots = 0;
            for (i = 0; i < EF_MISSION(group)->flight_count; ++i) {
                flight = EF_MISSION_FLIGHT(group, i);
                if (flight->type == 0u)
                    pilots += flight->count;
            }
            for (i = 0; i < EF_MISSION(group)->flight_count; ++i) {
                flight = EF_MISSION_FLIGHT(group, i);
                start_hour = EF_MISSION_WAYPOINT(flight, 0)->hour;
                end_hour = EF_MISSION_WAYPOINT(flight, flight->waypoint_count - 1)->hour;
                if (flight->type != 0u || flight->last_waypoint != 0)
                    continue;
                if (start_hour < (int16_t)(uint16_t)g_campaign_hour && ((uint16_t)g_campaign_hour != 0u || start_hour >= 8))
                    continue;
                if (end_hour >= limit)
                    continue;
                if (g_custom_player_mode != 0u && pilots < (int16_t)(uint16_t)g_dialog_active_index_count)
                    continue;
                if (EF_MISSION(group)->type == EF_MISSION_CAP) {
                    if (kind2 >= 5 || mission_index >= 2)
                        continue;
                    ++kind2;
                }
                if (i > 0 && g_custom_player_mode != 0u)
                    continue;
                EF_U16(PAIRS + (uint32_t)(int32_t)count * 4u) = (uint16_t)EF_MISSION(group)->number;
                EF_U16(PAIRS + 2u + (uint32_t)(int32_t)count * 4u) = (uint16_t)i;
                ++count;
            }
        }
        mission = find_child_b4cdc(mission, 0u, ef_guest_address(&g_campaign_bases),
            ef_guest_address(&g_campaign_sides));
    }

    EF_WINDOW(window)->work_height = (uint16_t)(count * 0x14);
    resize_gui_window(window, (uint32_t)(int32_t)EF_WINDOW(window)->width,
                        count > 5 ? 0x7cu : (uint32_t)(int32_t)(int16_t)(count * 0x14 + 0x18), 0u);
    if (count == 1 || count == 0)
        close_gui_window(EF_WINDOW(window)->number);
    else
        open_gui_window(EF_WINDOW(window)->number);
    g_target_window_open = (uint16_t)count;
    sort_pairs_946c();
    icon = find_gui_icon(window, 0x00180580u /* "1" */);
    for (i = 0; i < (int16_t)(uint16_t)g_target_window_open; ++i) {
        guest_sprintf_a4342(ef_guest_address(line), EF_LOCALIZED(0x0012f682u) /* "Einsatz  %d,   Gruppe#  %d" */,
                            (int32_t)(int16_t)EF_U16(PAIRS + (uint32_t)(int32_t)i * 4u) + 1,
                            (int32_t)(int16_t)EF_U16(PAIRS + 2u + (uint32_t)(int32_t)i * 4u) + 1);
        if (icon != 0u) {
            set_icon_text(icon, ef_guest_address(line));
            icon = EF_ICON(icon)->next;
        }
    }
}

/* 0x946c, 142 bytes. Bubble-sort the (key, value) word pairs at 0x197370 by key. */
void sort_pairs_946c(void)
{
    int16_t count = g_target_window_open;
    int32_t pass;

    if (count > 0) {
        for (pass = 0; (int16_t)count > (int16_t)pass; pass++) {
            int16_t j;

            for (j = 0; (int32_t)j < (int32_t)count - 1; j++) {
                ef_addr32 p = 0x00197370u + (uint32_t)((int32_t)j * 4);
                int16_t a = (int16_t)EF_U16(p);
                int16_t b = (int16_t)EF_U16(p + 4u);

                if (a > b) {
                    uint16_t value_a = EF_U16(p + 2u);
                    uint16_t value_b = EF_U16(p + 6u);

                    EF_U16(p + 4u) = (uint16_t)a;
                    EF_U16(p) = (uint16_t)b;
                    EF_U16(p + 6u) = value_a;
                    EF_U16(p + 2u) = value_b;
                }
            }
        }
    }
    g_target_window_open = (uint16_t)count;
}
