/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Append an entry to the combat result table written out by combat_log.c. */

#include "ef_abi.h"
#include "ef_mem.h"

#define RESULT_TABLE    EF_U32(0x001379bcu) /* pointer to 54-byte result records */
#define RESULT_COUNT    EF_S32(0x001379b0u)
#define RESULT_CAPACITY EF_S32(0x001379a8u)
#define RESULT_SIZE     0x36

/* Result record fields; words unless noted. */
#define RESULT_WEAPON           0x09u /* byte */
#define RESULT_OUTCOME          0x0cu
#define RESULT_DAMAGE           0x0eu
#define RESULT_TARGET_CATEGORY  0x10u /* 0 plane */
#define RESULT_TARGET_MISSION   0x16u
#define RESULT_TARGET_GROUP     0x18u
#define RESULT_TARGET           0x1au
#define RESULT_TARGET_SLOT      0x1cu
#define RESULT_X                0x20u
#define RESULT_Z                0x22u
#define RESULT_HOUR             0x2cu
#define RESULT_MINUTE           0x2eu
#define RESULT_SHOOTER_MISSION  0x30u
#define RESULT_SHOOTER_GROUP    0x32u
#define RESULT_SHOOTER          0x34u

#define OUTCOME_HIT     1
#define OUTCOME_NONE    5
#define NO_SHOOTER_MISSION 0xffffu

/* The pending hit, filled in by 0x106b0. */
#define HIT_SHOOTER     EF_S16(0x00197c28u)
#define HIT_X           EF_S16(0x00197c2au)
#define HIT_Z           EF_S16(0x00197c2cu)
#define HIT_WEAPON      EF_U8(0x00197c2eu)
#define HIT_UNGUIDED    EF_U8(0x00197c2fu)
#define NO_SHOOTER      (-1)

#define TACTICAL_EVENTS EF_U8(0x00126576u)
#define CLOCK_HOUR      EF_U16(0x0012583cu)
#define CLOCK_MINUTE    EF_U16(0x0012583eu)
#define GAME_MODE       EF_U8(0x00125846u)
#define MODE_SINGLE     1u
#define REPLAY_ACTIVE   EF_U8(0x00127da8u)

/* Object fields. */
#define OBJECT_STATE    0x24u /* byte */
#define STATE_DEAD      0x04u
#define STATE_DAMAGED   0x02u
#define OBJECT_FLIGHT   0x28u
#define OBJECT_COMPUTER 0x2au /* byte, 0 for the player */
#define OBJECT_ID       0x47u

/* Flight records of 0xca bytes. */
#define FLIGHTS         EF_U32(0x0019bb58u)
#define FLIGHT(index)   (FLIGHTS + (uint32_t)((int32_t)(index) * 0xca))
#define FLIGHT_GROUP    0x15u
#define FLIGHT_SIDE     0x19u /* byte */
#define FLIGHT_MISSION  0x1cu
#define FLIGHT_SIZE     0x4eu /* byte, aircraft in the flight */

/* Mission objectives: CURRENT_MISSION +4 count, +0xa pointer to 0x2c-byte
 * objectives (byte kind, word mission, word slot, byte +0x2b percent done). */
#define CURRENT_MISSION EF_U32(0x001379c4u)
#define MISSION_COUNT   0x04u
#define MISSION_GOALS   0x0au
#define GOAL_SIZE       0x2c
#define GOAL_KIND       0x00u
#define GOAL_MISSION    0x01u
#define GOAL_SLOT       0x03u
#define GOAL_DONE       0x2bu
#define KIND_KILL_FLIGHT 2u
#define DONE_NEARLY     0x5f
#define DONE_FULL       100u

#define GROUP_ROUTES    EF_U32(0x001fcb40u) /* 17-byte records, word slots from +1 */
#define ROUTE_SIZE      0x11

static ef_addr32 result_at(int32_t index)
{
	return RESULT_TABLE + (uint32_t)(index * RESULT_SIZE);
}

/* Credit the objectives of the current mission that ask for the target's
 * flight: each aircraft of the flight adds its share of 100 percent. */
static void credit_goals(ef_addr32 target)
{
	int16_t i;
	ef_addr32 goal;
	ef_addr32 flight;
	uint16_t mission;
	int16_t slot;
	int32_t share;

	for (i = 0; i < EF_S16(CURRENT_MISSION + MISSION_COUNT); i++) {
		goal = EF_U32(CURRENT_MISSION + MISSION_GOALS) + (uint32_t)(i * GOAL_SIZE);
		if (EF_U8(goal + GOAL_KIND) != KIND_KILL_FLIGHT)
			continue;
		mission = EF_U16(goal + GOAL_MISSION);
		slot = EF_S16(goal + GOAL_SLOT);
		flight = FLIGHT(EF_S16(target + OBJECT_FLIGHT));
		if (mission != EF_U16(flight + FLIGHT_MISSION))
			continue;
		if (EF_U16(GROUP_ROUTES + (uint32_t)((int16_t)mission * ROUTE_SIZE) + (uint32_t)(slot * 2) + 1u) !=
		    EF_U16(target + OBJECT_FLIGHT))
			continue;
		share = 100 / (int32_t)EF_U8(flight + FLIGHT_SIZE);
		EF_U8(goal + GOAL_DONE) = (uint8_t)(EF_U8(goal + GOAL_DONE) + share);
		goal = EF_U32(CURRENT_MISSION + MISSION_GOALS) + (uint32_t)(i * GOAL_SIZE);
		if ((int32_t)EF_U8(goal + GOAL_DONE) > DONE_NEARLY)
			EF_U8(goal + GOAL_DONE) = DONE_FULL;
	}
}

