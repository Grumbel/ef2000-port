/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"

enum {
    grid_row_none = 0xff,
    grid_point_launch = 5
};

static ef_world_grid_cell *clock_row(int16_t row)
{
    return ef_guest_memory_ptr(g_world_grid_base + (int32_t)row * (int32_t)sizeof(ef_world_grid_cell));
}

static int16_t slot_height_unit(void)
{
    return (int16_t)(g_grid_secondary_selector >> 16);
}

#ifdef __WATCOMC__
static uint16_t slot_height_compare(double previous, const double *remembered);
#pragma aux slot_height_compare = "fcomp qword ptr [eax]" "fnstsw ax" \
    parm [8087] [eax] value [ax] modify exact [eax]
#endif

/* C3 is set for equality and unordered comparisons on the original x87. */
static int slot_height_matches(double previous)
{
#ifdef __WATCOMC__
    return (slot_height_compare(previous, &g_grid_remembered_slot_height) & 0x4000u) != 0;
#else
    return !(previous < g_grid_remembered_slot_height ||
             previous > g_grid_remembered_slot_height);
#endif
}

static void refresh_active_slot_height(void)
{
    uint8_t slot;
    double previous;
    double next;

    if (g_world_grid_mode != 0) {
        int16_t row = g_active_grid_index;
        send_two_word_byte_packet_42((uint16_t)row, clock_row(row)->activity_countdown, 1);
    }
    slot = clock_row(g_active_grid_index)->activity_countdown;
    previous = unit_slot_value_84f60(slot_height_unit(), (uint8_t)(slot - 1));
    if (!slot_height_matches(previous) && previous != 0.0)
        return;

    slot = clock_row(g_active_grid_index)->activity_countdown;
    next = unit_slot_value_84f60(slot_height_unit(), slot);
    g_grid_remembered_slot_height = next == 0.0 ? -304.8 : next;
    if (g_cockpit_view_target_mode == 0)
        g_grid_displayed_slot_height = g_grid_remembered_slot_height;
}

/* 0x8516c, 489 bytes. Step to the next grid point and consult the preceding
 * point's clock when the next point is a launch entry. */
void advance_grid_clock_point_8516c(int16_t row)
{
    ef_world_grid_cell *cell = clock_row(row);
    unsigned previous_slot = cell->activity_countdown;
    const ef_grid_clock_point *points;

    if ((int)previous_slot >= (int)cell->activity_count - 1)
        return;

    ++cell->activity_countdown;
    if (row == grid_row_none)
        return;

    if (row == g_active_grid_index)
        refresh_active_slot_height();

    cell = clock_row(row);
    points = ef_guest_memory_ptr(cell->clock_base);
    if (points[previous_slot + 1].kind != grid_point_launch) {
        cell->use_activity_clock = 0;
    } else {
        uint8_t has_clock = clock_triplet_is_present((ef_addr32)(uintptr_t)points[previous_slot].clock);
        clock_row(row)->use_activity_clock = has_clock != 0;
    }
}
