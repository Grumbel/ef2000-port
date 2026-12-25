/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Event records placed on the campaign map. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Original 0xafbc: scatter `count` random probes around (x, y) with spread
 * w (x) and s (y); when the probed 3x3 neighbourhood of the read_buffer_byte
 * map is all ones, spawn a record through 0xbefb8. */
void scatter_probe_afbc(int16_t x, int16_t y, int16_t count, int16_t w, int16_t s)
{
	int32_t i = 0;
	int16_t px = x, py = y;
	int32_t xs, ys, cy, sum, nx;

	if (count <= 0)
		return;
	do {
		int32_t r = (int32_t)(uint16_t)step_generator_a45b3();
		int32_t rem = r % (int32_t)w;
		int32_t half = ((int32_t)w - ((int32_t)w >> 31)) >> 1;

		px = (int16_t)(px + (rem - half));
		r = (int32_t)(uint16_t)step_generator_a45b3();
		rem = r % (int32_t)s;
		half = ((int32_t)s - ((int32_t)s >> 31)) >> 1;
		py = (int16_t)(py + (rem - half));
		xs = px;
		if (xs > 0x18b)
			px = 0x18b;
		else if (xs < 5)
			px = 5;
		ys = py;
		if (ys > 0x18b)
			py = 0x18b;
		else if (ys < 5)
			py = 5;
		nx = px;
		cy = 0x190 - (int32_t)py;
		sum = 0;
		sum += read_buffer_byte((uint32_t)nx, (uint32_t)cy);
		sum += read_buffer_byte((uint32_t)nx, (uint32_t)(cy - 1));
		sum += read_buffer_byte((uint32_t)nx, (uint32_t)(cy + 1));
		sum += read_buffer_byte((uint32_t)(nx - 1), (uint32_t)cy);
		sum += read_buffer_byte((uint32_t)(nx - 1), (uint32_t)(cy - 1));
		sum += read_buffer_byte((uint32_t)(nx - 1), (uint32_t)(cy + 1));
		sum += read_buffer_byte((uint32_t)(nx + 1), (uint32_t)cy);
		sum += read_buffer_byte((uint32_t)(nx + 1), (uint32_t)(cy - 1));
		sum += read_buffer_byte((uint32_t)(nx + 1), (uint32_t)(cy + 1));
		if (sum == 9) {
			int32_t v = (int32_t)(int16_t)g_last_route_event;
			uint32_t rnd = guest_random_word();
			int32_t k = (int32_t)(uint16_t)rnd % 2 + 1;

			g_last_route_event = (uint16_t)spawn_event_record_befb8(
				ef_guest_address(&g_campaign_groups), ef_guest_address(&g_campaign_groups.tail),
				ef_guest_address(&g_campaign_targets), ef_guest_address(&g_campaign_sides),
				EF_MISSION_ANTI_PLAYER_SAS, 6u, 1u, 3u, 4u, (uint32_t)(int32_t)(int16_t)k,
				(uint32_t)nx, (uint32_t)(int32_t)py, 0u, (uint32_t)v);
		}
		i++;
	} while ((int16_t)i < count);
}

/* 0xbefb8, 1145 bytes. Add a mission against the player to the list HEAD/TAIL:
 * a flight of planes (ANTI_PLAYER_AA), a ground unit (ANTI_PLAYER_SA) or a
 * ship (ANTI_PLAYER_SAS); other mission types do nothing. It has one flight of
 * COUNT units of TYPE at the map cell (X, Y). A ground unit gets a single
 * waypoint, at the first free place (type 0xff) of the target area found
 * there in TARGETS; the others get a route at HEIGHT (0xb5d8c), and planes
 * also the stores for a target of kind LOADOUT (EF_LOAD_...). SIDES tells whether the side of
 * a ground unit is hostile. Returns NUMBER + 1. */
