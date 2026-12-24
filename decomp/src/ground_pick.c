/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Picking the nearest visible ground target for the player's object. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define OBJECT_GROUP 0x28u
#define OBJECT_POINT 0x49u
#define PICK_RANGE 0x00186114u
#define NO_SITE 0xff

static uint32_t node_visible(ef_addr32 node)
{
    uint32_t screen[2];

    return project_fixedpoint_pair_from_stack((uint32_t)(int32_t)(int16_t)(EF_SCENE_NODE(node)->position[2] >> 8),
                                              (uint32_t)(int32_t)(int16_t)(EF_SCENE_NODE(node)->position[1] >> 8),
                                              (uint32_t)(int32_t)(int16_t)(EF_SCENE_NODE(node)->position[0] >> 8),
                                              ef_guest_address(screen));
}

static void clear_targets(void)
{
    g_tactical_tracked = 0u;
    g_ground_target_candidate = 0u;
    g_tactical_target = 0u;
}

/* 0x00065e10, 673 bytes. Keep or replace the current ground target
 * (0x1a820c) of the player's object. A current target that is neither
 * destroyed nor gone, within range, on screen and with line of sight
 * (0x66bf4 returns 0) is kept. Otherwise every ground site of the
 * enemy within range offers its ten units: a live node with active children becomes the target when
 * there is none, or when it is closer in both x and z, on screen and in
 * sight. A destroyed target, or one without line of sight, is dropped. */
void pick_ground_target_65e10(void)
{
    ef_addr32 object;
    ef_addr32 target;
    ef_addr32 node;
    int16_t index;
    int16_t member;
    int32_t id;

    object = lookup_filtered_indexed_object(g_watched_unit);
    if (object == 0u) {
        clear_targets();
        return;
    }
    target = g_tactical_target;
    if (target != 0u && (EF_SCENE_NODE(target)->flags & EF_SCENE_NODE_DESTROYED) == 0u &&
        (EF_SCENE_NODE(target)->flags & EF_SCENE_NODE_GONE) == 0u &&
        !(distance_to_site(object + OBJECT_POINT, EF_SCENE_NODE(target)->site) >
          EF_F64(PICK_RANGE)) &&
        node_visible(g_tactical_target) != 0u &&
        request_los_66bf4(g_tactical_target) == 0u)
        return;
    for (index = 0; index < g_ground_site_count; index++) {
        id = index;
        if (id == NO_SITE)
            continue;
        if (sides_are_enemies(
                (uint8_t)EF_FLIGHT_GROUP(EF_S16(object + OBJECT_GROUP))->side,
                (uint8_t)EF_GROUND_SITE(id)->side) == 0u)
            continue;
        if (distance_to_site(object + OBJECT_POINT, (int16_t)id) > EF_F64(PICK_RANGE))
            continue;
        for (member = 0; member < EF_SITE_UNITS; member++) {
            if (EF_GROUND_SITE(id)->units[member] == 0)
                continue;
            node = lookup_scene_node(EF_GROUND_SITE(id)->units[member]);
            if (node == 0u)
                continue;
            if (scene_node_has_active_children(EF_SCENE_NODE(node)->number) == 0u)
                continue;
            if ((EF_SCENE_NODE(node)->flags & EF_SCENE_NODE_GONE) != 0u)
                continue;
            g_ground_target_candidate = node;
            if (g_tactical_target == 0u) {
                g_tactical_target = node;
                continue;
            }
            if ((int32_t)abs_a28f2(EF_SCENE_NODE(node)->position[0] - EF_S32(object)) >=
                (int32_t)abs_a28f2(EF_S32(g_tactical_target) - EF_S32(object)))
                continue;
            if ((int32_t)abs_a28f2(EF_S32(g_ground_target_candidate + 8u) - EF_S32(object + 8u)) >=
                (int32_t)abs_a28f2(EF_S32(g_tactical_target + 8u) - EF_S32(object + 8u)))
                continue;
            if (node_visible(g_ground_target_candidate) == 0u)
                continue;
            if (request_los_66bf4(g_ground_target_candidate) == 0u)
                continue;
            g_tactical_target = g_ground_target_candidate;
        }
    }
    target = g_tactical_target;
    if (target != 0u && (EF_SCENE_NODE(target)->flags & EF_SCENE_NODE_GONE) != 0u)
        clear_targets();
    target = g_tactical_target;
    if (target != 0u && request_los_66bf4(target) != 0u)
        clear_targets();
}
