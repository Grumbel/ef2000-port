/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Resetting the state of a flight. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Original 0x58d64 (437 bytes): reset the in-flight game state - latches,
 * object links, colour tables, limits and angle tables - then the scalar
 * defaults of the mission/HUD state; the mode limits and the 0xff pair probe
 * run last. */
void init_game_state_58d64(void)
{
	int16_t i;
	int theatre;

	reset_dialog_latches();
	reset_object_link_controls();
	reset_colour_tables_767f4();
	set_limit_768fc();
	init_angle_tables_3bd50();
	draw_label_entries_150d4();
	g_cockpit_panel_x = 0;
	g_cockpit_panel_y = 0x1c;
	EF_U16(0x001f88f6u) = 0xffff;
	g_cockpit_panel_shown_y = 0xffff;
	EF_U16(0x00198460u) = 0xffff;
	EF_U16(0x0019845eu) = 0xffff;
	g_cockpit_panel_settle_frames = 2;
	g_chaff_stock = 0x96;
	g_flare_stock = 0x96;
	g_start_altitude = 0x270f;
	EF_U8(0x00197de5u) = 0;
	EF_U8(0x00197de4u) = 0;
	theatre = g_player_plane_index;
	EF_U16(0x00128154u) = 0xa;
	if (theatre == 1)
		EF_U8(0x00197de4u) = 1;
	EF_U16(0x00123770u) = 3;
	EF_U16(0x00123772u) = 2;
	g_key_bindings_ready = 0;
	EF_U8(0x00128168u) = 1;
	EF_U8(0x00128163u) = 0;
	EF_U32(0x00128164u) = 0;
	g_full_map_enabled = 1;
	EF_U8(0x0012289fu) = 0;
	g_next_trigger_index = 0;
	g_map_grid_shown = 0;
	for (i = 0; i < 12; i++)
		EF_U8(0x00123764u + (uint32_t)i) = 2;
	theatre = g_player_plane_index;
	EF_U16(0x0012815cu) = 2;
	if (theatre == 1) {
		EF_U16(0x0012815eu) = 2;
		EF_U16(0x00128160u) = 4;
	} else {
		EF_U16(0x0012815eu) = 0;
		EF_U16(0x00128160u) = 0;
	}
	g_follow_fixed_point[2] = 0;
	g_follow_fixed_point[1] = 0;
	g_follow_fixed_point[0] = 0;
	EF_U32(0x001258f8u) = 0;
	g_follow_fixed_point_active = 0;
	g_mission_elapsed_ticks = 0;
	EF_U16(0x001a6cdeu) = 0;
	EF_U8(0x00128159u) = 0;
	EF_U8(0x00128152u) = 3;
	initialize_mode_limits();
	g_scene_transition_flags = 0;
	step_view_transition_913dc(0xff, 4);
}

/* Original 0x8cd78 (406 bytes): reposition object `id` (called with a unit
 * index in AX).  Skipped unless the object belongs to the local side (or has
 * the 0xff owner) and is not flagged 4.  For the local object it also resets
 * the working state and updates the per-side counters; then it snapshots the
 * object position, clears its link words and notifies the remote side. */
void reset_object_position_8cd78(int16_t id)
{
	uint32_t obj;
	int32_t x, y, z;
	uint32_t result;

	obj = lookup_filtered_indexed_object(id);
	if (obj == 0)
		return;
	if (EF_U16(obj + 0x18u) != (uint16_t)g_local_player && EF_S16(obj + 0x18u) != 0xff)
		return;
	if (EF_U8(obj + 0x24u) & 4u)
		return;
	if ((uint16_t)id == g_player_unit) {
		uint32_t side;

		g_flight_frozen = 1;
		reset_working_state_e76c8();
		side = g_local_player;
		g_right_engine_running = 0;
		g_left_engine_running = 0;
		if ((int32_t)side < 8 && g_linked_session != 0) {
			EF_U16(0x001a6378u + side * 2u) = (uint16_t)(EF_U16(0x001a6378u + side * 2u) + 1);
			if (g_kots_mode == 3)
				EF_U16(0x001a6398u + side * 2u) = (uint16_t)(EF_U16(0x001a6398u + side * 2u) - 8);
			else
				EF_U16(0x001a6398u + side * 2u) = (uint16_t)(EF_U16(0x001a6398u + side * 2u) - 4);
			send_owner_summary_56a4c();
			send_packet_2c(0, (uint8_t)g_local_player, 1, 0, 0);
		}
	}
	x = EF_S32(obj) >> 8;
	y = EF_S32(obj + 4u) >> 8;
	z = EF_S32(obj + 8u) >> 8;
	result = read_plane_cell(0, EF_S32(obj) >> 0x13, EF_S32(obj + 8u) >> 0x13);
	EF_U32(obj + 0x12u) = 0;
	EF_U8(0x001a3608u) = 1;
	EF_U32(obj + 0x91u) = 0;
	EF_U16(0x001a3615u) = (uint16_t)result;
	EF_U32(obj + 0x95u) = 0;
	EF_U8(obj + 0x26u) &= 0xf7u;
	EF_U32(0x001a3609u) = (uint32_t)x;
	EF_U32(0x001a360du) = (uint32_t)y;
	EF_U32(0x001a3611u) = (uint32_t)z;
	update_view_sound_7ef14();
	guest_fn_106b0_x(0xffffffffu, (uint32_t)x, (uint32_t)y, (uint32_t)z, 0);
	send_or_defer_748f4(id, 0, 0, 100);
	if (EF_U8(obj + 0x22fu) != 0)
		clear_panel_strip((int16_t)(EF_S32(obj + 0x20bu) >> 16));
}

/* 0x54010, 191 bytes. Reset the flight-control state words and floats. */
void reset_flight_state_54010(void)
{
    g_flight_exited_early = 0;
    EF_U16(0x00127d34u) = 1;
    g_view_pitch = 0;
    g_view_heading = 0;
    g_view_roll = 0;
    EF_U32(0x00127d70u) = 0;
    EF_U32(0x00127d74u) = 0;
    g_scene_selection_inhibited = 0;
    g_flight_input_blocked = 0;
    g_drift_phase = 0;
    EF_U32(0x00127d38u) = 0x3c03126fu;
    EF_U32(0x00127d64u) = 0;
    EF_U32(0x00127d68u) = 0;
    EF_U32(0x00127d6cu) = 0;
    EF_U32(0x00127d78u) = 0;
    EF_U32(0x00127d7cu) = 0;
    EF_U32(0x00127d80u) = 0;
    EF_U32(0x00127d84u) = 0;
    EF_U16(0x00127d8cu) = 0;
    EF_U32(0x00127d88u) = 0x3f800000u;
    g_flight_frozen = 0;
    g_tactical_indicator_latch = 0xff;
}
