/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define MARKER_HALF  12
#define MARKER_LIMIT 0x18f

static int node_is_marked(ef_addr32 node)
{
    uint32_t type = EF_MISSION(node)->type;

    if (type == EF_MISSION_AIR_DEFENSE
        && (uint16_t)pair_matches_cc81c(EF_MISSION(node)->kind, EF_MISSION_FLIGHT(node, 0)->type) != 0u)
        return 1;
    type = EF_MISSION(node)->type;
    return type == EF_MISSION_ANTI_PLAYER_SA || type == EF_MISSION_ANTI_PLAYER_SAS;
}

static uint32_t clamp_coordinate(int32_t value)
{
    if (value > MARKER_LIMIT)
        value = MARKER_LIMIT;
    if (value < 0)
        value = 0;
    return (uint32_t)value << 11;
}

/* 0xf918, 504 bytes. EAX list head (0x137960 from both callers). Count
 * the marked nodes (air defence missions accepted by 0xcc81c and the two
 * surface-to-air missions against the player), allocate 16 bytes per node at 0x1a5904 (0 when none) and
 * store each node's 24-unit box around its position, clamped to
 * 0..0x18f and scaled by 0x800: left, bottom, right, top. The pointer
 * global's existing name predates this use. Called at 0xb273 and 0x505cf. */
void build_marker_rects_f918(ef_addr32 head)
{
    ef_addr32 node;
    int16_t count = 0;
    int16_t index = 0;

    for (node = EF_U32(head); node != 0u; node = EF_MISSION(node)->next)
        if (node_is_marked(node))
            ++count;
    if (count == 0) {
        g_secondary_parser_text = 0u;
        return;
    }
    g_secondary_parser_text = log_alloc_e764((uint32_t)((int32_t)count << 4));
    for (node = EF_U32(head); node != 0u; node = EF_MISSION(node)->next) {
        const ef_mission_waypoint *position;
        ef_addr32 rect;

        if (!node_is_marked(node))
            continue;
        position = EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT(node, 0), 0);
        rect = g_secondary_parser_text + (uint32_t)((int32_t)index << 4);
        EF_U32(rect) = clamp_coordinate((int32_t)position->x - MARKER_HALF);
        EF_U32(rect + 4u) = clamp_coordinate((int32_t)position->y + MARKER_HALF);
        EF_U32(rect + 8u) = clamp_coordinate((int32_t)position->x + MARKER_HALF);
        EF_U32(rect + 12u) = clamp_coordinate((int32_t)position->y - MARKER_HALF);
        ++index;
    }
}

/* 0x7e89c, 33 bytes. AL = 1 when the signed high word of dword 0x19bb5c is
 * not 0xff and 0x2c358 on it returns a nonzero low byte. */
uint8_t scene_slot_valid(void)
{
    int32_t slot = g_active_group;
    if (slot != 0xff && (guest_fn_2c358(slot) & 0xffu) != 0)
        return 1;
    return 0;
}
