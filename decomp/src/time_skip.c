/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Skipping mission time forward in fixed steps. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define SKIP_TO_START EF_U8(0x001f9010u)  /* skip to the player's start time */
#define SKIP_SCREEN_DONE 0xdcu

#define MISSION_CLOCK 0x0012583cu
#define STEP F64(0x0012b064u)          /* seconds per step */
#define TICKS_PER_SECOND F64(0x001886c8u)
#define CONTROL_SKIP 3000u

#define NO_FLIGHT 0xff

#define PAIR_SIZE 5u

#define MSG_CANNOT_SKIP EF_LOCALIZED(0x0012f3d3u)     /* "KANN NICHT ZEITSCHWANZEN" */
#define MSG_THREATENED EF_LOCALIZED(0x0012f414u)      /* "KANN NICHT SCHWANZEN - UNTER ANDROHUNGUNG" */
#define MSG_SKIP_TO_START EF_LOCALIZED(0x0013293eu)   /* "SPRUNG ZUM STARTZEITPUNKT" */
#define SKIP_PICTURE 0x001886bcu        /* "eficon2.lbm" */
#define SKIP_PICTURE_DEST 0x0040c958u

static int skips_to_start(void)
{
	return g_message_filter != 0u && g_watched_group != NO_FLIGHT;
}

static uint8_t refuse(ef_addr32 message)
{
	configure_navigation_record(message);
	g_time_skip_running = 0;
	return 0;
}

/* 0x7e8c0, 1035 bytes. Skip up to LIMIT (EAX) seconds of mission time in
 * steps of STEP (30) seconds. The local player of a network game, an invalid
 * scene slot, an aborted skip or players that fail to sync refuse with a
 * message. Each step moves every flight, follower, table and tracked pair
 * on and advances the mission clock, until a threat or abort stops it.
 * With SKIP_TO_START the progress runs from the mission clock to the start
 * clock of the current flight. Afterwards visible flights are placed (and
 * network flights of this player sent). Returns 1 once skipped. */
uint8_t skip_time_7e8c0(int32_t limit)
{
	int32_t start;
	int32_t target;
	int32_t elapsed;
	uint8_t stop;
	int16_t i;

	g_time_skip_running = 1;
	start = 0;
	target = 0;
	if (skips_to_start()) {
		start = clock_words_to_seconds(MISSION_CLOCK);
		target = clock_words_to_seconds(ef_guest_address(EF_WAYPOINT(EF_FLIGHT_GROUP(g_watched_group), 0)->time));
	}
	if (g_local_player != 0u)
		return refuse(MSG_CANNOT_SKIP);

	g_skip_screen = 0;
	stop = 0;
	g_time_skip_blocked = 0;
	elapsed = 0;
	if (scene_slot_valid() != 0u)
		return refuse(MSG_THREATENED);
	for (i = 0; i < g_flight_count; i++)
		run_owner_action_15af0((uint32_t)(int32_t)i, 1u);
	if (g_time_skip_blocked != 0u)
		return refuse(MSG_THREATENED);
	if (g_network_game != 0u && sync_players_7e758() == 0u)
		return refuse(MSG_CANNOT_SKIP);

	for (i = 0; i < g_flight_count; i++)
		deactivate_flight(i);
	reset_radio_messages();
	store_runtime_control_word(CONTROL_SKIP);
	draw_iff_to_buffer_c36b4(SKIP_PICTURE, 0x27u, 0u, 0x23u, 0x1eu, SKIP_PICTURE_DEST);
	if (skips_to_start() && start != target)
		start_progress(g_tactical_display_mode, MSG_SKIP_TO_START, (uint32_t)start, (uint32_t)target);
	flush_pending_bytes_a3f30();

	while (limit > elapsed && stop == 0u) {
		if (skips_to_start() && start != target)
			show_progress(g_tactical_display_mode, elapsed + start);
		if (g_active_group != NO_FLIGHT) {
			for (i = 0; i < 3; i++)
				g_player_position[i] = EF_FLIGHT_GROUP(g_active_group)->position[i];
		}
		stop = scene_slot_valid();
		if (g_time_skip_blocked == 1u)
			stop = 1;
		if (stop != 0u)
			continue;

		for (i = 0; i < g_flight_count; i++)
			step_flight(i, STEP, 1u);
		for (i = 0; i < g_ground_site_count; i++)
			step_ground_site(i, STEP, 1u);
		for (i = 0; i < g_table_slot_count; i++)
			update_table_slots_8f4c((uint8_t)i);
		for (i = 0; i < g_tracked_pair_count; i++)
			update_tracked_pair_759c(EF_S16(g_tracked_pairs + (uint32_t)((int32_t)i * PAIR_SIZE) + 1u));
		refresh_owner_entries_544f8();
		elapsed = (int32_t)truncate_9d72c((double)elapsed + STEP);
		advance_clock_ticks_407c4(MISSION_CLOCK, (int16_t)(int32_t)truncate_9d72c(STEP * TICKS_PER_SECOND));
	}

	for (i = 0; i < g_flight_count; i++) {
		if (flight_near_any_player(i) != 0u)
			place_group_members_2e184(i);
		else if (g_network_game != 0u && g_local_player == EF_FLIGHT_GROUP(i)->owner)
			send_unit_state_packet_54c10((uint32_t)(int32_t)i);
		else
			continue;
		send_pending_packets(0u);
		wait_for_counter_15f748(1);
	}
	flush_pending_bytes_a3f30();
	g_skip_screen = SKIP_SCREEN_DONE;
	g_time_skip_running = 0;
	return 1u;
}
