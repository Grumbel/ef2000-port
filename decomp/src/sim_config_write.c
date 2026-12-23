/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define ADDRESS(pointer) (ef_guest_address((pointer)))

enum {
    SIM_SLOT_COUNT = 5,
    SIM_PYLON_COUNT = 20,
    SIM_WIDGET_SELECTED = 0x1d,
    SIM_DIALOG_INDEX = 0x10,
};

typedef struct sim_terrain {
    ef_addr32 widget;
    int16_t x;
    int16_t y;
} sim_terrain;

typedef struct sim_choice {
    ef_addr32 widget;
    uint8_t value;
} sim_choice;

static const sim_terrain terrain_options[] = {
    {EF_GLOBAL_ADDRESS(g_sim_glacier), 93, 102},
    {EF_GLOBAL_ADDRESS(g_sim_fjord), 57, 84},
    {EF_GLOBAL_ADDRESS(g_sim_city), 288, 104},
    {EF_GLOBAL_ADDRESS(g_sim_forest), 182, 103},
    {EF_GLOBAL_ADDRESS(g_sim_fields), 327, 50},
};

static const sim_choice distance_options[] = {
    {EF_GLOBAL_ADDRESS(g_sim_distance_60), 20},
    {EF_GLOBAL_ADDRESS(g_sim_distance_30), 10},
    {EF_GLOBAL_ADDRESS(g_sim_distance_12), 4},
    {EF_GLOBAL_ADDRESS(g_sim_distance_6), 2},
};

static const sim_choice difficulty_options[] = {
    {EF_GLOBAL_ADDRESS(g_sim_rookie), 0},
    {EF_GLOBAL_ADDRESS(g_sim_pro), 6},
    {EF_GLOBAL_ADDRESS(g_sim_topgun), 9},
};

static const sim_choice encounter_options[] = {
    {EF_GLOBAL_ADDRESS(g_sim_headon), 0},
    {EF_GLOBAL_ADDRESS(g_sim_advantage), 1},
    {EF_GLOBAL_ADDRESS(g_sim_disadvantage), 2},
};

typedef struct sim_player_route_formats {
    ef_addr32 position;
    ef_addr32 north_start;
    ef_addr32 north_end;
    ef_addr32 west_start;
    ef_addr32 west_end;
} sim_player_route_formats;

static const sim_player_route_formats player_routes[] = {
    {EF_GLOBAL_ADDRESS(g_sim_first_position),
     EF_GLOBAL_ADDRESS(g_sim_first_north_start),
     EF_GLOBAL_ADDRESS(g_sim_first_north_end),
     EF_GLOBAL_ADDRESS(g_sim_first_west_start),
     EF_GLOBAL_ADDRESS(g_sim_first_west_end)},
    {EF_GLOBAL_ADDRESS(g_sim_second_position),
     EF_GLOBAL_ADDRESS(g_sim_second_north_start),
     EF_GLOBAL_ADDRESS(g_sim_second_north_end),
     EF_GLOBAL_ADDRESS(g_sim_second_west_start),
     EF_GLOBAL_ADDRESS(g_sim_second_west_end)},
};

static const ef_addr32 base_lines[] = {
    EF_GLOBAL_ADDRESS(g_sim_base_count),
    EF_GLOBAL_ADDRESS(g_sim_gardermoen_base),
    EF_GLOBAL_ADDRESS(g_sim_gardermoen_position),
    EF_GLOBAL_ADDRESS(g_sim_timeslot_count),
    EF_GLOBAL_ADDRESS(g_sim_gardermoen_takeoff),
    EF_GLOBAL_ADDRESS(g_sim_rygge_base),
    EF_GLOBAL_ADDRESS(g_sim_rygge_position),
    EF_GLOBAL_ADDRESS(g_sim_timeslot_count),
    EF_GLOBAL_ADDRESS(g_sim_rygge_takeoff),
    EF_GLOBAL_ADDRESS(g_sim_flak),
};

static uint8_t read_sim_choice(ef_addr32 dialog, const sim_choice *choices,
                               unsigned count, uint8_t current)
{
    unsigned i;
    for (i = 0; i < count; ++i) {
        ef_addr32 widget = find_widget_checked_a78bc(dialog, choices[i].widget);
        if (widget && (EF_U8(widget + SIM_WIDGET_SELECTED) & 1))
            current = choices[i].value;
    }
    return current;
}

