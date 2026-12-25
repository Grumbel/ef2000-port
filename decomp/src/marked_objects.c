/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Objects marked for the next page. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x77748, 18 bytes. Count a pending frame while the marker word is -1. */
void count_pending_77748(void)
{
    if ((uint16_t)g_marked_objects_page == 0xffffu)
        g_marked_object_count = (uint16_t)(g_marked_object_count + 1u);
}

/* 0x7775c, 152 bytes. Collect the level-0x20 objects into a new table when the marker word is -1. */
void collect_marked_objects_7775c(void)
{
    ef_addr32 table = g_marked_objects;

    if ((uint16_t)g_marked_objects_page == 0xffffu && g_marked_object_count != 0) {
        uint16_t remaining;
        int32_t i = 0;

        g_marked_objects_page = (int16_t)guest_lookup_value(0x00186d94u);
        select_page_9e3f8((int32_t)g_marked_objects_page);
        table = lookup_id_b3f58((int32_t)(int16_t)take_pool_block_b3db0(((uint32_t)(int16_t)g_marked_object_count) << 2));
        remaining = g_marked_object_count;
        while (remaining != 0) {
            if ((int16_t)i != 0xff) {
                ef_addr32 object = EF_U32(0x0020f550u + (uint32_t)(int32_t)(int16_t)i * 4u);

                if (EF_UNIT(object)->aircraft == 0x20) {
                    remaining--;
                    EF_U32(table + (uint32_t)((int32_t)(int16_t)remaining * 4)) = object;
                }
            }
            i++;
        }
    }
    g_marked_objects = table;
}
