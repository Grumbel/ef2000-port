/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/world_grid.h"

#define GRID_CELL_NONE      0xff
#define CONNECTION_MODE_RECORDING 3u

/* 0x2e740, 461 bytes, EAX cell plus a stack double RATE and dword
 * IMMEDIATE, ret 0xc. Step one active grid cell. The rate is stored at
 * 0x1a3140 for the callees. IMMEDIATE (1) resets the cell state and runs
 * 0x2ced4 before the update. In multiplayer a cell owned by another
 * player is only reported (0x546c0) when its object belongs to the local
 * one. Otherwise the selected cell (0x19bb5e) or the reset state +0x20
 * pick one of the advance helpers, then 0x2d488 updates the cell; in
 * multiplayer a non-immediate step of an own or unowned cell is sent
 * through 0x54c10. */
void step_grid_cell_2e740(int32_t cell_index, double rate, uint32_t immediate)
{
    int16_t index = (int16_t)cell_index;
    ef_flight_group *cell;
    ef_addr32 obj;

    if (g_frontend_connection_mode == CONNECTION_MODE_RECORDING)
        record_track_sample_2e494();
    if (index == GRID_CELL_NONE)
        return;
    cell = EF_FLIGHT_GROUP(index);
    if (cell->count == 0u)
        cell->mode = EF_MODE_NONE;
    if (cell->mode == EF_MODE_NONE)
        return;
    g_grid_cell_step_rate = rate;

    if ((uint8_t)immediate == 1u) {
        cell->active = 0u;
        move_flight_2ced4(index, rate);
        update_unit_2d488(index, rate);
        return;
    }

    if (g_network_game != 0u && cell->owner != g_local_player) {
        obj = lookup_filtered_indexed_object(
            cell->units[0]);
        if (obj != 0u && EF_U16(obj + 0x18u) == (uint16_t)g_local_player)
            send_grid_marker_short_packet(index);
        return;
    }

    if (index == g_active_group) {
        if (EF_FLIGHT_GROUP(g_active_group)->active == 0u)
            place_group_members_2e184(index);
        track_flight_2c778(index);
    } else if (cell->active == 1u) {
        if ((uint8_t)position_clear_2dee4((uint32_t)(int32_t)index) != 0u)
            reset_grid_cell_state(index);
        else
            track_flight_2c778(index);
    } else if (grid_is_visible_from_reference(index) != 0u) {
        place_group_members_2e184(index);
    } else {
        move_flight_2ced4(index, rate);
    }
    update_unit_2d488(index, rate);

    if (g_network_game == 0u || (uint8_t)immediate != 0u)
        return;
    cell = EF_FLIGHT_GROUP(index);
    if (cell->owner == g_local_player || cell->owner == GRID_CELL_NONE)
        send_unit_state_packet_54c10(index);
}
