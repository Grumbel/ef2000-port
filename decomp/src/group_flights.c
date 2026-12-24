/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Group record (0x49228's group list). */

#define TARGET_ENTRY_SIZE 6u
#define TARGET_ENTRIES 0x18u         /* in the allocated target block */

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
	case EF_MISSION_NONE:
	case EF_MISSION_LAND_SUPPLY:
	case EF_MISSION_SEA_SUPPLY:
	case EF_MISSION_FERRY:
		return 3;
	case EF_MISSION_INTC:
		return g_frontend_connection_mode == 3 ? 0xd : 0;
	case EF_MISSION_CAP:
	case EF_MISSION_RESCAP:
	case EF_MISSION_ANTI_PLAYER_AA:
		return 0;
	case EF_MISSION_CAS:
		return 6;
	case EF_MISSION_AWACS_KILL:
	case EF_MISSION_JSTARS_KILL:
	case EF_MISSION_REFUELLER_KILL:
		return 9;
	case EF_MISSION_AF_KILL:
	case EF_MISSION_SEAD:
	case EF_MISSION_INTERD:
	case EF_MISSION_CAPTURE_BASE:
		return 1;
	case EF_MISSION_NCONV_KILL:
	case EF_MISSION_ANTI_ARMOUR:
	case EF_MISSION_BATTLEFIELD_AIR_INTERD:
		return 7;
	case EF_MISSION_AWACS_PATROL:
		return 4;
	case EF_MISSION_REFUELLER_PATROL:
		return 5;
	case EF_MISSION_JSTARS_PATROL:
		return 8;
	case EF_MISSION_SCRAMBLE:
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
	case EF_ACTION_LANDING: return 6;
	case EF_ACTION_INGRESS: return 4;
	case EF_ACTION_REFUEL: return 7;
	case EF_ACTION_PATROL: return 2;
	case EF_ACTION_PATROL_LOOP: return 3;
	case EF_ACTION_STRIKE_TARGET: return 5;
	case EF_ACTION_LOAD: return 8;
	case EF_ACTION_STANDBY: return 0xff;
	default: return 1;
	}
}

/* World position of a flight: grid cell plus fine offset, with the height
   negated (mode 3 stores the height in feet). */
static void flight_position(const ef_mission_flight *flight, double pos[3])
{
	double fine;

	fine = (double)flight->start.offset_y * FINE_TO_METRES;
	pos[0] = word_to_scaled_b4230((int16_t)flight->start.y) + fine;
	fine = (double)flight->start.offset_x * FINE_TO_METRES;
	pos[1] = word_to_scaled_b4230((int16_t)flight->start.x) + fine;
	if (g_frontend_connection_mode == 3)
		pos[2] = (double)(int32_t)flight->start.height * FEET_TO_METRES_DOWN;
	else {
		fine = (double)flight->start.offset_height * FINE_TO_METRES;
		pos[2] = -(word_to_scaled_b4230((int16_t)flight->start.height) + fine);
	}
}

/* Allocate the flight's target block and copy the target points into it:
   the first target for every network player slot, else one target per
   aircraft. */
