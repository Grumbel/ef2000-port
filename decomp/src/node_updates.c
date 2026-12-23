/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Updating the campaign nodes from tables and from each other. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xb0238, 110 bytes. Copy per-column values into every matching node of the list. */
void update_columns_b0238(ef_addr32 list, int16_t count)
{
    int16_t column;

    for (column = 0; column < count; column++) {
        uint16_t first = (uint16_t)guest_fn_b0208(list, (uint8_t)column, 0xf);
        uint16_t second = (uint16_t)guest_fn_b0208(list, (uint8_t)column, 0x11);
        ef_addr32 node = EF_U32(list);

        while (node != 0) {
            if ((uint16_t)EF_U8(node + 0xbu) == (uint16_t)column && EF_U8(node + 9u) == 0) {
                EF_U16(node + 0x17u) = first;
                EF_U16(node + 0x19u) = second;
            }
            node = EF_U32(node + 4u);
        }
    }
}

/* 0xcabb0, 56 bytes. Translate 400 bytes through the lookup routine at 0xcbef4. */
void translate_bytes_cabb0(ef_addr32 destination, ef_addr32 source)
{
    int16_t i;

    for (i = 0; i < 0x190; i++)
        EF_U8(destination + (uint32_t)(int32_t)i) = (uint8_t)code_if_one_to_four(EF_U8(source + (uint32_t)(int32_t)i));
}

/* 0xcabe8, 98 bytes. Copy fields from the first node of list A into every matching node of list B. */
void copy_matching_fields_cabe8(ef_addr32 list_a, ef_addr32 list_b)
{
    ef_addr32 source = EF_U32(list_a);
    ef_addr32 target = EF_U32(list_b);

    while (source != 0) {
        /* The original never reloads the target list, so only the first source node can match. */
        while (target != 0) {
            if (EF_BASE(source)->position.x == EF_AREA(target)->position.x && EF_BASE(source)->position.y == EF_AREA(target)->position.y) {
                EF_AREA(target)->supply = EF_BASE(source)->supply;
                if (EF_AREA(target)->supply < 1000)
                    EF_AREA(target)->supply = (int16_t)(EF_AREA(target)->supply + 1000);
                EF_AREA(target)->supply_used = EF_BASE(source)->supply_used;
            }
            target = EF_AREA(target)->next;
        }
        source = EF_BASE(source)->next;
    }
}

/* 0xcb688, 90 bytes. Count down the per-slot timers of every node and reload expired ones. */
void tick_slot_timers_cb688(ef_addr32 head)
{
    ef_addr32 node = EF_U32(head);

    while (node != 0) {
        int16_t i;

        for (i = 0; i < (int16_t)EF_U16(node + 9u); i++) {
            ef_addr32 timer = EF_U32(node + 0x10u) + (uint32_t)(int32_t)i;

            if (EF_U8(timer) != 0)
                EF_U8(timer) = (uint8_t)(EF_U8(timer) - 1);
            if (EF_U8(EF_U32(node + 0x10u) + (uint32_t)(int32_t)i) == 0)
                EF_U8(EF_U32(node + 0xcu) + (uint32_t)(int32_t)i) = EF_U8(EF_U32(node + 0x14u) + (uint32_t)(int32_t)i);
        }
        node = EF_U32(node + 4u);
    }
}

/* 0xcbc54, 71 bytes. Look up each node's tile byte in a 40-wide grid from its position. */
void lookup_tiles_cbc54(ef_addr32 grid, ef_addr32 list)
{
    ef_addr32 node = EF_U32(list);

    while (node != 0) {
        int32_t row = (0x190 - (int32_t)EF_AREA(node)->position.y) / 10;
        int32_t column = (int32_t)EF_AREA(node)->position.x / 10;

        EF_AREA(node)->side = EF_U8(grid + (uint32_t)(int32_t)(int16_t)(uint16_t)(column + row * 0x28));
        node = EF_AREA(node)->next;
    }
}
