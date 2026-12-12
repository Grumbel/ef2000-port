/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>

#include "ef_abi.h"

typedef struct {
    uint8_t control[4];
    uint16_t status;
    uint8_t environment_tail[22];
    uint8_t top[10];
    uint8_t remaining[70];
} X87SavedState;

EF_STATIC_ASSERT(x87_saved_status_offset, offsetof(X87SavedState, status) == 4);
EF_STATIC_ASSERT(x87_saved_top_offset, offsetof(X87SavedState, top) == 28);
EF_STATIC_ASSERT(x87_saved_state_size, sizeof(X87SavedState) == 108);

void x87_store_pop_extended(uint8_t *value);
void x87_push_extended(const uint8_t *value);
void x87_save_state(X87SavedState *state);
void x87_restore_state(const X87SavedState *state);
uint16_t x87_status_word(void);
#ifdef __WATCOMC__
#pragma aux x87_store_pop_extended = "fstp tbyte ptr ss:[eax]" parm [eax] modify exact []
#pragma aux x87_push_extended = "fld tbyte ptr ss:[eax]" parm [eax] modify exact []
#pragma aux x87_save_state = "fnsave ss:[eax]" parm [eax] modify exact []
#pragma aux x87_restore_state = "frstor ss:[eax]" parm [eax] modify exact []
#pragma aux x87_status_word = "fnstsw ax" value [ax] modify exact [eax]
#endif

/* 0x10848c. Run the software arctangent with only its two operands on the
 * x87 stack, then merge its result and exception bits into the saved state. */
void emulate_x87_atan_10848c(void)
{
    X87SavedState state;
    uint8_t first[10];
    uint16_t status;

    x87_store_pop_extended(first);
    x87_save_state(&state);
    x87_push_extended(state.top);
    x87_push_extended(first);
    calculate_x87_atan();
    status = x87_status_word();
    x87_store_pop_extended(state.top);
    state.status |= status & 0x00ffu;
    x87_restore_state(&state);
}

/* Software FPATAN (0x118910..0x118b10).
 *
 * The routine replaces FPATAN with an argument reduction that does not rely
 * on the Pentium divider: both divisions go through the run-time library's
 * FDIV-safe dispatcher.  For finite, normal operands it computes
 *
 *     t      = min(|x|, |y|) / max(|x|, |y|)
 *     k      = round(16 t),  c = k / 16
 *     u      = (t - c) / (1 + t c)
 *     atan t = atan(c) + u + u (a1 u^2 + a2 u^4 + ... + a6 u^12)
 *
 * at 64-bit precision with round-to-nearest, then maps the octant back with
 * pi or pi/2 and the operand signs.  Zero, denormal, unnormal, infinite and
 * NaN operands use FPATAN itself.  The original evaluates everything on the
 * x87 stack; the 80-bit temporaries below hold the same values exactly, so
 * every rounding step and exception flag is the same. */

#pragma pack(push, 1)
typedef struct {
    uint32_t significand_low;
    uint32_t significand_high;
    uint16_t sign_exponent;
} X87Extended;

typedef struct {
    X87Extended angle;
    uint8_t padding[6];
} X87AtanSegment;
#pragma pack(pop)

EF_STATIC_ASSERT(x87_extended_size, sizeof(X87Extended) == 10);
EF_STATIC_ASSERT(x87_atan_segment_size, sizeof(X87AtanSegment) == 16);

#define X87_SIGN_BIT 0x8000u
#define X87_EXPONENT_MASK 0x7fffu
#define X87_INTEGER_BIT 0x80000000u
#define X87_ATAN_SEGMENTS 16
#define X87_ATAN_SERIES_TERMS 6
/* Selector of the FDIV-safe dispatcher that divides ST0 by ST1 and pops
 * both operands. */
#define X87_SAFE_DIVIDE_TOP_BY_NEXT 15u

extern const X87Extended g_x87_atan_pi;
extern const X87Extended g_x87_atan_half_pi;
/* Coefficients of u^2, u^4, ..., u^12. */
extern const X87Extended g_x87_atan_series[X87_ATAN_SERIES_TERMS];
/* atan(k / 16) for k = 0..16. */
extern const X87AtanSegment g_x87_atan_segment_angles[X87_ATAN_SEGMENTS + 1];
extern const float g_x87_atan_segments_per_unit;
extern const float g_x87_atan_segment_width;
extern const double g_x87_atan_one;

