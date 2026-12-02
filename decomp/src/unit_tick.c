/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define UNIT(n) (EF_U32(0x19bb58u) + (uint32_t)(int32_t)(n) * 0xcau)
#define ACTIVE_UNIT 0x19bb5eu       /* word */
#define WATCHED_OBJECT 0x1f71cau    /* word */
#define LAST_DISTANCE 0x19bb50u     /* dword */
#define NO_UNIT 0xff

#define U_TIMER 0x3fu        /* byte, counts down to zero */
#define U_STATE 0x1au        /* byte: 1 airborne .. 12 waypoint hold */
#define U_MISSION 0x1bu      /* byte mission class */
#define U_ACTIVE 0x20u       /* byte */
#define U_LEADER 0x22u       /* word unit */
#define U_PARTNER 0x24u      /* word unit */
#define U_PARTNER_OK 0x26u   /* byte */
#define U_TARGET 0x27u       /* position */
#define U_SIDE 0x15u         /* word */
#define U_FLAG_4F 0x4fu      /* byte */
#define U_OBJECT 0x50u       /* word object id */
#define U_ENTRY 0x5fu        /* byte */
#define U_POS 0x61u          /* position */
#define U_WAYPOINTS 0x8au    /* dword, 25-byte waypoint records */
#define U_WAYPOINT 0x8eu     /* byte current waypoint */
#define U_SLOT_EVENT 0x90u   /* byte */
#define U_TRACK 0xb9u        /* word */
#define U_TRACK_KIND 0xbbu   /* byte */

/* Object word compare as the original does it: zero-extended unit word
   against the sign-extended watched object. */
static int is_watched_object(ef_addr32 unit)
{
	return EF_S16(WATCHED_OBJECT) >= 0 && EF_U16(unit + U_OBJECT) == EF_U16(WATCHED_OBJECT);
}

static void check_partner(int16_t n)
{
	ef_addr32 unit = UNIT(n), partner;
	int32_t link = EF_S16(unit + U_PARTNER);

	if (EF_U8(UNIT(link) + U_FLAG_4F) == 0) {
		EF_U16(unit + U_PARTNER) = NO_UNIT;
		return;
	}
	copy_grid_link_position(n);
	unit = UNIT(n);
	if (EF_U8(unit + U_PARTNER_OK) != 0)
		return;
	link = EF_S16(unit + U_PARTNER);
	partner = UNIT(link);
	if (EF_U8(partner + U_MISSION) != 5 || EF_U16(partner + U_SIDE) != EF_U16(unit + U_SIDE) || link == NO_UNIT)
		return;
	if (scaled_grid_distance_to_point(unit + U_POS, (int16_t)link) >= 15.0)
		return;
	unit = UNIT(n);
	partner = UNIT(link);
	if (EF_U16(unit + U_OBJECT) == NO_UNIT || EF_U16(partner + U_OBJECT) == NO_UNIT ||
		EF_U8(unit + U_ACTIVE) != 1 || EF_U8(partner + U_ACTIVE) != 1)
		return;
	dispatch_unit_event_46254((uint32_t)(int32_t)EF_S16(unit + U_OBJECT), EF_S16(partner + U_OBJECT), 0x41, 0, 0, 0);
}

void update_unit_2d488(int16_t n, double rate)
{
	ef_addr32 unit, leader;
	int32_t link;
	uint8_t state;

	if (n == NO_UNIT)
		return;
	unit = UNIT(n);
	if (EF_U8(unit + U_TIMER) != 0)
		EF_U8(unit + U_TIMER) = (uint8_t)(EF_U8(unit + U_TIMER) - 1);

	unit = UNIT(n);
	link = EF_S16(unit + U_LEADER);
	if (link != NO_UNIT) {
		leader = UNIT(link);
		if (EF_U8(leader + U_STATE) != 3 || EF_S16(leader + U_PARTNER) == NO_UNIT ||
			EF_U8(leader + U_PARTNER_OK) != 0)
			EF_U16(UNIT(n) + U_LEADER) = NO_UNIT;
	}

	unit = UNIT(n);
	switch (EF_U8(unit + U_STATE)) {
	case 1:
		if (is_watched_object(unit)) {
			ef_addr32 object = lookup_filtered_indexed_object(EF_S16(WATCHED_OBJECT));

			if (object != 0 && EF_S16(object + 0x28) == n) {
				int32_t distance = (int32_t)truncate_9d72c(entry_distance_80f4(UNIT(n) + U_POS,
					EF_U8(UNIT(n) + U_ENTRY)));

				EF_S32(LAST_DISTANCE) = distance;
				if (distance > 0x3000 && EF_U8(UNIT(n) + U_SLOT_EVENT) != 2)
					set_grid_slot_event(n, 2);
			}
		}
		check_row_target_85604((uint32_t)(int32_t)n, rate);
		break;
	case 3:
		if (!(distance_2d_b415c(unit + U_POS, unit + U_TARGET) >= 1500.0))
			set_grid_link_state(n, 1);
		break;
	case 11:
		if (EF_U8(unit + U_SLOT_EVENT) != 0)
			set_grid_slot_event(n, 0);
		check_row_target_85604((uint32_t)(int32_t)n, rate);
		break;
	case 12:
		if (EF_U8(EF_U32(unit + U_WAYPOINTS) + (uint32_t)EF_U8(unit + U_WAYPOINT) * 25u + 0x18u) != 1)
			break;
		if (grid_clock_reaches_reference(n))
			update_unit_90c0(n);
		return;
	default:
		check_row_target_85604((uint32_t)(int32_t)n, rate);
		break;
	}

	unit = UNIT(n);
	if (EF_U8(unit + U_ACTIVE) == 1 && n == EF_S16(ACTIVE_UNIT) && is_watched_object(unit))
		return;

	unit = UNIT(n);
	state = EF_U8(unit + U_STATE);
	switch (EF_U8(unit + U_MISSION)) {
	case 4:
		if (state == 1)
			update_tracked_pair_759c(n);
		break;
	case 8:
		if (state == 1)
			advance_follow_slot_3a148(n);
		break;
	case 6:
	case 7:
	case 9:
		unit = UNIT(n);
		if ((EF_U8(unit + U_STATE) == 3 || EF_U8(unit + U_STATE) == 1) && EF_S16(unit + U_TRACK) != NO_UNIT &&
			EF_U8(unit + U_TRACK_KIND) != 0xff)
			check_target_range_2d9a4((uint32_t)(int32_t)n);
		break;
	}

	unit = UNIT(n);
	state = EF_U8(unit + U_STATE);
	if (state == 3)
		check_partner(n);
	else if (state == 8 && EF_U16(unit + U_OBJECT) != NO_UNIT)
		dispatch_unit_event_46254((uint32_t)(int32_t)EF_S16(unit + U_OBJECT), 0x899, 0x52, 0, 0, 0);
}
