/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

enum {
    NO_GRID_ROW = 0xff,
    GRID_ROW_SIZE = 0xca,
    GRID_ROW_UNIT = 0x50,
    GRID_ROW_WAYPOINT = 0x8e
};

static const double DEFAULT_WAYPOINT_ALTITUDE = -304.8; /* 1000 ft */

/* Nonzero when the active grid row belongs to the player's unit. */
static int active_row_is_player(void)
{
    ef_addr32 row;

    if (g_active_grid_index == NO_GRID_ROW)
        return 0;
    row = g_world_grid_base + (uint32_t)(g_active_grid_index * GRID_ROW_SIZE);
    return (int32_t)EF_U16(row + GRID_ROW_UNIT) == (int32_t)g_watched_unit;
}

/* 0x85a24. AUTOPILOT HOEHER on the waypoint axis: advance the player's
 * row to its next target. */
void refresh_player_row_target(void)
{
    if (active_row_is_player())
        refresh_row_target_857bc(g_active_grid_index);
}

/* 0x85a60. AUTOPILOT NIEDRIGER on the waypoint axis: go back to the
 * previous waypoint, take the autopilot altitude from it, and tell the
 * other side in a linked game. */
void step_player_row_back(void)
{
    uint8_t waypoint;
    double altitude;

    if (!active_row_is_player())
        return;
    decrement_grid_activity(g_active_grid_index);
    waypoint = EF_U8(g_world_grid_base + (uint32_t)(g_active_grid_index * GRID_ROW_SIZE)
                     + GRID_ROW_WAYPOINT);
    altitude = unit_slot_value_84f60(g_watched_unit, waypoint);
    g_grid_remembered_slot_height = altitude == 0.0 ? DEFAULT_WAYPOINT_ALTITUDE : altitude;
    if (g_cockpit_view_target_mode == 0)
        g_grid_displayed_slot_height = g_grid_remembered_slot_height;
    if (g_world_grid_mode)
        send_two_word_byte_packet_42((uint16_t)g_active_grid_index,
            EF_U8(g_world_grid_base + (uint32_t)(g_active_grid_index * GRID_ROW_SIZE)
                  + GRID_ROW_WAYPOINT), 0);
}
