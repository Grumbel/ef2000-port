/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define CONNECTION_MODE 0x125846u    /* byte, 1..3 */
#define LOAD_FROM_FILE 0x125847u     /* byte */
#define START_KIND 0x125839u         /* byte, 1 = pick from the side table */
#define CONFIG_NAME 0x125828u        /* string */
#define SELECTION_VALUE 0x12583bu    /* byte, 1..9 */
#define LOCAL_OWNER 0x1a666bu        /* byte */
#define NETWORK_ACTIVE 0x126576u     /* byte */
#define NETWORK_GAME 0x127da9u       /* byte */
#define MODE_3_FLAG 0x125848u        /* byte, connection mode was 3 */
#define START_GRID_X 0x125835u       /* word */
#define START_GRID_Y 0x125837u       /* byte */
#define START_GRID_Z 0x125838u       /* byte */

#define GROUP_COUNT 0x1a53c2u        /* word, records in GROUP_LIST */
#define SIDE_COUNT 0x1a53c0u         /* word */
#define SIDE_CELL_COUNT 0x1a53b0u    /* word per side */
#define SIDE_ID 0x1a5280u            /* word per side */
#define SIDE_CELLS 0x1a5330u         /* 8 words per side */
#define GROUP_LIST 0x137960u         /* list, head dword */
#define BASE_LIST 0x137958u          /* list, head dword */
#define WATCHED_GROUP 0x1f71ccu      /* word */
#define PLAYER_ID 0x1f71ceu          /* word */
#define PLAYER_UNIT_WORD 0x1f71cau
#define UNIT_TYPES 0x19bb58u
#define START_SLOT_VALUE 0x12379cu   /* double */

#define REC_NEXT 0x4u
#define REC_OWNER 0x9u               /* byte, 0 = own side */
#define REC_SIDE_KIND 0xbu           /* byte */
#define REC_KIND 0xcu                /* byte, 0x31 = base */
#define REC_DATA 0xdu                /* dword */
#define REC_Y 0x11u                  /* word */
#define REC_SIZE 0x12u               /* byte */
#define REC_X 0x15u                  /* word */

#define BASE_KIND 0x31u
#define NO_ID 0xffu

/* Per-side cell table: side count from the adjacency list, then for every
   side its type's cell count, its id and the cell words. */
static void mission_build_side_cells(void)
{
	int16_t side, cell;

	EF_U16(SIDE_COUNT) = (uint16_t)((EF_S16(g_grid_adjacency_base + 3u) != 0xff) + 1);
	for (side = 0; side < EF_S16(SIDE_COUNT); ++side) {
		EF_U16(SIDE_CELL_COUNT + (uint32_t)side * 2u) =
			EF_U8(EF_U32(UNIT_TYPES) + (uint32_t)side * 0xcau + 0x4eu);
		EF_U16(SIDE_ID + (uint32_t)side * 2u) = (uint16_t)side;
		for (cell = 0; cell < EF_S16(SIDE_CELL_COUNT + (uint32_t)side * 2u); ++cell)
			EF_U16(SIDE_CELLS + (uint32_t)side * 16u + (uint32_t)cell * 2u) =
				grid_cell_word_49f28(0, side, cell);
	}
}

