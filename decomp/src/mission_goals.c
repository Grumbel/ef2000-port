/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The goals of a quick-combat mission and the end of the mission once they
 * are met (or can no longer be met). */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define PLAYER_SELECTOR EF_S32(0x001f71c8u) /* unit index in the high word */
#define GAME_MODE_CAMPAIGN 1u

/* The mission clock (hours, minutes, seconds) and its value when the
 * time limit started. */
#define DAY_SECONDS 86400
#define END_DELAY 10

/* Progress of the current mission. */

/* The goal block of the mission. */
#define GOAL_MINUTES 0x00u /* s16, time to survive */
#define GOAL_SECONDS 0x02u /* s16 */
#define GOAL_COUNT 0x04u   /* s16 */
#define GOAL_END 0x06u     /* u16, end the mission once decided */
#define GOAL_PERCENT 0x08u /* s16, required share of destroyed targets */
#define GOAL_LIST 0x0au    /* 0x2c-byte goal records */
#define GOAL_SIZE 0x2cu

/* Goal record fields. */
#define GOAL_KIND 0x00u     /* byte */
#define GOAL_STATIONS 0x01u /* s16 count, then up to 20 s16 station numbers */
#define GOAL_REQUIRED 0x05u /* s16, required percent of a target group */
#define GOAL_DONE 0x2bu     /* byte, percent done */

#define KIND_LAND 0u        /* stop on the ground */
#define KIND_LOW 1u         /* stay airborne below 40 units */
#define KIND_GROUP 2u       /* destroy part of a group */
#define KIND_TARGET 3u      /* destroy a target */
#define KIND_UNARMED 4u     /* fail once the listed stores are spent */
#define KIND_TOUCHDOWN 5u   /* land after the order */
#define DONE 100u
#define MAX_STATIONS 20

/* Player object fields. */
#define OBJECT_SPEED 0x12u    /* int32 */
#define OBJECT_FLAGS 0x24u    /* byte */
#define OBJECT_ALTITUDE 0x59u /* double, negative up */
#define OBJECT_WHEELS 0x18au  /* byte */
#define OBJECT_GROUNDED 0x18du /* byte */
#define OBJECT_ROUNDS(station) (0x19cu + (uint32_t)((int32_t)(station) * 3))
#define FLAG_DYING 0x04u
#define TAXI_SPEED 6
#define LOW_ALTITUDE -40.0

/* Rounds in flight, linked through +0x34 between the head and the
 * sentinel record. */
#define ROUND_NEXT 0x34u
#define ROUND_OWNER 0x4bu

#define TEXT_TARGET_DESTROYED 0x00130befu /* "ZIEL ZERSTORT! ..." */
#define TEXT_ENOUGH_KILLS 0x00130c1du     /* "GENUG FIENDE ZERSTORT! ..." */
#define TEXT_LEVEL_COMPLETE 0x00130c53u   /* "NIVEAU KOMPLETT! SPITZE!" */
#define TEXT_ORDER_DONE 0x00130c6cu       /* "BEFEHL GESCHAFFT! SEHR GUT!" */
#define TEXT_NO_WEAPONS 0x00130c88u       /* "BEFAHL VERSAGST! KEINE WAFFE UBRIG!" */

static ef_addr32 player_object(void)
{
	return lookup_filtered_indexed_object((int16_t)(PLAYER_SELECTOR >> 16));
}

static int32_t clock_seconds(void)
{
	return (int16_t)g_mission_hour * 3600 + (int16_t)g_mission_minute * 60 + (int16_t)g_mission_second;
}

/* Whether the time limit of the mission is still running. */
static int time_left(ef_addr32 goals)
{
	if (g_mission_clock_restart != 0u) {
		g_goal_start_hours = g_mission_hour;
		g_goal_start_minutes = g_mission_minute;
		g_mission_clock_restart = 0;
		g_goal_start_seconds = g_mission_second;
	}
	if ((int16_t)g_mission_minute - g_goal_start_minutes < EF_S16(goals + GOAL_MINUTES))
		return 1;
	if (g_mission_minute == (uint16_t)g_goal_start_minutes &&
	    (int16_t)g_mission_second - g_goal_start_seconds < EF_S16(goals + GOAL_SECONDS))
		return 1;
	if (g_frontend_connection_mode == GAME_MODE_CAMPAIGN)
		g_arcade_mission_won = 1;
	return 0;
}