void x87_partial_arctangent(void);
void x87_store_control_word(uint16_t *control);
void x87_load_control_word(const uint16_t *control);
void extended_multiply(X87Extended *result, const X87Extended *left, const X87Extended *right);
void extended_add(X87Extended *result, const X87Extended *left, const X87Extended *right);
void extended_subtract(X87Extended *result, const X87Extended *minuend,
    const X87Extended *subtrahend);
void extended_add_double(X87Extended *result, const X87Extended *left, const double *right);
void extended_round_scaled(int32_t *result, const X87Extended *value, const float *scale);
void extended_from_scaled_int(X87Extended *result, const int32_t *value, const float *scale);
#ifdef __WATCOMC__
#pragma aux x87_partial_arctangent = "fpatan" modify exact []
#pragma aux x87_store_control_word = "fnstcw word ptr [eax]" parm [eax] modify exact []
#pragma aux x87_load_control_word = "fldcw word ptr [eax]" parm [eax] modify exact []
#pragma aux extended_multiply = \
    "fld tbyte ptr [edx]" "fld tbyte ptr [eax]" "fmul st,st(1)" \
    "fstp tbyte ptr [ebx]" "fstp st(0)" parm [ebx] [eax] [edx] modify exact []
#pragma aux extended_add = \
    "fld tbyte ptr [edx]" "fld tbyte ptr [eax]" "fadd st,st(1)" \
    "fstp tbyte ptr [ebx]" "fstp st(0)" parm [ebx] [eax] [edx] modify exact []
#pragma aux extended_subtract = \
    "fld tbyte ptr [edx]" "fld tbyte ptr [eax]" "fsub st,st(1)" \
    "fstp tbyte ptr [ebx]" "fstp st(0)" parm [ebx] [eax] [edx] modify exact []
#pragma aux extended_add_double = \
    "fld tbyte ptr [eax]" "fadd qword ptr [edx]" "fstp tbyte ptr [ebx]" \
    parm [ebx] [eax] [edx] modify exact []
#pragma aux extended_round_scaled = \
    "fld tbyte ptr [eax]" "fmul dword ptr [edx]" "fistp dword ptr [ebx]" \
    parm [ebx] [eax] [edx] modify exact []
#pragma aux extended_from_scaled_int = \
    "fild dword ptr [eax]" "fmul dword ptr [edx]" "fstp tbyte ptr [ebx]" \
    parm [ebx] [eax] [edx] modify exact []
#endif

static int atan_operand_is_normal(const X87Extended *value)
{
    uint16_t exponent = value->sign_exponent & X87_EXPONENT_MASK;

    return (value->significand_high & X87_INTEGER_BIT) != 0u &&
        exponent != 0u && exponent != X87_EXPONENT_MASK;
}

static int atan_magnitude_below(const X87Extended *left, const X87Extended *right)
{
    uint16_t left_exponent = left->sign_exponent & X87_EXPONENT_MASK;
    uint16_t right_exponent = right->sign_exponent & X87_EXPONENT_MASK;

    if (left_exponent != right_exponent) {
        return left_exponent < right_exponent;
    }
    if (left->significand_high != right->significand_high) {
        return left->significand_high < right->significand_high;
    }
    return left->significand_low < right->significand_low;
}

/* numerator / denominator through the FDIV-safe dispatcher. */
static void atan_safe_divide(X87Extended *result, const X87Extended *numerator,
    const X87Extended *denominator)
{
    x87_push_extended((const uint8_t *)denominator);
    x87_push_extended((const uint8_t *)numerator);
    dispatch_x87_divide(X87_SAFE_DIVIDE_TOP_BY_NEXT);
    x87_store_pop_extended((uint8_t *)result);
}

