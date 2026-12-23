/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Record the results of hits (g_combat_results). */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"


/* The pending hit, filled in by 0x106b0. */
#define NO_SHOOTER      (-1)

#define MODE_SINGLE     1u
#define MODE_CAMPAIGN   3u

/* Team scoring of network games: a hit on the team's own target scores
 * 5, any other hit costs 10. */
#define SCORE_LOSSES    3u
#define TEAM(side)      EF_U8(0x0012584cu + (uint32_t)(side))
#define SCORE(side)     EF_U16(0x001a6398u + (uint32_t)(side) * 2u)
#define TARGET_BONUS    5
#define WRONG_TARGET    10

/* Static objects of the campaign, linked through +4. */

/* Scene nodes (0x8ffe8): ground units and the like. */
#define NODE_SIDE_STRENGTH 0x32u /* word, campaign */
#define NODE_GROUP      0x38u /* index of the 0x45-byte group record */
#define NODE_COMMAND    0x3au /* byte */
#define NODE_STRENGTH   0x3bu /* byte */
#define NODE_OWNER      0x3eu /* group of the flight the unit belongs to */
#define GROUPS          EF_U32(0x001a14f8u)
#define GROUP(index)    (GROUPS + (uint32_t)((int32_t)(index) * 0x45))
#define GROUP_SIDE      0x1cu /* byte */
#define GROUP_SLOT      0x1du
#define GROUP_MISSION   0x21u
#define GROUP_SIZE      0x26u
#define ADJUST_GROUND   2u
#define NODE_SCORE      2
#define NODE_PENALTY    5

/* Object fields. */
#define OBJECT_SIDE     0x18u /* byte, word in scoring */
#define OBJECT_STATE    0x24u /* byte */
#define STATE_DEAD      0x04u
#define STATE_DAMAGED   0x02u
#define OBJECT_FLIGHT   0x28u
#define OBJECT_COMPUTER 0x2au /* byte, 0 for the player */
#define OBJECT_ID       0x47u

/* Flight records of 0xca bytes. */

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
#define KIND_DESTROY_TARGET 3u
#define ADJUST_TARGET   3u
#define DONE_NEARLY     0x5f
#define DONE_FULL       100u

#define ROUTE_SIZE      0x11

/* The record that is filled in next. */
static ef_combat_result *next_result(void)
{
	return EF_COMBAT_RESULT((int32_t)g_combat_result_count);
}

/* Credit the objectives of the current mission that ask for the target's
 * flight: each aircraft of the flight adds its share of 100 percent. */
static void credit_goals(ef_addr32 target)
{
	int16_t i;
	ef_addr32 goal;
	ef_flight_group *flight;
	uint16_t mission;
	int16_t slot;
	int32_t share;

	for (i = 0; i < EF_S16(g_current_mission + MISSION_COUNT); i++) {
		goal = EF_U32(g_current_mission + MISSION_GOALS) + (uint32_t)(i * GOAL_SIZE);
		if (EF_U8(goal + GOAL_KIND) != KIND_KILL_FLIGHT)
			continue;
		mission = EF_U16(goal + GOAL_MISSION);
		slot = EF_S16(goal + GOAL_SLOT);
		flight = EF_FLIGHT_GROUP(EF_S16(target + OBJECT_FLIGHT));
		if (mission != (uint16_t)flight->mission_group)
			continue;
		if (EF_U16(g_mission_groups + (uint32_t)((int16_t)mission * ROUTE_SIZE) + (uint32_t)(slot * 2) + 1u) !=
		    EF_U16(target + OBJECT_FLIGHT))
			continue;
		share = 100 / (int32_t)flight->start_count;
		EF_U8(goal + GOAL_DONE) = (uint8_t)(EF_U8(goal + GOAL_DONE) + share);
		goal = EF_U32(g_current_mission + MISSION_GOALS) + (uint32_t)(i * GOAL_SIZE);
		if ((int32_t)EF_U8(goal + GOAL_DONE) > DONE_NEARLY)
			EF_U8(goal + GOAL_DONE) = DONE_FULL;
	}
}

