/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"

/* 0xf0cb6, 13 bytes. Evaluate tangent in place on an extended operand. */
uint32_t extended_tangent_f0cb6(ef_addr32 operand)
{
    return evaluate_soft_extended_trig_f0aa8(operand, 1u);
}
