/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Which object the seeker camera looks at. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/world_grid.h"

enum {
    OBJECT_X = 0x00,
    OBJECT_Y = 0x04,
    OBJECT_Z = 0x08,
    OBJECT_INDEX = 0x16,
    OBJECT_STATE = 0x24,
    OBJECT_STATE_IGNORED = 0x0c,
    OBJECT_GROUP = 0x28,
    OBJECT_FLAGS = 0x30,
    OBJECT_HIDDEN = 0x02,
    GROUP_SIDE = 0x15,
    FIRST_SCENE_NODE_INDEX = 0x2000,
    SEEKER_RANGE = 0x500000,
    FARTHEST = 1000000
};

/* 0x8be6c, 140 bytes. The object after OBJECT among the other side's
 * units, followed by the scene nodes; 0 starts over and ends the list. */
ef_addr32 next_seeker_object(ef_addr32 object)
{
    int16_t index = object != 0 ? EF_S16(object + OBJECT_INDEX) : -1;

    if (index >= FIRST_SCENE_NODE_INDEX)
        return next_scene_node(object);
    while (index < g_indexed_object_count) {
        ef_addr32 unit;
        ef_addr32 group;

        index++;
        if (index >= g_indexed_object_count)
            break;
        unit = lookup_filtered_indexed_object(index);
        if (unit == 0 || (EF_U8(unit + OBJECT_STATE) & OBJECT_STATE_IGNORED) != 0)
            continue;
        group = g_world_grid_base +
                (uint32_t)(EF_S16(unit + OBJECT_GROUP) * (int32_t)sizeof(ef_world_grid_cell));
        if (EF_U8(group + offsetof(ef_world_grid_cell, reset_state)) != 0 &&
            EF_U16(group + GROUP_SIDE) != g_info_target_id)
            return unit;
    }
    return next_scene_node(0);
}

/* Position of OBJECT on the page; 0 when it lies behind the camera. */
static uint32_t project_object(ef_addr32 object, int16_t point[2])
{
    return project_fixedpoint_pair_from_stack(
        (uint32_t)(int32_t)(int16_t)(EF_S32(object + OBJECT_Z) >> 8),
        (uint32_t)(int32_t)(int16_t)(EF_S32(object + OBJECT_Y) >> 8),
        (uint32_t)(int32_t)(int16_t)(EF_S32(object + OBJECT_X) >> 8), ef_guest_address(point));
}

static int in_seeker_range(ef_addr32 object, ef_addr32 unit)
{
    return (int32_t)abs_cf94a(EF_S32(object + OBJECT_X) - EF_S32(unit + OBJECT_X)) < SEEKER_RANGE &&
           (int32_t)abs_cf94a(EF_S32(object + OBJECT_Z) - EF_S32(unit + OBJECT_Z)) < SEEKER_RANGE;
}

/* 0x66130, 623 bytes. Take the first visible object nearer to the middle
 * of the page than the current target as the new target. */
void update_seeker_target(int16_t page)
{
    const map_display_box *box = &g_map_display_boxes[page];
    int16_t center_x = box->x, center_y = box->y;
    int16_t width = box->width, height = box->height;
    int32_t nearest = FARTHEST;
    int16_t point[2];
    ef_addr32 unit = lookup_filtered_indexed_object(g_watched_unit);
    uint8_t done = 0;

    if (unit == 0) {
        g_seeker_lock = 0;
        g_seeker_candidate = 0;
        g_seeker_target = 0;
        return;
    }
    if (g_seeker_target != 0) {
        if ((EF_U8(g_seeker_target + OBJECT_FLAGS) & OBJECT_HIDDEN) != 0) {
            g_seeker_target = 0;
        } else if ((uint8_t)project_object(g_seeker_target, point) != 0) {
            point[0] = (int16_t)abs_a28f2(point[0] - center_x);
            point[1] = (int16_t)abs_a28f2(point[1] - center_y);
            nearest = point[1] * point[1] + point[0] * point[0];
        }
    }
    g_seeker_candidate = 0;
    do {
        g_seeker_candidate = next_seeker_object(g_seeker_candidate);
        if (g_seeker_candidate == 0) {
            done = 1;
            continue;
        }
        if ((EF_U8(g_seeker_candidate + OBJECT_FLAGS) & OBJECT_HIDDEN) != 0 ||
            !in_seeker_range(g_seeker_candidate, unit) ||
            project_object(g_seeker_candidate, point) == 0)
            continue;
        point[0] = (int16_t)abs_cf94a(point[0] - center_x);
        point[1] = (int16_t)abs_cf94a(point[1] - center_y);
        if (point[0] < width >> 1 && point[1] < height >> 1 &&
            point[0] * point[0] + point[1] * point[1] < nearest &&
            request_los_66bf4(g_seeker_candidate) == 0)
            done = 1;
    } while (!done);

    if (g_seeker_candidate != 0)
        g_seeker_target = g_seeker_candidate;
    else
        g_seeker_candidate = g_seeker_target;
    if (g_seeker_target == 0) {
        g_seeker_lock = 0;
    } else if (request_los_66bf4(g_seeker_target) != 0) {
        g_seeker_target = 0;
        g_seeker_candidate = 0;
        g_seeker_lock = 0;
    }
}
