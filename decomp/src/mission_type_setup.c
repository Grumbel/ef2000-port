/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Type-specific setup of a newly created mission (called last by the two
 * mission constructors in mission_create.c). The mission type byte picks
 * the route or slot builder; most types then fill the remaining slots from
 * the nearest candidates (0xb686c). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define MISSION_KIND   0x0au  /* byte, 1..25 */
#define OWNER_GROUP    0x0bu  /* byte of the owner record */

/* 0xb47e4  size 0x1b5  Run the setup of MISSION's type; returns 1, or 0
 * for an unknown type. The arguments are passed through to the builders
 * as the two constructors supply them. */
uint32_t setup_mission_type_b47e4(ef_addr32 mission, uint32_t escort, uint32_t value,
		ef_addr32 weights, ef_addr32 anchor, ef_addr32 owner, uint32_t area,
		uint32_t target, uint32_t kind, uint32_t mask, ef_addr32 head)
{
	int32_t kind16 = (int16_t)kind;
	ef_addr32 slots = owner;

	switch (EF_U8(mission + MISSION_KIND)) {
	case 1:
		init_sub_records_b4fb4(mission, owner);
		break;
	case 2:
		build_cap_route_b5fe8(mission, owner, kind16);
		break;
	case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11:
	case 18: case 19:
		build_mission_route_slots_b8510(mission, escort, owner, target, kind16, value, head);
		break;
	case 13:
		return 1;
	case 14:
		build_slot_records_b97a4(mission, owner, area, (uint32_t)kind16, value);
		return 1;
	case 15: case 16: case 17:
		build_awacs_routes_b69e4(mission, owner,
			(uint16_t)find_paired_node_b49b4(weights, anchor, EF_U8(owner + OWNER_GROUP), mask), 0);
		break;
	case 21:
		build_random_route_slots_b7d4c(mission, owner, target, (int16_t)kind16, value);
		break;
	case 23:
		build_path_slot_records_b9aa4(mission, owner, area, (uint32_t)kind16, value);
		return 1;
	case 25:
		build_ferry_route_slots_b80ac(mission, owner, target, (int16_t)kind16, value, weights, head);
		slots = find_node_by_record_b(weights, target);
		break;
	default:
		return 0;
	}
	fill_slots_from_nearest_b686c(mission, slots, weights, mask);
	return 1;
}
