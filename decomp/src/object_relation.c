/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Object record fields. */
#define OBJECT_FLAG_ANCHOR 0x02u
#define OBJECT_FLAG_4      0x04u
#define OBJECT_FLAG_8      0x08u

static uint16_t grid_cell_key(ef_addr32 object)
{
    return (uint16_t)EF_FLIGHT_GROUP(EF_UNIT(object)->flight)->side;
}

/* 0x23800, 160 bytes. True when the current object's target is a live
   object on the selected secondary grid, in a grid cell with a different
   key, without flags 4 or 8 and, when anchored, with its anchor also on
   the secondary grid. */
uint8_t check_current_object_relation(void)
{
    ef_addr32 target = lookup_filtered_indexed_object(EF_UNIT(g_current_object)->threat);
    uint8_t flags;

    if (target == 0)
        return 0;
    if ((int32_t)EF_UNIT_ID(target, target) != g_current_unit_index)
        return 0;
    if (grid_cell_key(target) == grid_cell_key(g_current_object))
        return 0;
    flags = EF_UNIT(target)->flags;
    if ((flags & (OBJECT_FLAG_4 | OBJECT_FLAG_8)) != 0)
        return 0;
    if ((flags & OBJECT_FLAG_ANCHOR) != 0 && unit_is_a_players(EF_UNIT(target)->id) == 0)
        return 0;
    return 1;
}
