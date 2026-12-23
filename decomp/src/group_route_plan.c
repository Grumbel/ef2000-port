/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/*
 * Builds the waypoint list of a flight sent from a home position to a
 * target: out to the target, through a jittered midpoint, back home and
 * out to the target again.
 */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* target fields */
#define TARGET_KIND      0x0b   /* byte */
#define TARGET_X         0x11
#define TARGET_Y         0x15
#define TARGET_OFFSET_X  0x1d
#define TARGET_OFFSET_Y  0x1f

#define WP(flight, n)    EF_MISSION_WAYPOINT(flight, n)

#define MIDPOINT_MIN     0x19
#define MIDPOINT_MAX     0x176
#define DEFAULT_SPEED    0x1c2

static int32_t random_below_30(void)
{
	return (int32_t)(uint16_t)step_generator_a45b3() % 30;
}

/* Places waypoint n halfway between home and target, shifted by a random
 * amount (x 20..49 down, y 0..29 up).  Only for target kinds 0..5; the
 * original switches on the kind with two identical case groups. */
static void jitter_midpoint(ef_mission_flight *flight, int n, ef_addr32 target,
		int32_t home_x, int32_t home_y)
{
	int32_t mid;

	if (EF_U8(target + TARGET_KIND) > 5)
		return;
	mid = (home_x + EF_S32(target + TARGET_X)) / 2;
	WP(flight, n)->x = mid - (random_below_30() + 20);
	mid = (home_y + EF_S32(target + TARGET_Y)) / 2;
	WP(flight, n)->y = random_below_30() + mid;
}

static int32_t clamp_midpoint(int32_t value)
{
	if (value > MIDPOINT_MAX)
		return MIDPOINT_MAX;
	if (value < MIDPOINT_MIN)
		return MIDPOINT_MIN;
	return value;
}

static int is_strike_flight(ef_mission_flight *flight)
{
	uint8_t type = flight->role;

	return type == 2 || type == 0xa;
}

static int16_t cruise_height(ef_mission_flight *flight)
{
	return flight->role == 3 ? 0xfa : 5;
}

/* Clears the leg words of waypoint n and sets its speed and action. */
static void finish_waypoint(ef_mission_flight *flight, int n, uint8_t action)
{
	WP(flight, n)->hour = 0;
	WP(flight, n)->minute = 0;
	WP(flight, n)->second = 0;
	WP(flight, n)->slot = 0;
	WP(flight, n)->speed = DEFAULT_SPEED;
	WP(flight, n)->action = action;
}

static void copy_target_position(ef_mission_flight *flight, int n, ef_addr32 target)
{
	WP(flight, n)->x = EF_U32(target + TARGET_X);
	WP(flight, n)->y = EF_U32(target + TARGET_Y);
	WP(flight, n)->offset_x = EF_S16(target + TARGET_OFFSET_X);
	WP(flight, n)->offset_y = EF_S16(target + TARGET_OFFSET_Y);
}

static void set_home(ef_mission_flight *flight, int n, int32_t home_x, int32_t home_y,
		uint16_t offset_x, uint16_t offset_y)
{
	WP(flight, n)->x = home_x;
	WP(flight, n)->y = home_y;
	WP(flight, n)->offset_x = (int16_t)offset_x;
	WP(flight, n)->offset_y = (int16_t)offset_y;
}

void plan_group_route_b914c(ef_addr32 target, int32_t home_x, int32_t home_y,
		uint16_t home_offset_x, uint16_t home_offset_y, ef_addr32 group,
		int16_t first_entry, uint8_t escorted, ef_addr32 slot_head)
{
	ef_mission_flight *flight = EF_MISSION_FLIGHT_AT(group);
	int midpoint;

	/* 0: the target */
	copy_target_position(flight, 0, target);
	WP(flight, 0)->height = 0;
	WP(flight, 0)->hour = 0;
	WP(flight, 0)->minute = 0;
	WP(flight, 0)->second = 0;
	WP(flight, 0)->action = EF_ACTION_TAKE_OFF;
	WP(flight, 0)->slot = (int16_t)find_free_entry(first_entry, target);

	if (escorted != 0) {
		/* 1: an escort slot, 2: the midpoint kept on the map */
		fill_group_slot_b513c(group, 1, target, slot_head);
		midpoint = 2;
		jitter_midpoint(flight, midpoint, target, home_x, home_y);
		WP(flight, 2)->x = clamp_midpoint(WP(flight, 2)->x);
		WP(flight, 2)->y = clamp_midpoint(WP(flight, 2)->y);
	} else {
		midpoint = 1;
		jitter_midpoint(flight, midpoint, target, home_x, home_y);
	}

	/* midpoint, home, target */
	WP(flight, midpoint)->offset_x = 0;
	WP(flight, midpoint)->offset_y = 0;
	finish_waypoint(flight, midpoint, is_strike_flight(flight) ? EF_ACTION_INGRESS : EF_ACTION_NONE);
	set_home(flight, midpoint + 1, home_x, home_y, home_offset_x, home_offset_y);
	WP(flight, midpoint)->height = cruise_height(flight);
	WP(flight, midpoint + 1)->height = cruise_height(flight);
	finish_waypoint(flight, midpoint + 1, is_strike_flight(flight) ? EF_ACTION_STRIKE_TARGET : EF_ACTION_NONE);
	copy_target_position(flight, midpoint + 2, target);
	WP(flight, midpoint + 2)->height = 0;
	finish_waypoint(flight, midpoint + 2, EF_ACTION_LANDING);

	flight->last_waypoint = 0;
	flight->speed = 0;
	flight->waypoint_count = escorted != 0 ? escorted + 4 : 4;
}
