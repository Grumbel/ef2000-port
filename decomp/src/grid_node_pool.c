/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"
#include "ef_mem.h"

/* 0x0002a934  size 0x39  drafted. Callers 0x2a7f8 and 0x2a8ac.
 * The original requires a nonempty queue: there is deliberately no
 * null-head check. The oldest node moves to the free list, leaving the
 * original next pointer intact until the free-list head is installed. */
void recycle_oldest_grid_node(void)
{
    ef_addr32 old = g_grid_node_head;
    ef_grid_pool_node *node = (ef_grid_pool_node *)ef_guest_memory_ptr(old);
    if (old == g_grid_node_tail) {
        g_grid_node_head = 0;
        g_grid_node_tail = 0;
    } else {
        g_grid_node_head = node->next;
    }
    {
        ef_addr32 free_head = g_grid_node_free;
        g_grid_node_free = old;
        node->next = free_head;
    }
}

/* 0x2a970, 104 bytes. Pop one entry of the 6-byte stack at 0x125262 into the current triple. */
void pop_triple_2a970(void)
{
    uint16_t count = EF_U16(0x00125260u);

    if (count != 0) {
        ef_addr32 entry;

        count--;
        entry = 0x00125262u + (uint32_t)((int32_t)(int16_t)count * 6);
        EF_U16(0x0012dc42u) = EF_U16(entry);
        EF_U16(0x0012dc44u) = EF_U16(entry + 2u);
        EF_U16(0x0012dc46u) = EF_U16(entry + 4u);
    } else {
        EF_U16(0x0012dc42u) = 0;
        EF_U16(0x0012dc44u) = 0;
        EF_U16(0x0012dc46u) = 0;
    }
    EF_U16(0x00125260u) = count;
}
