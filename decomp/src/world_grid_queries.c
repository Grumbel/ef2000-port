/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"

#include <math.h>
#include "ef_mem.h"

/* 0x0002beb0  size 0x55  drafted. Never short-circuit the seven lookup
 * attempts: each visit increments the original diagnostic lookup counter. */
uint8_t grid_has_active_link(int16_t cell)
{
    uint16_t entry;
    uint8_t found = 0;
    for (entry = 0; entry < 7; ++entry) {
        int16_t index = EF_FLIGHT_GROUP(cell)->units[entry];
        ef_addr32 ptr = lookup_filtered_indexed_object(index);
        if (ptr != 0) {
            const uint8_t *object = (const uint8_t *)ef_guest_memory_ptr(ptr);
            if (object[0x18d] != 0) {
                found = 1;
            }
        }
    }
    return found;
}

/* 0x0002bf08  size 0x5f  drafted. The +0x4f entry count is not capped at
 * seven in the original; the iteration also continues after a match. */
uint8_t grid_has_object_mode(int16_t cell, uint8_t mode)
{
    uint16_t entry = 0;
    uint8_t found = 0;
    for (;;) {
        const ef_flight_group *row = EF_FLIGHT_GROUP(cell);
        if (entry >= row->count) {
            break;
        }
        {
            int16_t index = row->units[entry];
            ef_addr32 ptr = lookup_filtered_indexed_object(index);
            if (ptr != 0) {
                const uint8_t *object = (const uint8_t *)ef_guest_memory_ptr(ptr);
                if ((object[0x24] & 0x08) == 0 && object[0x16c] == mode) {
                    found = 1;
                }
            }
        }
        ++entry;
    }
    return found;
}

/* 0x0002dba4  size 0x52  drafted. The 0xff sentinel is a signed-AX
 * equality check; other negative values remain eligible for the loop. */
uint8_t grid_is_current_or_external(int16_t cell)
{
    uint16_t i;
    if (cell == 0xff) {
        return 0;
    }
    if (cell == g_active_group) {
        return 1;
    }
    if (g_network_game != 0) {
        for (i = 0; i < g_network_player_count; ++i) {
            if (external_grid_link_matches(cell, (uint8_t)i) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

/* 0x0002e910  size 0x39  drafted. Byte-level event relation predicate;
 * this changes AH and sometimes EDX in the original, but callers only
 * consume AL. No input signedness applies to either byte. */
uint8_t grid_event_matches(uint8_t code, uint8_t mode)
{
    if (code == 0) return (uint8_t)(mode == 1);
    if (code == 1) return (uint8_t)(mode == 0);
    if (code == 2) return (uint8_t)(mode != 2);
    return 0;
}

static ef_scene_child *scene_target_child(const ef_scene_node *node, uint8_t child_index)
{
    return ef_guest_memory_ptr(node->child_slots + (uint32_t)child_index * sizeof(ef_scene_child));
}

static uint8_t scene_child_trace_blocked(const ef_scene_node *node, const ef_motion_object *unit)
{
    double point[3];

    point[0] = (int32_t)node->position[2] * g_child_target_grid_scale * g_child_target_trace_scale;
    point[1] = (int32_t)node->position[0] * g_child_target_grid_scale * g_child_target_trace_scale;
    point[2] = (int32_t)node->position[1] * g_child_target_grid_scale * g_child_target_trace_scale +
        g_child_target_trace_height_offset;
    return (uint8_t)store_scaled_vectors_7b08c(ef_guest_address(point),
        ef_guest_address(unit->position));
}

/* 0x270d0, 631 bytes. Select the first eligible attached unit in range. */
void select_scene_child_target_270d0(int16_t scene_index, uint8_t child_index)
{
    ef_addr32 node_address = lookup_scene_node(scene_index);
    const ef_scene_node *node = ef_guest_memory_ptr(node_address);
    ef_scene_child *child = scene_target_child(node, child_index);
    uint8_t category = child->category;
    double radius = g_grid_category_types[category].selection_range * g_child_target_grid_scale;
    volatile double range = radius;
    volatile double extent = radius * (category == 1 ? g_child_target_category_one_extent_scale :
                                       g_child_target_extent_scale);
    volatile double x = ((int32_t)node->position[2] >> 8) * g_child_target_grid_scale;
    volatile double y = ((int32_t)node->position[0] >> 8) * g_child_target_grid_scale;
    int16_t cell_index;

    child->target_index = 0xff;
    for (cell_index = 0; cell_index < g_unit_count; ++cell_index) {
        const ef_flight_group *cell = EF_FLIGHT_GROUP(cell_index);
        const ef_external_grid_node *group;
        uint16_t slot;

        if (cell->active != 1 ||
            fabs(cell->position[0] - x) > extent ||
            fabs(cell->position[1] - y) > extent)
            continue;
        group = ef_guest_memory_ptr(g_ground_sites +
            (node->owner_packed >> 16) * (int32_t)sizeof(ef_external_grid_node));
        if (grid_event_matches((uint8_t)cell->side, group->event_mode) == 0)
            continue;

        for (slot = 0; slot < 6; ++slot) {
            int16_t index = cell->units[slot];
            ef_addr32 unit_address = lookup_filtered_indexed_object(index);
            const ef_motion_object *unit;

            if (unit_address == 0)
                continue;
            unit = ef_guest_memory_ptr(unit_address);
            if ((unit->flags & 0x0cu) != 0 ||
                (unit->association != 0 && scene_target_child(node, child_index)->category != 1))
                continue;
            if ((double)unit_vector_distance_8bf58(index, node_address) >= range ||
                scene_child_trace_blocked(node, unit) != 0)
                continue;

            index = cell->units[slot];
            child = scene_target_child(node, child_index);
            child->target_index = index;
            dispatch_unit_event_46254(0x089au, index, 0x82u, (uint32_t)(int32_t)scene_index, 0u, 0u);
            return;
        }
    }
}

/* 0x17474, 9 bytes. */
uint32_t call_2dba4_17474(int16_t index)
{
    return (uint32_t)grid_is_current_or_external((int32_t)index) & 0xffff00ffu;
}

/* 0x3bd28, 34 bytes. Grid row byte +0x1a in 0x0a..0x0c returns 0, else 1. */
uint8_t grid_row_state_allowed(int16_t cell)
{
    uint8_t state = EF_FLIGHT_GROUP(cell)->mode;
    if (state >= EF_MODE_WAIT_FOR_RUNWAY && state <= EF_MODE_IN_HANGAR)
        return 0;
    return 1;
}

/* 0x17480, 71 bytes. */
uint32_t cell_blocked_17480(uint32_t index, int32_t x)
{
    int32_t row = EF_FLIGHT_GROUP(index)->allegiance;
    int32_t column = (int16_t)g_side_relation_count;
    int8_t cell = (int8_t)EF_U8(g_side_relations + (uint32_t)(column * row + x));
    if (cell > 0)
        return 0;
    return (uint8_t)unit_kind_allows_174f8(index) != 0;
}