/* atan(ratio) for 0 <= ratio <= 1. */
static void atan_unit_ratio(X87Extended *result, const X87Extended *ratio)
{
    const X87Extended *series = g_x87_atan_series;
    X87Extended center, numerator, denominator, reduced;
    X87Extended u2, u4, u8, term, high_even, even_sum, high_odd, odd_sum, sum;
    int32_t segment;

    extended_round_scaled(&segment, ratio, &g_x87_atan_segments_per_unit);
    extended_from_scaled_int(&center, &segment, &g_x87_atan_segment_width);
    extended_subtract(&numerator, ratio, &center);
    extended_multiply(&denominator, ratio, &center);
    extended_add_double(&denominator, &denominator, &g_x87_atan_one);
    atan_safe_divide(&reduced, &numerator, &denominator);

    extended_multiply(&u2, &reduced, &reduced);
    extended_multiply(&u4, &u2, &u2);
    extended_multiply(&u8, &u4, &u4);

    /* a2 u^4 + (a4 u^8 + a6 u^8 u^4) */
    extended_multiply(&term, &series[5], &u8);
    extended_multiply(&term, &term, &u4);
    extended_multiply(&high_even, &series[3], &u8);
    extended_add(&high_even, &high_even, &term);
    extended_multiply(&even_sum, &series[1], &u4);
    extended_add(&even_sum, &even_sum, &high_even);

    /* a1 u^2 + (a5 u^8 u^2 + a3 u^4 u^2) */
    extended_multiply(&term, &series[4], &u8);
    extended_multiply(&high_odd, &term, &u2);
    extended_multiply(&term, &series[2], &u4);
    extended_multiply(&term, &term, &u2);
    extended_add(&high_odd, &high_odd, &term);
    extended_multiply(&odd_sum, &series[0], &u2);
    extended_add(&odd_sum, &odd_sum, &high_odd);

    extended_add(&sum, &odd_sum, &even_sum);
    extended_multiply(&sum, &sum, &reduced);
    extended_add(&sum, &sum, &reduced);
    extended_add(result, &g_x87_atan_segment_angles[segment].angle, &sum);
}

/* 0x118910. FPATAN replacement: replaces ST1 (y) and ST0 (x) with
 * atan2(y, x). */
void calculate_x87_atan(void)
{
    X87Extended x, y, smaller, larger, ratio, angle;
    uint16_t original_control, work_control;
    unsigned octant;

    x87_store_pop_extended((uint8_t *)&x);
    x87_store_pop_extended((uint8_t *)&y);
    if (!atan_operand_is_normal(&y) || !atan_operand_is_normal(&x)) {
        x87_push_extended((const uint8_t *)&y);
        x87_push_extended((const uint8_t *)&x);
        x87_partial_arctangent();
        return;
    }

    /* Full 64-bit precision, round to nearest, all exceptions masked. */
    x87_store_control_word(&original_control);
    work_control = (uint16_t)((original_control | 0x033fu) & 0xf3ffu);
    x87_load_control_word(&work_control);

    smaller = y;
    larger = x;
    smaller.sign_exponent &= X87_EXPONENT_MASK;
    larger.sign_exponent &= X87_EXPONENT_MASK;
    octant = 0u;
    if (!atan_magnitude_below(&smaller, &larger)) {
        X87Extended swap = smaller;

        smaller = larger;
        larger = swap;
        octant = 1u;
    }
    atan_safe_divide(&ratio, &smaller, &larger);
    atan_unit_ratio(&angle, &ratio);

    octant = octant << 1 | ((x.sign_exponent & X87_SIGN_BIT) != 0u);
    octant = octant << 1 | ((y.sign_exponent & X87_SIGN_BIT) != 0u);
    switch (octant) {
    case 0: /* |y| < |x|, x >= 0, y >= 0 */
        break;
    case 1:
        angle.sign_exponent ^= X87_SIGN_BIT;
        break;
    case 2: /* x < 0 */
        extended_subtract(&angle, &g_x87_atan_pi, &angle);
        break;
    case 3:
        extended_subtract(&angle, &g_x87_atan_pi, &angle);
        angle.sign_exponent ^= X87_SIGN_BIT;
        break;
    case 4: /* |y| >= |x| */
        extended_subtract(&angle, &g_x87_atan_half_pi, &angle);
        break;
    case 5:
        extended_subtract(&angle, &g_x87_atan_half_pi, &angle);
        angle.sign_exponent ^= X87_SIGN_BIT;
        break;
    case 6:
        extended_add(&angle, &g_x87_atan_half_pi, &angle);
        break;
    default:
        extended_add(&angle, &g_x87_atan_half_pi, &angle);
        angle.sign_exponent ^= X87_SIGN_BIT;
        break;
    }
    x87_load_control_word(&original_control);
    x87_push_extended((const uint8_t *)&angle);
}
