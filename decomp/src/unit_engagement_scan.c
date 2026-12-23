/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define ENGAGE_RANGE        0x001817d3u /* double */

static int out_of_range(double a, double b)
{
    double d = a - b;

    if (d < 0.0)
        d = -d;
    return d > EF_F64(ENGAGE_RANGE);
}

/* 0x16034, 416 bytes. Let unit INDEX try an engagement against every unit
 * within ENGAGE_RANGE on both position axes. Nothing happens unless 0x169b4
 * reports the unit in the right state and 0x174f8 allows its kind. In
 * connection mode 3 a target qualifies when either relation byte between
 * the two groups (grid[mine][theirs] or grid[theirs][mine]) is negative;
 * otherwise when it is on a different side. The target must also pass
 * 0x174f8. 0x168d8 then gets INDEX, the target and SKIP's low byte.
 *
 * The record index J advances by one per pass, but the loop bound is
 * checked against a separate counter that steps over INDEX and 0xff. */
void scan_engagements_16034(uint32_t index, uint32_t skip)
{
    int32_t my_side = EF_FLIGHT_GROUP(index)->side;
    const ef_flight_group *me, *them;
    const double *position;
    int32_t row, their_group, column;
    int32_t counter;
    uint32_t j;
    int8_t mine_to_theirs, theirs_to_mine;

    if ((uint16_t)unit_in_state_169b4((int32_t)index) == 0u)
        return;
    if ((uint8_t)unit_kind_allows_174f8(index) == 0u)
        return;
    me = EF_FLIGHT_GROUP(index);
    row = me->allegiance * (int16_t)g_side_relation_count;
    position = me->position;
    j = 0;
    for (counter = 0; counter < (int16_t)(uint16_t)g_flight_count;
         counter += 1 + (counter == (int32_t)index) + (counter == 0xff), j++) {
        them = EF_FLIGHT_GROUP(j);
        their_group = them->allegiance;
        column = their_group * (int16_t)g_side_relation_count;
        if (out_of_range(them->position[0], position[0]))
            continue;
        if (out_of_range(them->position[1], position[1]))
            continue;
        if (g_frontend_connection_mode == 3u) {
            me = EF_FLIGHT_GROUP(index);
            mine_to_theirs = (int8_t)EF_U8(g_side_relations + row + their_group);
            theirs_to_mine = (int8_t)EF_U8(g_side_relations + column + me->allegiance);
            if ((uint8_t)unit_kind_allows_174f8(j) == 0u)
                continue;
            if (mine_to_theirs >= 0 && theirs_to_mine >= 0)
                continue;
        } else {
            if ((uint8_t)unit_kind_allows_174f8(j) == 0u)
                continue;
            if (EF_FLIGHT_GROUP(j)->side == my_side)
                continue;
        }
        try_engagement_168d8(index, j, skip & 0xffu);
    }
}
