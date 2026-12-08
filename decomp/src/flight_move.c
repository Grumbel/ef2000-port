/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Moving an inactive (not simulated) flight along its waypoints. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define FEET_TO_METRES 2.4384 /* waypoint units (8 ft) to metres */

/* Flight record fields (0xca bytes per flight). */
#define FLIGHT_TYPE 0x19u      /* byte, aircraft type */
#define FLIGHT_STATE 0x1au     /* byte */
#define FLIGHT_ROLE 0x1bu      /* byte */
#define FLIGHT_TARGET 0x24u    /* int16 at the high half of +0x22 */
#define FLIGHT_TARGET_POS 0x27u /* three doubles */
#define FLIGHT_MEMBERS 0x50u   /* seven int16 */
#define FLIGHT_X 0x61u         /* double */
#define FLIGHT_Z 0x69u         /* double */
#define FLIGHT_ALTITUDE 0x71u  /* double */
#define FLIGHT_SPEED 0x79u     /* double */
#define FLIGHT_HEADING 0x81u   /* double */
#define FLIGHT_TIMED 0x89u     /* byte */
#define FLIGHT_WAYPOINTS 0x8au /* pointer to 25-byte waypoints */
#define FLIGHT_WAYPOINT 0x8eu  /* byte, current waypoint */
#define FLIGHT_FUEL 0x99u      /* double */

/* Aircraft type table, 0xe5 bytes per type: minimum, cruise and the
 * reduced escort speed. */
#define TYPE_MIN_SPEED(k) (0x00128589u + (uint32_t)(k) * 0xe5u)
#define TYPE_CRUISE_SPEED(k) (0x00128591u + (uint32_t)(k) * 0xe5u)
#define TYPE_SLOW_SPEED(k) (0x00128599u + (uint32_t)(k) * 0xe5u)

static void copy_f64(ef_addr32 to, ef_addr32 from)
{
	EF_U32(to) = EF_U32(from);
	EF_U32(to + 4u) = EF_U32(from + 4u);
}

static void set_f64_bits(ef_addr32 to, uint32_t high)
{
	EF_U32(to) = 0u;
	EF_U32(to + 4u) = high;
}

/* Escorts (role 2 within 7000, role 0xb within 14000 of their neighbour)
 * halve their speed when they lead, else fall back to the slow speed. */