static void write_sim_pylons(uint32_t handle, unsigned slot, uint8_t type)
{
    uint8_t stores[SIM_PYLON_COUNT];
    unsigned i;

    init_event_record_bb324(ADDRESS(stores), type, 4);
    for (i = 0; i < SIM_PYLON_COUNT; ++i) {
        if (g_custom_slot_guns_only[slot] == 1)
            print_to_handle_b1bb0(handle, ADDRESS(g_sim_empty_pylon), i);
        else
            print_to_handle_b1bb0(handle, ADDRESS(g_sim_pylon), i, g_sim_store_names[stores[i]]);
    }
}

static void write_player_flight(uint32_t handle, int count,
                                const sim_player_route_formats *formats)
{
    const sim_terrain *terrain = &terrain_options[g_sim_saved_terrain];
    const int16_t *altitudes = g_sim_altitudes[g_sim_saved_terrain];
    int32_t x = terrain->x, y = terrain->y;
    int32_t altitude;

    print_to_handle_b1bb0(handle, ADDRESS(g_sim_player_flight), count);
    write_sim_pylons(handle, 0, 0);
    altitude = altitudes[g_custom_slot_skill[0]];
    print_to_handle_b1bb0(handle, formats->position, x, y,
                          (altitude * 100 - 8192) >> 3);
    print_to_handle_b1bb0(handle, ADDRESS(g_sim_route));
    if (g_sim_encounter <= 1) {
        print_to_handle_b1bb0(handle, formats->north_start, x, y,
                              (int32_t)altitudes[g_custom_slot_skill[0]]);
        print_to_handle_b1bb0(handle, formats->north_end, x, y + g_sim_saved_distance,
                              (int32_t)altitudes[g_custom_slot_skill[0]]);
    } else if (g_sim_encounter == 2) {
        print_to_handle_b1bb0(handle, formats->west_start, x, y,
                              (int32_t)altitudes[g_custom_slot_skill[0]]);
        print_to_handle_b1bb0(handle, formats->west_end, x - g_sim_saved_distance, y,
                              (int32_t)altitudes[g_custom_slot_skill[0]]);
    }
    print_to_handle_b1bb0(handle, ADDRESS(g_sim_player_target));
}

static void write_enemy_flight(uint32_t handle, unsigned slot, int32_t ordinal)
{
    const sim_terrain *terrain = &terrain_options[g_sim_saved_terrain];
    const int16_t *altitudes = g_sim_altitudes[g_sim_saved_terrain];
    int16_t aircraft = g_custom_slot_type[slot];
    int16_t type = g_aircraft_type_text[aircraft];
    const char *format = object_kind_is_eligible((uint8_t)type) ?
        g_sim_escort_flight : g_sim_supply_flight;
    int32_t x = terrain->x, y = terrain->y + g_sim_saved_distance;
    int32_t shift = 1024 + ordinal * 200;
    int32_t altitude;

    print_to_handle_b1bb0(handle, ADDRESS(format), (uint32_t)g_custom_slot_count[slot],
                          g_sim_flight_names[type]);
    write_sim_pylons(handle, slot, (uint8_t)g_aircraft_type_text[g_custom_slot_type[slot]]);

    type = g_aircraft_type_text[g_custom_slot_type[slot]];
    if (g_object_kind_modes[(int32_t)type * (int32_t)sizeof(ef_unit_type_record)] == 4 &&
        g_custom_slot_skill[slot] == 0)
        g_custom_slot_skill[slot] = 1;

    altitude = altitudes[g_custom_slot_skill[slot]] + 10;
    print_to_handle_b1bb0(handle, ADDRESS(g_sim_enemy_position),
                          x, y, shift, shift, (altitude * 100 - 8192) >> 3);
    print_to_handle_b1bb0(handle, ADDRESS(g_sim_route));
    if (g_sim_encounter == 1) {
        print_to_handle_b1bb0(handle, ADDRESS(g_sim_enemy_advantage_start),
                              x, y, (int32_t)altitudes[g_custom_slot_skill[slot]] + 10, shift, shift);
        print_to_handle_b1bb0(handle, ADDRESS(g_sim_enemy_advantage_end),
                              x, y + g_sim_saved_distance,
                              (int32_t)altitudes[g_custom_slot_skill[slot]] + 10, shift, shift);
    } else if (g_sim_encounter == 0 || g_sim_encounter == 2) {
        print_to_handle_b1bb0(handle, ADDRESS(g_sim_enemy_headon_start),
                              x, y, (int32_t)altitudes[g_custom_slot_skill[slot]] + 10, shift, shift);
        print_to_handle_b1bb0(handle, ADDRESS(g_sim_enemy_headon_end),
                              x, terrain->y, (int32_t)altitudes[g_custom_slot_skill[slot]] + 10, shift, shift);
    }
    print_to_handle_b1bb0(handle, ADDRESS(g_sim_enemy_target));
}

