/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define ROUTE_TARGET_STATUS  8
#define ROUTE_SLOT_X(i)      EF_U16(0x001a55a2u + 2u * (uint32_t)(i))  /* g_route_slot_x[i] */
#define ROUTE_SLOT_Y(i)      EF_U16(0x001a55d6u + 2u * (uint32_t)(i))  /* g_route_slot_y[i] */

#define EVENT_ROLE           3
#define EVENT_LOADOUT        EF_LOAD_AIR
#define DEFAULT_ROUTE_SIDE   1

#define S16ARG(v)            ((uint32_t)(int32_t)(int16_t)(v))

static uint32_t random_code(void)
{
    return g_route_side == 1 ? random_code_aa6c() : random_step_aaec();
}

/* Spawn one route event at (x, y) and keep its record as the latest. */
static void spawn_route_event(uint32_t code, uint32_t side, int16_t x, int16_t y)
{
    uint32_t height = random_height_a9fc();
    int32_t count = pick_count_a9a8();

    g_last_route_event = (uint16_t)spawn_event_record_befb8(
        ef_guest_address(&g_campaign_groups), ef_guest_address(&g_campaign_groups.tail),
        ef_guest_address(&g_campaign_targets), ef_guest_address(&g_campaign_sides),
        EF_MISSION_ANTI_PLAYER_AA, code & 0xffu, side, EVENT_ROLE, EVENT_LOADOUT,
        S16ARG(count), S16ARG(x), S16ARG(y), S16ARG(height), S16ARG(g_last_route_event));
}

/* 0xe490, 625 bytes. Find the first route slot with status 8, keep it as
 * the route target and the slot before it as the route origin. Without
 * a selected assignment spawn one route event at the target for side 1.
 * Otherwise spawn two or three events spread around the origin
 * (+-8, +-14) and one or two around the target (+-4), coding each by the
 * route side. */
void spawn_route_events_e490(void)
{
    int16_t slot = 0;
    int16_t count, i;
    int16_t x, y;

    while (g_waypoint_types[slot] != ROUTE_TARGET_STATUS)
        slot++;
    g_route_target_x = ROUTE_SLOT_X(slot);
    g_route_target_y = ROUTE_SLOT_Y(slot);
    g_route_origin_x = ROUTE_SLOT_X(slot - 1);
    g_route_origin_y = ROUTE_SLOT_Y(slot - 1);

    if (g_assignment_selected_record == 0) {
        spawn_route_event(random_code_aa6c(), DEFAULT_ROUTE_SIDE, g_route_target_x, g_route_target_y);
        return;
    }

    count = (int16_t)(half_word_9c960() % 2 + 2);
    for (i = 0; i < count; i++) {
        x = (int16_t)random_clamped_ab2c(g_route_origin_x, 8);
        y = (int16_t)random_clamped_ab2c(g_route_origin_y, 14);
        spawn_route_event(random_code(), g_route_side, x, y);
    }

    count = (int16_t)(half_word_9c960() % 2 + 1);
    for (i = 0; i < count; i++) {
        x = (int16_t)random_clamped_ab2c(g_route_target_x, 4);
        y = (int16_t)random_clamped_ab2c(g_route_target_y, 4);
        spawn_route_event(random_code(), g_route_side, x, y);
    }
}

static void spawn_mission_events_near(const int16_t *x, const int16_t *y,
                                       int16_t spread_x, int16_t spread_y,
                                       int count_adjustment)
{
    uint16_t random = (uint16_t)half_word_9c960();
    int count = (g_tactical_lookup_count + 4) / 6 + random % 3 + count_adjustment;
    int i;

    for (i = 0; i < count; ++i) {
        int16_t event_x = (int16_t)random_clamped_ab2c(*x, spread_x);
        int16_t event_y = (int16_t)random_clamped_ab2c(*y, spread_y);
        spawn_route_event(random_code_aa6c(), DEFAULT_ROUTE_SIDE, event_x, event_y);
    }
}