/* 0x10750, 843 bytes. Record OUTCOME (DX) with DAMAGE (BX) for the object
 * UNIT (AX) hit by the pending hit at 0x197c28: target and shooter
 * identities, position, time and weapon go into the next result
 * (the table stops advancing at its capacity). A hit on a dead, or damaged
 * and not secondary-grid, object counts as no result. Hits credit kill
 * objectives of the current mission, and in a single game a hit scored by a
 * player-flown aircraft of flight 0 of mission 0 adjusts the score (unless
 * a replay is running). With tactical events on, the position is also added
 * to the event ring. */
void record_plane_result(int16_t unit, int16_t outcome, int16_t damage)
{
	int32_t x;
	int32_t z;
	ef_addr32 shooter;
	ef_addr32 target;
	ef_combat_result *result;
	ef_flight_group *flight;
	int32_t index;

	x = g_hit_x;
	z = g_hit_z;
	if (g_campaign_step_state != 0u)
		append_tactical_ring_event((int16_t)x, (int16_t)z, 0);
	if ((int16_t)g_hit_shooter != NO_SHOOTER)
		shooter = lookup_filtered_indexed_object((int16_t)g_hit_shooter);
	else
		shooter = 0;
	target = lookup_filtered_indexed_object(unit);
	if (target == 0u || g_combat_result_limit == 0)
		return;

	if (outcome == EF_STATUS_DEAD) {
		uint8_t state = EF_U8(target + OBJECT_STATE);

		if ((state & STATE_DEAD) != 0u ||
		    ((state & STATE_DAMAGED) != 0u && unit_is_a_players(unit) == 0u))
			outcome = EF_STATUS_NO_RESULT;
	}

	result = next_result();
	result->target_kind = EF_RESULT_PLANE;
	result->outcome = outcome;
	result->damage = damage;
	flight = EF_FLIGHT_GROUP(EF_S16(target + OBJECT_FLIGHT));
	result->target_mission = flight->mission_group;
	result->target_flight = EF_S16(target + OBJECT_FLIGHT);
	result->target_unit = EF_S16(target + OBJECT_ID);
	result->target_side = flight->side;
	result->x = (int16_t)x;
	result->y = (int16_t)z;
	result->hour = g_mission_hour;
	result->minute = g_mission_minute;
	result->weapon = g_hit_weapon;

	if (result->outcome == EF_STATUS_DEAD && g_current_mission != 0u)
		credit_goals(target);

	if (shooter != 0u) {
		result->shooter_mission = EF_FLIGHT_GROUP(EF_S16(shooter + OBJECT_FLIGHT))->mission_group;
		result->shooter_flight = EF_S16(shooter + OBJECT_FLIGHT);
		result->shooter_unit = EF_S16(shooter + OBJECT_ID);
		if (g_frontend_connection_mode == MODE_SINGLE && outcome == EF_STATUS_DEAD && result->shooter_mission == 0 &&
		    result->shooter_flight == 0 && EF_U8(shooter + OBJECT_COMPUTER) == 0u &&
		    g_linked_session == 0u) {
			flight = EF_FLIGHT_GROUP(EF_S16(target + OBJECT_FLIGHT));
			apply_total_adjustment_4430(0u, flight->aircraft, g_hit_was_unguided,
			                            (uint32_t)(int32_t)flight->side);
		}
	} else {
		result->shooter_mission = -1;
	}

	index = (int32_t)g_combat_result_count;
	if (g_combat_result_limit - 1 > index)
		g_combat_result_count = index + 1;
}

/* Whether the hit at X, Z lies in the target zone of OBJECT's flight. */
static int hit_in_zone(ef_addr32 object, int32_t x, int32_t z)
{
	ef_addr32 zone = EF_FLIGHT_GROUP(EF_S16(object + OBJECT_FLIGHT))->target_points;

	return zone != 0u && EF_S16(zone) == z && EF_S16(zone + 2u) == x &&
	       point_in_window_10f70(zone, EF_U8(object + OBJECT_COMPUTER)) != 0u;
}

