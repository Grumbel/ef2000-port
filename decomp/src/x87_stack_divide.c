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

enum x87_divide_form {
    DIVIDE_TOP_BY_REGISTER = 0,
    DIVIDE_REGISTER_BY_TOP = 2,
    DIVIDE_REGISTER_BY_TOP_IN_REGISTER = 4,
    DIVIDE_REGISTER_BY_TOP_AND_POP = 5,
    DIVIDE_TOP_BY_REGISTER_IN_REGISTER = 6,
    DIVIDE_TOP_BY_REGISTER_AND_POP = 7
};

static void store_divide_operand(x87_divide_operand *operand);
static void load_divide_operand(const x87_divide_operand *operand);
static void exchange_st1(void);
static void exchange_st2(void);
static void exchange_st3(void);
static void exchange_st4(void);
static void exchange_st5(void);
static void exchange_st6(void);
static void exchange_st7(void);
static void divide_st0(void);
static void divide_reverse_st0(void);
static void divide_pop_st0(void);
static void divide_reverse_pop_st0(void);

#pragma aux store_divide_operand = "fstp tbyte ptr ss:[eax]" parm [eax] modify exact []
#pragma aux load_divide_operand = "fld tbyte ptr ss:[eax]" parm [eax] modify exact []
#pragma aux exchange_st1 = "fxch st(1)" modify exact []
#pragma aux exchange_st2 = "fxch st(2)" modify exact []
#pragma aux exchange_st3 = "fxch st(3)" modify exact []
#pragma aux exchange_st4 = "fxch st(4)" modify exact []
#pragma aux exchange_st5 = "fxch st(5)" modify exact []
#pragma aux exchange_st6 = "fxch st(6)" modify exact []
#pragma aux exchange_st7 = "fxch st(7)" modify exact []
#pragma aux divide_st0 = "fdiv st,st(0)" modify exact []
#pragma aux divide_reverse_st0 = "fdivr st,st(0)" modify exact []
#pragma aux divide_pop_st0 = "fdivp st(0),st" modify exact []
#pragma aux divide_reverse_pop_st0 = "fdivrp st(0),st" modify exact []

static void exchange_stack_register(unsigned depth)
{
    switch (depth) {
    case 1: exchange_st1(); break;
    case 2: exchange_st2(); break;
    case 3: exchange_st3(); break;
    case 4: exchange_st4(); break;
    case 5: exchange_st5(); break;
    case 6: exchange_st6(); break;
    case 7: exchange_st7(); break;
    }
}

static void divide_top_against_itself(unsigned form)
{
    switch (form) {
    case DIVIDE_TOP_BY_REGISTER:
    case DIVIDE_REGISTER_BY_TOP_IN_REGISTER:
        divide_st0();
        break;
    case DIVIDE_REGISTER_BY_TOP:
    case DIVIDE_TOP_BY_REGISTER_IN_REGISTER:
        divide_reverse_st0();
        break;
    case DIVIDE_REGISTER_BY_TOP_AND_POP:
        divide_pop_st0();
        break;
    case DIVIDE_TOP_BY_REGISTER_AND_POP:
        divide_reverse_pop_st0();
        break;
    }
}

/* 0x11f7ef. The high three bits select ST(i). The low three select
 * numerator, destination and whether to pop ST(0). For distinct
 * operands, put the quotient back where the original x87 opcode would
 * leave it, preserving the order of every other stack element. */
static void dispatch_x87_divide_body(uint32_t opcode);
#pragma aux dispatch_x87_divide_body parm [eax] modify exact [eax]

static void dispatch_x87_divide_body(uint32_t opcode)
{
    unsigned form = opcode & 7u;
    unsigned depth = opcode >> 3;
    int top_is_numerator;
    x87_divide_frame frame;
    x87_divide_operand *top;
    x87_divide_operand *other;

    if (depth == 0u) {
        divide_top_against_itself(form);
        return;
    }

    top_is_numerator = form == DIVIDE_TOP_BY_REGISTER ||
                       form == DIVIDE_TOP_BY_REGISTER_IN_REGISTER ||
                       form == DIVIDE_TOP_BY_REGISTER_AND_POP;
    top = top_is_numerator ? &frame.numerator : &frame.divisor;
    other = top_is_numerator ? &frame.divisor : &frame.numerator;

    store_divide_operand(top);
    exchange_stack_register(depth - 1u);
    store_divide_operand(other);
    divide_x87_frame(&frame);
    exchange_stack_register(depth - 1u);

    switch (form) {
    case DIVIDE_TOP_BY_REGISTER:
    case DIVIDE_REGISTER_BY_TOP:
        load_divide_operand(other);
        exchange_stack_register(depth);
        break;
    case DIVIDE_REGISTER_BY_TOP_IN_REGISTER:
    case DIVIDE_TOP_BY_REGISTER_IN_REGISTER:
        load_divide_operand(top);
        break;
    }
}

static void enter_x87_divide_dispatch(uint32_t opcode);
/* Faulting forms enter INT 6 with the caller's stack and register state. */
#pragma aux enter_x87_divide_dispatch = \
    "cmp eax,64" "jae short invalid_x87_divide" \
    "test al,1" "jz short valid_x87_divide" \
    "test al,4" "jnz short valid_x87_divide" \
    "invalid_x87_divide:" "int 6" "jmp short done_x87_divide" \
    "valid_x87_divide:" "call dispatch_x87_divide_body" "done_x87_divide:" \
    parm [eax] modify exact [eax]

void dispatch_x87_divide(uint32_t opcode)
{
    enter_x87_divide_dispatch(opcode);
}

#endif
