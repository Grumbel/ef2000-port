/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Target choice of an AI fighter: keep its target, take its leader's or
 * pick the nearest aircraft of a hostile flight. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define FLIGHT_SLOTS 7

#define TYPE_SENSOR_RANGE(type) EF_U8(0x00128635u + (uint32_t)(type) * 0xe5u) /* km */

#define OBJECT_ID 0x16u      /* word */
#define OBJECT_WRECK 0x1cu   /* dword, nonzero once destroyed */
#define OBJECT_FLAGS 0x24u   /* byte */
#define OBJECT_FLIGHT 0x28u  /* s16 */
#define OBJECT_LEADER 0x43u  /* s16 */
#define OBJECT_POSITION 0x49u /* x, y, z doubles */
#define OBJECT_MODE 0x12au   /* byte */
#define OBJECT_TARGET 0x146u /* s16 */
#define OBJECT_CLOSING 0x150u /* double */

#define FLAG_DAMAGED 0x02u
#define FLAG_DYING 0x04u
#define FLAG_DEAD 0x08u
#define MODE_GROUND 1u

#define SEARCH_RANGE 50000.0
#define KM 1000.0
#define RECHECK_CHANCE 100

/* A target is worth keeping while it is intact; a damaged or destroyed
 * one is kept only when the roll says so. */
static int keep(ef_addr32 target, int16_t roll)
{
	return (EF_U32(target + OBJECT_WRECK) == 0u && (EF_U8(target + OBJECT_FLAGS) & FLAG_DAMAGED) == 0u) ||
	       roll != 0;
}

/* The fighter's leader, when it is alive and its target is valid for
 * INDEX too. */
static ef_addr32 leader_with_target(int16_t index, ef_addr32 object)
{
	ef_addr32 leader;

	leader = lookup_filtered_indexed_object(EF_S16(object + OBJECT_LEADER));
	if (leader == 0u || (EF_U8(leader + OBJECT_FLAGS) & FLAG_DYING) != 0u ||
	    (EF_U8(leader + OBJECT_FLAGS) & FLAG_DEAD) != 0u)
		return 0;
	if (is_valid_target_6a82c(index, EF_S16(leader + OBJECT_TARGET)) == 0u)
		return 0;
	return leader;
}

static void share_target(ef_addr32 object, ef_addr32 leader)
{
	EF_U32(object + OBJECT_CLOSING) = 0;
	EF_U32(object + OBJECT_CLOSING + 4u) = 0;
	EF_U16(object + OBJECT_TARGET) = EF_U16(leader + OBJECT_TARGET);
}

static int closer(ef_addr32 object, ef_addr32 member, uint32_t axis, double best)
{
	return (double)(int32_t)abs_a28f2((int32_t)truncate_9d72c(F64(object + OBJECT_POSITION + axis) -
	                                                          F64(member + OBJECT_POSITION + axis))) < best;
}

/* 0x6aeb4, 1165 bytes. Choose the target of AI fighter INDEX (AX). The
 * current target stays when valid (0x6a82c) and intact, or by a roll of
 * 1 in 100 / frame step + 1 against a damaged one; otherwise the leader's
 * target is taken. Failing that, each member of an airborne hostile
 * flight (0x2e910) that is valid and intact, closer on every axis than the
 * best so far (from 50 km) and seen by the flight's sensor (0x24480) or
 * already targeting the fighter becomes the target when its distance
 * (0x6a5f0) is the best. Ground attackers try 0x6a8fc, then the current
 * target and the leader's are checked without the intact test. Returns
 * whether there is a target. */
