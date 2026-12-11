/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Per-slot route records of a mission flown along two random paths. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* Mission record fields. */
#define MISSION_DIRECT 0x09u /* byte, fly straight back */
#define MISSION_SIDE 0x0au   /* byte */
#define MISSION_SKIP 0x0du   /* byte, skip the first point */
#define MISSION_GROUP 0x10u  /* s16 */
#define MISSION_COUNT 0x12u  /* byte, number of slots */
#define MISSION_SLOTS 0x13u  /* slot records of 0x7c bytes */

/* Slot record fields. */
#define SLOT_TYPE 0x00u   /* byte, aircraft type */
#define SLOT_ROLE 0x02u   /* byte */
#define SLOT_POINT 0x1au  /* word, current point */
#define SLOT_POINTS 0x1cu /* word, point count */
#define SLOT_LEG 0x1eu    /* word */
#define SLOT_PATH 0x20u   /* points of 0x19 bytes */
#define SLOT_TIMER 0x74u
#define SLOT_SIZE 0x7cu

#define POINT_SIZE 0x19u
#define POINT_ID 0x0eu /* word */

#define ROLE_ESCORT 0x0cu

/* Target record fields. */
#define TARGET_X 0x16u
#define TARGET_Y 0x1au
#define TARGET_W8 0x22u /* s16 */
#define TARGET_WA 0x24u /* s16 */
#define TARGET_KEY 0x28u /* s16 */

/* Route node: path groups of 10 bytes, each with a path table at +6 of
 * 6-byte paths that start with their point count. */
#define NODE_GROUPS 0x20u
#define GROUP_SIZE 10
#define GROUP_PATHS 6u
#define PATH_SIZE 6

/* Per-type records of 0xe5 bytes; +0x128591 is the cruise speed. */
#define TYPE_CRUISE(type) EF_F64(0x00128591u + (uint32_t)(type) * 0xe5u)
#define CRUISE_SCALE 1.942

#define ALLOC_MESSAGE 0x0018ea0cu /* "Unable to alloc mem %d no:%d wp rout" */
#define ROUTE_SPEED 0x78u

static ef_addr32 path_at(ef_addr32 node, int16_t group, int16_t path)
{
	return EF_U32(EF_U32(node + NODE_GROUPS) + (uint32_t)(group * GROUP_SIZE) + GROUP_PATHS) +
	       (uint32_t)(path * PATH_SIZE);
}

static int16_t role_takes_timer(uint8_t role)
{
	return role == 2u || role == 10u || role == 11u || role == 1u;
}

/* 0xb7d4c, 864 bytes. Find the route node of TARGET's key for VALUE
 * (stack) and OWNER (EDX), pick two random path groups and a random path
 * in each, then give every slot of MISSION (EAX) a point buffer for both
 * paths (one for escorts), initialise the slot for KIND (CX), lay its route
 * points out towards TARGET (EBX) at the slot type's cruise speed and
 * register its first and (other than escorts) last points for the side. */
