/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Resetting the viewpoint and flight state when a flight starts. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define VIEW_MATRIX 0x001a5bc0u     /* 3x3 fixed point, 0x7fff = 1 */
#define VIEW_ANGLES 0x00127d3cu     /* three u16 angles */
#define VIEWED_OBJECT 0x0019bb5cu   /* high word: object index, 0xff none */
#define ONE_FIXED 0x7fffu
#define CELL 2048
#define HALF_CELL 0x400

static int32_t center_in_cell(int32_t value)
{
    return value / CELL * CELL + HALF_CELL;
}

static void level_attitude(void)
{
    g_player_attitude_00 = 1.0;
    g_player_attitude_11 = 1.0;
    g_player_attitude_22 = 1.0;
    g_player_attitude_01 = 0.0;
    g_player_attitude_02 = 0.0;
    g_player_attitude_10 = 0.0;
    g_player_attitude_12 = 0.0;
    g_player_attitude_20 = 0.0;
    g_player_attitude_21 = 0.0;
}

/* 0x00052f38, 781 bytes. Center the viewpoint in its map cell, reset the
 * view matrix and attitude to level, apply the stored view angles,
 * publish the eye position, reset the flight model, take the position from
 * the viewed group (or the first one) and clear the flight inputs. */
void reset_cockpit_view_52f38(void)
{
    const ef_flight_group *flight;
    int16_t viewed;
    uint32_t i;

    g_flight_frozen = 0u;
    g_player_x = center_in_cell(g_player_x);
    g_player_y = center_in_cell(g_player_y);
    latch_tick_counter();
    for (i = 0u; i < 9u; ++i)
        EF_U32(VIEW_MATRIX + i * 4u) = (i % 4u) == 0u ? ONE_FIXED : 0u;
    level_attitude();
    update_scene_angle_second(VIEW_MATRIX, (uint16_t)g_view_pitch);
    update_scene_angle_first(VIEW_MATRIX, EF_U16(VIEW_ANGLES + 2u));
    update_scene_angle_third(VIEW_MATRIX, EF_U16(VIEW_ANGLES + 4u));
    g_player_eye_y = (float)g_player_x;
    EF_U32(0x00127d70u) = 0u;
    EF_U32(0x00127d78u) = 0u;
    g_player_speed = 0u;
    g_player_eye_z = (float)g_player_height;
    EF_U32(0x00127d74u) = 0u;
    g_player_eye_x = (float)g_player_y;
    reset_flight_model_e78b4();
    viewed = (int16_t)(EF_S32(VIEWED_OBJECT) >> 16);
    flight = EF_FLIGHT_GROUP(viewed != 0xff ? viewed : 0);
    g_player_position[0] = flight->position[0];
    g_player_position[1] = flight->position[1];
    g_player_position[2] = 0.0;
    clear_flight_switches();
    publish_view_799d4();
    g_drag_chute_fitted = 1u;
    for (i = 0u; i < 3u; ++i) {
        g_player_external_force[i] = 0.0;
        g_player_external_moment[i] = 0.0;
        g_player_unused_inputs[i] = 0.0;
        g_wind[i] = 0.0;
    }
    g_player_store_mass = 0.0;
    g_player_store_drag = 0.0;
    g_player_elevator_trim = 0.0;
    g_player_flap_demand = 0.0;
    g_drag_chute_released = 0u;
    g_drag_chute_open = 0u;
    g_player_probe_out = 0u;
    g_player_airbrake_out = 0u;
    g_brakes_forced = 0u;
    g_autopilot_engaged = 0u;
}

/* 0x5fd8, 67 bytes. Reinitialise the game screens. */
void reinit_screens_5fd8(void)
{
    initialize_runtime_probe_latch();
    reinitialize_runtime_slots();
    reset_target_state_65960();
    reset_menu_page_5f634();
    set_indicator_5f8d4(g_pilot_aids_enabled);
    g_cockpit_mode_initialized = 0;
    clear_command_state_6bf4();
    refresh_all_event_slots();
    draw_label_entries_150d4();
    g_info_percent = 0;
}

/* 0x5f60, 120 bytes. Initialisation sequence. */
void init_sequence_5f60(void)
{
    fill_sine_table_5f944();
    initialize_runtime_probe_latch();
    reinitialize_runtime_slots();
    init_free_list_64fa4();
    reset_target_state_65960();
    reset_menu_page_5f634();
    reset_scroll_state_1f960();
    load_resource_1f0c8();
    notify_selected_object();
    g_pilot_aids_enabled = 1;
    g_tactical_overlay_enabled = 0;
    set_indicator_5f8d4(1);
    g_cockpit_mode_initialized = 0;
    clear_command_state_6bf4();
    update_flag_6b1c();
    copy_pending_name_6b50();
    refresh_all_event_slots();
    draw_label_entries_150d4();
    g_info_percent = 0;
    g_watched_unit_matches_grid = 0;
}
