/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"

extern uint32_t g_x32_dos_registers[6];
extern uint16_t g_x32_dos_segments[6];

void dos_interrupt_with_segments(ef_addr32 registers, ef_addr32 segments);
#ifdef __WATCOMC__
/* FS retains the caller's data selector while DOS uses the requested DS/ES. */
#pragma aux dos_interrupt_with_segments = \
    "push ds" \
    "push es" \
    "push fs" \
    "push gs" \
    "pushad" \
    "push edx" \
    "mov ebp,eax" \
    "push ds" \
    "pop fs" \
    "push dword ptr [edx+6]" \
    "push dword ptr [edx]" \
    "mov ebx,ds:[ebp+4]" \
    "mov ecx,ds:[ebp+8]" \
    "mov edx,ds:[ebp+12]" \
    "mov esi,ds:[ebp+16]" \
    "mov edi,ds:[ebp+20]" \
    "mov eax,ds:[ebp]" \
    "pop es" \
    "pop ds" \
    "push fs" \
    "push ebp" \
    "call dos_int21_register_gate" \
    "pop ebp" \
    "pop fs" \
    "mov fs:[ebp],eax" \
    "mov fs:[ebp+4],ebx" \
    "mov fs:[ebp+8],ecx" \
    "mov fs:[ebp+12],edx" \
    "mov fs:[ebp+16],esi" \
    "mov fs:[ebp+20],edi" \
    "pop eax" \
    "mov fs:[eax],es" \
    "mov fs:[eax+6],ds" \
    "popad" \
    "pop gs" \
    "pop fs" \
    "pop es" \
    "pop ds" \
    parm [eax] [edx] modify exact []
#endif

/* 0x348. Query an X-32 protected-mode vector through the shared DOS blocks. */
uint64_t dos_call_2502_348(uint32_t vector)
{
    uint32_t selector;

    g_x32_dos_registers[0] = 0x2502u;
    g_x32_dos_registers[2] = vector;
    dos_interrupt_with_segments((ef_addr32)(uintptr_t)g_x32_dos_registers,
                                (ef_addr32)(uintptr_t)g_x32_dos_segments);
    /* The original replaces only the low word of EDX after loading the block address. */
    selector = ((uint32_t)(uintptr_t)g_x32_dos_registers & 0xffff0000u) |
               g_x32_dos_segments[0];
    return ((uint64_t)selector << 32) | g_x32_dos_registers[1];
}
