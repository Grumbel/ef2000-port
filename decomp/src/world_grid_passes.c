/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/world_grid.h"

#define UNIT_SLOTS 6

enum unit_pass { FIRST_UNIT_PASS, SECOND_UNIT_PASS, RETARGET_UNIT_PASS };

static void run_unit_pass(enum unit_pass pass, int16_t unit)
{
    switch (pass) {
    case FIRST_UNIT_PASS:
        update_unit_frame(unit);
        break;
    case SECOND_UNIT_PASS:
        update_unit_pass(unit);
        break;
    default:
        maybe_retarget_8d554(unit);
        break;
    }
}

/* Run PASS for the six unit words at +0x50 of every active flight (reset
 * state 1), skipping the sentinel row 255. The count is reread after
 * every flight. */
static void for_each_active_unit(enum unit_pass pass)
{
    int16_t row, slot;

    for (row = 0; row < g_flight_count; ++row) {
        ef_flight_group *flight;

        if (row == 0xff)
            continue;
        flight = EF_FLIGHT_GROUP(row);
        if (((const ef_flight_group *)&flight->owner)->active != 1u)
            continue;
        for (slot = 0; slot < UNIT_SLOTS; ++slot) {
            flight = EF_FLIGHT_GROUP(row);
            run_unit_pass(pass, flight->units[slot]);
        }
    }
}

/* 0x8dd48, 339 bytes. Run the three passes over the units of all active
 * flights, then check the cell triggers. The number of flights is read again
 * after every flight. */
void run_unit_passes(void)
{
    g_player_link_checked = 0;
    for_each_active_unit(FIRST_UNIT_PASS);
    for_each_active_unit(SECOND_UNIT_PASS);
    for_each_active_unit(RETARGET_UNIT_PASS);
    check_cell_trigger_8d030();
}