/* 0x10750, 843 bytes. Record OUTCOME (DX) with DAMAGE (BX) for the object
 * UNIT (AX) hit by the pending hit at 0x197c28: target and shooter
 * identities, position, time and weapon go into the next result record
 * (the table stops advancing at its capacity). A hit on a dead, or damaged
 * and not secondary-grid, object counts as no result. Hits credit kill
 * objectives of the current mission, and in a single game a hit scored by a
 * player-flown aircraft of flight 0 of mission 0 adjusts the score (unless
 * a replay is running). With tactical events on, the position is also added
 * to the event ring. */
void record_combat_result_10750(int16_t unit, int16_t outcome, int16_t damage)
{
	int32_t x;
	int32_t z;
	ef_addr32 shooter;
	ef_addr32 target;
	ef_addr32 result;
	ef_addr32 flight;
	int32_t index;

	x = HIT_X;
	z = HIT_Z;
	if (TACTICAL_EVENTS != 0u)
		append_tactical_ring_event((int16_t)x, (int16_t)z, 0);
	if (HIT_SHOOTER != NO_SHOOTER)
		shooter = lookup_filtered_indexed_object(HIT_SHOOTER);
	else
		shooter = 0;
	target = lookup_filtered_indexed_object(unit);
	if (target == 0u || RESULT_CAPACITY == 0)
		return;

	if (outcome == OUTCOME_HIT) {
		uint8_t state = EF_U8(target + OBJECT_STATE);

		if ((state & STATE_DEAD) != 0u ||
		    ((state & STATE_DAMAGED) != 0u && object_uses_secondary_grid(unit) == 0u))
			outcome = OUTCOME_NONE;
	}

	result = result_at(RESULT_COUNT);
	EF_U16(result + RESULT_TARGET_CATEGORY) = 0;
	EF_U16(result + RESULT_OUTCOME) = (uint16_t)outcome;
	EF_U16(result + RESULT_DAMAGE) = (uint16_t)damage;
	flight = FLIGHT(EF_S16(target + OBJECT_FLIGHT));
	EF_U16(result + RESULT_TARGET_MISSION) = EF_U16(flight + FLIGHT_MISSION);
	EF_U16(result + RESULT_TARGET_GROUP) = EF_U16(target + OBJECT_FLIGHT);
	EF_U16(result + RESULT_TARGET) = EF_U16(target + OBJECT_ID);
	EF_U16(result + RESULT_TARGET_SLOT) = EF_U16(flight + FLIGHT_GROUP);
	EF_U16(result + RESULT_X) = (uint16_t)x;
	EF_U16(result + RESULT_Z) = (uint16_t)z;
	EF_U16(result + RESULT_HOUR) = CLOCK_HOUR;
	EF_U16(result + RESULT_MINUTE) = CLOCK_MINUTE;
	EF_U8(result + RESULT_WEAPON) = HIT_WEAPON;

	if (EF_S16(result + RESULT_OUTCOME) == OUTCOME_HIT && CURRENT_MISSION != 0u)
		credit_goals(target);

	if (shooter != 0u) {
		result = result_at(RESULT_COUNT);
		EF_U16(result + RESULT_SHOOTER_MISSION) = EF_U16(FLIGHT(EF_S16(shooter + OBJECT_FLIGHT)) + FLIGHT_MISSION);
		EF_U16(result + RESULT_SHOOTER_GROUP) = EF_U16(shooter + OBJECT_FLIGHT);
		EF_U16(result + RESULT_SHOOTER) = EF_U16(shooter + OBJECT_ID);
		if (GAME_MODE == MODE_SINGLE && outcome == OUTCOME_HIT && EF_U16(result + RESULT_SHOOTER_MISSION) == 0u &&
		    EF_U16(result + RESULT_SHOOTER_GROUP) == 0u && EF_U8(shooter + OBJECT_COMPUTER) == 0u &&
		    REPLAY_ACTIVE == 0u) {
			flight = FLIGHT(EF_S16(target + OBJECT_FLIGHT));
			apply_total_adjustment_4430(0u, EF_U8(flight + FLIGHT_SIDE), HIT_UNGUIDED,
			                            (uint32_t)(int32_t)EF_S16(flight + FLIGHT_GROUP));
		}
	} else {
		EF_U16(result_at(RESULT_COUNT) + RESULT_SHOOTER_MISSION) = NO_SHOOTER_MISSION;
	}

	index = RESULT_COUNT;
	if (RESULT_CAPACITY - 1 > index)
		RESULT_COUNT = index + 1;
}
