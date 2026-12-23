/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_DOS_CALLS_H
#define EF_DOS_CALLS_H

/* Interrupt calls with a freshly read segment block. */

#include "ef_abi.h"

/* Run int 21h/10h with the given EAX, EBX, ECX, EDX (ESI/EDI zero); the result block is returned in OUT (EAX, EBX, ECX, EDX, ESI, EDI, carry). */
static void run_dos_int_ex(uint32_t intno, uint32_t eax, uint32_t ebx, uint32_t ecx, uint32_t edx, uint32_t *out)
{
    uint32_t in[7];
    uint8_t sregs[12];
    segread_9be0d((uint32_t)(uintptr_t)sregs);
    in[0] = eax;
    in[1] = ebx;
    in[2] = ecx;
    in[3] = edx;
    in[4] = 0u;
    in[5] = 0u;
    in[6] = 0u;
    guest_dos_int_x(intno, (uint32_t)(uintptr_t)in, (uint32_t)(uintptr_t)out, (uint32_t)(uintptr_t)sregs);
}

#endif
