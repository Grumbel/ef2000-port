/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"
#include "ef_mem.h"

enum {
    NO_FLIGHT = 0xff,
    WAYPOINT_TARGET = 5
};

#define DEFAULT_WAYPOINT_HEIGHT (-304.8) /* 1000 ft */

#ifdef __WATCOMC__
static uint16_t compare_doubles(double a, const double *b);
#pragma aux compare_doubles = "fcomp qword ptr [eax]" "fnstsw ax" \
    parm [8087] [eax] value [ax] modify exact [eax]
#endif

/* The original's x87 test also takes unordered values for equal. */
static int is_autopilot_waypoint_height(double height)
{
#ifdef __WATCOMC__
    return (compare_doubles(height, &g_autopilot_waypoint_height) & 0x4000u) != 0;
#else
    return !(height < g_autopilot_waypoint_height ||
             height > g_autopilot_waypoint_height);
#endif
}

/* Take the autopilot's height from the new waypoint, unless the player has
 * changed it since the last one. Tell the other side in a linked game. */
static void take_waypoint_height(void)
{
    uint8_t waypoint;
    double height;

    if (g_network_game != 0) {
        int16_t flight = g_active_group;
        send_waypoint_packet_42((uint16_t)flight, EF_FLIGHT_GROUP(flight)->waypoint, 1);
    }
    waypoint = EF_FLIGHT_GROUP(g_active_group)->waypoint;
    height = waypoint_height_84f60(g_watched_unit, (uint8_t)(waypoint - 1));
    if (!is_autopilot_waypoint_height(height) && height != 0.0)
        return;

    waypoint = EF_FLIGHT_GROUP(g_active_group)->waypoint;
    height = waypoint_height_84f60(g_watched_unit, waypoint);
    g_autopilot_waypoint_height = height == 0.0 ? DEFAULT_WAYPOINT_HEIGHT : height;
    if (g_autopilot_mode == 0)
        g_autopilot_height = g_autopilot_waypoint_height;
}

/* 0x8516c, 489 bytes. Send a flight to its next waypoint, if there is one.
 * On the way to a target it keeps to the schedule when the waypoint it
 * leaves has a time. */
void advance_waypoint_8516c(int16_t index)
{
    ef_flight_group *flight = EF_FLIGHT_GROUP(index);
    unsigned previous = flight->waypoint;
    const ef_waypoint *waypoints;

    if ((int)previous >= (int)flight->waypoint_count - 1)
        return;

    ++flight->waypoint;
    if (index == NO_FLIGHT)
        return;

    if (index == g_active_group)
        take_waypoint_height();

    flight = EF_FLIGHT_GROUP(index);
    waypoints = ef_guest_memory_ptr(flight->waypoints);
    if (waypoints[previous + 1].kind != WAYPOINT_TARGET) {
        flight->keep_schedule = 0;
    } else {
        uint8_t has_time = waypoint_has_time(ef_guest_address(waypoints[previous].time));
        EF_FLIGHT_GROUP(index)->keep_schedule = has_time != 0;
    }
}

/* 0x173a4, 30 bytes. As 0x85400 but with a full 32-bit row index. */
void go_to_last_waypoint_wide(int32_t cell)
{
    ef_flight_group *flight = EF_FLIGHT_GROUP(cell);
    flight->waypoint = (uint8_t)(flight->waypoint_count - 1u);
}
