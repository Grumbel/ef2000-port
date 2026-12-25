/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Steering a formation member towards its slot. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0x38284, 743 bytes. Send ground unit INDEX to where it has to go: the first one
 * of a site to the waypoint, the others to their place in the formation, seen
 * from the first unit or the one in front, whose heading turns the offset. In a
 * network game the machine that runs the unit sends its position, and the
 * others only let go of its parts (0x27348). */
void lead_ground_unit(int16_t index)
{
    ef_addr32 node = lookup_scene_node(index);
    ef_scene_node *unit;
    const ef_ground_site *site;
    const ef_scene_node *leader;
    const ef_scene_node *ahead;
    const ef_scene_formation_slot *slot;
    const ef_site_waypoint *waypoint;
    ef_addr32 other;
    int32_t m[9];
    int16_t formation;
    int32_t ox, oy, oz;
    int32_t x = 0, y = 0, z = 0;

    if (node == 0u)
        return;
    unit = EF_SCENE_NODE(node);
    if ((uint16_t)g_local_player != unit->owner) {
        if (g_network_game != 0u)
            detach_parts_27348(node);
        return;
    }
    if (unit->site_record == 0u)
        return;
    site = ef_guest_memory_ptr(unit->site_record);
    if (site->in_scene != 1u || g_flight_finished != 0u)
        return;
    if ((unit->flags & (EF_SCENE_NODE_DESTROYED | EF_SCENE_NODE_GONE)) == 0u) {
        formation = site->formation;
        if (unit->place != 0u) {
            other = lookup_scene_node(site->units[0]);
            if (other == 0u)
                return;
            leader = EF_SCENE_NODE(other);
            other = lookup_scene_node(site->units[unit->place - 1]);
            if (other == 0u)
                return;
            ahead = EF_SCENE_NODE(other);
            slot = &g_scene_formation_slots[formation][unit->place];
            set_identity_matrix(ef_guest_address(m));
            update_scene_angle_first(ef_guest_address(m),
                                     (uint16_t)-(slot->placement == 0u ? leader->heading : ahead->heading));
            ox = slot->offset[0];
            oy = slot->offset[1];
            oz = slot->offset[2];
            x = (ox * m[0] + oy * m[3] + oz * m[6]) >> 7;
            y = (ox * m[1] + oy * m[4] + oz * m[7]) >> 7;
            z = (ox * m[2] + oy * m[5] + oz * m[8]) >> 7;
            unit->place_offset[0] = x;
            unit->place_offset[1] = y;
            unit->place_offset[2] = z;
            switch (g_scene_formation_slots[formation][unit->place].placement) {
            case 0:
                x += leader->position[0];
                y += leader->position[1];
                z += leader->position[2];
                break;
            case 1:
                x += ahead->position[0];
                y += ahead->position[1];
                z += ahead->position[2];
                break;
            default:
                guest_callptr3_x(g_gui_error_hook, 0x00183400u, (uint32_t)(int32_t)formation, unit->place);
                break;
            }
        } else {
            waypoint = EF_SITE_WAYPOINT(site->waypoint);
            x = waypoint->y << 8;
            y = waypoint->height << 8;
            z = waypoint->x << 8;
        }
        g_formation_target_x = x;
        g_formation_target_z = z;
        send_ground_unit_to((uint32_t)(int32_t)unit->number, (uint32_t)x, (uint32_t)y, (uint32_t)z);
    }
    if (g_network_game == 1u && unit->speed != 0)
        send_object_block_54720(unit->number);
}

/* 0x8fcec, 130 bytes. Name the units of a player's formation from the name table. */
void name_formation_units_8fcec(int16_t player)
{
    ef_flight_group *owner;
    uint32_t i;
    uint32_t table_offset = 0;

    if (player == 0xff)
        return;
    owner = EF_FLIGHT_GROUP(player);
    for (i = 0; (int32_t)i < (int32_t)owner->count; i++) {
        ef_addr32 unit = lookup_filtered_indexed_object(owner->units[i]);

        if (unit == 0)
            ui_report_missing_record(0x0018aa48u);
        copy_string_9d749(unit + 0x2bu, EF_U32(0x0012b1a8u + table_offset));
        table_offset += 8u;
        EF_UNIT(unit)->name_entry = find_named_entry_81354(unit + 0x2bu);
    }
}
