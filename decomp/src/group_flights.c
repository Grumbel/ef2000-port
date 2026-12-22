/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Group record (0x49228's group list). */
#define GROUP_MISSION_TYPE 0x0au     /* byte */
#define GROUP_SIDE_KIND 0x0bu        /* byte */
#define GROUP_TAG 0x0eu              /* byte */
#define GROUP_MISSION 0x10u          /* word, mission number */
#define GROUP_FLIGHT_COUNT 0x12u     /* byte */
#define GROUP_FLIGHTS 0x13u          /* dword, FLIGHT_SIZE records */

/* Flight record. */
#define FLIGHT_SIZE 0x7cu
#define FLIGHT_KIND 0x00u            /* byte */
#define FLIGHT_AIRCRAFT 0x01u        /* byte, aircraft count */
#define FLIGHT_ROLE 0x02u            /* byte */
#define FLIGHT_GRID_X 0x0cu          /* word */
#define FLIGHT_GRID_Y 0x08u          /* word */
#define FLIGHT_GRID_Z 0x10u          /* word, or dword feet in mode 3 */
#define FLIGHT_FINE_Y 0x14u          /* word */
#define FLIGHT_FINE_X 0x16u          /* word */
#define FLIGHT_FINE_Z 0x18u          /* word */
#define FLIGHT_WAYPOINT_COUNT 0x1cu  /* word, byte for 0x2ab54 */
#define FLIGHT_EXTRA_UNITS 0x1eu     /* word */
#define FLIGHT_WAYPOINTS 0x20u       /* dword, WAYPOINT_SIZE records */
#define FLIGHT_START_ID 0x3fu        /* word */
#define FLIGHT_START_KIND 0x43u      /* word */
#define FLIGHT_ALTITUDE 0x4fu        /* word */
#define FLIGHT_TARGET 0x51u          /* dword, TARGET_SIZE records */
#define FLIGHT_LOADOUT 0x55u         /* 20 bytes */
#define FLIGHT_PARAM_A 0x69u         /* dword */
#define FLIGHT_PARAM_B 0x6eu         /* word */
#define FLIGHT_PARAM_C 0x70u         /* word */
#define FLIGHT_PARTNER 0x74u         /* dword */
#define FLIGHT_PARAM_D 0x78u         /* dword */

#define WAYPOINT_SIZE 0x19u
#define TARGET_SIZE 0x15u
#define TARGET_ENTRY_SIZE 6u
#define TARGET_ENTRIES 0x18u         /* in the allocated target block */

#define CONNECTION_MODE 0x125846u
#define LOAD_FROM_FILE 0x125847u
#define NETWORK_GAME 0x127da9u
#define NETWORK_PLAYERS 0x12583au
#define START_MISSION 0x125835u
#define START_FLIGHT 0x125837u
#define UNIT_TYPES 0x19bb58u
#define UNIT_TYPE_SIZE 0xcau
#define TARGET_ALLOCATIONS 0x127b2cu
#define TARGET_BLOCK_SIZE 0xbdu
#define NO_UNIT 0xff

#define FINE_TO_METRES 2.4384
#define FEET_TO_METRES_DOWN -30.48

/* Side class from the group's side kind outside connection mode 3. */
static uint8_t group_side_class(uint8_t kind)
{
	switch (kind) {
	case 0:
	case 6:
	case 7:
	case 8:
		return 1;
	case 1:
		return 0;
	default:
		return 2;
	}
}

/* Mission class from the group's mission type; 0xff for an unknown type. */
static uint8_t group_mission_class(uint8_t type)
{
	switch (type) {
	case 0: case 13: case 14: case 25:
		return 3;
	case 1:
		return EF_U8(CONNECTION_MODE) == 3 ? 0xd : 0;
	case 2: case 4: case 27:
		return 0;
	case 3:
		return 6;
	case 5: case 18: case 19:
		return 9;
	case 6: case 7: case 10: case 21:
		return 1;
	case 9: case 11: case 12:
		return 7;
	case 15:
		return 4;
	case 16:
		return 5;
	case 17:
		return 8;
	case 26:
		return 0xd;
	default:
		return 0xff;
	}
}

/* Loadout class from a loadout byte (1-based table index). */
static uint8_t loadout_class(uint8_t raw)
{
	static const uint8_t classes[32] = {
		2, 3, 4, 5, 0x11, 0x12, 0x13, 6, 7, 8, 9, 0x15, 0x14, 0x16, 0x17, 0xa,
		0xb, 0xc, 0xd, 0xe, 0xf, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0, 0x1d, 0x1e, 0x21, 0x22, 0x23
	};
	uint8_t index = (uint8_t)(raw - 1);

	return index < 32 ? classes[index] : 0;
}

/* Waypoint class from a waypoint action byte; 0xff keeps the previous class. */
static uint8_t waypoint_class(uint8_t action)
{
	switch (action) {
	case 2: return 6;
	case 3: return 4;
	case 5: return 7;
	case 6: return 2;
	case 7: return 3;
	case 8: return 5;
	case 11: return 8;
	case 13: return 0xff;
	default: return 1;
	}
}

/* World position of a flight: grid cell plus fine offset, with the height
   negated (mode 3 stores the height in feet). */
static void flight_position(ef_addr32 flight, double pos[3])
{
	double fine;

	fine = (double)EF_S16(flight + FLIGHT_FINE_X) * FINE_TO_METRES;
	pos[0] = word_to_scaled_b4230(EF_S16(flight + FLIGHT_GRID_X)) + fine;
	fine = (double)EF_S16(flight + FLIGHT_FINE_Y) * FINE_TO_METRES;
	pos[1] = word_to_scaled_b4230(EF_S16(flight + FLIGHT_GRID_Y)) + fine;
	if (EF_U8(CONNECTION_MODE) == 3)
		pos[2] = (double)(int32_t)EF_U32(flight + FLIGHT_GRID_Z) * FEET_TO_METRES_DOWN;
	else {
		fine = (double)EF_S16(flight + FLIGHT_FINE_Z) * FINE_TO_METRES;
		pos[2] = -(word_to_scaled_b4230(EF_S16(flight + FLIGHT_GRID_Z)) + fine);
	}
}

/* Allocate the flight's target block and copy the target points into it:
   the first target for every network player slot, else one target per
   aircraft. */
static ef_addr32 flight_alloc_targets(ef_addr32 group, uint8_t index, ef_addr32 flight)
{
	ef_addr32 block, target, entry;
	uint8_t i;

	++EF_U32(TARGET_ALLOCATIONS);
	block = guest_callptr_eax_ret_x(g_allocation_callback, TARGET_BLOCK_SIZE);
	if (block == 0)
		guest_callptr5_x(g_gui_error_hook, 0x184900u, (uint32_t)(int32_t)EF_S16(group + GROUP_MISSION),
			index, TARGET_BLOCK_SIZE, EF_U32(TARGET_ALLOCATIONS));
	if (EF_U32(group + GROUP_FLIGHTS) == 0)
		guest_callptr3_x(g_gui_error_hook, 0x184938u, (uint32_t)(int32_t)EF_S16(group + GROUP_MISSION), index);
	flight = EF_U32(group + GROUP_FLIGHTS) + (uint32_t)index * FLIGHT_SIZE;
	EF_U16(block) = EF_U16(flight + FLIGHT_START_KIND);
	EF_U32(block + 0xb5u) = 0x544486e0u;  /* 1.5707963268 */
	EF_U32(block + 0xb9u) = 0x3ff921fbu;
	EF_U16(block + 2u) = EF_U16(flight + FLIGHT_START_ID);
	EF_U8(block + 0xb4u) = 0xc;
	for (i = 0; i < EF_U8(flight + FLIGHT_AIRCRAFT); ++i) {
		entry = block + (uint32_t)i * TARGET_ENTRY_SIZE + TARGET_ENTRIES;
		target = EF_U32(flight + FLIGHT_TARGET);
		if (!(EF_U8(NETWORK_GAME) != 0 && i < EF_U8(NETWORK_PLAYERS) && EF_U8(CONNECTION_MODE) != 3))
			target += (uint32_t)i * TARGET_SIZE;
		EF_U16(entry) = EF_U16(target + 9u);
		EF_U16(entry + 2u) = EF_U16(target + 7u);
		EF_U16(entry + 4u) = (uint16_t)(-(int32_t)EF_U16(flight + FLIGHT_ALTITUDE) - EF_U16(target + 0xbu));
	}
	return block;
}

/* 0x4a210, 2020 bytes. Create the units of an own group's flights. Clears
   the group's grid marker, picks the side class (owner flag predicates in
   mode 3) and for every flight the mission class (0xd/0/3.. by group
   mission type, overridden by flight roles 0/1/5; an unknown type is
   reported and keeps the previous class), allocates and fills the target
   block, builds the 20-byte loadout class table and the start position,
   creates the unit with 0x2ab54, names the start flight's units, claims
   its slot, enters the waypoints (class kept for action 13), links a
   partner flight (0x4ae5c), adds the extra units and, when loading,
   restores the unit's saved state (0x2e184). */
void spawn_group_flights_4a210(ef_addr32 group, int16_t index_arg)
{
	double pos[3];
	double height_double;
	uint8_t loadout[20];
	uint16_t words[4];
	uint32_t position[2];
	ef_addr32 flight, waypoint, block;
	int16_t unit;
	int32_t height;
	uint8_t side_kind, side_class, mission_class = 0, waypoint_kind = 0;
	uint8_t flight_kind, start_kind, index, i, v;

	EF_U8(g_grid_adjacency_base + (int32_t)EF_S16(group + GROUP_MISSION) * 17) = 0;
	side_kind = EF_U8(group + GROUP_SIDE_KIND);
	if (EF_U8(CONNECTION_MODE) == 3) {
		if ((uint16_t)group_flag_negative_cc1ac(0, side_kind, 0x137980u) != 0)
			side_class = 0;
		else if (guest_fn_cc1ec_x(0, EF_U8(group + GROUP_SIDE_KIND), 0x137980u) != 0)
			side_class = 2;
		else
			side_class = 1;
	} else
		side_class = group_side_class(side_kind);

	for (index = 0; index < EF_U8(group + GROUP_FLIGHT_COUNT); ++index) {
		flight = EF_U32(group + GROUP_FLIGHTS) + (uint32_t)index * FLIGHT_SIZE;
		switch (EF_U8(flight + FLIGHT_ROLE)) {
		case 0:
			mission_class = 2;
			break;
		case 1:
			mission_class = 0xb;
			break;
		case 5:
			mission_class = 0xc;
			break;
		default:
			v = group_mission_class(EF_U8(group + GROUP_MISSION_TYPE));
			if (v != 0xff)
				mission_class = v;
			else
				guest_callptr3_x(g_gui_error_hook, 0x1848c0u, EF_U8(group + GROUP_MISSION_TYPE),
					(uint32_t)(int32_t)index_arg);
			break;
		}

		block = 0;
		if (EF_U32(flight + FLIGHT_TARGET) != 0)
			block = flight_alloc_targets(group, index, flight);
		flight = EF_U32(group + GROUP_FLIGHTS) + (uint32_t)index * FLIGHT_SIZE;
		flight_kind = EF_U8(flight + FLIGHT_KIND);
		for (i = 0; i < 20; ++i) {
			loadout[i] = loadout_class(EF_U8(flight + FLIGHT_LOADOUT + i));
			loadout[19] = 1;
		}
		start_kind = EF_U16(flight + FLIGHT_EXTRA_UNITS) == 0 ? 0xc : 1;
		flight_position(flight, pos);

		unit = (int16_t)create_unit_2ab54(EF_U8(flight + FLIGHT_AIRCRAFT), side_class, side_kind, flight_kind,
			start_kind, EF_U8(group + GROUP_TAG), mission_class, ef_guest_address(loadout), index, block,
			ef_guest_address(pos), (uint32_t)(int32_t)EF_S16(flight + FLIGHT_PARAM_B),
			(uint32_t)(int32_t)EF_S16(flight + FLIGHT_PARAM_C), EF_U8(flight + FLIGHT_WAYPOINT_COUNT),
			EF_U8(group + GROUP_SIDE_KIND), EF_U32(flight + FLIGHT_PARAM_A), EF_U32(flight + FLIGHT_PARAM_D));
		if (EF_U16(group + GROUP_MISSION) == EF_U16(START_MISSION) && index == EF_U8(START_FLIGHT))
			name_formation_units_8fcec(unit);
		claim_slot_82168(unit, EF_S16(group + GROUP_MISSION), 0);
		EF_U8(EF_U32(UNIT_TYPES) + (int32_t)unit * UNIT_TYPE_SIZE + 0x89u) = 0;
		if (unit != NO_UNIT) {
			for (i = 0; (int16_t)i < EF_S16(flight + FLIGHT_WAYPOINT_COUNT); ++i) {
				flight = EF_U32(group + GROUP_FLIGHTS) + (uint32_t)index * FLIGHT_SIZE;
				waypoint = EF_U32(flight + FLIGHT_WAYPOINTS) + (uint32_t)i * WAYPOINT_SIZE;
				words[0] = EF_U16(waypoint + 0x10u);
				words[1] = EF_U16(waypoint + 0x12u);
				words[2] = EF_U16(waypoint + 0x14u);
				words[3] = 0;
				position[0] = (EF_U32(waypoint + 4u) << 11) + (int32_t)EF_S16(waypoint + 0xau);
				position[1] = (int32_t)EF_S16(waypoint + 8u) + (EF_U32(waypoint) << 11);
				height = (int32_t)truncate_9d72c((double)EF_S16(waypoint + 0xcu) * FEET_TO_METRES_DOWN);
				v = waypoint_class(EF_U8(waypoint + 0x18u));
				if (v != 0xff)
					waypoint_kind = v;
				height_double = (double)height;
				fill_unit_entry_84ff0(unit, ef_guest_address(position),
					((uint32_t *)&height_double)[0], ((uint32_t *)&height_double)[1], i, waypoint_kind,
					ef_guest_address(words));
				flight = EF_U32(group + GROUP_FLIGHTS) + (uint32_t)index * FLIGHT_SIZE;
			}
		}
		EF_U8(EF_U32(UNIT_TYPES) + (int32_t)unit * UNIT_TYPE_SIZE + 0x8eu) = 0;
		flight = EF_U32(group + GROUP_FLIGHTS) + (uint32_t)index * FLIGHT_SIZE;
		if (EF_U32(flight + FLIGHT_PARTNER) != 0)
			build_flight_route_4ae5c(group, return_false_4b188(), index);
		for (i = 0; (int16_t)i < EF_S16(EF_U32(group + GROUP_FLIGHTS) + (uint32_t)index * FLIGHT_SIZE
		     + FLIGHT_EXTRA_UNITS); ++i)
			guest_fn_8516c_x(unit);
		if (EF_U8(LOAD_FROM_FILE) != 0)
			place_group_members_2e184(unit);
	}
}
