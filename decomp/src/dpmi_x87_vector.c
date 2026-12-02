/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"

extern uint16_t g_saved_x87_vector_selector;
extern uint32_t g_saved_x87_vector_offset;
extern uint32_t g_saved_x87_real_vector;
extern uint8_t g_x87_vector_number;
extern uint8_t g_x87_delivery_mode;

uint64_t query_dpmi_vector(uint32_t service, uint32_t vector);
void set_dpmi_protected_vector(uint32_t vector, ef_addr32 offset);
#ifdef __WATCOMC__
#pragma aux query_dpmi_vector = \
    "int 31h" \
    "mov eax,edx" \
    "movzx edx,cx" \
    parm [eax] [ebx] value [edx eax] modify exact [eax ebx ecx edx]
#pragma aux set_dpmi_protected_vector = \
    "mov ax,205h" \
    "mov cx,cs" \
    "int 31h" \
    parm [ebx] [edx] modify exact [eax ebx ecx edx]
#endif

/* 0x120c5e, 88 bytes. Save both DPMI vectors before installing the x87 handler. */
void install_dpmi_x87_vector(void)
{
    uint64_t vector;

    vector = query_dpmi_vector(0x0204u, g_x87_vector_number);
    g_saved_x87_vector_offset = (uint32_t)vector;
    g_saved_x87_vector_selector = (uint16_t)(vector >> 32);
    vector = query_dpmi_vector(0x0200u, g_x87_vector_number);
    g_saved_x87_real_vector = ((uint32_t)(vector >> 32) << 16) | (uint16_t)vector;

    set_dpmi_protected_vector(g_x87_vector_number,
                              g_x87_delivery_mode == 0x20u ? 0x120815u : 0x120822u);
}
