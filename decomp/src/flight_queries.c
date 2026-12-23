/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"

#include <math.h>
#include "ef_mem.h"

/* 0x2beb0. Whether a unit of the flight is on the ground. All seven places
 * are looked up, which counts in a diagnostic counter. */
uint8_t flight_has_unit_on_ground(int16_t flight)
{
    uint16_t entry;
    uint8_t found = 0;
    for (entry = 0; entry < 7; ++entry) {
        int16_t index = EF_FLIGHT_GROUP(flight)->units[entry];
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

/* 0x2bf08. Whether a living unit of the flight is in MODE. The unit count is
 * not limited to seven, and the search goes on after a match. */
uint8_t flight_has_unit_in_mode(int16_t flight, uint8_t mode)
{
    uint16_t entry = 0;
    uint8_t found = 0;
    for (;;) {
        const ef_flight_group *record = EF_FLIGHT_GROUP(flight);
        if (entry >= record->count) {
            break;
        }
        {
            int16_t index = record->units[entry];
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

/* 0x2dba4. Whether a flight is that of the player or, in a network game, of
 * any player. */
uint8_t is_player_flight(int16_t index)
{
    uint16_t i;
    if (index == 0xff) {
        return 0;
    }
    if (index == g_active_group) {
        return 1;
    }
    if (g_network_game != 0) {
        for (i = 0; i < g_network_player_count; ++i) {
            if (network_player_in_flight_x(index, (uint8_t)i) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

/* 0x2e910. Whether side OTHER is an enemy of SIDE: 0 and 1 are enemies
 * of each other, 2 of both. */
uint8_t sides_are_enemies(uint8_t side, uint8_t other)
{
    if (side == 0) return (uint8_t)(other == 1);
    if (side == 1) return (uint8_t)(other == 0);
    if (side == 2) return (uint8_t)(other != 2);
    return 0;
}

static ef_scene_child *scene_target_child(const ef_scene_node *node, uint8_t child_index)
{
    return ef_guest_memory_ptr(node->child_slots + (uint32_t)child_index * sizeof(ef_scene_child));
}

static uint8_t scene_child_trace_blocked(const ef_scene_node *node, const ef_motion_object *unit)
{
    double point[3];

    point[0] = (int32_t)node->position[2] * g_child_target_map_scale * g_child_target_trace_scale;
    point[1] = (int32_t)node->position[0] * g_child_target_map_scale * g_child_target_trace_scale;
    point[2] = (int32_t)node->position[1] * g_child_target_map_scale * g_child_target_trace_scale +
        g_child_target_trace_height_offset;
    return (uint8_t)store_scaled_vectors_7b08c(ef_guest_address(point),
        ef_guest_address(unit->position));
}

/* 0x270d0, 631 bytes. Aim gun or launcher CHILD of ground object SCENE at
 * the first enemy unit in range and in sight, of the flights whose units are
 * simulated. */
void select_scene_child_target(int16_t scene_index, uint8_t child_index)
{
    ef_addr32 node_address = lookup_scene_node(scene_index);
    const ef_scene_node *node = ef_guest_memory_ptr(node_address);
    ef_scene_child *child = scene_target_child(node, child_index);
    uint8_t category = child->category;
    double radius = g_weapon_type_records[category].range * g_child_target_map_scale;
    volatile double range = radius;
    volatile double extent = radius * (category == 1 ? g_child_target_category_one_extent_scale :
                                       g_child_target_extent_scale);
    volatile double x = ((int32_t)node->position[2] >> 8) * g_child_target_map_scale;
    volatile double y = ((int32_t)node->position[0] >> 8) * g_child_target_map_scale;
    int16_t flight_index;

    child->target_index = 0xff;
    for (flight_index = 0; flight_index < g_flight_count; ++flight_index) {
        const ef_flight_group *flight = EF_FLIGHT_GROUP(flight_index);
        const ef_ground_site *site;
        uint16_t slot;

        if (flight->active != 1 ||
            fabs(flight->position[0] - x) > extent ||
            fabs(flight->position[1] - y) > extent)
            continue;
        site = ef_guest_memory_ptr(g_ground_sites +
            (node->owner_packed >> 16) * (int32_t)sizeof(ef_ground_site));
        if (sides_are_enemies((uint8_t)flight->side, site->side) == 0)
            continue;

        for (slot = 0; slot < 6; ++slot) {
            int16_t index = flight->units[slot];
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

            index = flight->units[slot];
            child = scene_target_child(node, child_index);
            child->target_index = index;
            dispatch_unit_event_46254(0x089au, index, 0x82u, (uint32_t)(int32_t)scene_index, 0u, 0u);
            return;
        }
    }
}

/* 0x17474, 9 bytes. is_player_flight for callers that test AX. */
uint32_t is_player_flight_eax(int16_t index)
{
    return (uint32_t)is_player_flight((int32_t)index) & 0xffff00ffu;
}

/* 0x3bd28, 34 bytes. Whether a flight is not waiting for the runway, taxiing
 * or in the hangar. */
uint8_t flight_not_parked(int16_t index)
{
    uint8_t mode = EF_FLIGHT_GROUP(index)->mode;
    if (mode >= EF_MODE_WAIT_FOR_RUNWAY && mode <= EF_MODE_IN_HANGAR)
        return 0;
    return 1;
}

/* 0x17480, 71 bytes. Whether the side X may strike flight INDEX: X is not
 * friendly to the flight's allegiance, and the flight is neither on the
 * ground nor taking off or landing. */
uint32_t can_strike_flight(uint32_t index, int32_t x)
{
    int32_t own = EF_FLIGHT_GROUP(index)->allegiance;
    int32_t count = (int16_t)g_side_relation_count;
    int8_t relation = (int8_t)EF_U8(g_side_relations + (uint32_t)(count * own + x));
    if (relation > 0)
        return 0;
    return (uint8_t)unit_kind_allows_174f8(index) != 0;
}
