/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The player's keys and autopilot buttons for the next and the previous
 * waypoint. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

enum {
    NO_FLIGHT = 0xff
};

static const double DEFAULT_WAYPOINT_HEIGHT = -304.8; /* 1000 ft */

/* Only the leader of the flight chooses the waypoint. */
static int player_leads_flight(void)
{
    if (g_active_group == NO_FLIGHT)
        return 0;
    return EF_FLIGHT_MEMBER_IS(EF_FLIGHT_GROUP(g_active_group), 0, g_watched_unit);
}

/* 0x85a24. */
void next_player_waypoint(void)
{
    if (player_leads_flight())
        finish_waypoint_857bc(g_active_group);
}

/* 0x85a60. Go back to the previous waypoint, take the autopilot height from
 * it, and tell the other side in a linked game. */
void previous_player_waypoint(void)
{
    uint8_t waypoint;
    double height;

    if (!player_leads_flight())
        return;
    step_waypoint_back(g_active_group);
    waypoint = EF_FLIGHT_GROUP(g_active_group)->waypoint;
    height = waypoint_height_84f60(g_watched_unit, waypoint);
    g_autopilot_waypoint_height = height == 0.0 ? DEFAULT_WAYPOINT_HEIGHT : height;
    if (g_autopilot_mode == 0)
        g_autopilot_height = g_autopilot_waypoint_height;
    if (g_network_game)
        send_waypoint_packet_42((uint16_t)g_active_group,
            EF_FLIGHT_GROUP(g_active_group)->waypoint, 0);
}
