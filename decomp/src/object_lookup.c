/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_globals.h"
#include "ef_abi.h"
#include "ef_mem.h"

/* 0x0007489c  noncontiguous 0x5d-byte body (0x58 here plus 0x05 at
 * 0x6a1ac). Draft: not compiled, spliced or guest-verified. Rejection
 * branches in the original share another function's zero-return epilogue;
 * a future in-place splice must account for that cross-function edge.
 * Preserve the diagnostic increment even for a rejected lookup. */
ef_addr32 lookup_filtered_indexed_object(int16_t index)
{
    ef_addr32 object;

    ++g_filtered_object_lookup_calls;
    if (index < 0 || index >= g_indexed_object_count ||
        index == 0xff || index == g_excluded_object_index) {
        return 0;
    }
    object = g_indexed_object_table[index];
    if (object == 0xff) {
        return 0;
    }
    return object;
}

/* 0x3cd6c, 45 bytes. Find the node with tag 0x2117b0 in the ring starting after the head. */
ef_addr32 find_tagged_node_3cd6c(void)
{
    ef_addr32 stop = g_object_list_end;
    ef_addr32 node = EF_PROJECTILE(g_object_list_head)->next;

    while (node != stop) {
        if (EF_PROJECTILE(node)->target == ef_guest_address(g_tactical_view_origin))
            return node;
        node = EF_PROJECTILE(node)->next;
    }
    return 0;
}

/* 0x9075c, 148 bytes. Find the next free object id after a start id, wrapping at the table end. */
uint32_t next_free_object_9075c(uint32_t start)
{
    uint32_t cursor = start;
    uint32_t id;
    int32_t base;

    if ((int16_t)start < 0x2000)
        cursor = 0x2000;
    base = g_scene_node_count;
    if ((int16_t)cursor >= base + 0x2000)
        cursor = (cursor & 0xffff0000u) | (uint16_t)((uint16_t)g_scene_node_count + 0x1fffu);
    id = cursor;
    for (;;) {
        ef_addr32 object;

        base = g_scene_node_count;
        id++;
        if ((int16_t)id >= base + 0x2000)
            id = 0x2000;
        object = guest_lookup_object_8ffe8((int32_t)(int16_t)id);
        if (object != 0 && (EF_U8(object + 0x30u) & 2u) == 0 && EF_U32(object + 0x1cu) == 0 &&
            (scene_node_has_active_children((int32_t)(int16_t)id) & 0xffu) != 0)
            return id;
        if ((uint16_t)id == (uint16_t)cursor)
            break;
        if ((uint16_t)g_scene_node_count == 0)
            break;
    }
    return 0xffu;
}

/* 0x28a70, 25 bytes. Filtered lookup of signed index; true when the object
 * exists and its dword +0x1c is nonzero. */
uint8_t filtered_object_has_link(int16_t index)
{
    ef_addr32 object = lookup_filtered_indexed_object(index);
    if (object == 0)
        return 0;
    return (uint8_t)(EF_UNIT(object)->missile != 0);
}

/* 0x28a8c, 25 bytes. As 0x28a70 through the 0x8ffe8 lookup. */
uint8_t object_has_link(int16_t index)
{
    ef_addr32 object = guest_lookup_object_8ffe8((int32_t)index);
    if (object == 0)
        return 0;
    return (uint8_t)(EF_U32(object + 0x1cu) != 0);
}
