/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define CONFIG_NAME 0x125828u        /* string */

#define GROUP_COUNT 0x1a53c2u        /* word, records in GROUP_LIST */
#define SIDE_CELL_COUNT 0x1a53b0u    /* word per side */
#define SIDE_ID 0x1a5280u            /* word per side */
#define SIDE_CELLS 0x1a5330u         /* 8 words per side */

#define REC_OWNER 0x9u               /* byte, 0 = own side */

#define BASE_KIND 0x31u
#define NO_ID 0xffu

/* Per-side cell table: side count from the adjacency list, then for every
   side its type's cell count, its id and the cell words. */
static void mission_build_side_cells(void)
{
	int16_t side, cell;

	g_match_group_count = (uint16_t)((EF_S16(g_mission_groups + 3u) != 0xff) + 1);
	for (side = 0; side < g_match_group_count; ++side) {
		EF_U16(SIDE_CELL_COUNT + (uint32_t)side * 2u) =
			EF_FLIGHT_GROUP(side)->start_count;
		EF_U16(SIDE_ID + (uint32_t)side * 2u) = (uint16_t)side;
		for (cell = 0; cell < EF_S16(SIDE_CELL_COUNT + (uint32_t)side * 2u); ++cell)
			EF_U16(SIDE_CELLS + (uint32_t)side * 16u + (uint32_t)cell * 2u) =
				mission_group_unit(0, side, cell);
	}
}

static uint16_t mission_start_cell(void)
{
	return mission_group_unit(g_player_mission_group, g_player_mission_flight, g_player_mission_target);
}

/* Base side class for a base record outside connection mode 3. */
static int16_t mission_base_side(uint8_t kind)
{
	switch (kind) {
	case 0:
	case 6:
	case 7:
	case 8:
		return 1;
	case 1:
		return 0;
	default:
		return 2;
	}
}

/* 0x49228, 2484 bytes. Set up the mission world. When loading from file
   (and not a mode 3 restart without a local owner) the config name is
   used as is, or under the default path's cfg directory unless it is one
   of the add-on/custom configs; mode 3 first loads the theatre (0x1001c
   with norway.trg/campstat.cg) and its grids. The data file then gives
   the group and base lists and four header values, and mode 2 derives
   0x12b054 from the selection. Otherwise the lists already loaded are
   reused. Then the unit and record tables are sized from the own and
   other groups, the bases are placed (side class by owner flags in mode
   3, else by kind), the groups get their flights and slots, the side
   table and the player's cell and watched group are chosen by start kind
   and mode, the eight 0x1b-byte slots at 0x1a5c30 are cleared and the
   start slot value is fetched (0 becomes -304.8). */
