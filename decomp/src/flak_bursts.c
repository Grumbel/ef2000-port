/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"
#include "ef_mem.h"

/* 0x2a934. Move the oldest flak burst to the free list. The original does
 * not check for an empty list. */
void remove_oldest_flak_burst(void)
{
    ef_addr32 old = g_flak_burst_head;
    ef_flak_burst *node = (ef_flak_burst *)ef_guest_memory_ptr(old);
    if (old == g_flak_burst_tail) {
        g_flak_burst_head = 0;
        g_flak_burst_tail = 0;
    } else {
        g_flak_burst_head = node->next;
    }
    {
        ef_addr32 free_head = g_flak_burst_free;
        g_flak_burst_free = old;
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
