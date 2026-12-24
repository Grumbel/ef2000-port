/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* MakeGroup(): a ground site and its units placed in formation. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define UNKNOWN_FTYPE_TEXT 0x00183344u /* "MakeGroup() - Unknown ftype in formation %d %d" */

/* Placement in a formation. */
#define FTYPE_ABSOLUTE 0u /* from the position of the site */
#define FTYPE_TRAILING 1u /* from the unit in front, at its height */

/* The 0x44-byte turrets of a unit; the names in ef_scene_child cover few of the
 * fields. */
#define PART_SIZE 0x44u

static void zero16(ef_addr32 a)
{
	EF_U16(a) = 0;
}

static void zero32(ef_addr32 a)
{
	EF_U32(a) = 0;
}

#define PART(obj, k) ((obj)->turrets + (uint32_t)(k) * PART_SIZE)

/* Set up the turrets and launchers of OBJ from its type. */
static void init_parts(const ef_scene_node *obj, uint8_t type)
{
	uint8_t k;
	uint32_t src;

	for (k = 0; k < EF_GROUND_UNIT_TYPE(type)->turret_count; k++) {
		src = ef_guest_address(&EF_GROUND_UNIT_TYPE(type)->turrets[k]);
		EF_U8(PART(obj, k) + 0x19u) = EF_U8(src);
		EF_U16(PART(obj, k) + 0x1cu) = EF_U16(src + 0x01u);
		EF_U16(PART(obj, k) + 0x42u) = 0xffu;
		zero32(PART(obj, k) + 0x00u);
		zero32(PART(obj, k) + 0x04u);
		zero32(PART(obj, k) + 0x08u);
		zero16(PART(obj, k) + 0x0cu);
		zero16(PART(obj, k) + 0x0eu);
		zero16(PART(obj, k) + 0x10u);
		EF_U16(PART(obj, k) + 0x22u) = EF_U16(src + 0x03u);
		EF_U16(PART(obj, k) + 0x24u) = EF_U16(src + 0x05u);
		EF_U8(PART(obj, k) + 0x1bu) = EF_U8(src + 0x09u);
		EF_U16(PART(obj, k) + 0x26u) = EF_U16(src + 0x07u);
		EF_U32(PART(obj, k) + 0x28u) = EF_U32(src + 0x0au);
		EF_U32(PART(obj, k) + 0x2cu) = EF_U32(src + 0x0eu);
		EF_U32(PART(obj, k) + 0x30u) = EF_U32(src + 0x12u);
		zero16(PART(obj, k) + 0x34u);
		zero16(PART(obj, k) + 0x36u);
		zero16(PART(obj, k) + 0x38u);
		zero32(PART(obj, k) + 0x12u);
		EF_U8(PART(obj, k) + 0x16u) &= 0xfeu;
		EF_U8(PART(obj, k) + 0x1au) = 0;
		EF_U8(PART(obj, k) + 0x18u) = 0;
		zero32(PART(obj, k) + 0x1eu);
		EF_U32(PART(obj, k) + 0x3au) = EF_U32(src + 0x16u);
		EF_U32(PART(obj, k) + 0x3eu) = EF_U32(src + 0x1au);
	}
}

/* 0x37498, 1180 bytes (ret 0x24). MakeGroup(): make a ground site at Y, HEIGHT, X
 * (scene units) that drives ROUTE. Its COUNT units, ten at most, are placed in
 * FORMATION, each HEIGHT_STEP of the type higher than the one before. CAMPAIGN_UNITS
 * has the numbers of the units in the campaign, or is zero. Returns the number
 * of the site. */
