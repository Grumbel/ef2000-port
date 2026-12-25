/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Network packet 0x42: the leader of a flight chose another waypoint. */

#define DEFAULT_WAYPOINT_HEIGHT (-304.8) /* 1000 ft */

/* 0x55bf8. The packet holds the flight at +1, the waypoint at +3 and at +5
 * whether it is the next one. When it is, the autopilot takes over its height
 * only if the player has not changed the last one. */
void net_packet_42_55bf8(ef_addr32 data)
{
	const ef_packet_waypoint *packet = EF_PACKET(waypoint, data);
	int16_t unit = (int16_t)g_player_unit;
	int16_t flight;
	double height;

	if (lookup_filtered_indexed_object(unit) == 0)
		return;
	flight = g_watched_group;
	if (packet->flight != flight)
		return;
	EF_FLIGHT_GROUP(flight)->waypoint = (uint8_t)packet->waypoint;

	if (packet->next != 0) {
		double current = g_autopilot_waypoint_height;
		height = waypoint_height_84f60(unit, (uint8_t)(EF_FLIGHT_GROUP(flight)->waypoint - 1));
		if (!(height == current) && height != 0.0)
			return;
	}

	height = waypoint_height_84f60(unit, EF_FLIGHT_GROUP(flight)->waypoint);
	g_autopilot_waypoint_height = height == 0.0 ? DEFAULT_WAYPOINT_HEIGHT : height;
	if (g_autopilot_mode == 0)
		g_autopilot_height = g_autopilot_waypoint_height;
}