void build_random_route_slots_b7d4c(ef_addr32 mission, ef_addr32 owner, ef_addr32 target, int16_t kind,
                                    uint32_t value)
{
	ef_addr32 node;
	ef_addr32 slot;
	ef_addr32 points;
	int16_t group_a, group_b;
	int16_t path_a, path_b;
	int16_t count;
	int16_t speed;
	int16_t i;
	int16_t timer;

	node = find_node_by_key(value, owner, (uint16_t)(int16_t)EF_S16(target + TARGET_KEY), 0u);
	group_a = (int16_t)guest_fn_b5580(node);
	group_b = (int16_t)guest_fn_b5580(node);
	path_a = (int16_t)guest_fn_b55a4(EF_U32(node + NODE_GROUPS) + (uint32_t)(group_a * GROUP_SIZE));
	path_b = (int16_t)guest_fn_b55a4(EF_U32(node + NODE_GROUPS) + (uint32_t)(group_b * GROUP_SIZE));

	for (i = 0; (int16_t)EF_U8(mission + MISSION_COUNT) > i; i++) {
		if (EF_U8(EF_U32(mission + MISSION_SLOTS) + (uint32_t)(i * SLOT_SIZE) + SLOT_ROLE) == ROLE_ESCORT)
			count = (int16_t)(EF_U16(path_at(node, group_a, path_a)) + 2u);
		else
			count = (int16_t)(EF_U16(path_at(node, group_a, path_a)) +
			                  EF_U16(path_at(node, group_b, path_b)) + 3u);
		slot = EF_U32(mission + MISSION_SLOTS) + (uint32_t)(i * SLOT_SIZE);
		EF_U16(slot + SLOT_POINTS) = (uint16_t)count;
		EF_U16(EF_U32(mission + MISSION_SLOTS) + (uint32_t)(i * SLOT_SIZE) + SLOT_POINT) = 0u;
		EF_U16(EF_U32(mission + MISSION_SLOTS) + (uint32_t)(i * SLOT_SIZE) + SLOT_LEG) = 0u;
		points = guest_fn_cc6c0_q((uint32_t)(count * (int32_t)POINT_SIZE), ALLOC_MESSAGE,
		                          (uint32_t)(count * (int32_t)POINT_SIZE), (uint32_t)(int32_t)count);
		EF_U32(EF_U32(mission + MISSION_SLOTS) + (uint32_t)(i * SLOT_SIZE) + SLOT_PATH) = points;
		EF_U16(EF_U32(mission + MISSION_SLOTS) + (uint32_t)(i * SLOT_SIZE) + SLOT_POINT) = 0u;
		EF_U16(EF_U32(mission + MISSION_SLOTS) + (uint32_t)(i * SLOT_SIZE) + SLOT_LEG) = 0u;

		init_slot_record_b5640(EF_U32(mission + MISSION_SLOTS) + (uint32_t)(i * SLOT_SIZE), owner,
		                       (uint32_t)(int32_t)kind, 1u, EF_U8(mission + MISSION_COUNT));
		/* The target words go out sign-extended. */
		guest_fn_b8cf8_x(EF_U32(mission + MISSION_SLOTS) + (uint32_t)(i * SLOT_SIZE),
		                 path_at(node, group_a, path_a), path_at(node, group_b, path_b),
		                 EF_U32(target + TARGET_X), EF_U32(target + TARGET_Y),
		                 (uint32_t)(int32_t)EF_S16(target + TARGET_W8), (uint32_t)(int32_t)EF_S16(target + TARGET_WA),
		                 EF_U8(mission + MISSION_SKIP), EF_U8(mission + MISSION_DIRECT), ROUTE_SPEED);

		slot = EF_U32(mission + MISSION_SLOTS) + (uint32_t)(i * SLOT_SIZE);
		speed = (int16_t)(int32_t)truncate_9d72c(TYPE_CRUISE(EF_U8(slot + SLOT_TYPE)) * CRUISE_SCALE);
		if (EF_U8(slot + SLOT_ROLE) != ROLE_ESCORT)
			guest_fn_b570c(slot, owner, 2u);

		slot = EF_U32(mission + MISSION_SLOTS) + (uint32_t)(i * SLOT_SIZE);
		if (role_takes_timer(EF_U8(slot + SLOT_ROLE))) {
			timer = (int16_t)classify_object_b4ee0(EF_U32(mission + MISSION_SLOTS) + (uint32_t)(i * SLOT_SIZE));
		} else {
			EF_U32(slot + SLOT_TIMER) = 0u;
			timer = 0;
		}
		slot = EF_U32(mission + MISSION_SLOTS) + (uint32_t)(i * SLOT_SIZE);
		guest_fn_b52bc_x(slot, (uint32_t)(int32_t)speed, (uint32_t)(int32_t)timer);
		slot = EF_U32(mission + MISSION_SLOTS) + (uint32_t)(i * SLOT_SIZE);
		if (EF_U8(slot + SLOT_ROLE) != ROLE_ESCORT)
			guest_fn_b5800(slot, owner, EF_U8(mission + MISSION_COUNT));

		points = EF_U32(EF_U32(mission + MISSION_SLOTS) + (uint32_t)(i * SLOT_SIZE) + SLOT_PATH);
		guest_fn_b4e74(EF_S16(points + POINT_ID), EF_U8(mission + MISSION_SIDE), 1u, (uint16_t)i,
		               (uint32_t)(int32_t)EF_S16(mission + MISSION_GROUP), owner);
		slot = EF_U32(mission + MISSION_SLOTS) + (uint32_t)(i * SLOT_SIZE);
		if (EF_U8(slot + SLOT_ROLE) != ROLE_ESCORT) {
			points = EF_U32(slot + SLOT_PATH) +
			         (uint32_t)(((int32_t)EF_S16(slot + SLOT_POINTS) - 1) * (int32_t)POINT_SIZE);
			guest_fn_b4e74(EF_S16(points + POINT_ID), EF_U8(mission + MISSION_SIDE), 2u, (uint16_t)i,
			               (uint32_t)(int32_t)EF_S16(mission + MISSION_GROUP), owner);
		}
	}
}

