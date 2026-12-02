/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"

extern uint8_t g_dos_extender_mode;

uint64_t query_dos_vector(uint32_t service, uint32_t vector, uint32_t original_eax);
#ifdef __WATCOMC__
#pragma aux query_dos_vector = \
    "push es" \
    "int 21h" \
    "mov edx,es" \
    "pop es" \
    "mov eax,ebx" \
    parm [eax] [ecx] [ebx] value [edx eax] modify exact [eax ebx ecx edx]
#endif

/* 0x120451, 52 bytes. Return the protected-mode handler as selector:offset. */
uint64_t dos_int21_vector_bridge(uint32_t vector)
{
    uint8_t mode = g_dos_extender_mode;

    uint32_t vector_number = vector & 0xffu;
    if (mode >= 2u && mode <= 8u)
        return query_dos_vector(0x2502u, vector_number, vector);
    return query_dos_vector(0x3500u | vector_number, 0, vector);
}
