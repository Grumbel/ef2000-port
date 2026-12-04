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

/* 0x37934, 525 bytes. Refresh the scene nodes in the group's formation. */
void refresh_scene_formation_37934(ef_addr32 address)
{
    const ef_scene_formation_group *group;
    const ef_scene_node *previous = NULL;
    int32_t basis[9];
    uint32_t origin[3];
    uint16_t heading;
    uint8_t formation;
    unsigned member;
    unsigned axis;

    if (address == 0)
        return;

    group = ef_guest_memory_ptr(address);
    heading = group->heading;
    formation = group->formation;
    for (axis = 0; axis < 3; ++axis)
        origin[axis] = group->origin[axis] << 8;
    init_bounds_d0b68((ef_addr32)(uintptr_t)basis);
    update_scene_angle_first((ef_addr32)(uintptr_t)basis, (uint16_t)-heading);

    for (member = 0; member < EF_SCENE_FORMATION_MEMBERS; ++member) {
        ef_addr32 member_address;
        ef_scene_node *node;
        const ef_scene_formation_slot *slot;

        if (group->member_id[member] == 0)
            continue;
        member_address = lookup_scene_node(group->member_id[member]);
        if (member_address == 0)
            continue;
        node = ef_guest_memory_ptr(member_address);
        if (node->state_bits & 2)
            continue;

        slot = &g_scene_formation_slots[formation][member];
        node->formation_heading = heading;
        if (slot->placement <= 1) {
            for (axis = 0; axis < 3; ++axis) {
                uint32_t base = slot->placement == 1 && previous != NULL ?
                    previous->position[axis] : origin[axis];
                node->position[axis] = base + (uint32_t)formation_offset(basis, slot, axis);
            }
        } else {
            guest_callptr3_x(g_gui_error_hook, (ef_addr32)(uintptr_t)g_scene_formation_type_error,
                             formation, member);
        }
        previous = node;
        if (node->subkind == g_world_grid_marker && g_world_grid_mode == 1)
            send_object_block_54720((int16_t)(node->index_packed >> 16));
    }
}
