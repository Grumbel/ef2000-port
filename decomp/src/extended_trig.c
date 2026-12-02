/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"

/* The software x87 implementation accepts an operation selector in ESI. */
extern uint32_t guest_fn_f0aa8(ef_addr32 operand, uint32_t operation);
#ifdef __WATCOMC__
#pragma aux guest_fn_f0aa8 parm [eax] [esi] value [eax] modify exact [eax esi]
#endif

/* 0xf0cb6, 13 bytes. Evaluate tangent in place on an extended operand. */
uint32_t extended_tangent_f0cb6(ef_addr32 operand)
{
    return guest_fn_f0aa8(operand, 1u);
}
