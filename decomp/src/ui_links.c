/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Projectile and target links. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x87f9c, 71 bytes. A remote round is identified by the firing
 * player and its number in that player's pool. */
ef_addr32 find_ui_linked_tag(uint8_t tag, int16_t value)
{
    ef_addr32 node = EF_PROJECTILE(g_object_list_head)->next;
    while (node != g_object_list_end) {
        const ef_projectile *round = EF_PROJECTILE(node);
        if (round->player == tag && (int16_t)round->number == value)
            return node;
        node = round->next;
    }
    return 0;
}

/* 0x8d0e0, 57 bytes. Retire every round aimed at this unit. */
ef_addr32 mark_ui_links_by_slot(int16_t slot)
{
    ef_addr32 node = EF_PROJECTILE(g_object_list_head)->next;
    while (node != g_object_list_end) {
        ef_projectile *round = EF_PROJECTILE(node);
        if (round->target_index == slot)
            round->done = 1;
        node = round->next;
    }
    return node;
}

/* 0x8f5d8, 26 bytes. If guest check 0x8c09c(record, value) is nonzero and
 * value equals the dword at +0x1c, clear that dword. */
void clear_matching_link_a(ef_addr32 record, uint32_t value)
{
    if (indexed_object_is_canonical(record) != 0 && value == EF_U32(record + 0x1cu))
        EF_U32(record + 0x1cu) = 0;
}

/* 0x90924, 26 bytes. As 0x8f5d8, but with the 0x90050 check. */
void clear_matching_link_b(ef_addr32 record, uint32_t value)
{
    if (scene_node_is_registered(record) != 0 && value == EF_U32(record + 0x1cu))
        EF_U32(record + 0x1cu) = 0;
}
