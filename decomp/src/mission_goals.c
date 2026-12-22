/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The goals of a quick-combat mission and the end of the mission once they
 * are met (or can no longer be met). */

#include "ef_abi.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define PLAYER_SELECTOR EF_S32(0x001f71c8u) /* unit index in the high word */
#define MENU_DONE EF_U16(0x00126518u)
#define GAME_MODE EF_U8(0x00125846u)
#define GAME_MODE_CAMPAIGN 1u
#define CAMPAIGN_ENDED EF_U8(0x00132ac2u)
#define NETWORK_GAME EF_U8(0x00127da9u)
#define PLAYER_CRASHED EF_U8(0x001a363fu)
#define PLAYER_EJECTED EF_U8(0x001a3638u)
#define GUN_ROUNDS EF_S16(0x0020f19eu)

/* The mission clock (hours, minutes, seconds) and its value when the
 * time limit started. */
#define CLOCK_HOURS EF_S16(0x0012583cu)
#define CLOCK_MINUTES 0x0012583eu
#define CLOCK_SECONDS 0x00125840u
#define START_HOURS EF_U16(0x00197c30u)
#define START_MINUTES 0x00197c32u
#define START_SECONDS 0x00197c34u
#define DAY_SECONDS 86400
#define END_DELAY 10

/* Progress of the current mission. */
#define MISSION_DECIDED EF_U8(0x0012651eu)
#define RESTART_CLOCK EF_U8(0x00121ec1u)
#define QUOTA_REPORTED EF_U8(0x00121ec2u)
#define LANDING_ALLOWED EF_U8(0x00121ec3u)
#define TARGET_REPORTED EF_U8(0x00121ec4u)
#define ARCADE_WON EF_U8(0x00121ec5u)
#define DECIDED_AT EF_S32(0x00197c20u) /* clock in seconds */

/* The goal block of the mission. */
#define GOALS EF_U32(0x001379c4u)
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
#define ROUND_HEAD EF_U32(0x0020f160u)
#define ROUND_END EF_U32(0x0020f164u)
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
	return CLOCK_HOURS * 3600 + EF_S16(CLOCK_MINUTES) * 60 + EF_S16(CLOCK_SECONDS);
}

/* Whether the time limit of the mission is still running. */
static int time_left(ef_addr32 goals)
{
	if (RESTART_CLOCK != 0u) {
		START_HOURS = EF_U16(0x0012583cu);
		EF_U16(START_MINUTES) = EF_U16(CLOCK_MINUTES);
		RESTART_CLOCK = 0;
		EF_U16(START_SECONDS) = EF_U16(CLOCK_SECONDS);
	}
	if (EF_S16(CLOCK_MINUTES) - EF_S16(START_MINUTES) < EF_S16(goals + GOAL_MINUTES))
		return 1;
	if (EF_U16(CLOCK_MINUTES) == EF_U16(START_MINUTES) &&
	    EF_S16(CLOCK_SECONDS) - EF_S16(START_SECONDS) < EF_S16(goals + GOAL_SECONDS))
		return 1;
	if (GAME_MODE == GAME_MODE_CAMPAIGN)
		ARCADE_WON = 1;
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
	if (EF_S16(goal + GOAL_STATIONS) == 1 && GUN_ROUNDS > 0)
		spent = 0;
	return spent;
}

/* Whether a round of the player is still in flight. */
static int round_in_flight(void)
{
	ef_addr32 round;
	ef_addr32 next;
	int found = 0;

	for (round = EF_U32(ROUND_HEAD + ROUND_NEXT); round != ROUND_END; round = next) {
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
void check_mission_goals_11820(void)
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
	if (player == 0u || MENU_DONE != 0u || GOALS == 0u)
		return;

	if (MISSION_DECIDED == 0u) {
		if (EF_S16(GOALS + GOAL_MINUTES) > 0 || EF_S16(GOALS + GOAL_SECONDS) > 0) {
			if (time_left(GOALS))
				complete = 0;
		}
		for (i = 0; i < EF_S16(GOALS + GOAL_COUNT); i++) {
			goal = EF_U32(GOALS + GOAL_LIST) + (uint32_t)((int32_t)i * GOAL_SIZE);
			switch (EF_U8(goal + GOAL_KIND)) {
			case KIND_LAND:
				if (EF_U8(player + OBJECT_GROUNDED) == 0u || PLAYER_CRASHED != 0u || PLAYER_EJECTED != 0u ||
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
				if ((int16_t)EF_U8(goal + GOAL_DONE) < EF_S16(GOALS + GOAL_PERCENT)) {
					if (GAME_MODE != GAME_MODE_CAMPAIGN)
						complete = 0;
				} else if (TARGET_REPORTED == 0u) {
					configure_navigation_record(TEXT_TARGET_DESTROYED);
					TARGET_REPORTED = 1;
				}
				break;
			case KIND_UNARMED:
				spent = stores_spent(player, goal);
				break;
			case KIND_TOUCHDOWN:
				if (EF_U8(player + OBJECT_WHEELS) != 0u) {
					LANDING_ALLOWED = 1;
					complete = 0;
				} else if (LANDING_ALLOWED != 0u) {
					mark_done(goal);
				} else {
					complete = 0;
				}
				break;
			}
		}

		if (groups > 0 && QUOTA_REPORTED == 0u) {
			if (groups_met != 0u || (EF_S16(GOALS + GOAL_PERCENT) < 100 &&
			                         group_percent / groups >= EF_S16(GOALS + GOAL_PERCENT))) {
				configure_navigation_record(TEXT_ENOUGH_KILLS);
				QUOTA_REPORTED = 1;
			} else {
				complete = 0;
			}
		}
	}

	if (complete == 0u && spent == 0)
		return;
	if (MISSION_DECIDED == 0u) {
		DECIDED_AT = clock_seconds();
		if (complete != 0u) {
			if (GAME_MODE != GAME_MODE_CAMPAIGN)
				configure_navigation_record(TEXT_ORDER_DONE);
			else if (CAMPAIGN_ENDED == 0u)
				configure_navigation_record(TEXT_LEVEL_COMPLETE);
			MISSION_DECIDED = 1;
			RESTART_CLOCK = 1;
		} else if (spent != 0 && !round_in_flight()) {
			configure_navigation_record(TEXT_NO_WEAPONS);
			MISSION_DECIDED = 1;
			RESTART_CLOCK = 1;
		}
	}

	if (EF_U16(GOALS + GOAL_END) == 0u)
		return;
	now = clock_seconds();
	if (now < DECIDED_AT)
		now += DAY_SECONDS;
	if (now - DECIDED_AT > END_DELAY) {
		if (NETWORK_GAME == 0u) {
			run_flight_menu_19a80();
			EF_U16(GOALS + GOAL_END) = 0;
		} else {
			announce_ready_56bdc();
		}
	}
}