#define SLOT_HOME 0x08u   /* 18 bytes copied from the owner */
#define OWNER_HOME 0x11u
#define HOME_SIZE 18u
#define POINT_VISITED 0x18u /* byte */

#define PATH_POINTS 2u /* dword, points of the path */
#define FERRY_EXTRA_POINTS 4

#define FERRY_MESSAGE 0x0018ea3cu /* "Unable to alloc [%hd] wps in SetFerryWP" */
#define ROUTE_MESSAGE 0x0018ea64u /* "Unable to alloc mem %d no:%d wp route" */

#define SLOT(mission, i) (EF_U32((mission) + MISSION_SLOTS) + (uint32_t)((int32_t)(i) * (int32_t)SLOT_SIZE))

static ef_addr32 first_path(ef_addr32 node)
{
	return EF_U32(EF_U32(node + NODE_GROUPS) + GROUP_PATHS);
}

static void copy_bytes(ef_addr32 to, ef_addr32 from, uint32_t size)
{
	uint32_t n;

	for (n = 0; n < size; n++)
		EF_U8(to + n) = EF_U8(from + n);
}

/* Speed, start and end registration shared by both kinds of ferry slot. */
static void finish_ferry_slot(ef_addr32 mission, ef_addr32 owner, ef_addr32 record, int16_t i)
{
	ef_addr32 slot;
	ef_addr32 points;
	int16_t speed;

	slot = SLOT(mission, i);
	guest_fn_b570c(slot, record, 2u);
	slot = SLOT(mission, i);
	EF_U32(slot + SLOT_TIMER) = 0u;
	speed = (int16_t)(int32_t)truncate_9d72c(TYPE_CRUISE(EF_U8(SLOT(mission, i) + SLOT_TYPE)) * CRUISE_SCALE);
	guest_fn_b52bc_x(SLOT(mission, i), (uint32_t)(int32_t)speed, 0u);
	guest_fn_b5800(SLOT(mission, i), record, EF_U8(mission + MISSION_COUNT));

	points = EF_U32(SLOT(mission, i) + SLOT_PATH);
	guest_fn_b4e74(EF_S16(points + POINT_ID), EF_U8(mission + MISSION_SIDE), 1u, (uint16_t)i,
	               (uint32_t)(int32_t)EF_S16(mission + MISSION_GROUP), owner);
	slot = SLOT(mission, i);
	points = EF_U32(slot + SLOT_PATH) + (uint32_t)(((int32_t)EF_S16(slot + SLOT_POINTS) - 1) * (int32_t)POINT_SIZE);
	guest_fn_b4e74(EF_S16(points + POINT_ID), EF_U8(mission + MISSION_SIDE), 2u, (uint16_t)i,
	               (uint32_t)(int32_t)EF_S16(mission + MISSION_GROUP), record);
}

/* 0xb80ac, 1121 bytes. Set up the slots of a ferry MISSION (EAX). With a
 * route node for TARGET's key, VALUE (stack) and OWNER (EDX) each slot gets
 * the node's first path copied in after MISSION_SKIP leading points (left
 * to the group slot filler 0xb513c) and two more; without one the group
 * route planner 0xb914c lays out a short route towards TARGET (EBX). Every
 * slot is initialised for KIND (CX), flies at its type's cruise speed and
 * registers its first point for OWNER and its last point for the record
 * of TARGET in RECORDS (stack); HEAD (stack) is the slot list head. */