static void finish_simulator_exit(void)
{
    ef_addr32 loading;

    g_sim_session_active = 1;
    if (g_network_session_ready == 1) {
        g_plane_window_redrawn = 0;
        set_pending_name_ac7a8(ADDRESS(g_sim_transmit_page));
        return;
    }
    if (!g_custom_slot_guns_only[0]) {
        g_ui_reset_flag = 0;
        set_pending_name_ac7a8(ADDRESS(g_sim_weapons_page));
        return;
    }
    g_plane_window_redrawn = 0;
    loading = find_named_or_abort_a46cc(ADDRESS(g_sim_loading_page));
    refresh_all_widgets_a4c84();
    activate_widget_a4cb4(EF_U8(loading + SIM_DIALOG_INDEX));
    clear_word_41eeda();
    g_frontend_pending_latch = 100;
}

/* 0x7d2f8, 2916 bytes. Save the custom simulator scenario and exit its dialog. */
void close_simulator_7d2f8(void)
{
    ef_addr32 dialog;
    uint32_t handle;
    unsigned i, terrain;
    int players, flights, enemies, ordinal;

    read_button_selection_7cf64();
    copy_last_token_abe44(ADDRESS(g_sim_custom_token));
    g_player_mission_group = 0;
    g_player_mission_flight = 0;
    g_player_mission_target = 0;
    g_frontend_connection_mode = 2;
    g_flight_world_active = 1;

    memcpy_dc832(ADDRESS(g_sim_saved_slots), ADDRESS(g_custom_slot_type), sizeof(g_custom_slot_type));
    memcpy_dc832(ADDRESS(g_sim_saved_counts), ADDRESS(g_custom_slot_count), SIM_SLOT_COUNT);
    memcpy_dc832(ADDRESS(g_sim_saved_guns), ADDRESS(g_custom_slot_guns_only), SIM_SLOT_COUNT);
    memcpy_dc832(ADDRESS(g_sim_saved_skills), ADDRESS(g_custom_slot_skill), SIM_SLOT_COUNT);

    g_sim_debrief_group = 0;
    g_sim_scenario_texture = 0;
    g_map_sprite_sheet = 0;
    g_sim_session_active = 1;
    g_sim_replay_window_open = 1;

    handle = (uint32_t)open_slot_a7948(ADDRESS(g_sim_config_filename));
    if (handle == UINT32_MAX)
        guest_callptr1_x(g_gui_error_hook, ADDRESS(g_sim_create_error));

    dialog = find_named_or_abort_a46cc(ADDRESS(g_sim_custom_dialog));
    find_widget_checked_a78bc(dialog, ADDRESS(g_sim_guns_yes));

    players = g_custom_slot_count[0];
    flights = players > 4 ? 2 : 1;
    enemies = 0;
    for (i = 1; i < SIM_SLOT_COUNT; ++i)
        enemies += g_custom_slot_count[i] != 0;

    /* The dialog normally restores and checks one of these saved choices. */
    terrain = g_sim_saved_terrain;
    if (terrain >= sizeof(terrain_options) / sizeof(terrain_options[0]))
        terrain = 0;
    for (i = 0; i < sizeof(terrain_options) / sizeof(terrain_options[0]); ++i) {
        ef_addr32 widget = find_widget_checked_a78bc(dialog, terrain_options[i].widget);
        if (EF_U8(widget + SIM_WIDGET_SELECTED) & 1)
            terrain = i;
    }

    g_sim_saved_distance = read_sim_choice(dialog, distance_options, 4, 20);
    g_combat_skill_level = read_sim_choice(dialog, difficulty_options, 3, g_combat_skill_level);
    g_sim_encounter = read_sim_choice(dialog, encounter_options, 3, g_sim_encounter);
    g_sim_saved_terrain = (uint8_t)terrain;
    g_sim_saved_encounter = g_sim_encounter;
    g_sim_saved_difficulty = g_combat_skill_level;

    print_to_handle_b1bb0(handle, ADDRESS(g_sim_mission_count));
    print_to_handle_b1bb0(handle, ADDRESS(g_sim_world_status));
    print_to_handle_b1bb0(handle, ADDRESS(g_sim_completion), enemies);
    for (i = 0; i < (unsigned)enemies; ++i)
        print_to_handle_b1bb0(handle, ADDRESS(g_sim_condition), i);
    print_to_handle_b1bb0(handle, ADDRESS(g_sim_player_mission), flights);
    write_player_flight(handle, players < 4 ? players : 4, &player_routes[0]);
    if (flights == 2)
        write_player_flight(handle, players - 4, &player_routes[1]);

    print_to_handle_b1bb0(handle, ADDRESS(g_sim_enemy_mission), enemies);
    ordinal = 0;
    for (i = 1; i < SIM_SLOT_COUNT; ++i) {
        if (g_custom_slot_count[i]) {
            write_enemy_flight(handle, i, ordinal);
            ++ordinal;
        }
    }

    for (i = 0; i < sizeof(base_lines) / sizeof(base_lines[0]); ++i)
        print_to_handle_b1bb0(handle, base_lines[i]);
    close_handle_a7990(handle);
    finish_simulator_exit();
}

