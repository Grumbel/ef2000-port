/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"

extern ef_addr32 g_heap_list_head;
extern uint8_t g_heap_resize_latch;

static ef_addr32 find_extent_heap(ef_addr32 block)
{
    ef_addr32 heap = g_heap_list_head;
    ef_addr32 next = EF_U32(heap + 8u);

    while (next != 0u && (block < heap || block >= next)) {
        heap = next;
        next = EF_U32(heap + 8u);
    }
    return heap;
}

/* 0x10d235. The resize wrapper supplies the current data selector, so
 * both the allocation and the free-list metadata are in guest DS. */
uint32_t resize_heap_extent_10d235(uint32_t selector, ef_addr32 block,
                                 uint32_t size, uint32_t *extra)
{
    ef_addr32 header = block - 4u;
    uint32_t requested = (size + 7u) & ~3u;
    uint32_t current = EF_U32(header) & ~1u;
    ef_addr32 adjacent;
    uint32_t deficit;

    (void)selector;
    if (requested < size)
        requested = 0xffffffffu;
    if (requested < 12u)
        requested = 12u;

    if (requested <= current) {
        uint32_t remainder = current - requested;
        if (remainder >= 12u) {
            ef_addr32 split = header + requested;
            ef_addr32 heap;

            EF_U32(header) = requested | 1u;
            EF_U32(split) = remainder | 1u;
            heap = find_extent_heap(block);
            ++EF_U32(heap + 0x18u);
            heap_free_find_fa9d2(split + 4u);
        }
        return 0u;
    }

    adjacent = header + current;
    deficit = requested - current;
    for (;;) {
        uint32_t available;
        ef_addr32 heap, prev, next;

        *extra = deficit;
        available = EF_U32(adjacent);
        if (available == 0xffffffffu)
            return 2u;
        if (available & 1u)
            return 1u;

        next = EF_U32(adjacent + 8u);
        prev = EF_U32(adjacent + 4u);
        heap = find_extent_heap(block);
        if (EF_U32(heap + 0x0cu) == adjacent)
            EF_U32(heap + 0x0cu) = prev;

        if (available >= deficit && available - deficit >= 12u) {
            ef_addr32 split = adjacent + deficit;

            EF_U32(split) = available - deficit;
            EF_U32(split + 4u) = prev;
            EF_U32(split + 8u) = next;
            EF_U32(prev + 8u) = split;
            EF_U32(next + 4u) = split;
            EF_U32(header) += deficit;
            g_heap_resize_latch = 0;
            return 0u;
        }

        EF_U32(prev + 8u) = next;
        EF_U32(next + 4u) = prev;
        EF_U32(header) += available;
        --EF_U32(heap + 0x1cu);
        g_heap_resize_latch = 0;
        if (available >= deficit)
            return 0u;

        deficit -= available;
        adjacent += available;
    }
}
