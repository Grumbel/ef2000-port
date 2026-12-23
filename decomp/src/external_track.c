/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define NODE_STRIDE 0x45
#define NO_TRACK 0xff
#define REPORT_INTERVAL 0x226
#define TRACK_EVENT 0x3c
#define RANGE_SCALE 0x183561u /* 0.000539: world units to nautical miles */

static const ef_flight_group *tracked_flight(int16_t node)
{
	return EF_FLIGHT_GROUP(EF_U8(g_ground_sites + (int32_t)node * NODE_STRIDE + 1));
}

/* Keep external node `node`'s track on a flight of flight `unit`'s side: drop
   the track when that flight no longer intercepts this node; otherwise every 550 ticks report its bearing and range. */
void update_external_track_3a000(int16_t unit, int16_t node)
{
	const ef_flight_group *flight = tracked_flight(node);
	int32_t countdown;
	int16_t bearing;
	int16_t range;

	if (EF_FLIGHT_GROUP(unit)->side != flight->side)
		return;
	if (flight->mode != EF_MODE_INTERCEPT || (uint16_t)flight->intercept_target != (uint16_t)node ||
	    flight->intercept_kind != EF_TARGET_SITE) {
		EF_U8(g_ground_sites + (int32_t)node * NODE_STRIDE + 1) = NO_TRACK;
		return;
	}

	countdown = g_track_report_countdown - (int32_t)g_simulation_tick_step;
	g_track_report_countdown = countdown;
	if (countdown >= 0)
		return;
	g_track_report_countdown = REPORT_INTERVAL;

	bearing = (int16_t)scale_to_angle_45fc4(report_point_offset_37c0c(ef_guest_address(flight->position), node));
	range = (int16_t)(int32_t)truncate_9d72c(scaled_pair_distance_37bc8(ef_guest_address(tracked_flight(node)->position), node)
	                                         * EF_F64(RANGE_SCALE));
	dispatch_unit_event_46254((uint32_t)(int32_t)EF_FLIGHT_GROUP(unit)->units[0],
	                          tracked_flight(node)->units[0], TRACK_EVENT,
	                          (uint32_t)(int32_t)bearing, (uint32_t)(int32_t)range, 0);
}
