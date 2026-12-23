/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Unit state snapshot and cursor mode selection. */

/* Unit fields: doubles in the order of the flight model. */
#define OBJ_POSITION 0x49u
#define OBJ_ANGLES 0x61u
#define OBJ_MATRIX 0xa1u

/* 0x7222c, 354 bytes. Copy the player's position, angles and attitude matrix into a unit record and refresh it. */
void store_player_attitude_7222c(int16_t unit)
{
    ef_addr32 obj = lookup_filtered_indexed_object(unit);
    double *position;
    double *angles;
    double *attitude;

    if (obj == 0)
        return;
    position = ef_guest_memory_ptr(obj + OBJ_POSITION);
    angles = ef_guest_memory_ptr(obj + OBJ_ANGLES);
    attitude = ef_guest_memory_ptr(obj + OBJ_MATRIX);
    position[0] = g_player_position[0];
    position[1] = g_player_position[1];
    position[2] = g_player_position[2];
    angles[0] = g_player_heading_angle;
    angles[1] = g_player_pitch_angle;
    angles[2] = g_player_roll_angle;
    attitude[0] = g_player_attitude_00;
    attitude[1] = g_player_attitude_01;
    attitude[2] = g_player_attitude_02;
    attitude[3] = g_player_attitude_10;
    attitude[4] = g_player_attitude_11;
    attitude[5] = g_player_attitude_12;
    attitude[6] = g_player_attitude_20;
    attitude[7] = g_player_attitude_21;
    attitude[8] = g_player_attitude_22;
    guest_fn_73d50_w(unit);
}

/* 0x6697c, 330 bytes. Pick the cursor mode from the player's selected station kind and the panel mode. */
void select_cursor_mode_6697c(void)
{
    ef_addr32 obj = lookup_filtered_indexed_object(g_watched_unit);
    int32_t slot;
    int16_t kind;

    EF_U8(0x001f9098u) = 0;
    if (obj == 0)
        return;
    slot = EF_S32(obj + 0x1d4u) >> 24;
    g_radar_surface_mode = 0;
    kind = (int16_t)(int8_t)EF_U8(obj + (uint32_t)slot * 3u + 0x19bu);
    switch (g_cockpit_mode) {
    case 3:
        if (kind == 1) {
            g_tactical_panel_mode = 6;
        } else if (kind == 2) {
            if (g_tactical_cursor_lock == 0)
                EF_U8(0x001f9098u) = 1;
            else
                EF_U8(0x001f9098u) = 2;
            g_tactical_panel_mode = 0;
        } else if (kind == 4 || kind == 5) {
            g_tactical_panel_mode = 1;
        } else {
            g_tactical_panel_mode = 0;
        }
        return;
    case 4:
        if ((uint16_t)kind < 8) {
            if ((uint16_t)kind == 6)
                g_tactical_panel_mode = 7;
            else if ((uint16_t)kind < 6)
                g_tactical_panel_mode = ((uint16_t)kind == 1) ? 6 : 3;
            else
                g_tactical_panel_mode = 4;
        } else if ((uint16_t)kind == 8) {
            g_tactical_panel_mode = 2;
            g_radar_surface_mode = 1;
        } else if ((uint16_t)kind < 10) {
            g_tactical_panel_mode = 9;
        } else if ((uint16_t)kind == 0xa || (uint16_t)kind == 0xb || (uint16_t)kind == 0x1c) {
            g_tactical_panel_mode = 5;
        } else {
            g_tactical_panel_mode = 3;
        }
        return;
    case 6:
        g_tactical_panel_mode = 8;
        return;
    default:
        g_tactical_panel_mode = 10;
        return;
    }
}
