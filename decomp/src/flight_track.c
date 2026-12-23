/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Tracking an active (simulated) flight from its member aircraft. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define FEET_TO_METRES 2.4384 /* waypoint units (8 ft) to metres */

/* Flight record fields (0xca bytes per flight). */

/* Object record fields. */
#define OBJECT_POSITION 0x49u /* three doubles */
#define OBJECT_HEADING 0x61u  /* double */
#define OBJECT_SPEED 0x91u    /* double */
#define OBJECT_LANDED 0x18du  /* byte, nonzero when down */

/* The object of member I of FLIGHT, 0 when the slot is empty. */
static ef_addr32 member_object(const ef_flight_group *flight, int16_t i)
{
	if ((uint16_t)flight->units[i] == 0xffu)
		return 0u;
	return lookup_filtered_indexed_object(flight->units[i]);
}

/* State 9: a flight whose members have all landed (+0x18d set) and
 * left their slots (0x7dec) is done (0x2b0b4 state 12, event 0x899 for the
 * lead). */
static void check_flight_done(int16_t index, const ef_flight_group *flight)
{
	ef_addr32 object;
	uint8_t busy = 0u;
	int16_t i;

	for (i = 0; i < 6; ++i) {
		object = member_object(flight, i);
		if (object == 0u)
			continue;
		if (EF_U8(object + OBJECT_LANDED) == 0u ||
		    (uint8_t)apply_slot_7dec(flight->units[i],
		                             flight->base, flight->runway) != 0u)
			busy = 1u;
	}
	if (busy != 0u)
		return;
	set_record_state_2b0b4((uint32_t)(int32_t)index, EF_MODE_IN_HANGAR);
	if ((uint16_t)flight->units[0] != 0xffu)
		dispatch_unit_event_46254((uint32_t)(int32_t)flight->units[0], 0x899, 0x5fu, 0u, 0u, 0u);
}

/* 0x2c778, 1398 bytes. Update the active flight INDEX (+0x20) from its
 * members: the average position and speed of the live members (their
 * count goes to +0x4f), or the lead's position, speed and heading when the
 * lead lives. The state (+0x1a) then advances: 3 drops out without a
 * target, 5 and 6 go to state 2 on an object in mode 2, 7 raises the slot
 * event and, without an active link, ends (link state 3 for role 0xd),
 * 9 ends once every member is down. Unless the player's flight is
 * selected, state 2 picks the next link state (6 for a live escort, 5 at a
 * waypoint of kind 5, else 1) when the owner check (0x2c6dc) fails, state 4
 * counts its timer down to link state 1 and state 14 returns to state 1
 * without objects in modes 14..16. */
void track_flight_2c778(int16_t index)
{
	double sum[3];
	double goal[3];
	double speed = 0.0;
	double count = 0.0;
	double scale;
	ef_flight_group *flight;
	ef_addr32 waypoint;
	ef_addr32 object;
	int16_t i;

	if (index == 0xff)
		return;
	flight = EF_FLIGHT_GROUP(index);
	if (flight->active == 0u || flight->mode == EF_MODE_IN_HANGAR)
		return;
	waypoint = flight->waypoints + (uint32_t)flight->waypoint * 25u;
	goal[0] = (double)EF_S32(waypoint) * FEET_TO_METRES;
	goal[1] = (double)EF_S32(waypoint + 4u) * FEET_TO_METRES;
	goal[2] = 0.0;
	sum[0] = 0.0;
	sum[1] = 0.0;
	sum[2] = 0.0;
	for (i = 0; i < 6; ++i) {
		object = member_object(flight, i);
		if (object == 0u)
			continue;
		sum[0] += EF_F64(object + OBJECT_POSITION);
		sum[1] += EF_F64(object + OBJECT_POSITION + 8u);
		sum[2] += EF_F64(object + OBJECT_POSITION + 16u);
		speed += EF_F64(object + OBJECT_SPEED);
		count = 1.0 + count;
	}
	if (count == 0.0)
		return;

	flight->count = (uint8_t)(int32_t)truncate_9d72c(count);
	scale = 1.0 / count;
	sum[0] *= scale;
	sum[1] *= scale;
	sum[2] *= scale;
	speed *= scale;
	flight->position[0] = sum[0];
	flight->position[1] = sum[1];
	flight->position[2] = sum[2];
	flight->speed = speed;
	object = member_object(flight, 0);
	if (object != 0u) {
		flight->position[0] = EF_F64(object + OBJECT_POSITION);
		flight->position[1] = EF_F64(object + OBJECT_POSITION + 8u);
		flight->position[2] = EF_F64(object + OBJECT_POSITION + 16u);
		flight->speed = EF_F64(object + OBJECT_SPEED);
		flight->heading = EF_F64(object + OBJECT_HEADING);
	}
	(void)distance_2d_b415c(ef_guest_address(sum), ef_guest_address(goal));

	switch (flight->mode) {
	case EF_MODE_INTERCEPT:
		if (flight->intercept_target == 0xff)
			set_grid_link_state(index, EF_MODE_CRUISE);
		break;
	case EF_MODE_STRIKE:
	case EF_MODE_ATTACK_SITE:
		if (grid_has_object_mode(index, 2u) != 0u)
			set_record_state_2b0b4((uint32_t)(int32_t)index, EF_MODE_DOGFIGHT);
		break;
	case EF_MODE_TAKE_OFF:
		if (flight->departure != 1u)
			set_grid_slot_event(index, 1u);
		if (grid_has_active_link(index) != 0u)
			break;
		if (flight->mission == EF_FLIGHT_MISSION_SCRAMBLE)
			set_grid_link_state(index, EF_MODE_INTERCEPT);
		else
			set_record_state_2b0b4((uint32_t)(int32_t)index, EF_MODE_CRUISE);
		break;
	case EF_MODE_LAND:
		check_flight_done(index, flight);
		break;
	}

	if ((uint16_t)g_active_group == (uint16_t)index) {
		flight = EF_FLIGHT_GROUP(g_active_group);
		if (g_watched_unit >= 0 && (uint16_t)flight->units[0] == (uint16_t)g_watched_unit)
			return;
	}
	flight = EF_FLIGHT_GROUP(index);
	switch (flight->mode) {
	case EF_MODE_DOGFIGHT:
		if (owner_check_fails_2c6dc(index) == 0u)
			break;
		if ((uint16_t)g_active_group == (uint16_t)index) {
			set_grid_link_state(index, EF_MODE_CRUISE);
			break;
		}
		if (flight->target != 0xff &&
		    count_live_38674(flight->target) != 0) {
			flight->target_kind = EF_TARGET_SITE;
			set_grid_link_state(index, EF_MODE_ATTACK_SITE);
			break;
		}
		waypoint = flight->waypoints + (uint32_t)flight->waypoint * 25u;
		set_grid_link_state(index, EF_U8(waypoint + 0x18u) == 5u ? 5 : 1);
		break;
	case EF_MODE_SEARCH:
		if (--flight->search_timer == 0u)
			set_grid_link_state(index, EF_MODE_CRUISE);
		break;
	case EF_MODE_REFUEL:
		if (grid_has_object_mode(index, 0x0eu) == 0u && grid_has_object_mode(index, 0x0fu) == 0u &&
		    grid_has_object_mode(index, 0x10u) == 0u)
			set_record_state_2b0b4((uint32_t)(int32_t)index, EF_MODE_CRUISE);
		break;
	}
}
