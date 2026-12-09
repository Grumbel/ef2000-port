/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Resolve a strike flight's attack on its target group without flying it. */

#include "ef_abi.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* Flight records of 0xca bytes at *0x19bb58. */
#define FLIGHT(index) (EF_U32(0x0019bb58u) + (uint32_t)(index) * 0xcau)
#define FLIGHT_STATE 0x1au   /* byte */
#define FLIGHT_TYPE 0x1bu    /* byte */
#define FLIGHT_COUNT 0x4fu   /* byte, aircraft in the flight */
#define FLIGHT_MEMBERS 0x50u /* s16 object indices */
#define FLIGHT_Y 0x61u       /* doubles */
#define FLIGHT_X 0x69u
#define FLIGHT_TARGET 0xb9u  /* s16 target group, 0xff none */
#define FLIGHT_MISSION 0xbbu /* byte */
#define FLIGHT_STORES 0xbcu  /* byte, weapon load */

#define STATE_ATTACK 6u
#define MISSION_STRIKE 1u
#define STORES_NONE 1u
#define STORES_CLUSTER 9u
#define TYPE_SPECIAL 7u
#define NO_TARGET 0xff

/* Target groups of 0x45 bytes at *0x1a14f8 with ten scene node ids. */
#define GROUP_ELEMENTS(group) (EF_U32(0x001a14f8u) + (uint32_t)((int32_t)(group) * 0x45) + 0x28u)
#define GROUP_SIZE 10
#define NODE_FLAGS 0x30u
#define NODE_DESTROYED 0x01u
#define NODE_DAMAGED 0x02u

#define TO_GAME_UNITS EF_F64(0x001817ebu) /* 1 / 2.4384 */
#define STRIKE_DAMAGE 100

/* Object record fields. */
#define OBJECT_FLIGHT 0x28u  /* s16 */
#define OBJECT_ID 0x47u      /* word */
#define OBJECT_PAGE 0x1d4u   /* page index in the top byte */
#define OBJECT_WEAPONS 0x198u /* three bytes per page, weapon type in the third */
#define WEAPON_SPECIAL 8

/* Hit tallies: lists of ids at 0x1a52b0 (8 per list), their lengths at
 * 0x1a53b0, the list count at 0x1a53c0 and a byte counter per position. */
#define TALLY_IDS 0x001a52b0u
#define TALLY_LENGTHS 0x001a53b0u
#define TALLY_LISTS EF_S16(0x001a53c0u)
#define TALLY_HITS 0x0019b966u

#define NO_DEFERRAL EF_U16(0x00126518u)
#define STRIKE_PENDING EF_U8(0x001f9011u)

static void tally_special_hit(ef_addr32 object)
{
	int16_t list;
	int16_t n;

	for (list = 0; list < TALLY_LISTS; list++)
		for (n = 0; n < EF_S16(TALLY_LENGTHS + (uint32_t)((int32_t)list * 2)); n++)
			if (EF_U16(TALLY_IDS + (uint32_t)((int32_t)list * 16) + (uint32_t)((int32_t)n * 2)) ==
			    EF_U16(object + OBJECT_ID))
				EF_U8(TALLY_HITS + (uint32_t)(int32_t)n)++;
}

/* 0x16588, 846 bytes. When FLIGHT (EAX) is a strike flight in its attack
 * state with a target group, spread its aircraft over the group's elements
 * that are still intact (an even share each, the last one taking the rest)
 * and let every aircraft hit its element: report its position, damage and
 * flag the element and spend the flight's stores. Unless 0x126518 is set,
 * the check 0x17474 can defer the strike (setting 0x1f9011); QUIET (DL)
 * skips it. */
void resolve_flight_strike_16588(uint32_t flight, uint8_t quiet)
{
	ef_addr32 record;
	ef_addr32 object;
	ef_addr32 node;
	int16_t target;
	int16_t element;
	int16_t elements[GROUP_SIZE];
	int32_t count;
	int32_t share;
	int32_t left;
	int32_t current;
	int32_t i;
	int32_t k;
	int32_t x;
	int32_t z;
	uint8_t aircraft;
	uint8_t stores;
	ef_addr32 page;

	record = FLIGHT(flight);
	target = EF_S16(record + FLIGHT_TARGET);
	if (target == NO_TARGET)
		return;
	if (EF_U8(record + FLIGHT_MISSION) != MISSION_STRIKE)
		return;
	if (EF_U8(record + FLIGHT_STATE) != STATE_ATTACK)
		return;
	if (NO_DEFERRAL == 0u && (uint16_t)call_2dba4_17474((int16_t)flight) != 0u) {
		STRIKE_PENDING = 1u;
		return;
	}
	if (quiet != 0u)
		return;

	set_record_state_2b0b4((uint32_t)(int32_t)(int16_t)flight, 1u);
	count = 0;
	for (k = 0; k < GROUP_SIZE; k++) {
		element = EF_S16(GROUP_ELEMENTS(target) + (uint32_t)(k * 2));
		if (element == 0)
			continue;
		node = lookup_scene_node(element);
		if ((EF_U8(node + NODE_FLAGS) & NODE_DESTROYED) != 0u)
			continue;
		if ((EF_U8(node + NODE_FLAGS) & NODE_DAMAGED) != 0u)
			continue;
		elements[count++] = element;
	}
	if (count == 0)
		return;

	aircraft = EF_U8(record + FLIGHT_COUNT);
	share = (int32_t)aircraft / count;
	if (share == 0)
		share = 1;
	left = share;
	current = 0;
	for (i = 0; (int32_t)aircraft > i; i++) {
		element = elements[current];
		if (--left == 0) {
			left = share;
			if (++current >= count)
				current--;
		}
		if (element == 0)
			continue;

		object = lookup_filtered_indexed_object(EF_S16(FLIGHT(flight) + FLIGHT_MEMBERS + (uint32_t)(i * 2)));
		record = FLIGHT(flight);
		x = (int32_t)truncate_9d72c(EF_F64(record + FLIGHT_X) * TO_GAME_UNITS);
		z = (int32_t)truncate_9d72c(TO_GAME_UNITS * EF_F64(record + FLIGHT_Y));
		refresh_grid_category((int16_t)flight);
		stores = EF_U8(FLIGHT(flight) + FLIGHT_STORES);
		if (stores == STORES_NONE)
			continue;

		pack_runtime_position(EF_S16(FLIGHT(flight) + FLIGHT_MEMBERS + (uint32_t)(i * 2)), x, z,
		                      tfx2_weapon_type_8ac64(stores));
		apply_slot_result_90124(element, STRIKE_DAMAGE,
		                        tfx2_weapon_type_8ac64(EF_U8(FLIGHT(flight) + FLIGHT_STORES)));
		flag_object_and_forward(element);
		if (object == 0u)
			continue;

		if (EF_U8(FLIGHT(EF_S16(object + OBJECT_FLIGHT)) + FLIGHT_TYPE) == TYPE_SPECIAL) {
			page = object + (uint32_t)((EF_S32(object + OBJECT_PAGE) >> 24) * 3);
			if ((EF_S32(page + OBJECT_WEAPONS) >> 24) == WEAPON_SPECIAL)
				tally_special_hit(object);
		}
		stores = EF_U8(FLIGHT(flight) + FLIGHT_STORES);
		count_down_slots_16d60(object, stores, stores == STORES_CLUSTER ? 6 : 1);
	}
}
