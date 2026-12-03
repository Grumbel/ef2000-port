/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>

#include "ef_abi.h"

typedef struct {
    uint32_t significand_low;
    uint32_t significand_high;
    uint16_t sign_exponent;
} X87TangentOperand;

EF_STATIC_ASSERT(tangent_significand_offset, offsetof(X87TangentOperand, significand_high) == 4);
EF_STATIC_ASSERT(tangent_exponent_offset, offsetof(X87TangentOperand, sign_exponent) == 8);

extern const float g_x87_tangent_range;
extern const float g_x87_tangent_scale;
extern const uint8_t g_x87_tangent_scale_table[16];

void tangent_pop_operand(X87TangentOperand *operand);
void tangent_push_operand(const X87TangentOperand *operand);
uint16_t tangent_compare_magnitude(const float *limit);
void tangent_hardware(void);
void tangent_sincos_round_cosine(X87TangentOperand *cosine);
uint16_t tangent_read_control_word(uint16_t *storage);
void tangent_load_control_word(const uint16_t *storage);
void tangent_scale_pair(const float *scale);
void tangent_divide_and_push_one(void);
#ifdef __WATCOMC__
#pragma aux tangent_pop_operand = "fstp tbyte ptr ss:[eax]" parm [eax] modify exact []
#pragma aux tangent_push_operand = "fld tbyte ptr ss:[eax]" parm [eax] modify exact []
#pragma aux tangent_compare_magnitude = \
    "fabs" "fcomp dword ptr [eax]" "fnstsw ax" parm [eax] value [ax] modify exact [eax]
#pragma aux tangent_hardware = "fptan" modify exact []
#pragma aux tangent_sincos_round_cosine = \
    "fsincos" "fstp tbyte ptr ss:[eax]" "fld tbyte ptr ss:[eax]" parm [eax] modify exact []
#pragma aux tangent_read_control_word = \
    "fwait" "fstcw word ptr ss:[eax]" "mov ax,ss:[eax]" parm [eax] value [ax] modify exact [eax]
#pragma aux tangent_load_control_word = "fldcw word ptr ss:[eax]" parm [eax] modify exact []
#pragma aux tangent_scale_pair = \
    "fmul dword ptr [eax]" "fxch st(1)" "fmul dword ptr [eax]" "fxch st(1)" \
    parm [eax] modify exact []
#pragma aux tangent_divide_and_push_one = "fdivp st(1),st" "fld1" modify exact []
#endif

/* 0xfa3d4. Preserve FPTAN's stack convention while taking the scaled
 * sine/cosine path for the affected extended-precision inputs. */
void evaluate_x87_tangent_fa3d4(void)
{
    X87TangentOperand operand;
    uint16_t exponent;
    uint32_t cosine_bits;

    tangent_pop_operand(&operand);
    exponent = operand.sign_exponent & 0x7fffu;
    tangent_push_operand(&operand);
    if (exponent == 0u || exponent == 0x7fffu ||
        (operand.significand_high & 0x80000000u) == 0u) {
        tangent_hardware();
        return;
    }
    if ((tangent_compare_magnitude(&g_x87_tangent_range) & 0x0100u) == 0u) {
        tangent_push_operand(&operand);
        tangent_hardware();
        return;
    }

    tangent_push_operand(&operand);
    tangent_sincos_round_cosine(&operand);
    cosine_bits = (operand.significand_high << 1) ^ 0x0e000000u;
    if ((cosine_bits & 0x0e000000u) == 0u &&
        g_x87_tangent_scale_table[cosine_bits >> 28] != 0u) {
        uint16_t original_control;
        uint16_t scaled_control = tangent_read_control_word(&original_control) | 0x033fu;

        tangent_load_control_word(&scaled_control);
        tangent_scale_pair(&g_x87_tangent_scale);
        tangent_load_control_word(&original_control);
    }
    tangent_divide_and_push_one();
}
