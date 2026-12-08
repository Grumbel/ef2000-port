/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Tracking an active (simulated) flight from its member aircraft. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define FEET_TO_METRES 2.4384 /* waypoint units (8 ft) to metres */
#define SELECTED_FLIGHT 0x0019bb5eu /* word */

/* Flight record fields (0xca bytes per flight). */
#define FLIGHT_ACTIVE 0x20u    /* byte */
#define FLIGHT_STATE 0x1au     /* byte */
#define FLIGHT_ROLE 0x1bu      /* byte */
#define FLIGHT_TARGET 0x24u    /* int16 at the high half of +0x22 */
#define FLIGHT_TIMER 0x48u     /* byte */
#define FLIGHT_COUNT 0x4fu     /* byte, live members */
#define FLIGHT_MEMBERS 0x50u   /* six int16, 0xff = none */
#define FLIGHT_SLOT_TABLE 0x5fu /* byte */
#define FLIGHT_SLOT_INDEX 0x60u /* byte */
#define FLIGHT_POSITION 0x61u  /* three doubles */
#define FLIGHT_SPEED 0x79u     /* double */
#define FLIGHT_HEADING 0x81u   /* double */
#define FLIGHT_WAYPOINTS 0x8au /* pointer to 25-byte waypoints */
#define FLIGHT_WAYPOINT 0x8eu  /* byte, current waypoint */
#define FLIGHT_SLOT_EVENT 0x90u /* byte */
#define FLIGHT_ESCORT 0xb9u    /* int16 at the high half of +0xb7 */
#define FLIGHT_ESCORTED 0xbbu  /* byte */

/* Object record fields. */
#define OBJECT_POSITION 0x49u /* three doubles */
#define OBJECT_HEADING 0x61u  /* double */
#define OBJECT_SPEED 0x91u    /* double */
#define OBJECT_LANDED 0x18du  /* byte, nonzero when down */

static void copy_f64(ef_addr32 to, ef_addr32 from)
{
	EF_U32(to) = EF_U32(from);
	EF_U32(to + 4u) = EF_U32(from + 4u);
}

/* The object of member I of FLIGHT, 0 when the slot is empty. */
static ef_addr32 member_object(ef_addr32 flight, int16_t i)
{
	if (EF_U16(flight + FLIGHT_MEMBERS + (uint32_t)(int32_t)i * 2u) == 0xffu)
		return 0u;
	return lookup_filtered_indexed_object(EF_S16(flight + FLIGHT_MEMBERS + (uint32_t)(int32_t)i * 2u));
}

/* State 9: a flight whose members have all landed (+0x18d set) and
 * left their slots (0x7dec) is done (0x2b0b4 state 12, event 0x899 for the
 * lead). */
