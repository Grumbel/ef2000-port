/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>

#include "ef_abi.h"

#ifdef __WATCOMC__
typedef struct x87_divide_operand {
    uint32_t low;
    uint32_t high;
    uint32_t sign_and_exponent;
} x87_divide_operand;

typedef struct x87_divide_frame {
    x87_divide_operand divisor;
    x87_divide_operand numerator;
    uint16_t saved_control;
    uint16_t padding;
    uint32_t scaling_control;
} x87_divide_frame;

EF_STATIC_ASSERT(x87_divide_numerator_offset, offsetof(x87_divide_frame, numerator) == 12);
EF_STATIC_ASSERT(x87_divide_saved_control_offset, offsetof(x87_divide_frame, saved_control) == 24);
EF_STATIC_ASSERT(x87_divide_scaling_control_offset, offsetof(x87_divide_frame, scaling_control) == 28);

extern const uint8_t g_x87_divide_risk_patterns[16];
extern const float g_x87_divide_scale_down;
extern const float g_x87_divide_scale_up;
extern const float g_x87_divide_denormal_scale;

static uint32_t read_divide_frame_word(const uint32_t *field);
static void load_divide_operands(const x87_divide_frame *frame);
static uint16_t save_divide_control(uint16_t *field);
static void load_divide_control(const void *field);
static void write_divide_scaling_control(uint32_t *field, uint32_t value);
static void scale_divide_pair(const float *scale);
static void normalize_divide_operand(x87_divide_frame *frame, const float *scale);
static void finish_divide(void);
#pragma aux read_divide_frame_word = "mov eax,ss:[eax]" \
    parm [eax] value [eax] modify exact [eax]
#pragma aux load_divide_operands = "fld tbyte ptr ss:[eax+12]" "fld tbyte ptr ss:[eax]" \
    parm [eax] modify exact []
#pragma aux save_divide_control = "fnstcw word ptr ss:[eax]" "mov ax,ss:[eax]" \
    parm [eax] value [ax] modify exact [eax]
#pragma aux load_divide_control = "fldcw word ptr ss:[eax]" parm [eax] modify exact []
#pragma aux write_divide_scaling_control = "mov ss:[eax],edx" \
    parm [eax] [edx] modify exact []
#pragma aux scale_divide_pair = \
    "fmul dword ptr [eax]" "fxch st(1)" "fmul dword ptr [eax]" "fxch st(1)" \
    parm [eax] modify exact []
#pragma aux normalize_divide_operand = \
    "fxch st(1)" "fstp st(0)" "fld st(0)" "fmul dword ptr [edx]" \
    "fstp tbyte ptr ss:[eax]" "fld tbyte ptr ss:[eax+12]" "fxch st(1)" "fwait" \
    parm [eax] [edx] modify exact []
#pragma aux finish_divide = "fdivp st(1),st" modify exact []

static void use_divide_scaling_control(x87_divide_frame *frame)
{
    uint16_t control = save_divide_control(&frame->saved_control);
    write_divide_scaling_control(&frame->scaling_control, (control | 0x033fu) & 0xf3ffu);
    load_divide_control(&frame->scaling_control);
}

static void divide_x87_frame(x87_divide_frame *frame);
#pragma aux divide_x87_frame parm [eax] modify exact [eax]

static void divide_x87_frame(x87_divide_frame *frame)
{
    uint32_t high;
    uint32_t exponent;
    uint32_t numerator_exponent;
    uint32_t numerator_integer_bit;

    load_divide_operands(frame);
    for (;;) {
        high = read_divide_frame_word(&frame->divisor.high);
        exponent = read_divide_frame_word(&frame->divisor.sign_and_exponent) & 0x7fffu;
        if ((high & 0x80000000u) != 0u) {
            if ((high & 0x07000000u) == 0x07000000u
                    && g_x87_divide_risk_patterns[(high >> 27) & 0x0fu] != 0u
                    && exponent != 0u && exponent != 0x7fffu) {
                use_divide_scaling_control(frame);
                numerator_exponent = read_divide_frame_word(&frame->numerator.sign_and_exponent) & 0x7fffu;
                scale_divide_pair(numerator_exponent == 1u
                                  ? &g_x87_divide_scale_up : &g_x87_divide_scale_down);
                load_divide_control(&frame->saved_control);
            }
            break;
        }
        if ((high | read_divide_frame_word(&frame->divisor.low)) == 0u || exponent != 0u)
            break;

        use_divide_scaling_control(frame);
        numerator_exponent = read_divide_frame_word(&frame->numerator.sign_and_exponent) & 0x7fffu;
        numerator_integer_bit = read_divide_frame_word(&frame->numerator.high) & 0x80000000u;
        if (numerator_exponent == 0x7fffu
                || ((numerator_exponent == 0u) == (numerator_integer_bit != 0u))) {
            load_divide_control(&frame->saved_control);
            break;
        }
        normalize_divide_operand(frame, &g_x87_divide_denormal_scale);
        load_divide_control(&frame->saved_control);
    }
    finish_divide();
}

static void dispatch_x87_stack_divide(void);
/* The dispatch caller owns both padded operands and the control-word slots. */
#pragma aux dispatch_x87_stack_divide = \
    "lea eax,[esp+4]" "call divide_x87_frame" parm [] modify exact [eax]

/* 0x11f6d8. Divide caller-stacked extended operands with the FDIV workaround. */
void divide_x87_stack_11f6d8(void)
{
    dispatch_x87_stack_divide();
}
#endif