/* Network team scoring of a hit by SHOOTER at X, Z. */
static void score_team_hit(ef_addr32 shooter, int32_t x, int32_t z)
{
	int16_t side = EF_S16(shooter + OBJECT_SIDE);
	int on_target;

	if (TEAM(side) == 0u)
		on_target = g_kots_side_bases[1].position[0] == x && g_kots_side_bases[1].position[1] == z;
	else
		on_target = g_kots_side_bases[0].position[0] == x && g_kots_side_bases[0].position[1] == z;
	if (on_target) {
		SCORE(side) = (uint16_t)(SCORE(side) + TARGET_BONUS);
		send_packet_2c(EF_U8(shooter + OBJECT_SIDE), 0, 0, 1, 0);
	} else {
		SCORE(EF_S16(shooter + OBJECT_SIDE)) = (uint16_t)(SCORE(EF_S16(shooter + OBJECT_SIDE)) - WRONG_TARGET);
	}
	send_owner_summary_56a4c();
}

/* Credit the destroy-target objectives of the current mission with DAMAGE. */
static void credit_target_goals(int16_t outcome, int16_t damage)
{
	int16_t i;
	ef_addr32 goal;

	for (i = 0; i < EF_S16(g_current_mission + MISSION_COUNT); i++) {
		goal = EF_U32(g_current_mission + MISSION_GOALS) + (uint32_t)(i * GOAL_SIZE);
		if (EF_U8(goal + GOAL_KIND) != KIND_DESTROY_TARGET)
			continue;
		EF_U8(goal + GOAL_DONE) = (uint8_t)(EF_U8(goal + GOAL_DONE) + (uint8_t)damage);
		goal = EF_U32(g_current_mission + MISSION_GOALS) + (uint32_t)(i * GOAL_SIZE);
		if (EF_U8(goal + GOAL_DONE) < DONE_FULL)
			continue;
		EF_U8(goal + GOAL_DONE) = DONE_FULL;
		if (g_frontend_connection_mode == MODE_SINGLE && outcome == EF_STATUS_DEAD && g_linked_session == 0u)
			apply_total_adjustment_4430(ADJUST_TARGET, 0u, g_hit_was_unguided, 0u);
	}
}

/* 0x110ec, 1140 bytes. Record OUTCOME (AX) with DAMAGE (DX) for a hit on
 * the ground at the pending hit position. In the campaign the hit must lie
 * on a static object (else nothing is recorded); its index and part go into
 * the record. With targets active, a network hit on a team's target scores
 * (any other hit costs), and a hit in the target zone of the player's flight
 * credits the destroy-target objectives. With tactical events on, the
 * position is also added to the event ring. */
void record_area_result(int16_t outcome, int16_t damage)
{
	int32_t x;
	int32_t z;
	ef_addr32 node;
	ef_addr32 shooter;
	ef_addr32 player;
	ef_combat_result *result;
	int16_t found;
	uint16_t index;
	int32_t count;

	x = g_hit_x;
	z = g_hit_z;
	found = 0;
	index = 0;
	if (g_campaign_step_state != 0u)
		append_tactical_ring_event((int16_t)x, (int16_t)z, 1);

	if (g_frontend_connection_mode == MODE_CAMPAIGN) {
		for (node = g_campaign_targets.head; found == 0 && node != 0u;) {
			if ((int32_t)EF_AREA(node)->position.x == x && (int32_t)EF_AREA(node)->position.y == z) {
				found = 1;
				if (g_combat_result_limit != 0)
					next_result()->target_part = (int16_t)find_entry_at_cursor_11014(node);
			} else {
				index++;
				node = EF_AREA(node)->next;
			}
		}
		if (found == 0)
			return;
	}

	if ((int16_t)g_hit_shooter != NO_SHOOTER)
		shooter = lookup_filtered_indexed_object((int16_t)g_hit_shooter);
	else
		shooter = 0;
	if (g_combat_result_limit == 0)
		return;

	result = next_result();
	result->target_mission = -1;
	result->target_kind = EF_RESULT_AREA;
	result->target_area = index;
	result->outcome = outcome;
	result->damage = damage;
	result->x = (int16_t)x;
	result->y = (int16_t)z;
	result->hour = g_mission_hour;
	result->minute = g_mission_minute;
	result->weapon = g_hit_weapon;
	if (shooter != 0u) {
		if (g_flight_world_active != 0u && hit_in_zone(shooter, x, z))
			result->on_goal = 1;
		result->shooter_mission = EF_FLIGHT_GROUP(EF_S16(shooter + OBJECT_FLIGHT))->mission_group;
		result->shooter_flight = EF_S16(shooter + OBJECT_FLIGHT);
		if (g_frontend_connection_mode == MODE_CAMPAIGN)
			result->shooter_unit = EF_S16(shooter + OBJECT_ID);
		else
			result->shooter_unit = EF_U8(shooter + OBJECT_COMPUTER);
	} else {
		result->shooter_mission = -1;
	}

	if (g_flight_world_active != 0u) {
		if (outcome == EF_STATUS_DEAD && g_hit_on_mapped_object == 0u && g_linked_session != 0u && g_kots_mode == SCORE_LOSSES &&
		    shooter != 0u)
			score_team_hit(shooter, x, z);
		player = lookup_filtered_indexed_object(g_watched_unit);
		if (player != 0u && hit_in_zone(player, x, z) && g_current_mission != 0u)
			credit_target_goals(outcome, damage);
	}

	count = (int32_t)g_combat_result_count;
	if (g_combat_result_limit - 1 > count)
		g_combat_result_count = count + 1;
}