static void scatter_events_along_route(const ef_mission_flight *route, int stage)
{
    int first = stage > 3 ? stage - 2 : 1;
    int i;

    for (i = first; i < stage + 2 && i < route->waypoint_count; ++i) {
        const ef_mission_waypoint *previous = EF_MISSION_WAYPOINT(route, i - 1);
        const ef_mission_waypoint *next = previous + 1;
        int32_t x = (int32_t)(previous->x + next->x) / 2;
        int32_t y = (int32_t)(previous->y + next->y) / 2;
        int count = route->waypoint_count / 2 - 4;

        scatter_probe_afbc((int16_t)x, (int16_t)y,
                           (int16_t)(count < 2 ? 2 : count), 40, 40);
    }
}

void spawn_selected_mission_events_ab74(void)
{
    int16_t mission_index = g_target_group_index;
    ef_addr32 mission, route;
    int i, route_stage = 0;
    int16_t alternate_mission = 0;
    int has_route = 0, has_alternate = 0, found_stage = 0;

    if (mission_index == -1 || g_target_window_open == 0)
        return;

    EF_U16(0x00121e88u) = g_overview_flight_code;
    EF_U16(0x00121e92u) = g_overview_flight_role;
    mission = list_nth(ef_guest_address(&g_campaign_groups), S16ARG(mission_index));
    if (mission == 0u) {
        guest_callptr1_x(g_gui_error_hook, 0x001807f8u);
        return;
    }

    route = EF_MISSION(mission)->flights;
    for (i = 0; i < EF_MISSION(mission)->flight_count; ++i) {
        const ef_mission_flight *member = EF_MISSION_FLIGHT_AT(route) + i;
        uint8_t kind = member->role;
        if (kind == 2u) {
            has_route = 1;
            if (g_briefing_target_window_open == 0u) {
                g_route_target_x = (int16_t)member->area.x;
                g_route_target_y = (int16_t)member->area.y;
            }
            route_stage = 0;
            found_stage = 0;
            while (route_stage < EF_MISSION_FLIGHT_AT(route)->waypoint_count - 1 && !found_stage) {
                ++route_stage;
                found_stage = EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT_AT(route), route_stage)->action ==
                              EF_ACTION_INGRESS;
            }
        } else if (kind == 11u) {
            has_alternate = 1;
            alternate_mission = member->target_mission;
        }
    }

    if (has_route) {
        spawn_mission_events_near(&g_route_origin_x, &g_route_origin_y, 8, 14, 0);
        spawn_mission_events_near(&g_route_target_x, &g_route_target_y, 4, 4, -1);
        guest_fn_c34cc(0x0018080cu);
        draw_to_frame_a();
        if (found_stage)
            scatter_events_along_route(EF_MISSION_FLIGHT(mission, 0), route_stage);
        leave_scroll_mode_c39ac();
    } else if (has_alternate) {
        uint32_t code, height;
        int32_t count;

        mission = list_nth(ef_guest_address(&g_campaign_groups), S16ARG(alternate_mission));
        code = random_code_aa6c();
        height = random_height_a9fc();
        count = pick_count_a9a8();
        route = EF_MISSION(mission)->flights;
        g_last_route_event = (uint16_t)spawn_event_record_befb8(
            ef_guest_address(&g_campaign_groups), ef_guest_address(&g_campaign_groups.tail),
            ef_guest_address(&g_campaign_targets), ef_guest_address(&g_campaign_sides),
            EF_MISSION_ANTI_PLAYER_AA, code & 0xffu, DEFAULT_ROUTE_SIDE, EVENT_ROLE, EVENT_LOADOUT,
            S16ARG(count), S16ARG((int16_t)EF_MISSION_FLIGHT_AT(route)->start.x), S16ARG((int16_t)EF_MISSION_FLIGHT_AT(route)->start.y),
            S16ARG(height), S16ARG(g_last_route_event));
    }
}
