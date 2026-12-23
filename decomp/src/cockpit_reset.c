/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Resetting the viewpoint and flight state when a flight starts. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define VIEW_MATRIX 0x001a5bc0u     /* 3x3 fixed point, 0x7fff = 1 */
#define VIEW_ANGLES 0x00127d3cu     /* three u16 angles */
#define VIEWED_OBJECT 0x0019bb5cu   /* high word: object index, 0xff none */
#define OBJECT_SIZE 0xcau
#define GROUP_POSITION 0x61u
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
    ef_addr32 object;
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
    object = g_group_table;
    if (viewed != 0xff)
        object += (int32_t)viewed * OBJECT_SIZE;
    g_player_position[0] = EF_F64(object + GROUP_POSITION);
    g_player_position[1] = EF_F64(object + GROUP_POSITION + 8u);
    g_player_position[2] = 0.0;
    clear_runtime_transient_counters();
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
