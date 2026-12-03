/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"

#include "ef_heap_services.h"

#ifdef __WATCOMC__
void release_dpmi_heap(uint32_t handle);
#pragma aux release_dpmi_heap = \
    "mov esi,edi" \
    "shr esi,16" \
    "mov eax,502h" \
    "call dpmi_int31_register_gate" \
    parm [edi] modify exact [eax ebx ecx edx esi edi]
#pragma aux ef_heap_release_dos = \
    "push es" \
    "mov es,ax" \
    "mov ah,49h" \
    "call dos_int21_register_gate" \
    "pop es" \
    parm [eax] modify exact [eax ebx ecx edx esi edi]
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
    ef_addr32 heap = EF_U32(0x16464cu);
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