static void check_flight_done(int16_t index, ef_addr32 flight)
{
	ef_addr32 object;
	uint8_t busy = 0u;
	int16_t i;

	for (i = 0; i < 6; ++i) {
		object = member_object(flight, i);
		if (object == 0u)
			continue;
		if (EF_U8(object + OBJECT_LANDED) == 0u ||
		    (uint8_t)apply_slot_7dec(EF_S16(flight + FLIGHT_MEMBERS + (uint32_t)(int32_t)i * 2u),
		                             EF_U8(flight + FLIGHT_SLOT_TABLE), EF_U8(flight + FLIGHT_SLOT_INDEX)) != 0u)
			busy = 1u;
	}
	if (busy != 0u)
		return;
	set_record_state_2b0b4((uint32_t)(int32_t)index, 0x0cu);
	if (EF_U16(flight + FLIGHT_MEMBERS) != 0xffu)
		dispatch_unit_event_46254((uint32_t)(int32_t)EF_S16(flight + FLIGHT_MEMBERS), 0x899, 0x5fu, 0u, 0u, 0u);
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
	ef_addr32 flight;
	ef_addr32 waypoint;
	ef_addr32 object;
	int16_t i;

	if (index == 0xff)
		return;
	flight = g_world_grid_base + (uint32_t)(int32_t)index * 0xcau;
	if (EF_U8(flight + FLIGHT_ACTIVE) == 0u || EF_U8(flight + FLIGHT_STATE) == 12u)
		return;
	waypoint = EF_U32(flight + FLIGHT_WAYPOINTS) + (uint32_t)EF_U8(flight + FLIGHT_WAYPOINT) * 25u;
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

	EF_U8(flight + FLIGHT_COUNT) = (uint8_t)(int32_t)truncate_9d72c(count);
	scale = 1.0 / count;
	sum[0] *= scale;
	sum[1] *= scale;
	sum[2] *= scale;
	speed *= scale;
	EF_F64(flight + FLIGHT_POSITION) = sum[0];
	EF_F64(flight + FLIGHT_POSITION + 8u) = sum[1];
	EF_F64(flight + FLIGHT_POSITION + 16u) = sum[2];
	EF_F64(flight + FLIGHT_SPEED) = speed;
	object = member_object(flight, 0);
	if (object != 0u) {
		copy_f64(flight + FLIGHT_POSITION, object + OBJECT_POSITION);
		copy_f64(flight + FLIGHT_POSITION + 8u, object + OBJECT_POSITION + 8u);
		copy_f64(flight + FLIGHT_POSITION + 16u, object + OBJECT_POSITION + 16u);
		copy_f64(flight + FLIGHT_SPEED, object + OBJECT_SPEED);
		copy_f64(flight + FLIGHT_HEADING, object + OBJECT_HEADING);
	}
	(void)distance_2d_b415c((ef_addr32)(uintptr_t)sum, (ef_addr32)(uintptr_t)goal);

	switch (EF_U8(flight + FLIGHT_STATE)) {
	case 3:
		if ((int16_t)EF_U16(flight + FLIGHT_TARGET) == 0xff)
			set_grid_link_state(index, 1);
		break;
	case 5:
	case 6:
		if (grid_has_object_mode(index, 2u) != 0u)
			set_record_state_2b0b4((uint32_t)(int32_t)index, 2u);
		break;
	case 7:
		if (EF_U8(flight + FLIGHT_SLOT_EVENT) != 1u)
			set_grid_slot_event(index, 1u);
		if (grid_has_active_link(index) != 0u)
			break;
		if (EF_U8(flight + FLIGHT_ROLE) == 0x0du)
			set_grid_link_state(index, 3);
		else
			set_record_state_2b0b4((uint32_t)(int32_t)index, 1u);
		break;
	case 9:
		check_flight_done(index, flight);
		break;
	}

	if (EF_U16(SELECTED_FLIGHT) == (uint16_t)index) {
		flight = g_world_grid_base + (uint32_t)(int32_t)EF_S16(SELECTED_FLIGHT) * 0xcau;
		if (EF_S16(0x001f71cau) >= 0 && EF_U16(flight + FLIGHT_MEMBERS) == EF_U16(0x001f71cau))
			return;
	}
	flight = g_world_grid_base + (uint32_t)(int32_t)index * 0xcau;
	switch (EF_U8(flight + FLIGHT_STATE)) {
	case 2:
		if (owner_check_fails_2c6dc(index) == 0u)
			break;
		if (EF_U16(SELECTED_FLIGHT) == (uint16_t)index) {
			set_grid_link_state(index, 1);
			break;
		}
		if ((int16_t)EF_U16(flight + FLIGHT_ESCORT) != 0xff &&
		    count_live_38674(EF_S16(flight + FLIGHT_ESCORT)) != 0) {
			EF_U8(flight + FLIGHT_ESCORTED) = 1u;
			set_grid_link_state(index, 6);
			break;
		}
		waypoint = EF_U32(flight + FLIGHT_WAYPOINTS) + (uint32_t)EF_U8(flight + FLIGHT_WAYPOINT) * 25u;
		set_grid_link_state(index, EF_U8(waypoint + 0x18u) == 5u ? 5 : 1);
		break;
	case 4:
		if (--EF_U8(flight + FLIGHT_TIMER) == 0u)
			set_grid_link_state(index, 1);
		break;
	case 14:
		if (grid_has_object_mode(index, 0x0eu) == 0u && grid_has_object_mode(index, 0x0fu) == 0u &&
		    grid_has_object_mode(index, 0x10u) == 0u)
			set_record_state_2b0b4((uint32_t)(int32_t)index, 1u);
		break;
	}
}
