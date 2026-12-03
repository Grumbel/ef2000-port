/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"

extern const double g_x87_exp_upper_limit;
extern const double g_x87_exp_lower_limit;

uint16_t compare_x87_exp_limit(const double *limit);
void dispatch_x87_exp_overflow(void);
void evaluate_x87_exp_reduced(void);
void push_x87_exp_zero(void);
void finish_x87_exp_result(void);
#ifdef __WATCOMC__
#pragma aux compare_x87_exp_limit = \
    "fcom qword ptr cs:[eax]" "fstsw ax" "fwait" \
    parm [eax] value [ax] modify exact [eax]
#pragma aux dispatch_x87_exp_overflow = \
    "push 4" \
    "sub esp,8" \
    "fstp qword ptr ss:[esp]" \
    "call x87_math_error_entry" \
    modify exact []
/* Reduce x * log2(e) around its rounded integer, then scale 2^fraction. */
#pragma aux evaluate_x87_exp_reduced = \
    "fldl2e" "fmulp st(1),st" \
    "fld st(0)" "frndint" "fxch st(1)" "fsub st,st(1)" \
    "f2xm1" "fld1" "faddp st(1),st" "fscale" \
    modify exact []
#pragma aux push_x87_exp_zero = "fldz" modify exact []
#pragma aux finish_x87_exp_result = "fstp st(1)" modify exact []
#endif

/* 0xdcb96. Return the overflow flag in AL and the exponential in ST0. */
uint8_t evaluate_x87_exp_dcb96(void)
{
    /* C0 and C3 distinguish greater-than from less, equal and unordered. */
    const uint16_t not_greater = 0x4100u;

    if ((compare_x87_exp_limit(&g_x87_exp_upper_limit) & not_greater) == 0u) {
        dispatch_x87_exp_overflow();
        return 1u;
    }
    if (compare_x87_exp_limit(&g_x87_exp_lower_limit) & not_greater)
        push_x87_exp_zero();
    else
        evaluate_x87_exp_reduced();
    finish_x87_exp_result();
    return 0u;
}
