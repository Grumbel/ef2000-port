/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"
#include "ef_heap_services.h"

#ifdef __WATCOMC__
ef_addr32 allocate_x32_extended_heap(uint32_t size);
#pragma aux allocate_x32_extended_heap = \
    "mov eax,80004800h" \
    "call dos_int21_register_gate" \
    "sbb ebx,ebx" \
    "not ebx" \
    "and eax,ebx" \
    parm [ebx] value [eax] modify exact [eax ebx ecx edx esi edi]
#else
static ef_addr32 allocate_x32_extended_heap(uint32_t size)
{
    ef_heap_extended_result result;

    ef_heap_allocate_extended(size, &result);
    return result.carry == 0u ? result.address : 0u;
}
#endif

/* 0x10d75c, 175 bytes plus the shared epilogue at 0x10d753. */
uint32_t heap_grow_alternate_10d75c(uint32_t size)
{
    ef_addr32 heap, block;
    uint32_t length;
    if (g_heap_growth_enabled == 0u || EF_U32(0x132a30u) == 0xfffffffeu)
        return 0u;
    if (align_block_size_10d94f(&size) == 0u) return 0u;
    if (g_dos_extender_mode == 1u) {
        heap = heap_alloc_mode1_10d689(size);
        if (heap != 0u) size = EF_U32(heap);
    } else {
        heap = allocate_x32_extended_heap(size);
        size -= 4u;
    }
    if (heap == 0u) return 0u;
    length = size - 4u;
    if (length > size || length < 0x38u) return 0u;
    EF_U32(heap) = length;
    block = insert_heap_block_10d5c7(heap);
    EF_U32(block) |= 1u;
    EF_U32(heap + 0x14u) = 0xffffffffu;
    ++EF_U32(heap + 0x18u);
    heap_free_find_fa9d2(block + 4u);
    return 1u;
}
