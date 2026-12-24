/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

static int32_t formation_offset(const int32_t basis[9],
                                const ef_scene_formation_slot *slot,
                                unsigned axis)
{
    uint32_t offset = (uint32_t)basis[axis] * (uint32_t)(int32_t)slot->offset[0] +
        (uint32_t)basis[3 + axis] * (uint32_t)(int32_t)slot->offset[1] +
        (uint32_t)basis[6 + axis] * (uint32_t)(int32_t)slot->offset[2];
    return (int32_t)offset >> 7;
}

/* 0x37934, 525 bytes. Refresh the scene nodes of a site in its formation. */
void place_site_units(ef_addr32 address)
{
    const ef_ground_site *site;
    const ef_scene_node *previous = NULL;
    int32_t basis[9];
    uint32_t origin[3];
    uint16_t heading;
    uint8_t formation;
    unsigned place;
    unsigned axis;

    if (address == 0)
        return;

    site = ef_guest_memory_ptr(address);
    heading = site->heading;
    formation = site->formation;
    origin[0] = (uint32_t)site->position_y << 8;
    origin[1] = (uint32_t)site->position_height << 8;
    origin[2] = (uint32_t)site->position_x << 8;
    set_identity_matrix(ef_guest_address(basis));
    update_scene_angle_first(ef_guest_address(basis), (uint16_t)-heading);

    for (place = 0; place < EF_SITE_UNITS; ++place) {
        ef_addr32 member_address;
        ef_scene_node *node;
        const ef_scene_formation_slot *slot;

        if (site->units[place] == 0)
            continue;
        member_address = lookup_scene_node(site->units[place]);
        if (member_address == 0)
            continue;
        node = ef_guest_memory_ptr(member_address);
        if (node->flags & EF_SCENE_NODE_GONE)
            continue;

        slot = &g_scene_formation_slots[formation][place];
        node->heading = heading;
        if (slot->placement <= 1) {
            for (axis = 0; axis < 3; ++axis) {
                uint32_t base = slot->placement == 1 && previous != NULL ?
                    (uint32_t)previous->position[axis] : origin[axis];
                node->position[axis] = (int32_t)(base + (uint32_t)formation_offset(basis, slot, axis));
            }
        } else {
            guest_callptr3_x(g_gui_error_hook, ef_guest_address(g_scene_formation_type_error),
                             formation, place);
        }
        previous = node;
        if (node->owner == g_local_player && g_network_game == 1)
            send_object_block_54720(node->number);
    }
}