static void mark_done(ef_addr32 goal)
{
	if (EF_U8(goal + GOAL_DONE) == 0u)
		EF_U8(goal + GOAL_DONE) = DONE;
}

/* Whether none of the listed stations has rounds left (the gun counts
 * when it is the only one listed). */
static int16_t stores_spent(ef_addr32 player, ef_addr32 goal)
{
	int16_t spent = 1;
	int16_t i;
	int32_t station;

	for (i = MAX_STATIONS; i >= 1; i--) {
		station = EF_S16(goal + GOAL_STATIONS + (uint32_t)((int32_t)i * 2));
		if (station > -1 && EF_S16(player + OBJECT_ROUNDS(station)) > 0)
			spent = 0;
	}
	if (EF_S16(goal + GOAL_STATIONS) == 1 && g_player_gun_rounds > 0)
		spent = 0;
	return spent;
}

/* Whether a round of the player is still in flight. */
static int round_in_flight(void)
{
	ef_addr32 round;
	ef_addr32 next;
	int found = 0;

	for (round = EF_U32(g_object_list_head + ROUND_NEXT); round != g_object_list_end; round = next) {
		next = EF_U32(round + ROUND_NEXT);
		if (player_object() == EF_U32(round + ROUND_OWNER))
			found = 1;
	}
	return found;
}

/* 0x11820, 1265 bytes. Check the goals of the current mission each frame.
 * Until the mission is decided, every goal must hold: the time limit has
 * run out, the player has stopped on the ground (kind 0), stays below
 * 40 units (1), has destroyed the required share of a group or of all
 * groups (2, GOAL_PERCENT), the target (3) or has touched down after the
 * order (5); goals reaching their mark get 100 percent, and the first
 * destroyed target and quota are announced. Kind 4 fails the mission when
 * the listed stores are spent and no round is in flight. Once decided, the
 * flight menu (or the network handshake 0x56bdc) follows ten seconds
 * later when GOAL_END is set. */
