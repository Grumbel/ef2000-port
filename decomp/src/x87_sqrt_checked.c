/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"

uint16_t square_root_test_operand(void);
void square_root_top(void);
void pop_square_root_operand(double *argument);
void dispatch_square_root_error(const double *argument, uint32_t code);
#ifdef __WATCOMC__
#pragma aux square_root_test_operand = \
    "ftst" "fstsw ax" "fwait" value [ax] modify exact [eax]
#pragma aux square_root_top = "fsqrt" modify exact []
#pragma aux pop_square_root_operand = "fstp qword ptr ss:[eax]" parm [eax] modify exact []
#pragma aux dispatch_square_root_error = \
    "push edx" \
    "push dword ptr ss:[eax+4]" \
    "push dword ptr ss:[eax]" \
    "call x87_math_error_entry" \
    parm [eax] [edx] modify exact [eax]
#endif

/* 0xa4472. Return the error flag in AL and leave the result on the x87 stack. */
uint8_t sqrt_checked_a4472(uint32_t code)
{
    double argument;

    if ((square_root_test_operand() & 0x0100u) == 0u) {
        square_root_top();
        return 0u;
    }

    pop_square_root_operand(&argument);
    if ((uint8_t)code != 3u)
        pop_square_root_operand(&argument);
    dispatch_square_root_error(&argument, code);
    return 1u;
}

/* 0xa4470. The domain-entry prefix supplies the single-operand error code. */
uint8_t sqrt_checked_domain_a4470(void)
{
    return sqrt_checked_a4472(3u);
}
