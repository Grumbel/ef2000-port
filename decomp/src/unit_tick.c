/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define NO_UNIT 0xff

/* Object word compare as the original does it: zero-extended unit word
   against the sign-extended watched object. */
static int is_watched_object(const ef_flight_group *unit)
{
	return g_watched_unit >= 0 && (uint16_t)unit->units[0] == (uint16_t)g_watched_unit;
}

static void check_partner(int16_t n)
{
	ef_flight_group *unit = EF_FLIGHT_GROUP(n);
	const ef_flight_group *partner;
	int32_t link = unit->intercept_target;

	if (EF_FLIGHT_GROUP(link)->count == 0) {
		unit->intercept_target = NO_UNIT;
		return;
	}
	copy_grid_link_position(n);
	unit = EF_FLIGHT_GROUP(n);
	if (unit->intercept_kind != EF_TARGET_FLIGHT)
		return;
	link = unit->intercept_target;
	partner = EF_FLIGHT_GROUP(link);
	if (partner->mission != EF_FLIGHT_MISSION_TANKER || (uint16_t)partner->side != (uint16_t)unit->side || link == NO_UNIT)
		return;
	if (scaled_grid_distance_to_point(ef_guest_address(unit->position), (int16_t)link) >= 15.0)
		return;
	unit = EF_FLIGHT_GROUP(n);
	partner = EF_FLIGHT_GROUP(link);
	if ((uint16_t)unit->units[0] == NO_UNIT || (uint16_t)partner->units[0] == NO_UNIT ||
		unit->active != 1 || partner->active != 1)
		return;
	dispatch_unit_event_46254((uint32_t)(int32_t)unit->units[0], partner->units[0], 0x41, 0, 0, 0);
}

void update_unit_2d488(int16_t n, double rate)
{
	ef_flight_group *unit;
	ef_flight_group *leader;
	int32_t link;
	uint8_t state;

	if (n == NO_UNIT)
		return;
	unit = EF_FLIGHT_GROUP(n);
	if (unit->under_attack != 0)
		unit->under_attack = (uint8_t)(unit->under_attack - 1);

	unit = EF_FLIGHT_GROUP(n);
	link = unit->intercepted_by;
	if (link != NO_UNIT) {
		leader = EF_FLIGHT_GROUP(link);
		if (leader->mode != EF_MODE_INTERCEPT || leader->intercept_target == NO_UNIT ||
			leader->intercept_kind != EF_TARGET_FLIGHT)
			EF_FLIGHT_GROUP(n)->intercepted_by = NO_UNIT;
	}

	unit = EF_FLIGHT_GROUP(n);
	switch (unit->mode) {
	case EF_MODE_CRUISE:
		if (is_watched_object(unit)) {
			ef_addr32 object = lookup_filtered_indexed_object(g_watched_unit);

			if (object != 0 && EF_S16(object + 0x28) == n) {
				int32_t distance = (int32_t)truncate_9d72c(entry_distance_80f4(ef_guest_address(EF_FLIGHT_GROUP(n)->position),
					EF_FLIGHT_GROUP(n)->base));

				g_unit_last_distance = distance;
				if (distance > 0x3000 && EF_FLIGHT_GROUP(n)->departure != 2)
					set_grid_slot_event(n, 2);
			}
		}
		check_row_target_85604((uint32_t)(int32_t)n, rate);
		break;
	case EF_MODE_INTERCEPT:
		if (!(distance_2d_b415c(ef_guest_address(unit->position), ef_guest_address(unit->intercept_position)) >= 1500.0))
			set_grid_link_state(n, EF_MODE_CRUISE);
		break;
	case EF_MODE_TAXI:
		if (unit->departure != 0)
			set_grid_slot_event(n, 0);
		check_row_target_85604((uint32_t)(int32_t)n, rate);
		break;
	case EF_MODE_IN_HANGAR:
		if (EF_U8(unit->waypoints + (uint32_t)unit->waypoint * 25u + 0x18u) != 1)
			break;
		if (waypoint_time_reached(n))
			update_unit_90c0(n);
		return;
	default:
		check_row_target_85604((uint32_t)(int32_t)n, rate);
		break;
	}

	unit = EF_FLIGHT_GROUP(n);
	if (unit->active == 1 && n == g_active_group && is_watched_object(unit))
		return;

	unit = EF_FLIGHT_GROUP(n);
	state = unit->mode;
	switch (unit->mission) {
	case EF_FLIGHT_MISSION_AWACS:
		if (state == EF_MODE_CRUISE)
			update_tracked_pair_759c(n);
		break;
	case EF_FLIGHT_MISSION_JSTARS:
		if (state == EF_MODE_CRUISE)
			advance_follow_slot_3a148(n);
		break;
	case EF_FLIGHT_MISSION_CLOSE_SUPPORT:
	case EF_FLIGHT_MISSION_BATTLEFIELD:
	case EF_FLIGHT_MISSION_HUNT_SUPPORT:
		unit = EF_FLIGHT_GROUP(n);
		if ((unit->mode == EF_MODE_INTERCEPT || unit->mode == EF_MODE_CRUISE) && unit->target != NO_UNIT &&
			unit->target_kind != EF_TARGET_NONE)
			check_target_range_2d9a4((uint32_t)(int32_t)n);
		break;
	}

	unit = EF_FLIGHT_GROUP(n);
	state = unit->mode;
	if (state == EF_MODE_INTERCEPT)
		check_partner(n);
	else if (state == EF_MODE_WAIT_TO_LAND && (uint16_t)unit->units[0] != NO_UNIT)
		dispatch_unit_event_46254((uint32_t)(int32_t)unit->units[0], 0x899, 0x52, 0, 0, 0);
}
