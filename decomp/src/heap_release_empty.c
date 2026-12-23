/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#include "ef_heap_services.h"

#ifdef __WATCOMC__
void release_dpmi_heap(uint32_t handle);
#pragma aux release_dpmi_heap = \
    "mov esi,edi" \
    "shr esi,16" \
    "mov eax,502h" \
    "call dpmi_int31_register_gate" \
    parm [edi] modify exact [eax ebx ecx edx esi edi]
#else
void ef_heap_release_dpmi(uint16_t handle_low, uint16_t handle_high);

static void release_dpmi_heap(uint32_t handle)
{
    ef_heap_release_dpmi((uint16_t)handle, (uint16_t)(handle >> 16));
}
#endif

/* 0x10d466, 94 bytes plus the shared register-restore tail at 0x10d756. */
void heap_release_empty_10d466(void)
{
    ef_addr32 heap = g_heap_list_head;
    while (heap != 0u) {
        ef_addr32 free_block = EF_U32(heap + 0x24u);
        if (EF_U32(free_block) + 0x2cu == EF_U32(heap)) {
            ef_addr32 backing = heap - 8u;
            ef_addr32 next = EF_U32(heap + 8u);
            uint32_t selector;
            unlink_node_10d427(heap);
            /* Read the backing header after unlinking, as in the original. */
            selector = EF_U32(backing + 4u);
            if (selector == 0u) {
                release_dpmi_heap(EF_U32(backing));
            } else {
                ef_heap_release_dos(selector);
            }
            /* Release failure does not put the heap back on the list. */
            heap = next;
        } else {
            heap = EF_U32(heap + 8u);
        }
    }
}

/* 0x10d427, 63 bytes. Unlink a node from the doubly linked list with heads at dwords 0x164650 and 0x16464c. */
void unlink_node_10d427(ef_addr32 node)
{
    ef_addr32 previous;
    ef_addr32 next;
    if (node == g_heap_rover)
        g_heap_rover = EF_U32(node + 8u);
    if (node == g_heap_list_head)
        g_heap_list_head = EF_U32(node + 8u);
    previous = EF_U32(node + 4u);
    next = EF_U32(node + 8u);
    if (previous != 0)
        EF_U32(previous + 8u) = next;
    if (next != 0)
        EF_U32(next + 4u) = previous;
}