static ef_addr32 flight_alloc_targets(ef_addr32 group, uint8_t index)
{
	const ef_mission_flight *flight;
	const ef_mission_target *target;
	ef_addr32 block, entry;
	uint8_t i;

	++g_target_allocations;
	block = guest_callptr_eax_ret_x(g_allocation_callback, TARGET_BLOCK_SIZE);
	if (block == 0)
		guest_callptr5_x(g_gui_error_hook, 0x184900u, (uint32_t)(int32_t)EF_MISSION(group)->number,
			index, TARGET_BLOCK_SIZE, g_target_allocations);
	if (EF_MISSION(group)->flights == 0)
		guest_callptr3_x(g_gui_error_hook, 0x184938u, (uint32_t)(int32_t)EF_MISSION(group)->number, index);
	flight = EF_MISSION_FLIGHT(group, index);
	EF_U16(block) = (uint16_t)flight->area.y;
	EF_U32(block + 0xb5u) = 0x544486e0u;  /* 1.5707963268 */
	EF_U32(block + 0xb9u) = 0x3ff921fbu;
	EF_U16(block + 2u) = (uint16_t)flight->area.x;
	EF_U8(block + 0xb4u) = 0xc;
	for (i = 0; i < flight->count; ++i) {
		entry = block + (uint32_t)i * TARGET_ENTRY_SIZE + TARGET_ENTRIES;
		target = EF_MISSION_TARGET(flight, 0);
		if (!(g_network_game != 0 && i < g_network_player_count && g_frontend_connection_mode != 3))
			target += i;
		EF_U16(entry) = (uint16_t)target->y;
		EF_U16(entry + 2u) = (uint16_t)target->x;
		EF_U16(entry + 4u) = (uint16_t)(-(int32_t)(uint16_t)flight->area.offset_height - (uint16_t)target->height);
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
	const ef_mission_flight *flight;
	const ef_mission_waypoint *waypoint;
	ef_addr32 block;
	int16_t unit;
	int32_t height;
	uint8_t side_kind, side_class, mission_class = 0, waypoint_kind = 0;
	uint8_t flight_kind, start_kind, index, i, v;

	EF_U8(g_mission_groups + (int32_t)EF_MISSION(group)->number * 17) = 0;
	side_kind = EF_MISSION(group)->side;
	if (g_frontend_connection_mode == 3) {
		if ((uint16_t)side_is_hostile(0, side_kind, ef_guest_address(&g_campaign_sides)) != 0)
			side_class = 0;
		else if (guest_fn_cc1ec_x(0, EF_MISSION(group)->side, ef_guest_address(&g_campaign_sides)) != 0)
			side_class = 2;
		else
			side_class = 1;
	} else
		side_class = group_side_class(side_kind);

	for (index = 0; index < EF_MISSION(group)->flight_count; ++index) {
		flight = EF_MISSION_FLIGHT(group, index);
		switch (flight->role) {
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
			v = group_mission_class(EF_MISSION(group)->type);
			if (v != 0xff)
				mission_class = v;
			else
				guest_callptr3_x(g_gui_error_hook, 0x1848c0u, EF_MISSION(group)->type,
					(uint32_t)(int32_t)index_arg);
			break;
		}

		block = 0;
		if (flight->targets != 0)
			block = flight_alloc_targets(group, index);
		flight = EF_MISSION_FLIGHT(group, index);
		flight_kind = flight->type;
		for (i = 0; i < 20; ++i) {
			loadout[i] = loadout_class(flight->pylons[i]);
			loadout[19] = 1;
		}
		start_kind = flight->last_waypoint == 0 ? 0xc : 1;
		flight_position(flight, pos);

		unit = (int16_t)create_unit_2ab54(flight->count, side_class, side_kind, flight_kind,
			start_kind, (uint8_t)EF_MISSION(group)->base, mission_class, ef_guest_address(loadout), index, block,
			ef_guest_address(pos), (uint32_t)(int32_t)flight->target_mission,
			(uint32_t)(int32_t)flight->target_flight, (uint8_t)flight->waypoint_count,
			EF_MISSION(group)->side, flight->pilots, flight->unit_numbers);
		if ((uint16_t)EF_MISSION(group)->number == (uint16_t)g_player_mission_group && index == g_player_mission_flight)
			name_formation_units_8fcec(unit);
		join_mission_group(unit, EF_MISSION(group)->number, 0);
		EF_FLIGHT_GROUP(unit)->keep_schedule = 0;
		if (unit != NO_UNIT) {
			for (i = 0; (int16_t)i < flight->waypoint_count; ++i) {
				flight = EF_MISSION_FLIGHT(group, index);
				waypoint = EF_MISSION_WAYPOINT(flight, i);
				words[0] = (uint16_t)waypoint->hour;
				words[1] = (uint16_t)waypoint->minute;
				words[2] = (uint16_t)waypoint->second;
				words[3] = 0;
				position[0] = (waypoint->y << 11) + (int32_t)waypoint->offset_y;
				position[1] = (int32_t)waypoint->offset_x + (waypoint->x << 11);
				height = (int32_t)truncate_9d72c((double)waypoint->height * FEET_TO_METRES_DOWN);
				v = waypoint_class(waypoint->action);
				if (v != 0xff)
					waypoint_kind = v;
				height_double = (double)height;
				fill_unit_entry_84ff0(unit, ef_guest_address(position),
					((uint32_t *)&height_double)[0], ((uint32_t *)&height_double)[1], i, waypoint_kind,
					ef_guest_address(words));
				flight = EF_MISSION_FLIGHT(group, index);
			}
		}
		EF_FLIGHT_GROUP(unit)->waypoint = 0;
		flight = EF_MISSION_FLIGHT(group, index);
		if (flight->attack_route != 0)
			build_flight_route_4ae5c(group, return_false_4b188(), index);
		for (i = 0; (int16_t)i < EF_MISSION_FLIGHT(group, index)->last_waypoint; ++i)
			guest_fn_8516c_x(unit);
		if (g_flight_world_active != 0)
			place_group_members_2e184(unit);
	}
}
