/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_guest_memory.h"
#include "ef_globals.h"

#define ADDRESS(pointer) (ef_guest_address((pointer)))

typedef struct {
    ef_addr32 mission;
    ef_addr32 group;
    ef_addr32 position;
    ef_addr32 waypoint;
    uint8_t side;
} kots_ground_mission;

static const kots_ground_mission ground_missions[] = {
    {EF_GLOBAL_ADDRESS(g_kots_ground_nato_0), EF_GLOBAL_ADDRESS(g_kots_vulcan_0),
     EF_GLOBAL_ADDRESS(g_kots_ground_near), EF_GLOBAL_ADDRESS(g_kots_scan_nato_0), 0},
    {EF_GLOBAL_ADDRESS(g_kots_ground_nato_1), EF_GLOBAL_ADDRESS(g_kots_vulcan_1),
     EF_GLOBAL_ADDRESS(g_kots_ground_far), EF_GLOBAL_ADDRESS(g_kots_scan_nato_1), 0},
    {EF_GLOBAL_ADDRESS(g_kots_ground_russian_0), EF_GLOBAL_ADDRESS(g_kots_shilka_0),
     EF_GLOBAL_ADDRESS(g_kots_ground_far), EF_GLOBAL_ADDRESS(g_kots_scan_russian_0), 1},
    {EF_GLOBAL_ADDRESS(g_kots_ground_russian_1), EF_GLOBAL_ADDRESS(g_kots_shilka_1),
     EF_GLOBAL_ADDRESS(g_kots_ground_near), EF_GLOBAL_ADDRESS(g_kots_scan_russian_1), 1},
    {EF_GLOBAL_ADDRESS(g_kots_ground_nato_2), EF_GLOBAL_ADDRESS(g_kots_challenger_0),
     EF_GLOBAL_ADDRESS(g_kots_patrol_near), EF_GLOBAL_ADDRESS(g_kots_patrol_nato_0), 0},
    {EF_GLOBAL_ADDRESS(g_kots_ground_nato_3), EF_GLOBAL_ADDRESS(g_kots_challenger_1),
     EF_GLOBAL_ADDRESS(g_kots_patrol_far), EF_GLOBAL_ADDRESS(g_kots_patrol_nato_1), 0},
    {EF_GLOBAL_ADDRESS(g_kots_ground_russian_2), EF_GLOBAL_ADDRESS(g_kots_t80),
     EF_GLOBAL_ADDRESS(g_kots_patrol_near), EF_GLOBAL_ADDRESS(g_kots_patrol_russian_0), 1},
    {EF_GLOBAL_ADDRESS(g_kots_ground_russian_3), EF_GLOBAL_ADDRESS(g_kots_t80),
     EF_GLOBAL_ADDRESS(g_kots_patrol_far), EF_GLOBAL_ADDRESS(g_kots_patrol_russian_1), 1},
};

static const ef_addr32 base_names[2] = {
    EF_GLOBAL_ADDRESS(g_kots_nato_airfield), EF_GLOBAL_ADDRESS(g_kots_russian_airfield),
};
static const ef_addr32 timeslots[2][8] = {
    {EF_GLOBAL_ADDRESS(g_kots_nato_timeslot_0), EF_GLOBAL_ADDRESS(g_kots_nato_timeslot_1),
     EF_GLOBAL_ADDRESS(g_kots_nato_timeslot_2), EF_GLOBAL_ADDRESS(g_kots_nato_timeslot_3),
     EF_GLOBAL_ADDRESS(g_kots_nato_timeslot_4), EF_GLOBAL_ADDRESS(g_kots_nato_timeslot_5),
     EF_GLOBAL_ADDRESS(g_kots_nato_timeslot_6), EF_GLOBAL_ADDRESS(g_kots_nato_timeslot_7)},
    {EF_GLOBAL_ADDRESS(g_kots_russian_timeslot_0), EF_GLOBAL_ADDRESS(g_kots_russian_timeslot_1),
     EF_GLOBAL_ADDRESS(g_kots_russian_timeslot_2), EF_GLOBAL_ADDRESS(g_kots_russian_timeslot_3),
     EF_GLOBAL_ADDRESS(g_kots_russian_timeslot_4), EF_GLOBAL_ADDRESS(g_kots_russian_timeslot_5),
     EF_GLOBAL_ADDRESS(g_kots_russian_timeslot_6), EF_GLOBAL_ADDRESS(g_kots_russian_timeslot_7)},
};

static void write_base_position(uint32_t handle, ef_addr32 format, int side)
{
    const ef_kots_side_base *base = &g_kots_side_bases[side];

    print_to_handle_b1bb0(handle, format, (int32_t)base->position[0],
        (int32_t)base->position[1]);
}

static void write_kots_pylons(uint32_t handle)
{
    int pylon;

    for (pylon = 0; pylon < 20; ++pylon) {
        const char *format = g_kots_pylon_empty;

        if (pylon < 4)
            format = g_kots_pylon_sidewinder;
        else if (g_kots_lock == 3 && pylon < 8)
            format = pylon < 6 ? g_kots_pylon_crv7 : g_kots_pylon_mk83;
        print_to_handle_b1bb0(handle, ADDRESS(format), (int32_t)pylon);
    }
}