void build_ferry_route_slots_b80ac(ef_addr32 mission, ef_addr32 owner, ef_addr32 target, int16_t kind,
                                   uint32_t value, ef_addr32 records, ef_addr32 head)
{
	ef_addr32 node;
	ef_addr32 slot;
	ef_addr32 path;
	ef_addr32 points;
	ef_addr32 record;
	int16_t i;
	int16_t j;
	int16_t count;
	uint8_t skip;

	node = find_node_by_key(value, owner, (uint16_t)(int16_t)EF_S16(target + TARGET_KEY), 0u);
	if (node != 0u) {
		for (i = 0; (int16_t)EF_U8(mission + MISSION_COUNT) > i; i++) {
			count = EF_S16(first_path(node));
			points = guest_fn_cc6c0_z((uint32_t)(((int32_t)count + 2 + (int32_t)EF_U8(mission + MISSION_SKIP)) *
			                                     (int32_t)POINT_SIZE),
			                          FERRY_MESSAGE, (uint32_t)(int32_t)count);
			EF_U32(SLOT(mission, i) + SLOT_PATH) = points;
			EF_U16(SLOT(mission, i) + SLOT_POINTS) =
				(uint16_t)(EF_U16(first_path(node)) + 2u + EF_U8(mission + MISSION_SKIP));
			EF_U16(SLOT(mission, i) + SLOT_POINT) = 0u;
			EF_U16(SLOT(mission, i) + SLOT_LEG) = 0u;
			copy_bytes(SLOT(mission, i) + SLOT_HOME, owner + OWNER_HOME, HOME_SIZE);
			init_slot_record_b5640(SLOT(mission, i), owner, (uint32_t)(int32_t)kind, 1u,
			                       EF_U8(mission + MISSION_COUNT));
			if (EF_U8(mission + MISSION_SKIP) != 0u)
				fill_group_slot_b513c(SLOT(mission, i), 1, owner, head);

			for (j = (int16_t)(EF_U8(mission + MISSION_SKIP) + 1u);
			     (int32_t)j < (int32_t)EF_S16(first_path(node)) + 1 + (int32_t)EF_U8(mission + MISSION_SKIP); j++) {
				skip = EF_U8(mission + MISSION_SKIP);
				path = first_path(node);
				copy_bytes(EF_U32(SLOT(mission, i) + SLOT_PATH) + (uint32_t)((int32_t)j * (int32_t)POINT_SIZE),
				           EF_U32(path + PATH_POINTS) +
				                   (uint32_t)(((int32_t)j - 1 - (int32_t)skip) * (int32_t)POINT_SIZE),
				           POINT_SIZE);
				EF_U8(EF_U32(SLOT(mission, i) + SLOT_PATH) + (uint32_t)((int32_t)j * (int32_t)POINT_SIZE) +
				      POINT_VISITED) = 0u;
			}

			record = guest_fn_bfcfc(records, target);
			finish_ferry_slot(mission, owner, record, i);
		}
		return;
	}

	for (i = 0; (int16_t)EF_U8(mission + MISSION_COUNT) > i; i++) {
		slot = SLOT(mission, i);
		EF_U16(slot + SLOT_POINTS) = (uint16_t)(EF_U8(mission + MISSION_SKIP) + FERRY_EXTRA_POINTS);
		EF_U16(SLOT(mission, i) + SLOT_POINT) = 0u;
		EF_U16(SLOT(mission, i) + SLOT_LEG) = 0u;
		copy_bytes(SLOT(mission, i) + SLOT_HOME, owner + OWNER_HOME, HOME_SIZE);
		count = EF_S16(SLOT(mission, i) + SLOT_POINTS);
		points = guest_fn_cc6c0_q((uint32_t)((int32_t)count * (int32_t)POINT_SIZE), ROUTE_MESSAGE,
		                          (uint32_t)((int32_t)count * (int32_t)POINT_SIZE), (uint32_t)(int32_t)count);
		EF_U32(SLOT(mission, i) + SLOT_PATH) = points;
		if (EF_U8(mission + MISSION_SKIP) != 0u)
			fill_group_slot_b513c(SLOT(mission, i), 1, owner, head);

		/* The heading word goes out sign-extended. */
		guest_fn_b914c_x(owner, EF_U32(target + TARGET_X), EF_U32(target + TARGET_Y),
		                 (uint32_t)(int32_t)EF_S16(target + TARGET_W8), (uint32_t)(int32_t)EF_S16(target + TARGET_WA),
		                 SLOT(mission, i), (uint32_t)(int32_t)kind, EF_U8(mission + MISSION_SKIP), head);
		init_slot_record_b5640(SLOT(mission, i), owner, (uint32_t)(int32_t)kind, 1u, EF_U8(mission + MISSION_COUNT));
		record = guest_fn_bfcfc(records, target);
		finish_ferry_slot(mission, owner, record, i);
	}
}

