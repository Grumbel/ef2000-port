/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Moving an inactive (not simulated) flight along its waypoints. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define FEET_TO_METRES 2.4384 /* waypoint units (8 ft) to metres */

/* Flight record fields (0xca bytes per flight). */

/* Aircraft type table, 0xe5 bytes per type: minimum, cruise and the
 * reduced escort speed. */
#define TYPE_MIN_SPEED(k) (0x00128589u + (uint32_t)(k) * 0xe5u)
#define TYPE_CRUISE_SPEED(k) (0x00128591u + (uint32_t)(k) * 0xe5u)
#define TYPE_SLOW_SPEED(k) (0x00128599u + (uint32_t)(k) * 0xe5u)

/* Escorts (role 2 within 7000, role 0xb within 14000 of their neighbour)
 * halve their speed when they lead, else fall back to the slow speed. */
static void escort_speed(int16_t index, ef_flight_group *flight, double range)
{
	if (!(grid_neighbor_distance(index) > range))
		return;
	if (row_wins_over_neighbour_2bcb8((uint32_t)(int32_t)index) != 0u)
		flight->speed = flight->speed * 0.5;
	else
		flight->speed = EF_F64(TYPE_SLOW_SPEED(flight->aircraft));
}

/* 0x2ced4, 1387 bytes, ret 8. Advance flight INDEX by DT seconds. The
 * current waypoint (x, z in 8 ft units, altitude) is the goal; the state
 * (+0x1a) first runs its transitions (0x2b0b4, 0x2ce18, 0x2b1f4, member
 * release 0x740e4) and, for states 1, 3, 5 and 6, turns the heading to the
 * goal (state 3 aims at its target's position when it has one). The speed
 * is 330 in state 3, 0 in states 0, 10 and 12, else the timed (0x6b5a8) or
 * cruise speed, adjusted for escorts and kept above the type minimum; it is
 * limited to 0..500. The flight burns fuel (0x2ccf0), reaches the goal or
 * moves along its heading, takes the goal altitude and, faster than 50,
 * becomes active (0x15af0). */
void move_flight_2ced4(int16_t index, double dt)
{
	double goal[3];
	ef_flight_group *flight;
	ef_addr32 waypoint;
	double step;
	uint8_t role;

	if (index == 0xff)
		return;
	if (EF_FLIGHT_GROUP(index)->waypoints == 0u)
		guest_callptr2_x(g_gui_error_hook, 0x0018258cu /* "InactiveLogic() - Flight %d has no waypoint list" */,
		                 (uint32_t)(int32_t)index);
	flight = EF_FLIGHT_GROUP(index);
	waypoint = flight->waypoints + (uint32_t)flight->waypoint * 25u;
	goal[0] = (double)EF_S32(waypoint) * FEET_TO_METRES;
	goal[1] = (double)EF_S32(waypoint + 4u) * FEET_TO_METRES;
	goal[2] = EF_F64(waypoint + 8u);
	if (flight->mode == EF_MODE_IN_HANGAR)
		return;

	switch (flight->mode) {
	case EF_MODE_CRUISE:
	case EF_MODE_STRIKE:
	case EF_MODE_ATTACK_SITE:
		flight->heading = atan2_b4620(goal[1] - flight->position[1],
		                                             goal[0] - flight->position[0]);
		break;
	case EF_MODE_DOGFIGHT:
		set_record_state_2b0b4((uint32_t)(int32_t)index, EF_MODE_CRUISE);
		break;
	case EF_MODE_INTERCEPT:
		if (flight->intercept_target == 0xff) {
			set_record_state_2b0b4((uint32_t)(int32_t)index, EF_MODE_CRUISE);
		} else {
			goal[0] = flight->intercept_position[0];
			goal[1] = flight->intercept_position[1];
			goal[2] = flight->intercept_position[2];
		}
		flight->heading = atan2_b4620(goal[1] - flight->position[1],
		                                             goal[0] - flight->position[0]);
		break;
	case EF_MODE_TAKE_OFF:
	case EF_MODE_WAIT_FOR_RUNWAY: {
		int16_t i;

		for (i = 0; i < 7; ++i)
			assign_roster_slot_740e4((uint32_t)(int32_t)flight->units[i], 0xffu,
			                         0xffu, 0u, 0xffu);
		if (flight->mission == EF_FLIGHT_MISSION_SCRAMBLE)
			set_grid_link_state(index, EF_MODE_INTERCEPT);
		else
			set_record_state_2b0b4((uint32_t)(int32_t)index, EF_MODE_CRUISE);
		break;
	}
	case EF_MODE_LAND:
		set_record_state_2b0b4((uint32_t)(int32_t)index, EF_MODE_IN_HANGAR);
		break;
	case EF_MODE_TAXI:
		set_record_state_2b0b4((uint32_t)(int32_t)index, EF_MODE_TAKE_OFF);
		break;
	case EF_MODE_REFUEL:
		reset_page_record_2ce18((uint32_t)(int32_t)index);
		set_record_state_2b0b4((uint32_t)(int32_t)index, EF_MODE_CRUISE);
		break;
	}

	switch (flight->mode) {
	case EF_MODE_INTERCEPT:
		flight->speed = 330.0;
		break;
	case EF_MODE_NONE:
	case EF_MODE_WAIT_FOR_RUNWAY:
	case EF_MODE_IN_HANGAR:
		flight->speed = 0.0;
		break;
	default:
		if (flight->keep_schedule != 0u)
			flight->speed =
			    object_speed_from_clock(ef_guest_address(flight->position), ef_guest_address(goal), waypoint + 0x10u);
		else
			flight->speed = EF_F64(TYPE_CRUISE_SPEED(flight->aircraft));
		role = flight->mission;
		if (role == EF_FLIGHT_MISSION_ESCORT)
			escort_speed(index, flight, 7000.0);
		else if (role == EF_FLIGHT_MISSION_WILD_WEASEL)
			escort_speed(index, flight, 14000.0);
		if (!(flight->speed >= EF_F64(TYPE_MIN_SPEED(flight->aircraft))))
			flight->speed = EF_F64(TYPE_MIN_SPEED(flight->aircraft));
		break;
	}
	if (0.0 > flight->speed)
		flight->speed = 0.0;
	if (flight->speed > 500.0)
		flight->speed = 500.0;

	flight->fuel = flight->fuel -
	                               record_term_2ccf0((uint32_t)(int32_t)index, flight->aircraft,
	                                                 flight->position[2],
	                                                 flight->speed) *
	                                   dt;
	step = dt * flight->speed;
	if (!(distance_2d_b415c(ef_guest_address(flight->position), ef_guest_address(goal)) >= step)) {
		flight->position[0] = goal[0];
		flight->position[1] = goal[1];
	} else {
		flight->position[0] = flight->speed * dt * cos_b45a2(flight->heading) +
		                            flight->position[0];
		flight->position[1] = dt * flight->speed * sin_b45ac(flight->heading) +
		                            flight->position[1];
	}
	flight->position[2] = goal[2];
	if (flight->speed > 50.0)
		run_owner_action_15af0((uint32_t)(int32_t)index, 0u);
}
