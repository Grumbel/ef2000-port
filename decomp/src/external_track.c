/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define NO_TRACK 0xff
#define REPORT_INTERVAL 0x226
#define TRACK_EVENT 0x3c
#define RANGE_SCALE 0x183561u /* 0.000539: world units to nautical miles */

static const ef_flight_group *tracked_flight(int16_t site)
{
	return EF_FLIGHT_GROUP(EF_GROUND_SITE(site)->intercepted_by);
}

/* Tell flight UNIT of ground site SITE that a flight of its side goes for: every
 * 550 ticks that flight reports bearing and range. When it no longer goes for
 * the site, the site is free again. */
void report_intercepted_site(int16_t unit, int16_t site)
{
	const ef_flight_group *flight = tracked_flight(site);
	int32_t countdown;
	int16_t bearing;
	int16_t range;

	if (EF_FLIGHT_GROUP(unit)->side != flight->side)
		return;
	if (flight->mode != EF_MODE_INTERCEPT || (uint16_t)flight->intercept_target != (uint16_t)site ||
	    flight->intercept_kind != EF_TARGET_SITE) {
		EF_GROUND_SITE(site)->intercepted_by = NO_TRACK;
		return;
	}

	countdown = g_track_report_countdown - (int32_t)g_simulation_tick_step;
	g_track_report_countdown = countdown;
	if (countdown >= 0)
		return;
	g_track_report_countdown = REPORT_INTERVAL;

	bearing = (int16_t)scale_to_angle_45fc4(bearing_to_site(ef_guest_address(flight->position), site));
	range = (int16_t)(int32_t)truncate_9d72c(distance_to_site(ef_guest_address(tracked_flight(site)->position), site)
	                                         * EF_F64(RANGE_SCALE));
	dispatch_unit_event_46254((uint32_t)(int32_t)EF_FLIGHT_GROUP(unit)->units[0],
	                          tracked_flight(site)->units[0], TRACK_EVENT,
	                          (uint32_t)(int32_t)bearing, (uint32_t)(int32_t)range, 0);
}