static uint16_t mission_start_cell(void)
{
	return grid_cell_word_49f28(EF_S16(START_GRID_X), EF_U8(START_GRID_Y), EF_U8(START_GRID_Z));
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
	if (EF_U8(LOAD_FROM_FILE) != 0 && (EF_U8(CONNECTION_MODE) != 3
	    || (EF_U8(START_KIND) == 1 && EF_U8(LOCAL_OWNER) != 0))) {
		set_handler_9854c();
		if (EF_U8(CONNECTION_MODE) != 3) {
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
			open_resource_by_name_ad440(0x1847acu, 0x137988u);
			sort_nodes_by_order_e6848(0x1379ceu, 0x18, 0x137988u, 0x31);
			adjust_list_e6818(0x137988u);
			guest_fn_1001c(ef_guest_address(&theatre_b), 0x137988u, ef_guest_address(&theatre_a),
				0x137970u, 0x137974u, 0x137980u, 0x137984u, 0x134d8au, 0x1847b8u, 0);
			reset_list_entries_ca874(0x137970u, GROUP_LIST);
			init_nodes_from_grids_caa28(0x137988u, 0x13474au, 0x134d8au);
			g_campaign_load_mode = 0;
			lookup_tiles_cbc54(0x134d8au, 0x137988u);
		}
		load_data_file_f6a8(GROUP_COUNT, ef_guest_address(&groups), ef_guest_address(&base_count),
			ef_guest_address(&bases), ef_guest_address(&header0), ef_guest_address(&header1),
			ef_guest_address(&header2), ef_guest_address(&header3), path_addr);
		g_active_record_pool = alloc_record_pool_b0138(ef_guest_address(&groups), 0x1379a8u);
		g_campaign_hour = (uint16_t)header1;
		g_campaign_minute = (uint16_t)header2;
		if (EF_U8(CONNECTION_MODE) == 2) {
			step = (uint8_t)(EF_U8(SELECTION_VALUE) - 1);
			if (step < 3)
				side = 12;
			else if (step >= 6 && step < 9)
				side = 6;
			else
				side = 0x17;
			EF_U16(0x12b054u) = (uint16_t)(side - (uint16_t)g_campaign_hour);
		}
		translate_bytes_cabb0(0x134d8au, 0x13474au);
	} else {
		if (EF_U8(LOAD_FROM_FILE) != 0)
			set_handler_9854c();
		else
			install_allocator_hooks();
		EF_U16(GROUP_COUNT) = (uint16_t)list_count(GROUP_LIST);
		base_count = (uint16_t)list_count(BASE_LIST);
		groups = EF_U32(GROUP_LIST);
		bases = EF_U32(BASE_LIST);
		header0 = (uint16_t)g_campaign_day;
		header1 = (uint16_t)g_campaign_hour;
		header2 = (uint16_t)g_campaign_minute;
		header3 = (uint16_t)g_campaign_orientation_kind;
		c = cos_b45a2(heading);
		s = sin_b45ac(heading);
		EF_F64(0x1a3118u) = c * range;
		EF_F64(0x1a3120u) = range * s;
		EF_U32(0x1a3128u) = 0;
		EF_U32(0x1a312cu) = 0;
	}

	alloc_grid_table_82060(EF_S16(GROUP_COUNT));
	init_roster_state_77a8((uint8_t)base_count);
	reset_table_39dc4();
	reset_slots_6e18();
	init_slot_table_76cc4();
	rec = groups;
	for (i = 0; i < EF_S16(GROUP_COUNT); ++i) {
		if (rec == 0)
			continue;
		if (EF_U8(rec + REC_OWNER) == 0)
			own_size += EF_U8(rec + REC_SIZE);
		else
			other_size += EF_U8(rec + REC_SIZE);
		rec = EF_U32(rec + REC_NEXT);
	}
	alloc_unit_table_2aef8(own_size);
	alloc_record_table_372d4(other_size);
	reset_flag_ranges_2af64();
	reset_flags_85b70();
	reset_queue_46038();
	if ((uint16_t)base_count == 0)
		guest_callptr1_x(g_gui_error_hook, 0x1847c4u);
	init_buffer_8fee0();

	rec = bases;
	for (i = 0; i < (int16_t)base_count; ++i) {
		if (rec == 0)
			continue;
		if (EF_U8(rec + REC_KIND) == BASE_KIND) {
			base_pos[0] = EF_U16(rec + REC_X);
			base_pos[1] = EF_U16(rec + REC_Y);
			if (EF_U8(CONNECTION_MODE) == 3 && EF_U8(LOCAL_OWNER) == 0) {
				if ((uint16_t)group_flag_negative_cc1ac(0, EF_U8(rec + REC_SIDE_KIND), 0x137980u) != 0)
					side = 0;
				else if ((uint16_t)group_flag_zero_cc1ec(0, EF_U8(rec + REC_SIDE_KIND), 0x137980u) != 0)
					side = 2;
				else
					side = 1;
			} else
				side = mission_base_side(EF_U8(rec + REC_SIDE_KIND));
			load_airbase_8748(EF_U32(rec + REC_DATA), ef_guest_address(base_pos), EF_U8(rec + REC_OWNER), side);
		}
		rec = EF_U32(rec + REC_NEXT);
	}

	g_excluded_object_index = NO_ID;
	EF_U16(PLAYER_UNIT_WORD) = NO_ID;
	g_runtime_input_word_b = NO_ID;
	select_object_8cd48();
	if (EF_U8(NETWORK_ACTIVE) == 0)
		start_transfer_985b0(2, 0x13296cu, 0, (uint32_t)(EF_S16(GROUP_COUNT) - 1));
	rec = groups;
	for (i = 0; i < EF_S16(GROUP_COUNT); ++i) {
		if (EF_U8(NETWORK_ACTIVE) == 0)
			update_progress_985f4(2, i);
		if (rec == 0)
			continue;
		if (EF_U8(rec + REC_OWNER) == 0)
			spawn_group_flights_4a210(rec, (int16_t)i);
		else
			spawn_record_flights_4aa4c(rec);
		rec = EF_U32(rec + REC_NEXT);
	}
	rec = groups;
	for (i = 0; i < EF_S16(GROUP_COUNT); ++i) {
		if (rec == 0)
			continue;
		if (EF_U8(rec + REC_OWNER) == 0)
			assign_group_slots_49fd4(rec);
		rec = EF_U32(rec + REC_NEXT);
	}

	EF_U16(0x12583cu) = (uint16_t)header1;
	EF_U16(0x12583eu) = (uint16_t)header2;
	EF_U16(0x125844u) = (uint16_t)header3;
	EF_U16(0x125840u) = 0;
	EF_U16(0x125842u) = 0;
	mode = EF_U8(CONNECTION_MODE);
	EF_U8(MODE_3_FLAG) = mode == 3;
	if (EF_U8(START_KIND) == 1) {
		if (mode == 2) {
			locate_segment_4b0d0(groups);
			mission_build_side_cells();
			EF_U16(WATCHED_GROUP) = EF_U16(SIDE_ID);
		} else if (mode == 1) {
			EF_U16(PLAYER_ID) = mission_start_cell();
			EF_U16(WATCHED_GROUP) = EF_U8(LOCAL_OWNER);
		} else {
			if (EF_U8(LOAD_FROM_FILE) != 0 && mode == 3) {
				rebuild_group_tables_49bdc(groups);
				if (g_device_event_mode != 0)
					rebuild_word_map_49e00();
			}
			EF_U16(WATCHED_GROUP) = EF_U16(SIDE_ID);
			EF_U16(PLAYER_ID) = mission_start_cell();
		}
		if (EF_U8(LOCAL_OWNER) == 0)
			configure_scene_feature(EF_S16(PLAYER_ID));
		else {
			EF_U8(0x19bc02u) = 1;
			EF_U16(PLAYER_UNIT_WORD) = NO_ID;
		}
		g_external_grid_marked_count = 1;
	} else {
		EF_U16(PLAYER_ID) = mission_start_cell();
		g_external_grid_count = 1;
		configure_scene_feature(EF_S16(PLAYER_ID));
		g_external_grid_marked_count = 1;
		if (EF_U8(CONNECTION_MODE) == 3) {
			rebuild_group_tables_49bdc(groups);
			EF_U16(WATCHED_GROUP) = EF_U16(SIDE_ID + (uint32_t)EF_U8(START_GRID_Y) * 2u);
		} else if (EF_U8(CONNECTION_MODE) == 2) {
			mission_build_side_cells();
			EF_U16(WATCHED_GROUP) = EF_U16(SIDE_ID);
		}
	}

	g_message_filter = EF_U8(MODE_3_FLAG) != 0;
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
	if (EF_U8(LOAD_FROM_FILE) != 0)
		collect_marked_objects_7775c();
	if (EF_U8(NETWORK_GAME) != 0) {
		poll_device_ready_a42c4();
		reset_unit_teams_54410();
	}
	value = unit_slot_value_84f60(EF_S16(PLAYER_ID),
		EF_U8(EF_U32(UNIT_TYPES) + (int32_t)EF_S16(WATCHED_GROUP) * 0xca + 0x8eu));
	EF_F64(START_SLOT_VALUE) = value == 0.0 ? -304.8 : value;
	reset_working_state_e76c8();
}
