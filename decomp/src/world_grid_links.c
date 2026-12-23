/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"

static ef_external_grid_node *external_node(int16_t index)
{
    return (ef_external_grid_node *)((uint8_t *)ef_guest_memory_ptr(g_ground_sites)
                                     + (int32_t)index * 0x45);
}

/* 0x0002afcc  size 0xab  drafted. Called from 0x2b0b4 and 0x2b1f4.
 * The original uses literal 0xff as the absent-link sentinel, not -1. */
void detach_grid_link_on_mode_change(int16_t cell, uint8_t next_mode)
{
    ef_flight_group *row = EF_FLIGHT_GROUP(cell);
    if (row->mode == EF_MODE_INTERCEPT) {
        if (row->intercept_kind == EF_TARGET_FLIGHT) {
            int16_t next_cell = row->intercept_target;
            if (next_cell != 0xff) {
                ef_flight_group *other = EF_FLIGHT_GROUP(next_cell);
                if (other->intercepted_by == cell && next_mode != 3) {
                    other->intercepted_by = 0xff;
                    row->intercept_target = 0xff;
                    row->intercept_kind = EF_TARGET_NONE;
                }
            }
        }
    } else if (row->mode == EF_MODE_ATTACK_SITE) {
        if ((row->mission == EF_FLIGHT_MISSION_CLOSE_SUPPORT || row->mission == EF_FLIGHT_MISSION_BATTLEFIELD) &&
            cell != g_active_group) {
            EF_FLIGHT_GROUP(cell)->target_kind = EF_TARGET_NONE;
        }
    }
}

/* 0x0002b5c0  size 0x74  drafted. Original callers 0x46454 and 0x47764.
 * The external record stores only the low byte of the source cell index. */
void link_external_grid_cell(int16_t cell, int16_t node)
{
    ef_flight_group *row = EF_FLIGHT_GROUP(cell);
    row->intercept_kind = EF_TARGET_SITE;
    row->intercept_target = node;
    if (g_network_game == 0 ||
        external_node(node)->marker == g_local_player) {
        external_node(node)->back_reference = (uint8_t)cell;
    }
    set_grid_link_state(cell, EF_MODE_INTERCEPT);
    refresh_external_grid_position(cell);
}

/* 0x0002b634  size 0x5b  drafted. Copies the linked row's position
 * into this row's inherited position. Caller checks: 0x72fd/0x2b5b5. */
void copy_grid_link_position(int16_t cell)
{
    ef_flight_group *row = EF_FLIGHT_GROUP(cell);
    ef_flight_group *source = EF_FLIGHT_GROUP(row->intercept_target);
    row->intercept_position[0] = source->position[0];
    row->intercept_position[1] = source->position[1];
    row->intercept_position[2] = source->position[2];
}

/* 0x0002b690  size 0x76  drafted. 0x2b5c0 and 0x46454 call it.
 * Three signed 32-bit external coordinates are stored at +0x0f/+0x07/+0x0b
 * respectively as scaled 64-bit doubles in the world-grid row. */
void refresh_external_grid_position(int16_t cell)
{
    ef_flight_group *row = EF_FLIGHT_GROUP(cell);
    ef_external_grid_node *source = external_node(row->intercept_target);
    row->intercept_position[0] = (double)((long double)source->component_c *
                                          (long double)g_external_grid_scale);
    row->intercept_position[1] = (double)((long double)source->component_a *
                                          (long double)g_external_grid_scale);
    row->intercept_position[2] = (double)((long double)source->component_b *
                                          (long double)g_external_grid_scale);
}