uint32_t spawn_event_record_befb8(uint32_t head, uint32_t tail, uint32_t targets, uint32_t sides,
	uint32_t mission_type, uint32_t type, uint32_t side, uint32_t role, uint32_t loadout,
	uint32_t count, uint32_t x_arg, uint32_t y_arg, uint32_t height, uint32_t number)
{
	uint8_t kind = (uint8_t)mission_type;
	int16_t px = (int16_t)x_arg;
	int16_t py = (int16_t)y_arg;
	uint32_t rec;
	ef_mission *mission;
	ef_mission_flight *flight;

	if (kind != EF_MISSION_ANTI_PLAYER_AA && kind != EF_MISSION_ANTI_PLAYER_SA
	    && kind != EF_MISSION_ANTI_PLAYER_SAS)
		return number + 1u;
	rec = guest_fn_cc6c0_x((uint32_t)sizeof(ef_mission), 0x0018ec88u);
	mission = EF_MISSION(rec);
	mission->kind = kind == EF_MISSION_ANTI_PLAYER_AA ? EF_MISSION_KIND_PLANE
		: kind == EF_MISSION_ANTI_PLAYER_SA ? EF_MISSION_KIND_GROUND : EF_MISSION_KIND_SHIP;
	mission->type = kind;
	mission->flight_count = 1u;
	mission->side = (uint8_t)side;
	mission->number = (int16_t)number;
	mission->status = 0u;
	mission->reserved_d = 0u;
	mission->base = kind == EF_MISSION_ANTI_PLAYER_AA ? 0 : -1;
	mission->flights = guest_fn_cc6c0_z((uint32_t)sizeof(ef_mission_flight), 0x0018eca0u, (uint32_t)mission->flight_count);
	fill_bytes_b3fb0(mission->flights, 0u, (uint32_t)sizeof(ef_mission_flight));
	flight = EF_MISSION_FLIGHT(rec, 0);
	flight->type = (uint8_t)type;
	flight->count = (uint8_t)count;
	flight->role = (uint8_t)role;
	flight->status = 0u;
	flight->pilots = 0u;
	flight->diversion = 0u;
	flight->unit_numbers = 0u;
	flight->area_name = 0u;
	flight->targets = 0u;
	flight->attack_route = 0u;
	if (kind == EF_MISSION_ANTI_PLAYER_SA) {
		ef_mission_waypoint *waypoint;
		uint32_t node;
		uint16_t searching = 1u;

		flight->speed = 0;
		flight->waypoint_count = 1;
		flight->last_waypoint = 0;
		flight->waypoints = guest_fn_cc6c0_z((uint32_t)sizeof(ef_mission_waypoint), 0x0018ed24u,
			(uint32_t)sizeof(ef_mission_waypoint));
		waypoint = EF_MISSION_WAYPOINT(flight, 0);
		waypoint->x = (uint32_t)(int32_t)px;
		waypoint->y = (uint32_t)(int32_t)py;
		node = find_node_by_pair(px, py, targets);
		if (node != 0u) {
			int16_t i = (int16_t)(EF_AREA(node)->part_count - 1);

			while (i >= 0 && searching != 0u) {
				ef_mission_target *entry = EF_AREA_PART(node, i);

				if (entry->kind == EF_TARGET_DEFENCE_SITE) {
					waypoint->offset_x = entry->x;
					waypoint->offset_y = entry->y;
					searching = 0u;
				}
				i--;
			}
		}
		if (searching != 0u) {
			waypoint->offset_x = 100;
			waypoint->offset_y = -100;
		}
		waypoint->height = 0;
		waypoint->slot = 0;
		waypoint->hour = (int16_t)g_campaign_hour;
		waypoint->minute = (int16_t)g_campaign_minute;
		waypoint->second = g_campaign_second;
		waypoint->speed = 0;
		waypoint->action = (uint16_t)side_has_enemy((uint8_t)side, sides) != 0u
			? EF_ACTION_SCAN_TO_FIRE : EF_ACTION_SCAN_TO_LOCK;
		flight->start.x = waypoint->x;
		flight->start.y = waypoint->y;
		flight->start.offset_x = waypoint->offset_x;
		flight->start.offset_y = waypoint->offset_y;
		guest_fn_bc570_x(rec, head, tail);
		return number + 1u;
	}
	if (kind == EF_MISSION_ANTI_PLAYER_AA)
		load_plane_pylons(ef_guest_address(flight->pylons), (uint32_t)flight->type, loadout);
	build_waypoint_route_b5d8c(rec, (int16_t)px, (int16_t)py, (int16_t)height);
	guest_fn_bc570_x(rec, head, tail);
	return number + 1u;
}

/* 0xa9a8, 67 bytes. Smaller of (table byte + 1) and (random % 3 + 2). */
int32_t pick_count_a9a8(void)
{
    int32_t limit = (int32_t)(half_word_9c960() & 0xffffu) % 3 + 2;
    int32_t entry = (int32_t)EF_U8(0x001264e7u + (uint32_t)g_combat_skill_level * 5u) + 1;

    return entry < limit ? entry : limit;
}

/* 0xab2c, 72 bytes. Random value in [a - b, a + b], clamped to 10..0x186. */
uint32_t random_clamped_ab2c(int16_t center, int16_t spread)
{
    int32_t modulus = (int32_t)spread * 2 + 1;
    int32_t random = (int32_t)(half_word_9c960() & 0xffffu);
    int32_t value = random % modulus + (int32_t)center - (int32_t)spread;

    if ((int16_t)value > 0x18f)
        return 0x186;
    if ((int16_t)value < 0)
        return 0xa;
    return (uint32_t)value;
}