static void escort_speed(int16_t index, ef_addr32 flight, double range)
{
	if (!(grid_neighbor_distance(index) > range))
		return;
	if (row_wins_over_neighbour_2bcb8((uint32_t)(int32_t)index) != 0u)
		EF_F64(flight + FLIGHT_SPEED) = EF_F64(flight + FLIGHT_SPEED) * 0.5;
	else
		copy_f64(flight + FLIGHT_SPEED, TYPE_SLOW_SPEED(EF_U8(flight + FLIGHT_TYPE)));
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
	ef_addr32 flight;
	ef_addr32 waypoint;
	double step;
	uint8_t role;

	if (index == 0xff)
		return;
	if (EF_U32(g_world_grid_base + (uint32_t)(int32_t)index * 0xcau + FLIGHT_WAYPOINTS) == 0u)
		guest_callptr2_x(EF_U32(0x00132a74u), 0x0018258cu /* "InactiveLogic() - Flight %d has no waypoint list" */,
		                 (uint32_t)(int32_t)index);
	flight = g_world_grid_base + (uint32_t)(int32_t)index * 0xcau;
	waypoint = EF_U32(flight + FLIGHT_WAYPOINTS) + (uint32_t)EF_U8(flight + FLIGHT_WAYPOINT) * 25u;
	goal[0] = (double)EF_S32(waypoint) * FEET_TO_METRES;
	goal[1] = (double)EF_S32(waypoint + 4u) * FEET_TO_METRES;
	copy_f64((ef_addr32)(uintptr_t)&goal[2], waypoint + 8u);
	if (EF_U8(flight + FLIGHT_STATE) == 12u)
		return;

	switch (EF_U8(flight + FLIGHT_STATE)) {
	case 1:
	case 5:
	case 6:
		EF_F64(flight + FLIGHT_HEADING) = atan2_b4620(goal[1] - EF_F64(flight + FLIGHT_Z),
		                                             goal[0] - EF_F64(flight + FLIGHT_X));
		break;
	case 2:
		set_record_state_2b0b4((uint32_t)(int32_t)index, 1u);
		break;
	case 3:
		if ((int16_t)EF_U16(flight + FLIGHT_TARGET) == 0xff) {
			set_record_state_2b0b4((uint32_t)(int32_t)index, 1u);
		} else {
			copy_f64((ef_addr32)(uintptr_t)&goal[0], flight + FLIGHT_TARGET_POS);
			copy_f64((ef_addr32)(uintptr_t)&goal[1], flight + FLIGHT_TARGET_POS + 8u);
			copy_f64((ef_addr32)(uintptr_t)&goal[2], flight + FLIGHT_TARGET_POS + 16u);
		}
		EF_F64(flight + FLIGHT_HEADING) = atan2_b4620(goal[1] - EF_F64(flight + FLIGHT_Z),
		                                             goal[0] - EF_F64(flight + FLIGHT_X));
		break;
	case 7:
	case 10: {
		int16_t i;

		for (i = 0; i < 7; ++i)
			assign_roster_slot_740e4((uint32_t)(int32_t)EF_S16(flight + FLIGHT_MEMBERS + (uint32_t)i * 2u), 0xffu,
			                         0xffu, 0u, 0xffu);
		if (EF_U8(flight + FLIGHT_ROLE) == 0x0du)
			set_grid_link_state(index, 3);
		else
			set_record_state_2b0b4((uint32_t)(int32_t)index, 1u);
		break;
	}
	case 9:
		set_record_state_2b0b4((uint32_t)(int32_t)index, 0x0cu);
		break;
	case 11:
		set_record_state_2b0b4((uint32_t)(int32_t)index, 7u);
		break;
	case 14:
		reset_page_record_2ce18((uint32_t)(int32_t)index);
		set_record_state_2b0b4((uint32_t)(int32_t)index, 1u);
		break;
	}

	switch (EF_U8(flight + FLIGHT_STATE)) {
	case 3:
		set_f64_bits(flight + FLIGHT_SPEED, 0x4074a000u); /* 330.0 */
		break;
	case 0:
	case 10:
	case 12:
		set_f64_bits(flight + FLIGHT_SPEED, 0u);
		break;
	default:
		if (EF_U8(flight + FLIGHT_TIMED) != 0u)
			EF_F64(flight + FLIGHT_SPEED) =
			    object_speed_from_clock(flight + FLIGHT_X, (ef_addr32)(uintptr_t)goal, waypoint + 0x10u);
		else
			copy_f64(flight + FLIGHT_SPEED, TYPE_CRUISE_SPEED(EF_U8(flight + FLIGHT_TYPE)));
		role = EF_U8(flight + FLIGHT_ROLE);
		if (role == 2u)
			escort_speed(index, flight, 7000.0);
		else if (role == 0x0bu)
			escort_speed(index, flight, 14000.0);
		if (!(EF_F64(flight + FLIGHT_SPEED) >= EF_F64(TYPE_MIN_SPEED(EF_U8(flight + FLIGHT_TYPE)))))
			copy_f64(flight + FLIGHT_SPEED, TYPE_MIN_SPEED(EF_U8(flight + FLIGHT_TYPE)));
		break;
	}
	if (0.0 > EF_F64(flight + FLIGHT_SPEED))
		set_f64_bits(flight + FLIGHT_SPEED, 0u);
	if (EF_F64(flight + FLIGHT_SPEED) > 500.0)
		set_f64_bits(flight + FLIGHT_SPEED, 0x407f4000u); /* 500.0 */

	EF_F64(flight + FLIGHT_FUEL) = EF_F64(flight + FLIGHT_FUEL) -
	                               record_term_2ccf0((uint32_t)(int32_t)index, EF_U8(flight + FLIGHT_TYPE), 0u, 0u,
	                                                 EF_F64(flight + FLIGHT_ALTITUDE),
	                                                 EF_F64(flight + FLIGHT_SPEED)) *
	                                   dt;
	step = dt * EF_F64(flight + FLIGHT_SPEED);
	if (!(distance_2d_b415c(flight + FLIGHT_X, (ef_addr32)(uintptr_t)goal) >= step)) {
		copy_f64(flight + FLIGHT_X, (ef_addr32)(uintptr_t)&goal[0]);
		copy_f64(flight + FLIGHT_Z, (ef_addr32)(uintptr_t)&goal[1]);
	} else {
		EF_F64(flight + FLIGHT_X) = EF_F64(flight + FLIGHT_SPEED) * dt * guest_fn_b45a2(EF_F64(flight + FLIGHT_HEADING)) +
		                            EF_F64(flight + FLIGHT_X);
		EF_F64(flight + FLIGHT_Z) = dt * EF_F64(flight + FLIGHT_SPEED) * guest_fn_b45ac(EF_F64(flight + FLIGHT_HEADING)) +
		                            EF_F64(flight + FLIGHT_Z);
	}
	copy_f64(flight + FLIGHT_ALTITUDE, (ef_addr32)(uintptr_t)&goal[2]);
	if (EF_F64(flight + FLIGHT_SPEED) > 50.0)
		run_owner_action_15af0((uint32_t)(int32_t)index, 0u);
}
