/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Choosing the targets of a flight: parts of its target area or the air
 * defence units there (0xbdeec). */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_structs/weapon_names.h"
#include "ef_structs/campaign_nodes.h"

#define ROLE_WILD_WEASEL     1u
#define ROLE_STRIKE_A        2u
#define ROLE_STRIKE_B        10u
#define ALLOC_FAILED_TEXT    0x0018ec70u

static int part_usable(const ef_mission_target *part)
{
	if ((uint16_t)record_is_strong(ef_guest_address(part)) == 0u)
		return 0;
	return part->kind != EF_TARGET_DEFENCE_SITE && part->kind != EF_TARGET_RESERVED_SITE && part->value != 0u;
}

/* Give each aircraft of FLIGHT a part of AREA, least used first: the first
 * usable part with fewer than THRESHOLD uses (raising THRESHOLD after each
 * pass), then parts that want the same weapons. Only the first one counts
 * as a use. Returns the kind of load for the first part. */
static uint8_t collect_parts(ef_addr32 area, ef_mission_flight *flight)
{
	ef_mission_target *part;
	int16_t index = 0, found, threshold = 1, j;
	uint8_t weapons = 0;

	flight->targets = guest_fn_cc6c0_x((uint32_t)flight->count * (uint32_t)sizeof(ef_mission_target), ALLOC_FAILED_TEXT);
	for (found = 0; found == 0;) {
		part = EF_AREA_PART(area, index);
		if (part_usable(part) && part->uses < threshold) {
			*EF_MISSION_TARGET(flight, 0) = *part;
			part->uses++;
			weapons = load_kind_for_target(EF_MISSION_TARGET(flight, 0)->kind);
			found = 1;
		}
		if (++index == EF_AREA(area)->part_count) {
			threshold++;
			index = 0;
		}
	}

	while (flight->count > found) {
		for (j = index; j < EF_AREA(area)->part_count && flight->count > found; j++) {
			part = EF_AREA_PART(area, j);
			if (part_usable(part) && load_kind_for_target(part->kind) == weapons && part->uses < threshold) {
				*EF_MISSION_TARGET(flight, found) = *part;
				found++;
			}
		}
		threshold++;
		index = 0;
	}
	return weapons;
}

/* Set the target of FLIGHT to the last air defence flight at AREA among the
 * missions, scanning the list again until as many as the flight has
 * aircraft were seen. */
static void find_air_defence(ef_addr32 area, ef_mission_flight *flight, ef_addr32 missions)
{
	ef_addr32 node;
	int16_t found = 0, i;

	while (flight->count > found) {
		for (node = EF_U32(missions); node != 0u && flight->count > found; node = EF_MISSION(node)->next) {
			const ef_mission *mission = EF_MISSION(node);

			for (i = 0; i < (int16_t)mission->flight_count; i++) {
				const ef_mission_flight *other = EF_MISSION_FLIGHT(node, i);

				if (other->start.x != EF_AREA(area)->position.x || other->start.y != EF_AREA(area)->position.y)
					continue;
				if ((uint16_t)pair_matches_cc7e8(mission->kind, other->type) == 0u &&
				    (uint16_t)pair_matches_cc81c(mission->kind, other->type) == 0u)
					continue;
				flight->target_family = mission->type;
				found++;
				flight->target_mission = mission->number;
				flight->target_flight = i;
			}
		}
	}
	flight->targets = 0;
	flight->attack_route = 0;
}

/* 0xbdeec, 780 bytes. Choose the targets of FLIGHT in the target area AREA
 * by its role: a strike (2 and 10) takes parts of the area and returns the
 * kind of load for the first one; a wild weasel (1) takes an air
 * defence flight among the MISSIONS and returns 6; other roles return
 * FALLBACK. Like the original, the searches do not end until enough
 * targets exist. */
uint8_t fill_matches_bdeec(ef_addr32 area, ef_addr32 flight, ef_addr32 missions, uint8_t fallback)
{
	ef_mission_flight *to = EF_MISSION_FLIGHT_AT(flight);

	if (to->role == ROLE_STRIKE_A || to->role == ROLE_STRIKE_B)
		return collect_parts(area, to);
	if (to->role == ROLE_WILD_WEASEL) {
		find_air_defence(area, to, missions);
		return EF_LOAD_ANTI_RADAR;
	}
	return fallback;
}