uint8_t choose_fighter_target_6aeb4(int16_t index)
{
	ef_addr32 object;
	ef_addr32 leader;
	ef_addr32 target;
	ef_flight_group *flight;
	ef_addr32 member;
	double best;
	double distance;
	int16_t found;
	int16_t roll;
	int16_t i;
	int16_t k;
	int16_t id;

	object = lookup_filtered_indexed_object(index);
	if (object == 0u)
		return 0;
	best = SEARCH_RANGE;
	found = 0;
	roll = (int16_t)((int32_t)(uint16_t)half_word_9c960() % (RECHECK_CHANCE / (int32_t)g_simulation_tick_step + 1));

	if (is_valid_target_6a82c(index, EF_S16(object + OBJECT_TARGET)) != 0u) {
		target = lookup_filtered_indexed_object(EF_S16(object + OBJECT_TARGET));
		if (target != 0u && keep(target, roll))
			found = 1;
	}
	if (found == 0) {
		leader = leader_with_target(index, object);
		if (leader != 0u) {
			target = lookup_filtered_indexed_object(EF_S16(leader + OBJECT_TARGET));
			if (target != 0u && keep(target, roll)) {
				share_target(object, leader);
				best = indexed_object_distance(EF_S16(object + OBJECT_ID), EF_S16(leader + OBJECT_TARGET));
				found = 1;
			}
		}
	}

	if (found == 0) {
		for (i = 0; i < g_flight_count; i++) {
			flight = EF_FLIGHT_GROUP(i);
			if (flight->active != 1u ||
			    sides_are_enemies((uint8_t)flight->side,
			                       (uint8_t)EF_FLIGHT_GROUP(EF_S16(object + OBJECT_FLIGHT))->side) == 0u)
				continue;
			for (k = 0; k < FLIGHT_SLOTS; k++) {
				id = EF_FLIGHT_GROUP(i)->units[k];
				member = lookup_filtered_indexed_object(id);
				if (is_valid_target_6a82c(index, id) == 0u)
					continue;
				if (EF_U32(member + OBJECT_WRECK) != 0u || (EF_U8(member + OBJECT_FLAGS) & FLAG_DAMAGED) != 0u)
					continue;
				if (!closer(object, member, 0u, best) || !closer(object, member, 8u, best) ||
				    !closer(object, member, 16u, best))
					continue;
				if (test_indexed_spatial_overlap(EF_S16(object + OBJECT_ID), member + OBJECT_POSITION,
				                                 (double)TYPE_SENSOR_RANGE(EF_FLIGHT_GROUP(i)->aircraft) * KM) == 0u &&
				    (int32_t)EF_U16(member + OBJECT_TARGET) != (int32_t)EF_S16(object + OBJECT_ID))
					continue;
				distance = indexed_object_distance(EF_S16(object + OBJECT_ID),
				                                   EF_FLIGHT_GROUP(i)->units[k]);
				if (distance < best) {
					EF_U16(object + OBJECT_TARGET) = (uint16_t)id;
					best = distance;
					found = 1;
				}
			}
		}
	}

	if (found == 0 && EF_U8(object + OBJECT_MODE) == MODE_GROUND)
		found = (uint8_t)pick_nearest_candidate_6a8fc((uint32_t)(int32_t)index);
	if (found == 0 && is_valid_target_6a82c(index, EF_S16(object + OBJECT_TARGET)) != 0u)
		found = 1;
	if (found == 0) {
		leader = leader_with_target(index, object);
		if (leader != 0u && lookup_filtered_indexed_object(EF_S16(leader + OBJECT_TARGET)) != 0u) {
			share_target(object, leader);
			indexed_object_distance(EF_S16(object + OBJECT_ID), EF_S16(leader + OBJECT_TARGET));
			found = 1;
		}
	}
	return (uint8_t)found;
}

/* 0x2546c, 118 bytes. Reset or advance the current object's mode after a transition test. */
void update_current_mode_2546c(void)
{
    int32_t index = g_current_unit_index;

    if (lookup_filtered_indexed_object(index) == 0)
        return;
    if ((choose_fighter_target_6aeb4(index) & 0xffu) == 0) {
        transition_indexed_object_state(index, 1);
        EF_U16(g_current_object + 0x146u) = 0xff;
        EF_U32(g_current_object + 0x150u) = 0;
        EF_U32(g_current_object + 0x154u) = 0;
        return;
    }
    EF_U8(g_current_object + 0x16cu) = 2;
    set_indexed_object_mode((int16_t)index, 0);
}
