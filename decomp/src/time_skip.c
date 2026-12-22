/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Skipping mission time forward in fixed steps. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define SKIP_TO_START EF_U8(0x001f9010u)  /* skip to the player's start time */
#define SKIP_ABORT EF_U8(0x001f9011u)
#define SKIP_SCREEN EF_U8(0x001f8d58u)
#define SKIP_SCREEN_DONE 0xdcu

#define MISSION_CLOCK 0x0012583cu
#define STEP F64(0x0012b064u)          /* seconds per step */
#define TICKS_PER_SECOND F64(0x001886c8u)
#define CONTROL_SKIP 3000u

#define NO_FLIGHT 0xff
#define FLIGHT_SIZE 0xcau
#define FLIGHT_OWNER 0x00u  /* byte, player of a network flight */
#define FLIGHT_VIEW 0x61u   /* six dwords */
#define FLIGHT_CLOCK 0x8au  /* dword, record with the start clock at +0x10 */
#define VIEW 0x001a3020u

#define PAIR_SIZE 5u

#define MSG_CANNOT_SKIP 0x0012f3d3u     /* "KANN NICHT ZEITSCHWANZEN" */
#define MSG_THREATENED 0x0012f414u      /* "KANN NICHT SCHWANZEN - UNTER ANDROHUNGUNG" */
#define MSG_SKIP_TO_START 0x0013293eu   /* "SPRUNG ZUM STARTZEITPUNKT" */
#define SKIP_PICTURE 0x001886bcu        /* "eficon2.lbm" */
#define SKIP_PICTURE_DEST 0x0040c958u

static ef_addr32 flight(int32_t i)
{
	return g_group_table + (uint32_t)(i * (int32_t)FLIGHT_SIZE);
}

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
	ef_addr32 view;

	g_time_skip_running = 1;
	start = 0;
	target = 0;
	if (skips_to_start()) {
		start = clock_words_to_seconds(MISSION_CLOCK);
		target = clock_words_to_seconds(EF_U32(flight(g_watched_group) + FLIGHT_CLOCK) + 0x10u);
	}
	if (g_local_player != 0u)
		return refuse(MSG_CANNOT_SKIP);

	SKIP_SCREEN = 0;
	stop = 0;
	SKIP_ABORT = 0;
	elapsed = 0;
	if (scene_slot_valid() != 0u)
		return refuse(MSG_THREATENED);
	for (i = 0; i < g_unit_count; i++)
		run_owner_action_15af0((uint32_t)(int32_t)i, 1u);
	if (SKIP_ABORT != 0u)
		return refuse(MSG_THREATENED);
	if (g_network_game != 0u && sync_players_7e758() == 0u)
		return refuse(MSG_CANNOT_SKIP);

	for (i = 0; i < g_unit_count; i++)
		reset_grid_cell_state(i);
	reset_queue_46038();
	store_runtime_control_word(CONTROL_SKIP);
	draw_iff_to_buffer_c36b4(SKIP_PICTURE, 0x27u, 0u, 0x23u, 0x1eu, SKIP_PICTURE_DEST);
	if (skips_to_start() && start != target)
		start_transfer_985b0(g_tactical_display_mode, MSG_SKIP_TO_START, (uint32_t)start, (uint32_t)target);
	flush_pending_bytes_a3f30();

	while (limit > elapsed && stop == 0u) {
		if (skips_to_start() && start != target)
			update_progress_985f4(g_tactical_display_mode, elapsed + start);
		if (g_active_group != NO_FLIGHT) {
			view = flight(g_active_group) + FLIGHT_VIEW;
			for (i = 0; i < 6; i++)
				EF_U32(VIEW + (uint32_t)i * 4u) = EF_U32(view + (uint32_t)i * 4u);
		}
		stop = scene_slot_valid();
		if (SKIP_ABORT == 1u)
			stop = 1;
		if (stop != 0u)
			continue;

		for (i = 0; i < g_unit_count; i++)
			step_grid_cell_2e740(i, STEP, 1u);
		for (i = 0; i < g_map_row_count; i++)
			update_follower_37eac(i, STEP, 1u);
		for (i = 0; i < g_table_slot_count; i++)
			update_table_slots_8f4c((uint8_t)i);
		for (i = 0; i < g_tracked_pair_count; i++)
			update_tracked_pair_759c(EF_S16(g_tracked_pairs + (uint32_t)((int32_t)i * PAIR_SIZE) + 1u));
		refresh_owner_entries_544f8();
		elapsed = (int32_t)truncate_9d72c((double)elapsed + STEP);
		advance_clock_ticks_407c4(MISSION_CLOCK, (int16_t)(int32_t)truncate_9d72c(STEP * TICKS_PER_SECOND));
	}

	for (i = 0; i < g_unit_count; i++) {
		if (grid_is_visible_from_reference(i) != 0u)
			place_group_members_2e184(i);
		else if (g_network_game != 0u && g_local_player == EF_U8(flight(i) + FLIGHT_OWNER))
			send_unit_state_packet_54c10((uint32_t)(int32_t)i);
		else
			continue;
		tail_jump_58094(0u);
		wait_for_counter_15f748(1);
	}
	flush_pending_bytes_a3f30();
	SKIP_SCREEN = SKIP_SCREEN_DONE;
	g_time_skip_running = 0;
	return 1u;
}
