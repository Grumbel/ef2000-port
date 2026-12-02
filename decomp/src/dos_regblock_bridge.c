/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"

#ifdef __WATCOMC__
/* Use the guest interrupt gate so native64 can service INT 21h in its image. */
uint8_t dos_interrupt_register_block(ef_addr32 regs, ef_addr32 environment);
#pragma aux dos_interrupt_register_block = \
    "push ebp" \
    "mov ebp,edx" \
    "push ebp" \
    "mov edi,eax" \
    "mov eax,[edi]" \
    "mov ebx,[edi+4]" \
    "mov ecx,[edi+8]" \
    "mov edx,[edi+12]" \
    "mov esi,[edi+16]" \
    "mov edi,[edi+20]" \
    "clc" \
    "call dos_int21_register_gate" \
    "pop ebp" \
    "mov [ebp],eax" \
    "mov [ebp+4],ebx" \
    "mov [ebp+8],ecx" \
    "mov [ebp+12],edx" \
    "mov [ebp+16],esi" \
    "mov [ebp+20],edi" \
    "setc al" \
    "pop ebp" \
    parm [eax] [edx] value [al] modify exact [eax ebx ecx edx esi edi]
#else
static uint8_t dispatch_host_register_block(ef_addr32 regs, ef_addr32 environment)
{
    uint32_t a = EF_U32(regs);
    uint32_t b = EF_U32(regs + 4u);
    uint32_t c = EF_U32(regs + 8u);
    uint32_t d = EF_U32(regs + 12u);
    uint32_t s = EF_U32(regs + 16u);
    uint32_t i = EF_U32(regs + 20u);
    uint8_t carry = dos_dispatch_int21_11f287(&a, &b, &c, &d, &s, &i);

    EF_U32(environment) = a;
    EF_U32(environment + 4u) = b;
    EF_U32(environment + 8u) = c;
    EF_U32(environment + 12u) = d;
    EF_U32(environment + 16u) = s;
    EF_U32(environment + 20u) = i;
    return carry;
}
#endif

/* 11f287, 76 bytes: DOS INT 21h bridge using a six-register request block
 * and the X-32 environment. The environment receives all six results and
 * a 0/-1 carry mask at +0x18 before the status adapter runs. */
uint32_t dos_regblock_int21_11f287(ef_addr32 regs, ef_addr32 environment)
{
#ifdef __WATCOMC__
    uint8_t carry = dos_interrupt_register_block(regs, environment);
#else
    uint8_t carry = dispatch_host_register_block(regs, environment);
#endif
    uint32_t mask = carry ? 0xffffffffu : 0u;

    EF_U32(environment + 0x18u) = mask;
    dos_status_bridge_11f287(EF_U32(environment), mask);
    return EF_U32(environment);
}
