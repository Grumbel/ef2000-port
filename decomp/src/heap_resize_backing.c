/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>

#include "ef_abi.h"
#include "ef_heap_services.h"
#include "ef_mem.h"

extern ef_addr32 g_heap_list_head;

EF_STATIC_ASSERT(resize_result_handle_low_offset, offsetof(ef_heap_dpmi_result, handle_low) == 4);
EF_STATIC_ASSERT(resize_result_handle_high_offset, offsetof(ef_heap_dpmi_result, handle_high) == 6);
EF_STATIC_ASSERT(resize_result_carry_offset, offsetof(ef_heap_dpmi_result, carry) == 8);

void resize_dpmi_heap(uint32_t size, uint32_t handle, ef_heap_dpmi_result *result);
#ifdef __WATCOMC__
#pragma aux resize_dpmi_heap = \
    "push ecx" \
    "mov edi,edx" \
    "mov esi,edx" \
    "shr esi,16" \
    "mov ecx,eax" \
    "mov ebx,eax" \
    "shr ebx,16" \
    "mov eax,503h" \
    "call dpmi_int31_register_gate" \
    "setc dl" \
    "pop eax" \
    "shl ebx,16" \
    "mov bx,cx" \
    "mov ss:[eax],ebx" \
    "mov ss:[eax+4],di" \
    "mov ss:[eax+6],si" \
    "movzx edx,dl" \
    "mov ss:[eax+8],edx" \
    parm [eax] [edx] [ecx] modify exact [eax ebx ecx edx esi edi]
#endif

/* 0x10d4c4. Resize the DPMI backing of a heap with one allocated block. */
ef_addr32 resize_heap_backing_10d4c4(ef_addr32 header, uint32_t size)
{
    ef_addr32 heap, backing, resized_header;
    uint32_t total, remainder;
    ef_heap_dpmi_result result;

    heap_release_empty_10d466();
    heap = g_heap_list_head;
    while (heap != 0u && heap <= header) {
        if (heap + 0x2cu == header && EF_U32(heap + 0x18u) == 1u)
            break;
        heap = EF_U32(heap + 8u);
    }
    if (heap == 0u || heap > header)
        return 0u;

    unlink_node_10d427(heap);
    backing = heap - 8u;
    if (EF_U32(backing + 4u) != 0u)
        return 0u;

    total = (EF_U32(heap) + 12u + size - (EF_U32(header) - 4u) + 0xfffu) & ~0xfffu;
    resize_dpmi_heap(total, EF_U32(backing), &result);
    if (result.carry != 0u)
        return 0u;
    backing = result.address;
    EF_U16(backing) = result.handle_low;
    EF_U16(backing + 2u) = result.handle_high;
    if (backing == 0u)
        return 0u;

    EF_U32(backing + 4u) = 0u;
    heap = backing + 8u;
    EF_U32(heap) = total - 12u;
    resized_header = insert_heap_block_10d5c7(heap);
    EF_U32(heap + 0x18u) = 1u;
    size = (size + 1u) & ~1u;
    remainder = EF_U32(resized_header) - size;
    if (remainder >= 12u) {
        ef_addr32 split = resized_header + size;

        EF_U32(resized_header) = size | 1u;
        EF_U32(split) = remainder | 1u;
        EF_U32(heap + 0x14u) = 0xffffffffu;
        ++EF_U32(heap + 0x18u);
        heap_free_find_fa9d2(split + 4u);
    } else {
        EF_U8(resized_header) |= 1u;
    }
    return resized_header;
}