typedef struct mission_route_origin {
	uint32_t x, y;
	int16_t heading, altitude;
} mission_route_origin;

static mission_route_origin read_mission_route_origin(ef_addr32 address, uint32_t heading_offset)
{
	mission_route_origin origin;

	origin.x = EF_U32(address);
	origin.y = EF_U32(address + 4);
	origin.heading = EF_S16(address + heading_offset);
	origin.altitude = EF_S16(address + heading_offset + 2);
	return origin;
}

static mission_route_origin mission_route_origin_for(ef_addr32 escort, ef_addr32 target,
                                                     uint8_t kind, int use_first_waypoint)
{
	ef_addr32 flight;

	if (escort == 0)
		return read_mission_route_origin(target + TARGET_X, TARGET_W8 - TARGET_X);

	flight = EF_U32(escort + MISSION_SLOTS);
	if (kind == 9 || kind == 23 || (kind == 8 && !use_first_waypoint))
		return read_mission_route_origin(flight + SLOT_HOME, 0x0cu);

	return read_mission_route_origin(EF_U32(flight + SLOT_PATH), 0x08u);
}

static ef_addr32 mission_route_slot(ef_addr32 mission, int16_t index)
{
	return EF_U32(mission + MISSION_SLOTS) + (uint32_t)(index * SLOT_SIZE);
}

static void reserve_mission_route(ef_addr32 mission, int16_t index, int16_t count,
                                  const char *message)
{
	uint32_t bytes = (uint32_t)((int32_t)count * POINT_SIZE);
	ef_addr32 slot = mission_route_slot(mission, index);
	ef_addr32 points;

	EF_U16(slot + SLOT_POINTS) = count;
	EF_U16(slot + SLOT_POINT) = 0;
	EF_U16(slot + SLOT_LEG) = 0;
	points = guest_alloc_fmt_cc6c0(bytes, (ef_addr32)(uintptr_t)message, bytes, (int32_t)count);
	EF_U32(mission_route_slot(mission, index) + SLOT_PATH) = points;
}

static void register_mission_route(ef_addr32 mission, int16_t index, ef_addr32 owner,
                                   int16_t speed)
{
	ef_addr32 slot = mission_route_slot(mission, index);
	ef_addr32 point;
	int16_t timer = 0;

	if (role_takes_timer(EF_U8(slot + SLOT_ROLE)))
		timer = (int16_t)classify_object_b4ee0(slot);
	else
		EF_U32(slot + SLOT_TIMER) = 0;

	guest_fn_b52bc_x(mission_route_slot(mission, index), (int32_t)speed, (int32_t)timer);
	update_frame_slot_b5800(mission_route_slot(mission, index), owner, EF_U8(mission + MISSION_COUNT));

	slot = mission_route_slot(mission, index);
	point = EF_U32(slot + SLOT_PATH);
	set_table_entry_b4e74(EF_S16(point + POINT_ID), EF_U8(mission + MISSION_SIDE), 1,
	                      index, (int32_t)EF_S16(mission + MISSION_GROUP), owner);
	slot = mission_route_slot(mission, index);
	point = EF_U32(slot + SLOT_PATH) + (uint32_t)((EF_S16(slot + SLOT_POINTS) - 1) * POINT_SIZE);
	set_table_entry_b4e74(EF_S16(point + POINT_ID), EF_U8(mission + MISSION_SIDE), 2,
	                      index, (int32_t)EF_S16(mission + MISSION_GROUP), owner);
}

static int16_t mission_route_cruise(ef_addr32 slot)
{
	return (int16_t)(int32_t)truncate_9d72c(
	    g_unit_type_records[EF_U8(slot + SLOT_TYPE)].cruise_speed * CRUISE_SCALE);
}