uint32_t make_ground_site(int32_t y, int32_t height, int32_t x, uint32_t heading, int32_t route, uint32_t formation,
                          uint32_t side, uint32_t campaign_side, uint32_t count, uint32_t type,
                          uint32_t campaign_units, uint32_t flight, int32_t mission)
{
	int32_t m[9];
	uint32_t index;
	ef_ground_site *site;
	ef_scene_node *unit;
	const ef_scene_node *previous;
	const ef_scene_formation_slot *slot;
	ef_addr32 node;
	int32_t dy;
	int32_t dx;
	int16_t i;

	index = take_ground_site();
	site = EF_GROUND_SITE((int16_t)index);
	if (ef_guest_address(site) == 0u)
		return index;
	site->active = 1;
	site->route = (int16_t)route;
	site->waypoint = next_site_waypoint((int16_t)route, 0);
	site->side = (int16_t)side;
	site->campaign_side = (int16_t)campaign_side;
	site->made_mission = (int16_t)mission;
	site->made_flight = (int16_t)flight;
	site->unknown_3c = 0;
	site->owner = 0;
	site->formation = (uint8_t)formation;
	site->start_count = (int16_t)count;
	site->type = (uint8_t)type;
	site->intercepted_by = 0xffu;
	site->position_y = y >> 8;
	site->known = 1;
	site->position_height = height >> 8;
	site->in_scene = 1;
	site->position_x = x >> 8;
	site->heading = (uint16_t)heading;
	site->flight = (int16_t)flight;
	set_identity_matrix(ef_guest_address(m));
	update_scene_angle_first(ef_guest_address(m), (uint16_t)-heading);

	previous = 0;
	for (i = 0; i < EF_SITE_UNITS; i++) {
		if ((int16_t)count <= i) {
			site->units[i] = 0;
			continue;
		}
		site->units[i] = (int16_t)create_effect_record_8ff48();
		node = lookup_scene_node(site->units[i]);
		if (node == 0u)
			continue;
		unit = EF_SCENE_NODE(node);
		if (g_flight_world_active != 0u)
			unit->shape = (int16_t)load_page(EF_GROUND_UNIT_TYPE((uint8_t)type)->name);
		slot = &g_scene_formation_slots[(int16_t)formation][i];
		unit->site = (int16_t)index;
		unit->attacker = 0;
		dy = (slot->offset[1] * m[3] + m[0] * slot->offset[0] + m[6] * slot->offset[2]) >> 7;
		dx = (m[8] * slot->offset[2] + (slot->offset[1] * m[5] + slot->offset[0] * m[2])) >> 7;
		height += EF_GROUND_UNIT_TYPE((uint8_t)type)->height_step;
		if (slot->placement == FTYPE_ABSOLUTE || (slot->placement == FTYPE_TRAILING && previous == 0)) {
			unit->position[1] = height;
			unit->position[0] = y + dy;
			unit->position[2] = x + dx;
		} else if (slot->placement == FTYPE_TRAILING) {
			unit->position[0] = previous->position[0] + dy;
			unit->position[1] = previous->position[1];
			unit->position[2] = previous->position[2] + dx;
		} else {
			guest_callptr3_x(g_gui_error_hook, UNKNOWN_FTYPE_TEXT, (uint32_t)(int32_t)(int16_t)formation,
			                 (uint32_t)(int32_t)i);
		}
		unit->heading = (uint16_t)heading;
		unit->site_record = ef_guest_address(site);
		unit->type = (uint8_t)type;
		unit->place = (uint8_t)i;
		unit->side = (int16_t)side;
		unit->pitch = 0;
		unit->roll = 0;
		unit->speed = 0;
		unit->turn = 0;
		unit->hits = 0;
		zero32(ef_guest_address(unit->unknown_28));
		unit->event_state = 0;
		unit->fired = 0;
		zero16(ef_guest_address(&unit->unknown_40[0]));
		zero16(ef_guest_address(&unit->unknown_40[2]));
		zero16(ef_guest_address(&unit->unknown_40[4]));
		unit->flags &= 0xfcu;
		zero16(ef_guest_address(&unit->unknown_40[6]));
		unit->turrets = alloc_zero_68_8ff20(EF_GROUND_UNIT_TYPE((uint8_t)type)->turret_count);
		init_parts(unit, (uint8_t)type);
		if (campaign_units != 0u)
			unit->campaign_unit = EF_S16(campaign_units + (uint32_t)((int32_t)i * 2));
		else
			unit->campaign_unit = i;
		previous = unit;
	}
	return index;
}