/* 0x82e40, 483 bytes. Load the small text file named by the pointer at 0x12b36c (1..0x400 bytes), blank its 0x1a bytes, rewrite eleven keyword lines in turn (find the keyword fragment, compact it and append the current status value written by the matching 0x827xx/0x82bxx writer) and save the buffer back to the same file. */
void rewrite_status_file_82e40(void)
{
    char buffer[0x401];
    ef_addr32 buf = ef_guest_address(buffer);
    uint32_t name = g_settings_file_name;
    uint32_t size = read_file_payload_size_b3b90(name);
    int16_t i;

    if (size == 0u || size > 0x400u)
        return;
    load_file_unpacked_b3c04(name, buf);
    buffer[size] = 0;
    for (i = 0; (int32_t)i < (int32_t)size; i++) {
        if ((uint8_t)buffer[i] == 0x1au)
            buffer[i] = 0;
    }
    compact_ui_fragment(find_matching_ui_fragment(buf, 0x00188a90u));
    write_status_byte_15bdd0(buf + guest_string_length(buf));
    compact_ui_fragment(find_matching_ui_fragment(buf, 0x00188ad8u));
    format_state_bytes_82b6c(buf + guest_string_length(buf));
    compact_ui_fragment(find_matching_ui_fragment(buf, 0x00188aa4u));
    write_status_byte_15b7e4(buf + guest_string_length(buf));
    compact_ui_fragment(find_matching_ui_fragment(buf, 0x00188ae0u));
    write_ui_status_float(buf + guest_string_length(buf));
    compact_ui_fragment(find_matching_ui_fragment(buf, 0x00188aecu));
    write_status_high_word(buf + guest_string_length(buf));
    compact_ui_fragment(find_matching_ui_fragment(buf, 0x00188aacu));
    write_status_byte_1a5c0d(buf + guest_string_length(buf));
    compact_ui_fragment(find_matching_ui_fragment(buf, 0x00188a9cu));
    write_status_byte_1fcb30(buf + guest_string_length(buf));
    compact_ui_fragment(find_matching_ui_fragment(buf, 0x00188ab4u));
    write_ui_status_flags_a(buf + guest_string_length(buf));
    compact_ui_fragment(find_matching_ui_fragment(buf, 0x00188b00u));
    write_status_queried_value(buf + guest_string_length(buf));
    compact_ui_fragment(find_matching_ui_fragment(buf, 0x00188abcu));
    write_ui_status_flags_b(buf + guest_string_length(buf));
    compact_ui_fragment(find_matching_ui_fragment(buf, 0x00188b14u));
    write_status_dword_122dc4(buf + guest_string_length(buf));
    write_whole_file_b3d00(g_settings_file_name, buf, guest_string_length(buf));
}

/* 0x830b8, 219 bytes. Rewrite the settings file with the status text lines appended. */
void rewrite_settings_830b8(void)
{
    uint8_t text[0x400];
    ef_addr32 buf = ef_guest_address(text);
    ef_addr32 name = g_settings_file_name;
    uint32_t length = guest_fn_b3b90(name);
    uint32_t i;

    if (length == 0 || length > 0x400u)
        return;
    guest_fn_b3c04(name, buf);
    text[length] = 0;
    for (i = 0; (int16_t)i < (int32_t)length; i++) {
        if (text[(int16_t)i] == 0x1a)
            text[(int16_t)i] = 0;
    }
    compact_ui_fragment(find_matching_ui_fragment(buf, 0x00188ae0u));
    write_ui_status_float(buf + guest_string_length(buf));
    compact_ui_fragment(find_matching_ui_fragment(buf, 0x00188ab4u));
    write_ui_status_flags_a(buf + guest_string_length(buf));
    compact_ui_fragment(find_matching_ui_fragment(buf, 0x00188abcu));
    write_ui_status_flags_b(buf + guest_string_length(buf));
    write_whole_file_b3d00(g_settings_file_name, buf, guest_string_length(buf));
}
