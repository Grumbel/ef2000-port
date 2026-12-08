/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Picking the nearest visible ground target for the player's object. */

#include "ef_abi.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define PLAYER_OBJECT_ID 0x001f71cau
#define CURRENT_TARGET 0x001a820cu
#define CANDIDATE_TARGET 0x001a8218u
#define TARGET_EXTRA 0x001a8224u
#define SQUADRON_TABLE 0x001a14f8u
#define SQUADRON_COUNT 0x001a1506u
#define SQUADRON_STRIDE 0x45u
#define SQUADRON_EVENT 0x1du
#define SQUADRON_MEMBERS 0x28u
#define SQUADRON_MEMBER_COUNT 10
#define GROUP_TABLE 0x0019bb58u
#define GROUP_STRIDE 0xcau
#define GROUP_EVENT 0x15u
#define OBJECT_GROUP 0x28u
#define OBJECT_POINT 0x49u
#define NODE_FLAGS 0x30u
#define NODE_SQUADRON 0x38u
#define NODE_PARENT 0x16u
#define NODE_LOCKED 0x01u
#define NODE_DESTROYED 0x02u
#define PICK_RANGE 0x00186114u
#define NO_SQUADRON 0xff

static uint32_t node_visible(ef_addr32 node)
{
    uint32_t screen[2];

    return project_fixedpoint_pair_from_stack((uint32_t)(int32_t)(int16_t)(EF_S32(node + 8u) >> 8),
                                              (uint32_t)(int32_t)(int16_t)(EF_S32(node + 4u) >> 8),
                                              (uint32_t)(int32_t)(int16_t)(EF_S32(node) >> 8),
                                              (ef_addr32)(uintptr_t)screen);
}

static void clear_targets(void)
{
    EF_U32(TARGET_EXTRA) = 0u;
    EF_U32(CANDIDATE_TARGET) = 0u;
    EF_U32(CURRENT_TARGET) = 0u;
}

/* 0x00065e10, 673 bytes. Keep or replace the current ground target
 * (0x1a820c) of the player's object. A current target that is neither
 * locked nor destroyed, within range, on screen and with line of sight
 * (0x66bf4 returns 0) is kept. Otherwise every squadron whose event
 * matches the player's group and that lies within range offers its ten
 * member nodes: a live node with active children becomes the target when
 * there is none, or when it is closer in both x and z, on screen and in
 * sight. A destroyed target, or one without line of sight, is dropped. */
void pick_ground_target_65e10(void)
{
    ef_addr32 object;
    ef_addr32 target;
    ef_addr32 squadron;
    ef_addr32 node;
    int16_t index;
    int16_t member;
    int32_t id;

    object = lookup_filtered_indexed_object(EF_S16(PLAYER_OBJECT_ID));
    if (object == 0u) {
        clear_targets();
        return;
    }
    target = EF_U32(CURRENT_TARGET);
    if (target != 0u && (EF_U8(target + NODE_FLAGS) & NODE_LOCKED) == 0u &&
        (EF_U8(target + NODE_FLAGS) & NODE_DESTROYED) == 0u &&
        !(scaled_pair_distance_37bc8(object + OBJECT_POINT, EF_S16(target + NODE_SQUADRON)) >
          EF_F64(PICK_RANGE)) &&
        node_visible(EF_U32(CURRENT_TARGET)) != 0u &&
        request_los_66bf4(EF_U32(CURRENT_TARGET)) == 0u)
        return;
    for (index = 0; index < EF_S16(SQUADRON_COUNT); index++) {
        id = index;
        if (id == NO_SQUADRON)
            continue;
        if (grid_event_matches(
                EF_U8(EF_U32(GROUP_TABLE) + (int32_t)EF_S16(object + OBJECT_GROUP) * GROUP_STRIDE +
                      GROUP_EVENT),
                EF_U8(EF_U32(SQUADRON_TABLE) + id * SQUADRON_STRIDE + SQUADRON_EVENT)) == 0u)
            continue;
        if (scaled_pair_distance_37bc8(object + OBJECT_POINT, (int16_t)id) > EF_F64(PICK_RANGE))
            continue;
        for (member = 0; member < SQUADRON_MEMBER_COUNT; member++) {
            squadron = EF_U32(SQUADRON_TABLE) + id * SQUADRON_STRIDE + (uint32_t)member * 2u;
            if (EF_S16(squadron + SQUADRON_MEMBERS) == 0)
                continue;
            node = lookup_scene_node(EF_S16(squadron + SQUADRON_MEMBERS));
            if (node == 0u)
                continue;
            if (scene_node_has_active_children(EF_S16(node + NODE_PARENT)) == 0u)
                continue;
            if ((EF_U8(node + NODE_FLAGS) & NODE_DESTROYED) != 0u)
                continue;
            EF_U32(CANDIDATE_TARGET) = node;
            if (EF_U32(CURRENT_TARGET) == 0u) {
                EF_U32(CURRENT_TARGET) = node;
                continue;
            }
            if ((int32_t)abs_a28f2(EF_S32(node) - EF_S32(object)) >=
                (int32_t)abs_a28f2(EF_S32(EF_U32(CURRENT_TARGET)) - EF_S32(object)))
                continue;
            if ((int32_t)abs_a28f2(EF_S32(EF_U32(CANDIDATE_TARGET) + 8u) - EF_S32(object + 8u)) >=
                (int32_t)abs_a28f2(EF_S32(EF_U32(CURRENT_TARGET) + 8u) - EF_S32(object + 8u)))
                continue;
            if (node_visible(EF_U32(CANDIDATE_TARGET)) == 0u)
                continue;
            if (request_los_66bf4(EF_U32(CANDIDATE_TARGET)) == 0u)
                continue;
            EF_U32(CURRENT_TARGET) = EF_U32(CANDIDATE_TARGET);
        }
    }
    target = EF_U32(CURRENT_TARGET);
    if (target != 0u && (EF_U8(target + NODE_FLAGS) & NODE_DESTROYED) != 0u)
        clear_targets();
    target = EF_U32(CURRENT_TARGET);
    if (target != 0u && request_los_66bf4(target) != 0u)
        clear_targets();
}