/* Credit the objectives of the current mission that ask for NODE's group:
 * each unit of the group adds its share of 100 percent. */
static void credit_node_goals(ef_addr32 node)
{
	int16_t i;
	ef_addr32 goal;
	ef_addr32 group;
	int16_t mission;
	int16_t slot;
	int32_t share;

	for (i = 0; i < EF_S16(g_current_mission + MISSION_COUNT); i++) {
		goal = EF_U32(g_current_mission + MISSION_GOALS) + (uint32_t)(i * GOAL_SIZE);
		if (EF_U8(goal + GOAL_KIND) != KIND_KILL_FLIGHT)
			continue;
		slot = EF_S16(goal + GOAL_SLOT);
		group = GROUP(EF_S16(node + NODE_GROUP));
		mission = EF_S16(goal + GOAL_MISSION);
		if ((uint16_t)mission != EF_U16(group + GROUP_MISSION))
			continue;
		if (EF_U16(g_mission_groups + (uint32_t)(mission * ROUTE_SIZE) + (uint32_t)(slot * 2) + 1u) !=
		    EF_U16(node + NODE_GROUP))
			continue;
		share = 100 / (int32_t)EF_S16(group + GROUP_SIZE) + 1;
		EF_U8(goal + GOAL_DONE) = (uint8_t)(EF_U8(goal + GOAL_DONE) + share);
		next_result()->on_goal = 1;
		goal = EF_U32(g_current_mission + MISSION_GOALS) + (uint32_t)(i * GOAL_SIZE);
		if ((int32_t)EF_U8(goal + GOAL_DONE) > (int32_t)DONE_FULL)
			EF_U8(goal + GOAL_DONE) = DONE_FULL;
	}
}

/* 0x10a9c, 1163 bytes. Record OUTCOME (DX) with DAMAGE (BX) for the scene
 * node NODE_INDEX (AX) hit by the pending hit at 0x197c28: like 0x10750,
 * but the target is a ship or a ground unit, identified by its group. A
 * network hit by a team member scores 2 unless the unit belongs to the
 * shooter's own group, which costs 5. Kills credit the kill objectives of the
 * unit's group, and in a single game a kill by a player-flown aircraft of
 * flight 0 of mission 0 adjusts the score. */
