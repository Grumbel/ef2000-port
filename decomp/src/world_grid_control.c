/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"

/* 0x0002b558  size 0x65  drafted. The first row's link_state/forward_link
 * fields are updated before a possible back-link. The original updates
 * the back-link when mode is zero or the neighbor's tag matches a global. */
void link_grid_cell(int16_t cell, int16_t neighbor)
{
    ef_flight_group *row = EF_FLIGHT_GROUP(cell);
    row->intercept_kind = EF_TARGET_FLIGHT;
    row->intercept_target = neighbor;

    if (g_network_game == 0 ||
        EF_FLIGHT_GROUP(neighbor)->owner == g_local_player) {
        EF_FLIGHT_GROUP(neighbor)->intercepted_by = cell;
    }

    set_grid_link_state(cell, EF_MODE_INTERCEPT);
    copy_grid_link_position(cell);
}

/* 0x0002e030  size 0x5a  drafted. Row 0xff is the only rejected sentinel.
 * Reloading the grid pointer after the derived reset is observable if that
 * subroutine changes global state. Original stores are two 32-bit words. */
void reset_grid_cell_state(int16_t cell)
{
    if (cell != 0xff) {
        ef_flight_group *row = EF_FLIGHT_GROUP(cell);
        row->active = 0;
        reset_grid_cell_derived(cell);
        row = EF_FLIGHT_GROUP(cell);
        row->last_fuel = row->fuel;
        if (g_network_game != 0) {
            update_grid_visual_state(cell);
        }
    }
}