void check_mission_goals(void)
{
	ef_addr32 player;
	ef_addr32 goal;
	uint8_t complete = 1;
	uint8_t groups_met = 1;
	int16_t group_percent = 0;
	int16_t groups = 0;
	int16_t spent = 0;
	int16_t i;
	int32_t now;

	player = player_object();
	if (player == 0u || g_flight_finished != 0u || g_current_mission == 0u)
		return;

	if (g_mission_decided == 0u) {
		if (EF_S16(g_current_mission + GOAL_MINUTES) > 0 || EF_S16(g_current_mission + GOAL_SECONDS) > 0) {
			if (time_left(g_current_mission))
				complete = 0;
		}
		for (i = 0; i < EF_S16(g_current_mission + GOAL_COUNT); i++) {
			goal = EF_U32(g_current_mission + GOAL_LIST) + (uint32_t)((int32_t)i * GOAL_SIZE);
			switch (EF_U8(goal + GOAL_KIND)) {
			case KIND_LAND:
				if (EF_U8(player + OBJECT_GROUNDED) == 0u || g_left_engine_running != 0u || g_right_engine_running != 0u ||
				    EF_S32(player + OBJECT_SPEED) >= TAXI_SPEED || (EF_U8(player + OBJECT_FLAGS) & FLAG_DYING) != 0u)
					complete = 0;
				else
					mark_done(goal);
				break;
			case KIND_LOW:
				if (EF_U8(player + OBJECT_GROUNDED) == 1u || EF_F64(player + OBJECT_ALTITUDE) > LOW_ALTITUDE)
					complete = 0;
				else
					mark_done(goal);
				break;
			case KIND_GROUP:
				if ((int16_t)EF_U8(goal + GOAL_DONE) < EF_S16(goal + GOAL_REQUIRED))
					groups_met = 0;
				groups++;
				group_percent = (int16_t)(group_percent + EF_U8(goal + GOAL_DONE));
				break;
			case KIND_TARGET:
				if ((int16_t)EF_U8(goal + GOAL_DONE) < EF_S16(g_current_mission + GOAL_PERCENT)) {
					if (g_frontend_connection_mode != GAME_MODE_CAMPAIGN)
						complete = 0;
				} else if (g_mission_target_reported == 0u) {
					configure_navigation_record(TEXT_TARGET_DESTROYED);
					g_mission_target_reported = 1;
				}
				break;
			case KIND_UNARMED:
				spent = stores_spent(player, goal);
				break;
			case KIND_TOUCHDOWN:
				if (EF_U8(player + OBJECT_WHEELS) != 0u) {
					g_mission_landing_allowed = 1;
					complete = 0;
				} else if (g_mission_landing_allowed != 0u) {
					mark_done(goal);
				} else {
					complete = 0;
				}
				break;
			}
		}

		if (groups > 0 && g_mission_quota_reported == 0u) {
			if (groups_met != 0u || (EF_S16(g_current_mission + GOAL_PERCENT) < 100 &&
			                         group_percent / groups >= EF_S16(g_current_mission + GOAL_PERCENT))) {
				configure_navigation_record(TEXT_ENOUGH_KILLS);
				g_mission_quota_reported = 1;
			} else {
				complete = 0;
			}
		}
	}

	if (complete == 0u && spent == 0)
		return;
	if (g_mission_decided == 0u) {
		g_mission_decided_at = clock_seconds();
		if (complete != 0u) {
			if (g_frontend_connection_mode != GAME_MODE_CAMPAIGN)
				configure_navigation_record(TEXT_ORDER_DONE);
			else if (g_campaign_ended == 0u)
				configure_navigation_record(TEXT_LEVEL_COMPLETE);
			g_mission_decided = 1;
			g_mission_clock_restart = 1;
		} else if (spent != 0 && !round_in_flight()) {
			configure_navigation_record(TEXT_NO_WEAPONS);
			g_mission_decided = 1;
			g_mission_clock_restart = 1;
		}
	}

	if (EF_U16(g_current_mission + GOAL_END) == 0u)
		return;
	now = clock_seconds();
	if (now < g_mission_decided_at)
		now += DAY_SECONDS;
	if (now - g_mission_decided_at > END_DELAY) {
		if (g_network_game == 0u) {
			run_flight_menu_19a80();
			EF_U16(g_current_mission + GOAL_END) = 0;
		} else {
			announce_ready_56bdc();
		}
	}
}

/* 0x11770, 100 bytes. Whether UNIT of FLIGHT of MISSION was destroyed. Always
 * true once the campaign has ended. */
uint32_t unit_was_destroyed(uint32_t mission, uint32_t flight, uint32_t unit)
{
    int16_t i;

    if (g_campaign_ended != 0)
        return 1;
    for (i = 0; (int32_t)i < (int32_t)g_combat_result_count; i++) {
        const ef_combat_result *result = EF_COMBAT_RESULT(i);

        if (result->target_mission == (int16_t)mission && result->target_flight == (int16_t)flight &&
            result->target_unit == (int16_t)unit && result->outcome == EF_STATUS_DEAD)
            return 1;
    }
    return 0;
}

/* 0x117d4, 75 bytes. Is there an entry (0x2c bytes each, count word +4, array dword +0xa) with byte 0 clear
 * and byte +0x2b not 100? */
uint8_t has_free_entry_117d4(void)
{
    ef_addr32 table = g_current_mission;
    uint8_t result = 0;
    if (table == 0)
        return 0;
    {
        int16_t i;
        for (i = 0; i < (int16_t)EF_U16(table + 4u); ++i) {
            ef_addr32 entry = EF_U32(table + 0xau) + (uint32_t)(int32_t)i * 0x2cu;
            if (EF_U8(entry) == 0 && EF_U8(entry + 0x2bu) != 100u) {
                result = 1;
                break;
            }
        }
    }
    g_current_mission = table;
    return result;
}