void record_ground_unit_result(int16_t node_index, int16_t outcome, int16_t damage)
{
	ef_addr32 shooter;
	ef_addr32 node;
	ef_combat_result *result;
	ef_addr32 group;
	int32_t index;

	if ((int16_t)g_hit_shooter != NO_SHOOTER)
		shooter = lookup_filtered_indexed_object((int16_t)g_hit_shooter);
	else
		shooter = 0;
	node = lookup_scene_node(node_index);
	if (node == 0u || g_combat_result_limit == 0)
		return;

	result = next_result();
	result->outcome = outcome;
	result->damage = damage;
	if (command_code_is_group_1b(EF_U8(node + NODE_COMMAND)) != 0u)
		result->target_kind = EF_RESULT_SHIP;
	else
		result->target_kind = EF_RESULT_GROUND;
	group = GROUP(EF_S16(node + NODE_GROUP));
	result->target_mission = EF_S16(group + GROUP_MISSION);
	result->target_flight = EF_S16(node + NODE_GROUP);
	if (g_frontend_connection_mode == MODE_CAMPAIGN)
		result->target_unit = EF_S16(node + NODE_SIDE_STRENGTH);
	else
		result->target_unit = EF_U8(node + NODE_STRENGTH);
	result->target_side = EF_S16(GROUP(EF_S16(node + NODE_GROUP)) + GROUP_SLOT);
	result->x = (int16_t)g_hit_x;
	result->y = (int16_t)g_hit_z;
	result->hour = g_mission_hour;
	result->minute = g_mission_minute;
	result->weapon = g_hit_weapon;

	if (outcome == EF_STATUS_DEAD && g_linked_session != 0u && g_kots_mode == SCORE_LOSSES && shooter != 0u) {
		if ((uint16_t)EF_FLIGHT_GROUP(EF_S16(shooter + OBJECT_FLIGHT))->side != EF_U16(node + NODE_OWNER)) {
			SCORE(EF_S16(shooter + OBJECT_SIDE)) = (uint16_t)(SCORE(EF_S16(shooter + OBJECT_SIDE)) + NODE_SCORE);
			send_packet_2c(EF_U8(shooter + OBJECT_SIDE), 0, 0, 1, 0);
		} else {
			SCORE(EF_S16(shooter + OBJECT_SIDE)) = (uint16_t)(SCORE(EF_S16(shooter + OBJECT_SIDE)) - NODE_PENALTY);
		}
	}
	if (outcome == EF_STATUS_DEAD && g_current_mission != 0u)
		credit_node_goals(node);

	if (shooter != 0u) {
		result->shooter_mission = EF_FLIGHT_GROUP(EF_S16(shooter + OBJECT_FLIGHT))->mission_group;
		result->shooter_flight = EF_S16(shooter + OBJECT_FLIGHT);
		if (g_frontend_connection_mode == MODE_CAMPAIGN)
			result->shooter_unit = EF_S16(shooter + OBJECT_ID);
		else
			result->shooter_unit = EF_U8(shooter + OBJECT_COMPUTER);
		if (g_frontend_connection_mode == MODE_SINGLE && outcome == EF_STATUS_DEAD) {
			if (result->shooter_mission == 0 && result->shooter_flight == 0 &&
			    EF_U8(shooter + OBJECT_COMPUTER) == 0u && g_linked_session == 0u) {
				group = GROUP(EF_S16(node + NODE_GROUP));
				apply_total_adjustment_4430(ADJUST_GROUND, EF_U8(group + GROUP_SIDE), g_hit_was_unguided,
				                            (uint32_t)(int32_t)EF_S16(group + GROUP_SLOT));
			}
		}
	} else {
		result->shooter_mission = -1;
	}

	index = (int32_t)g_combat_result_count;
	if (g_combat_result_limit - 1 > index)
		g_combat_result_count = index + 1;
}

static uint8_t read8(ef_addr32 address)
{
    return *(const uint8_t *)ef_guest_memory_ptr(address);
}

static uint16_t read16(ef_addr32 address)
{
    return (uint16_t)((uint16_t)read8(address) |
                      ((uint16_t)read8(address + 1u) << 8));
}

static void write8(ef_addr32 address, uint8_t value)
{
    *(uint8_t *)ef_guest_memory_ptr(address) = value;
}

static void write16(ef_addr32 address, uint16_t value)
{
    write8(address, (uint8_t)value);
    write8(address + 1u, (uint8_t)(value >> 8));
}

/* 0x10f28, 71 bytes: the four exact unsigned AX command cases
 * leave, swap/negate or negate two packed words in place. */
void transform_runtime_word_pair(uint16_t mode, ef_addr32 a, ef_addr32 b)
{
    uint16_t first = read16(a);
    uint16_t second = read16(b);
    switch (mode) {
    case 1:
        write16(a, (uint16_t)(0u - second));
        write16(b, first);
        break;
    case 2:
        write16(a, (uint16_t)(0u - first));
        write16(b, (uint16_t)(0u - second));
        break;
    case 3:
        write16(a, second);
        write16(b, (uint16_t)(0u - first));
        break;
    default:
        break;
    }
}
