/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"
#include "ef_heap_services.h"

EF_STATIC_ASSERT(dpmi_result_handle_low_offset, offsetof(ef_heap_dpmi_result, handle_low) == 4);
EF_STATIC_ASSERT(dpmi_result_handle_high_offset, offsetof(ef_heap_dpmi_result, handle_high) == 6);
EF_STATIC_ASSERT(dpmi_result_carry_offset, offsetof(ef_heap_dpmi_result, carry) == 8);

#ifdef __WATCOMC__
#pragma aux ef_heap_allocate_dpmi = \
    "push edx" \
    "mov ecx,eax" \
    "shr eax,16" \
    "mov ebx,eax" \
    "mov ax,501h" \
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
    parm [eax] [edx] modify exact [eax ebx ecx edx esi edi]

#pragma aux ef_heap_allocate_dos = \
    "mov eax,4800h" \
    "call dos_int21_register_gate" \
    "rcl eax,1" \
    "ror eax,1" \
    parm [ebx] value [eax] modify exact [eax ebx ecx edx esi edi]

#pragma aux ef_heap_selector_base = \
    "mov eax,6" \
    "call dpmi_int31_register_gate" \
    "mov eax,ecx" \
    "shl eax,16" \
    "mov ax,dx" \
    parm [ebx] value [eax] modify exact [eax ebx ecx edx esi edi]
#endif

/* 0x10d689, 211 bytes. Clean up empty heaps, then try DPMI and DOS. */
ef_addr32 heap_alloc_mode1_10d689(uint32_t size)
{
    ef_heap_dpmi_result result;
    ef_addr32 address = 0u;
    uint32_t reservation, selector;
    heap_release_empty_10d466();
    ef_heap_allocate_dpmi(size, &result);
    if (result.carry == 0u) {
        address = result.address;
        /* These stores precede the null-address test in the original. */
        EF_U16(address) = result.handle_low;
        EF_U16(address + 2u) = result.handle_high;
    }
    if (address != 0u) {
        EF_U32(address + 8u) = size - 8u;
        EF_U32(address + 4u) = 0u;
        return address + 8u;
    }
    if ((EF_U16(0x4ddeeau) & 0xfff0u) != 0u)
        g_heap_dos_reservation_size = 0xfffffu;
    if (size > 0x10000u) return 0u;
    reservation = ef_heap_allocate_dos((g_heap_dos_reservation_size >> 4) | 1u);
    if ((reservation & 0x80000000u) != 0u) return 0u;
    selector = ef_heap_allocate_dos(size >> 4);
    /* Always release the temporary allocation before testing the second. */
    ef_heap_release_dos(reservation);
    if ((selector & 0x80000000u) != 0u) return 0u;
    address = ef_heap_selector_base(selector) + 8u;
    EF_U32(address - 4u) = selector;
    EF_U32(address) = size - 8u;
    return address;
}