void setup_mission_world_49228(void)
{
	char path[0x44];
	uint32_t theatre_a, theatre_b;
	uint32_t base_count = 0, header0 = 0, header1 = 0, header2 = 0, header3 = 0;
	ef_addr32 groups = 0, bases = 0;
	uint16_t base_pos[2];
	double heading = 0.0, range = 0.0;
	double c, s, value;
	ef_addr32 rec;
	ef_addr32 path_addr = ef_guest_address(path);
	int32_t i;
	int16_t own_size = 0, other_size = 0, side;
	uint8_t mode, step;

	g_sim_scenario_texture = 0;
	reset_pair_counter();
	if (g_flight_world_active != 0 && (g_frontend_connection_mode != 3
	    || (g_custom_player_mode == 1 && g_local_player != 0))) {
		set_handler_9854c();
		if (g_frontend_connection_mode != 3) {
			if (guest_strcmp(CONFIG_NAME, 0x184768u) != 0 && guest_strcmp(CONFIG_NAME, 0x184774u) != 0
			    && guest_strcmp(CONFIG_NAME, 0x184780u) != 0 && guest_strcmp(CONFIG_NAME, 0x18478cu) != 0
			    && guest_strcmp(CONFIG_NAME, 0x184798u) != 0) {
				build_default_path_9c980(path_addr);
				strcat_9ca57(path_addr, 0x1847a4u);
				strcat_9ca57(path_addr, CONFIG_NAME);
			} else
				copy_string_9d749(path_addr, CONFIG_NAME);
		} else {
			copy_string_9d749(path_addr, CONFIG_NAME);
			g_campaign_load_mode = 1;
			g_campaign_conflict = 0;
			g_campaign_mobiles.tail = 0;
			g_campaign_mobiles.head = 0;
			g_campaign_sides.tail = 0;
			g_campaign_sides.head = 0;
			g_campaign_targets.tail = 0;
			g_campaign_targets.head = 0;
			open_resource_by_name_ad440(0x1847acu, ef_guest_address(&g_campaign_targets));
			sort_nodes_by_order_e6848(0x1379ceu, 0x18, ef_guest_address(&g_campaign_targets), 0x31);
			adjust_list_e6818(ef_guest_address(&g_campaign_targets));
			guest_fn_1001c(ef_guest_address(&theatre_b), ef_guest_address(&g_campaign_targets),
				ef_guest_address(&theatre_a),
				ef_guest_address(&g_campaign_mobiles), ef_guest_address(&g_campaign_mobiles.tail),
				ef_guest_address(&g_campaign_sides), ef_guest_address(&g_campaign_sides.tail),
				ef_guest_address(g_campaign_territory), 0x1847b8u, 0);
			reset_list_entries_ca874(ef_guest_address(&g_campaign_mobiles), ef_guest_address(&g_campaign_groups));
			init_ground_nodes(ef_guest_address(&g_campaign_targets),
				ef_guest_address(g_campaign_grid_template), ef_guest_address(g_campaign_territory));
			g_campaign_load_mode = 0;
			lookup_tiles_cbc54(ef_guest_address(g_campaign_territory), ef_guest_address(&g_campaign_targets));
		}
		load_data_file_f6a8(GROUP_COUNT, ef_guest_address(&groups), ef_guest_address(&base_count),
			ef_guest_address(&bases), ef_guest_address(&header0), ef_guest_address(&header1),
			ef_guest_address(&header2), ef_guest_address(&header3), path_addr);
		g_combat_results = alloc_mission_combat_results(ef_guest_address(&groups),
			ef_guest_address(&g_combat_result_limit));
		g_campaign_hour = (uint16_t)header1;
		g_campaign_minute = (uint16_t)header2;
		if (g_frontend_connection_mode == 2) {
			step = (uint8_t)(g_marker_selection_value - 1);
			if (step < 3)
				side = 12;
			else if (step >= 6 && step < 9)
				side = 6;
			else
				side = 0x17;
			g_local_hour_offset = (uint16_t)(side - (uint16_t)g_campaign_hour);
		}
		translate_bytes_cabb0(ef_guest_address(g_campaign_territory), ef_guest_address(g_campaign_grid_template));
	} else {
		if (g_flight_world_active != 0)
			set_handler_9854c();
		else
			install_allocator_hooks();
		EF_U16(GROUP_COUNT) = (uint16_t)list_count(ef_guest_address(&g_campaign_groups));
		base_count = (uint16_t)list_count(ef_guest_address(&g_campaign_bases));
		groups = g_campaign_groups.head;
		bases = g_campaign_bases.head;
		header0 = (uint16_t)g_campaign_day;
		header1 = (uint16_t)g_campaign_hour;
		header2 = (uint16_t)g_campaign_minute;
		header3 = (uint16_t)g_campaign_orientation_kind;
		c = cos_b45a2(heading);
		s = sin_b45ac(heading);
		g_wind[0] = c * range;
		g_wind[1] = range * s;
		g_wind[2] = 0.0;
	}

	allocate_mission_groups(EF_S16(GROUP_COUNT));
	init_roster_state_77a8((uint8_t)base_count);
	init_follow_slots();
	reset_slots_6e18();
	init_object_links();
	rec = groups;
	for (i = 0; i < EF_S16(GROUP_COUNT); ++i) {
		if (rec == 0)
			continue;
		if (EF_MISSION(rec)->kind == EF_MISSION_KIND_PLANE)
			own_size += EF_MISSION(rec)->flight_count;
		else
			other_size += EF_MISSION(rec)->flight_count;
		rec = EF_MISSION(rec)->next;
	}
	alloc_unit_table_2aef8(own_size);
	alloc_record_table_372d4(other_size);
	clear_unit_table();
	reset_awacs_state();
	reset_radio_messages();
	if ((uint16_t)base_count == 0)
		guest_callptr1_x(g_gui_error_hook, 0x1847c4u);
	init_scene_nodes();

	rec = bases;
	for (i = 0; i < (int16_t)base_count; ++i) {
		if (rec == 0)
			continue;
		if (EF_BASE(rec)->type == BASE_KIND) {
			base_pos[0] = (uint16_t)EF_BASE(rec)->position.y;
			base_pos[1] = (uint16_t)EF_BASE(rec)->position.x;
			if (g_frontend_connection_mode == 3 && g_local_player == 0) {
				if ((uint16_t)side_is_hostile(0, EF_BASE(rec)->side, ef_guest_address(&g_campaign_sides)) != 0)
					side = 0;
				else if ((uint16_t)side_is_neutral(0, EF_BASE(rec)->side, ef_guest_address(&g_campaign_sides)) != 0)
					side = 2;
				else
					side = 1;
			} else
				side = mission_base_side(EF_BASE(rec)->side);
			load_airbase_8748(EF_BASE(rec)->name, ef_guest_address(base_pos), EF_U8(rec + REC_OWNER), side);
		}
		rec = EF_BASE(rec)->next;
	}

	g_excluded_object_index = NO_ID;
	g_watched_unit = NO_ID;
	g_active_group = NO_ID;
	select_object_8cd48();
	if (g_campaign_step_state == 0)
		start_progress(2, 0x13296cu, 0, (uint32_t)(EF_S16(GROUP_COUNT) - 1));
	rec = groups;
	for (i = 0; i < EF_S16(GROUP_COUNT); ++i) {
		if (g_campaign_step_state == 0)
			show_progress(2, i);
		if (rec == 0)
			continue;
		if (EF_MISSION(rec)->kind == EF_MISSION_KIND_PLANE)
			spawn_group_flights_4a210(rec, (int16_t)i);
		else
			spawn_record_flights_4aa4c(rec);
		rec = EF_MISSION(rec)->next;
	}
	rec = groups;
	for (i = 0; i < EF_S16(GROUP_COUNT); ++i) {
		if (rec == 0)
			continue;
		if (EF_MISSION(rec)->kind == EF_MISSION_KIND_PLANE)
			assign_group_slots_49fd4(rec);
		rec = EF_MISSION(rec)->next;
	}

	g_mission_hour = (uint16_t)header1;
	g_mission_minute = (uint16_t)header2;
	EF_U16(0x125844u) = (uint16_t)header3;
	g_mission_second = 0;
	EF_U16(0x125842u) = 0;
	mode = g_frontend_connection_mode;
	g_connection_mode_was_3 = mode == 3;
	if (g_custom_player_mode == 1) {
		if (mode == 2) {
			locate_segment_4b0d0(groups);
			mission_build_side_cells();
			g_watched_group = (uint16_t)g_match_group_ids[0];
		} else if (mode == 1) {
			g_player_unit = mission_start_cell();
			g_watched_group = g_local_player;
		} else {
			if (g_flight_world_active != 0 && mode == 3) {
				rebuild_group_tables_49bdc(groups);
				if (g_network_host != 0)
					rebuild_word_map_49e00();
			}
			g_watched_group = (uint16_t)g_match_group_ids[0];
			g_player_unit = mission_start_cell();
		}
		if (g_local_player == 0)
			configure_scene_feature((int16_t)g_player_unit);
		else {
			g_round_finish_pending = 1;
			g_watched_unit = NO_ID;
		}
		g_network_players_ready = 1;
	} else {
		g_player_unit = mission_start_cell();
		g_network_player_count = 1;
		configure_scene_feature((int16_t)g_player_unit);
		g_network_players_ready = 1;
		if (g_frontend_connection_mode == 3) {
			rebuild_group_tables_49bdc(groups);
			g_watched_group = EF_U16(SIDE_ID + (uint32_t)g_player_mission_flight * 2u);
		} else if (g_frontend_connection_mode == 2) {
			mission_build_side_cells();
			g_watched_group = (uint16_t)g_match_group_ids[0];
		}
	}

	g_message_filter = g_connection_mode_was_3 != 0;
	for (i = 0; i < 8; ++i) {
		rec = 0x1a5c30u + (uint32_t)i * 0x1bu;
		EF_U16(rec) = NO_ID;
		EF_U32(rec + 3u) = 0;
		EF_U32(rec + 7u) = 0;
		EF_U32(rec + 11u) = 0;
		EF_U32(rec + 15u) = 0;
		EF_U32(rec + 19u) = 0;
		EF_U32(rec + 23u) = 0;
		EF_U8(rec + 2u) = 0;
	}
	if (g_flight_world_active != 0)
		collect_marked_objects_7775c();
	if (g_network_game != 0) {
		poll_device_ready_a42c4();
		reset_unit_owners();
	}
	value = waypoint_height_84f60((int16_t)g_player_unit,
		EF_FLIGHT_GROUP(g_watched_group)->waypoint);
	g_autopilot_waypoint_height = value == 0.0 ? -304.8 : value;
	clear_flight_model_state();
}