static void write_kots_aircraft(uint32_t handle, int index)
{
    int side;
    int team_game;

    if (g_kots_lock == 1) {
        print_to_handle_b1bb0(handle, ADDRESS(g_kots_solo_mission),
            (uint32_t)g_kots_home_base_choice[index], (int32_t)index);
    } else if (g_kots_lock == 2) {
        print_to_handle_b1bb0(handle, ADDRESS(g_kots_team_mission),
            g_parser_enum_names[g_kots_base_side[index]],
            (uint32_t)g_kots_home_base_choice[index], (int32_t)index);
    } else {
        side = g_kots_base_side[index];
        print_to_handle_b1bb0(handle, ADDRESS(g_kots_base_mission),
            g_parser_enum_names[side], (uint32_t)side, (int32_t)index);
    }

    print_to_handle_b1bb0(handle, ADDRESS(g_kots_interceptor));
    write_kots_pylons(handle);

    team_game = g_kots_lock == 2;
    side = team_game ? g_kots_home_base_choice[index] : g_kots_base_side[index];
    write_base_position(handle, ADDRESS(team_game ? g_kots_team_position : g_kots_base_position), side);
    print_to_handle_b1bb0(handle, ADDRESS(g_kots_air_route));
    write_base_position(handle, ADDRESS(team_game ? g_kots_team_takeoff : g_kots_base_takeoff), side);
    write_base_position(handle, ADDRESS(team_game ? g_kots_team_patrol : g_kots_base_patrol), 1 - side);
    print_to_handle_b1bb0(handle, ADDRESS(g_kots_target));
}

static void write_kots_ground_missions(uint32_t handle)
{
    unsigned i;

    for (i = 0; i < sizeof(ground_missions) / sizeof(ground_missions[0]); ++i) {
        const kots_ground_mission *mission = &ground_missions[i];

        print_to_handle_b1bb0(handle, mission->mission,
            (int32_t)g_dialog_active_index_count + (int32_t)i);
        print_to_handle_b1bb0(handle, mission->group);
        write_base_position(handle, mission->position, mission->side);
        print_to_handle_b1bb0(handle, ADDRESS(g_kots_ground_route));
        write_base_position(handle, mission->waypoint, mission->side);
        print_to_handle_b1bb0(handle, ADDRESS(g_kots_target));
    }
}

static void write_kots_bases(uint32_t handle)
{
    unsigned base;
    unsigned slot;

    print_to_handle_b1bb0(handle, ADDRESS(g_kots_base_count));
    for (base = 0; base < 2; ++base) {
        print_to_handle_b1bb0(handle, base_names[base]);
        write_base_position(handle, ADDRESS(g_kots_airfield_position), (int)base);
        print_to_handle_b1bb0(handle, ADDRESS(g_kots_timeslot_count));
        for (slot = 0; slot < 8; ++slot)
            print_to_handle_b1bb0(handle, timeslots[base][slot]);
    }
    print_to_handle_b1bb0(handle, ADDRESS(g_kots_flak));
}

/* 0x5630, 2338 bytes. Write the custom campaign for the current KOTS
 * lobby, then queue the weapons screen. */
void initialize_campaign_5630(void)
{
    uint32_t handle;
    ef_addr32 dialog;
    int i;

    g_difficulty_word = 3;
    g_combat_skill_level = 3;
    copy_last_token_abe44(ADDRESS(g_kots_setup_token));
    g_frontend_connection_mode = 1;
    g_reference_mirror[0] = 0;
    g_reference_mirror[1] = 0;
    g_reference_mirror[2] = 0;
    select_chord_mode_5488();
    g_tactical_action_enabled = 1;
    g_sim_session_active = 1;
    g_sim_scenario_texture = 0;
    g_map_sprite_sheet = 0;

    handle = (uint32_t)open_slot_a7948(0, 0, 0, 0, ADDRESS(g_kots_custom_config));
    if (handle == UINT32_MAX)
        guest_callptr1_x(g_gui_error_hook, ADDRESS(g_kots_create_error));
    dialog = find_named_or_abort_a46cc(ADDRESS(g_kots_dialog_name));
    print_to_handle_b1bb0(handle, ADDRESS(g_kots_mission_count),
        (int32_t)g_dialog_active_index_count + (g_kots_lock == 3 ? 8 : 0));
    print_to_handle_b1bb0(handle, ADDRESS(g_kots_world_status));
    print_to_handle_b1bb0(handle, ADDRESS(g_kots_completion));
    find_widget_checked_a78bc(dialog, ADDRESS(g_kots_team_widget_name));
    find_widget_checked_a78bc(dialog, ADDRESS(g_kots_base_widget_name));

    for (i = 0; i < g_dialog_active_index_count; ++i)
        write_kots_aircraft(handle, i);
    if (g_kots_lock == 3)
        write_kots_ground_missions(handle);
    write_kots_bases(handle);

    close_handle_a7990(0, 0, 0, 0, handle);
    g_sim_session_active = 1;
    g_ui_reset_flag = 0;
    set_pending_name_ac7a8(ADDRESS(g_kots_weapons_page));
}