static void plan_mission_route_without_paths(ef_addr32 mission, ef_addr32 escort,
                                             ef_addr32 owner, ef_addr32 target,
                                             int16_t kind, ef_addr32 head)
{
	int16_t index;

	for (index = (int16_t)EF_U8(mission + MISSION_COUNT) - 1; index >= 0; --index) {
		mission_route_origin origin;
		ef_addr32 slot;
		int16_t speed;

		reserve_mission_route(mission, index, EF_U8(mission + MISSION_SKIP) + 4,
		                      g_mission_group_alloc_error);
		origin = mission_route_origin_for(escort, target, EF_U8(mission + MISSION_SIDE), 1);
		guest_fn_b914c_x(owner, origin.x, origin.y, (int32_t)origin.heading, (int32_t)origin.altitude,
		                      mission_route_slot(mission, index), kind,
		                      EF_U8(mission + MISSION_SKIP), head);
		guest_fn_b5640(mission_route_slot(mission, index), owner, kind, 1,
		               EF_U8(mission + MISSION_COUNT));
		slot = mission_route_slot(mission, index);
		fill_current_table_entry_b570c(slot, owner, 2);
		speed = mission_route_cruise(mission_route_slot(mission, index));
		register_mission_route(mission, index, owner, speed);
	}
}

static void plan_mission_route_with_paths(ef_addr32 mission, ef_addr32 escort,
                                          ef_addr32 owner, ef_addr32 target,
                                          int16_t kind, ef_addr32 head,
                                          ef_addr32 node, int16_t cruise)
{
	int16_t group_a = (int16_t)random_modulo_high_word(node);
	int16_t group_b = (int16_t)random_modulo_high_word(node);
	int16_t path_a = (int16_t)random_modulo_b55a4(EF_U32(node + NODE_GROUPS) + group_a * GROUP_SIZE);
	int16_t path_b = (int16_t)random_modulo_b55a4(EF_U32(node + NODE_GROUPS) + group_b * GROUP_SIZE);
	int16_t count = (int16_t)(EF_U16(path_at(node, group_a, path_a)) +
	                          EF_U16(path_at(node, group_b, path_b)) +
	                          3 + EF_U8(mission + MISSION_SKIP));
	int16_t index;

	for (index = (int16_t)EF_U8(mission + MISSION_COUNT) - 1; index >= 0; --index) {
		mission_route_origin origin;
		int16_t speed;

		reserve_mission_route(mission, index, count, g_mission_path_alloc_error);
		guest_fn_b5640(mission_route_slot(mission, index), owner, kind, 1,
		               EF_U8(mission + MISSION_COUNT));
		if (EF_U8(mission + MISSION_SKIP) != 0)
			fill_group_slot_b513c(mission_route_slot(mission, index), 1, owner, head);
		origin = mission_route_origin_for(escort, target, EF_U8(mission + MISSION_SIDE), 0);
		if (EF_U8(mission + MISSION_DIRECT) == 1)
			cruise = 0;
		guest_fn_b8cf8_x(mission_route_slot(mission, index),
		                 path_at(node, group_a, path_a), path_at(node, group_b, path_b),
		                 origin.x, origin.y, (int32_t)origin.heading, (int32_t)origin.altitude,
		                 EF_U8(mission + MISSION_SKIP), EF_U8(mission + MISSION_DIRECT), cruise);
		speed = mission_route_cruise(mission_route_slot(mission, index));
		fill_current_table_entry_b570c(mission_route_slot(mission, index), owner, 2);
		register_mission_route(mission, index, owner, speed);
	}
}

/* 0xb8510, 2021 bytes. Allocate and plan each mission flight's route,
 * then register its departure and recovery slots. */
void build_mission_route_slots_b8510(ef_addr32 mission, ef_addr32 escort, ef_addr32 owner,
                                    ef_addr32 target, int32_t kind, ef_addr32 routes, ef_addr32 head)
{
	int16_t key;
	int16_t cruise = 0;
	ef_addr32 node;

	if (escort != 0) {
		mission_route_origin origin = mission_route_origin_for(escort, target, 8, 0);

		key = (int16_t)grid_index_ca9fc(origin.x, (int32_t)(400u - origin.y));
	} else {
		key = EF_S16(target + TARGET_KEY);
	}

	if (EF_U8(mission + MISSION_DIRECT) == 0)
		cruise = (step_generator_a45b3() & 0x20u) != 0 ? 120 : 10;

	node = find_node_by_key(routes, owner, (uint16_t)key, 0);
	if (node != 0)
		plan_mission_route_with_paths(mission, escort, owner, target, (int16_t)kind, head, node, cruise);
	else
		plan_mission_route_without_paths(mission, escort, owner, target, (int16_t)kind, head);
}
