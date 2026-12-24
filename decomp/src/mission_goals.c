/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The goals of an arcade or quick-combat mission and the end of the mission once they
 * are met (or can no longer be met). */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define PLAYER_SELECTOR EF_S32(0x001f71c8u) /* unit index in the high word */
#define GAME_MODE_ARCADE 1u

/* The mission clock (hours, minutes, seconds) and its value when the
 * time limit started. */
#define DAY_SECONDS 86400
#define END_DELAY 10

#define DONE 100u
#define MAX_STATIONS 20

/* Player object fields. */
#define OBJECT_SPEED 0x12u    /* int32 */
#define OBJECT_FLAGS 0x24u    /* byte */
#define OBJECT_ALTITUDE 0x59u /* double, negative up */
#define OBJECT_ON_TANKER 0x18au /* byte */
#define OBJECT_GROUNDED 0x18du /* byte */
#define OBJECT_ROUNDS(station) (0x19cu + (uint32_t)((int32_t)(station) * 3))
#define FLAG_DYING 0x04u
#define TAXI_SPEED 6
#define SAFE_ALTITUDE -40.0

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
static int time_left(void)
{
	if (g_mission_clock_restart != 0u) {
		g_goal_start_hours = g_mission_hour;
		g_goal_start_minutes = g_mission_minute;
		g_mission_clock_restart = 0;
		g_goal_start_seconds = g_mission_second;
	}
	if ((int16_t)g_mission_minute - g_goal_start_minutes < EF_MISSION_GOALS->minutes)
		return 1;
	if (g_mission_minute == (uint16_t)g_goal_start_minutes &&
	    (int16_t)g_mission_second - g_goal_start_seconds < EF_MISSION_GOALS->seconds)
		return 1;
	if (g_frontend_connection_mode == GAME_MODE_ARCADE)
		g_arcade_mission_won = 1;
	return 0;
}

static void mark_done(ef_mission_goal *goal)
{
	if (goal->done == 0u)
		goal->done = DONE;
}

/* Whether none of the listed stations has rounds left (the gun counts
 * when it is the only one listed). */
static int16_t stores_spent(ef_addr32 player, const ef_mission_goal *goal)
{
	int16_t spent = 1;
	int16_t i;
	int32_t station;

	for (i = MAX_STATIONS; i >= 1; i--) {
		station = goal->of.stores[i];
		if (station > -1 && EF_S16(player + OBJECT_ROUNDS(station)) > 0)
			spent = 0;
	}
	if (goal->of.stores[0] == 1 && g_player_gun_rounds > 0)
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

/* 0x11820, 1265 bytes. Check the goals of the mission each frame. Until the
 * mission is decided, every goal must hold: the time to survive is over, the
 * player has landed and stopped, has taken off, has destroyed the required
 * share of each flight or of all of them, has destroyed the target and has
 * left the tanker after being on it. Goals that are reached get 100 percent;
 * the first destroyed target and enough destroyed flights are announced. The
 * mission fails when the stores of a NO_AMMO goal are spent and no round of
 * the player is in flight. Once decided, the flight menu (or the network
 * handshake 0x56bdc) follows ten seconds later when the goals end the
 * mission. */
void check_mission_goals(void)
{
	ef_addr32 player;
	ef_mission_goal *goal;
	uint8_t complete = 1;
	uint8_t groups_met = 1;
	int16_t group_percent = 0;
	int16_t groups = 0;
	int16_t spent = 0;
	int16_t i;
	int32_t now;

	player = player_object();
	if (player == 0u || g_flight_finished != 0u || g_mission_goals == 0u)
		return;

	if (g_mission_decided == 0u) {
		if (EF_MISSION_GOALS->minutes > 0 || EF_MISSION_GOALS->seconds > 0) {
			if (time_left())
				complete = 0;
		}
		for (i = 0; i < EF_MISSION_GOALS->count; i++) {
			goal = EF_MISSION_GOAL(i);
			switch (goal->kind) {
			case EF_GOAL_LANDED:
				if (EF_U8(player + OBJECT_GROUNDED) == 0u || g_left_engine_running != 0u || g_right_engine_running != 0u ||
				    EF_S32(player + OBJECT_SPEED) >= TAXI_SPEED || (EF_U8(player + OBJECT_FLAGS) & FLAG_DYING) != 0u)
					complete = 0;
				else
					mark_done(goal);
				break;
			case EF_GOAL_TAKEN_OFF:
				if (EF_U8(player + OBJECT_GROUNDED) == 1u || EF_F64(player + OBJECT_ALTITUDE) > SAFE_ALTITUDE)
					complete = 0;
				else
					mark_done(goal);
				break;
			case EF_GOAL_KILLED:
				if ((int16_t)goal->done < goal->of.killed.percent)
					groups_met = 0;
				groups++;
				group_percent = (int16_t)(group_percent + goal->done);
				break;
			case EF_GOAL_TARGET:
				if ((int16_t)goal->done < EF_MISSION_GOALS->percent) {
					if (g_frontend_connection_mode != GAME_MODE_ARCADE)
						complete = 0;
				} else if (g_mission_target_reported == 0u) {
					configure_navigation_record(TEXT_TARGET_DESTROYED);
					g_mission_target_reported = 1;
				}
				break;
			case EF_GOAL_NO_AMMO:
				spent = stores_spent(player, goal);
				break;
			case EF_GOAL_REFUEL:
				if (EF_U8(player + OBJECT_ON_TANKER) != 0u) {
					g_mission_refuelling = 1;
					complete = 0;
				} else if (g_mission_refuelling != 0u) {
					mark_done(goal);
				} else {
					complete = 0;
				}
				break;
			}
		}

		if (groups > 0 && g_mission_quota_reported == 0u) {
			if (groups_met != 0u || (EF_MISSION_GOALS->percent < 100 &&
			                         group_percent / groups >= EF_MISSION_GOALS->percent)) {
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
			if (g_frontend_connection_mode != GAME_MODE_ARCADE)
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

	if (EF_MISSION_GOALS->ends_mission == 0u)
		return;
	now = clock_seconds();
	if (now < g_mission_decided_at)
		now += DAY_SECONDS;
	if (now - g_mission_decided_at > END_DELAY) {
		if (g_network_game == 0u) {
			run_flight_menu_19a80();
			EF_MISSION_GOALS->ends_mission = 0;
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

/* 0x117d4, 75 bytes. Whether the mission asks for a landing that has not been
 * done. */
uint8_t landing_goal_unmet(void)
{
    int16_t i;

    if (g_mission_goals == 0)
        return 0;
    for (i = 0; i < EF_MISSION_GOALS->count; ++i) {
        if (EF_MISSION_GOAL(i)->kind == EF_GOAL_LANDED && EF_MISSION_GOAL(i)->done != DONE)
            return 1;
    }
    return 0;
}
