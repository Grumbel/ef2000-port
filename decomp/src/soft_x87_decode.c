/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"

#if defined(__WATCOMC__)
/* The device-not-available handlers save this frame before invoking the
 * decoder. GPRs are in PUSHAD order after three segment words. */
typedef struct EF_PACKED soft_x87_interrupt_frame {
    ef_addr32 return_address;
    uint16_t data_segment, stack_segment, extra_segment, reserved;
    uint32_t registers[8];
    uint32_t reserved_entries[3];
    ef_addr32 instruction;
    uint16_t code_segment;
} soft_x87_interrupt_frame;

typedef struct soft_x87_dispatch {
    uint16_t data_segment, operand_segment;
    uint32_t form;
    uint32_t edi, esi, ebp, saved_esp, ebx, edx, ecx, eax;
    ef_addr32 handler;
} soft_x87_dispatch;

EF_STATIC_ASSERT(soft_x87_interrupt_regs, offsetof(soft_x87_interrupt_frame, registers) == 0xc);
EF_STATIC_ASSERT(soft_x87_interrupt_ip, offsetof(soft_x87_interrupt_frame, instruction) == 0x38);
EF_STATIC_ASSERT(soft_x87_interrupt_cs, offsetof(soft_x87_interrupt_frame, code_segment) == 0x3c);
EF_STATIC_ASSERT(soft_x87_dispatch_regs, offsetof(soft_x87_dispatch, edi) == 8);
EF_STATIC_ASSERT(soft_x87_dispatch_target, offsetof(soft_x87_dispatch, handler) == 40);
EF_STATIC_ASSERT(soft_x87_dispatch_size, sizeof(soft_x87_dispatch) == 44);

typedef struct EF_PACKED soft_x87_value {
    uint32_t low, high;
    uint16_t exponent;
} soft_x87_value;

typedef struct EF_PACKED soft_x87_decode_environment {
    uint16_t control, reserved_control;
    uint16_t status, reserved_status;
    uint16_t tags;
    uint8_t reserved[0x12];
    soft_x87_value slots[8];
    soft_x87_value scratch;
    ef_addr32 precision_resume;
} soft_x87_decode_environment;
EF_STATIC_ASSERT(soft_x87_value_size, sizeof(soft_x87_value) == 10);
EF_STATIC_ASSERT(soft_x87_decode_tags, offsetof(soft_x87_decode_environment, tags) == 8);
EF_STATIC_ASSERT(soft_x87_decode_slots, offsetof(soft_x87_decode_environment, slots) == 0x1c);
EF_STATIC_ASSERT(soft_x87_decode_scratch, offsetof(soft_x87_decode_environment, scratch) == 0x6c);
EF_STATIC_ASSERT(soft_x87_decode_resume, offsetof(soft_x87_decode_environment, precision_resume) == 0x76);
EF_STATIC_ASSERT(soft_x87_decode_status, offsetof(soft_x87_decode_environment, status) == 4);

extern uint16_t g_soft_x87_game_data_selector;
extern soft_x87_decode_environment g_soft_x87_decode_environment;
extern ef_addr32 g_soft_x87_memory_handlers[64];
extern ef_addr32 g_soft_x87_register_handlers[64];

static uint32_t read_soft_x87_instruction_byte(ef_addr32 addr, uint16_t selector);
#pragma aux read_soft_x87_instruction_byte = \
    "push es" "mov es,dx" "movzx eax,byte ptr es:[eax]" "pop es" \
    parm [eax] [edx] value [eax] modify exact [eax]

static uint32_t read_soft_x87_instruction_dword(ef_addr32 addr, uint16_t selector);
#pragma aux read_soft_x87_instruction_dword = \
    "push es" "mov es,dx" "mov eax,dword ptr es:[eax]" "pop es" \
    parm [eax] [edx] value [eax] modify exact [eax]

/* The interpreter keeps the last memory operand selector in ES. */
static void select_soft_x87_operand_segment(uint16_t selector);
#pragma aux select_soft_x87_operand_segment = "mov es,ax" parm [eax] modify exact []

static uint32_t read_soft_x87_operand_dword(ef_addr32 addr);
#pragma aux read_soft_x87_operand_dword = "mov eax,dword ptr es:[eax]" \
    parm [eax] value [eax] modify exact [eax]

static uint16_t read_soft_x87_operand_word(ef_addr32 addr);
#pragma aux read_soft_x87_operand_word = "mov ax,word ptr es:[eax]" \
    parm [eax] value [ax] modify exact [eax]

static void write_soft_x87_operand_dword(ef_addr32 addr, uint32_t value);
#pragma aux write_soft_x87_operand_dword = "mov dword ptr es:[eax],edx" \
    parm [eax] [edx] modify exact []

static void write_soft_x87_operand_word(ef_addr32 addr, uint16_t value);
#pragma aux write_soft_x87_operand_word = "mov word ptr es:[eax],dx" \
    parm [eax] [edx] modify exact []

static uint32_t soft_x87_string_flags(void);
#pragma aux soft_x87_string_flags = "pushfd" "pop eax" value [eax] modify exact [eax]

static uint32_t read_soft_x87_handler(const ef_addr32 *entry);
#pragma aux read_soft_x87_handler = "mov eax,dword ptr cs:[eax]" \
    parm [eax] value [eax] modify exact [eax]

static uint32_t read_soft_x87_fs(void);
#pragma aux read_soft_x87_fs = "xor eax,eax" "mov ax,fs" value [eax] modify exact [eax]

static uint32_t read_soft_x87_gs(void);
#pragma aux read_soft_x87_gs = "xor eax,eax" "mov ax,gs" value [eax] modify exact [eax]

enum {
    SOFT_X87_END,
    SOFT_X87_MEMORY,
    SOFT_X87_REGISTER
};

static uint32_t replace_low_word(uint32_t value, uint16_t word)
{
    return (value & 0xffff0000u) | word;
}

/* The original always uses 32-bit addresses even after an address-size
 * prefix. ModRM and SIB resolve against the interrupted register values. */
static ef_addr32 decode_soft_x87_operand(const soft_x87_interrupt_frame *frame,
                                         soft_x87_dispatch *dispatch,
                                         ef_addr32 *cursor, uint32_t modrm)
{
    uint32_t mode = modrm >> 6;
    uint32_t base = modrm & 7u;
    uint32_t sib = 0;
    int indexed = base == 4;
    ef_addr32 address = 0;

    if (indexed) {
        sib = read_soft_x87_instruction_byte((*cursor)++, frame->code_segment);
        base = sib & 7u;
    }
    if (mode == 2 || (mode == 0 && base == 5)) {
        address = read_soft_x87_instruction_dword(*cursor, frame->code_segment);
        *cursor += 4;
    } else if (mode == 1) {
        address = (uint32_t)(int32_t)(int8_t)read_soft_x87_instruction_byte(
            (*cursor)++, frame->code_segment);
    }
    if (mode != 0 || base != 5) {
        address += frame->registers[7u - base];
        if (base == 4 || base == 5)
            dispatch->ecx = dispatch->edx;
    }
    if (indexed) {
        uint32_t index = (sib >> 3) & 7u;
        dispatch->edx = index == 4 ? 0x20u :
            frame->registers[7u - index] << (sib >> 6);
        if (index != 4)
            address += dispatch->edx;
    }
    return address;
}

static void set_soft_x87_top(soft_x87_decode_environment *env, uint32_t slot)
{
    env->status = (uint16_t)((env->status & 0xc7ffu) | (slot << 11));
}

static void set_soft_x87_tag(soft_x87_decode_environment *env, uint32_t slot,
                             uint32_t tag)
{
    uint32_t shift = slot * 2u;
    env->tags = (uint16_t)((env->tags & ~(3u << shift)) | (tag << shift));
}

static void pop_soft_x87_slot(soft_x87_decode_environment *env, uint32_t top)
{
    set_soft_x87_tag(env, top, 3);
    set_soft_x87_top(env, (top + 1u) & 7u);
}

static void compare_soft_x87_slots(soft_x87_decode_environment *env,
                                  const soft_x87_value *a, const soft_x87_value *b)
{
    int32_t order = (int32_t)compare_extended_efb16(
        (ef_addr32)(uintptr_t)a, (ef_addr32)(uintptr_t)b);
    uint16_t condition;
    switch (order) {
    case -1: condition = 0x0100; break;
    case 0:  condition = 0x4000; break;
    case 1:  condition = 0; break;
    default: condition = 0x4500; break;
    }
    env->status = (uint16_t)((env->status & 0xb8ffu) | condition);
}

/* Use ordinary DS/SS accesses even when a previous memory instruction left
 * ES pointing at another selector. A struct copy can emit MOVS through ES. */
static void copy_soft_x87_value(volatile soft_x87_value *dst,
                                const volatile soft_x87_value *src)
{
    dst->low = src->low;
    dst->high = src->high;
    dst->exponent = src->exponent;
}

static void examine_soft_x87_slot(ef_addr32 operand, uint32_t offset,
                                  soft_x87_decode_environment *env);
#pragma aux examine_soft_x87_slot = \
    "push ebp" "mov ebp,edx" "call examine_soft_extended_f06c6" "pop ebp" \
    parm [eax] [edi] [edx] modify exact [eax]

static void round_soft_x87_slot(soft_x87_value *value, uint32_t discarded_bits)
{
    uint64_t mantissa = ((uint64_t)value->high << 32) | value->low;
    uint64_t unit = (uint64_t)1 << discarded_bits;
    uint64_t remainder = mantissa & (unit - 1u);
    uint64_t rounded = mantissa - remainder;

    if (remainder > (unit >> 1) ||
        (remainder == (unit >> 1) && (rounded & unit))) {
        rounded += unit;
        if (rounded == 0) {
            rounded = (uint64_t)1 << 63;
            ++value->exponent;
        }
    }
    value->low = (uint32_t)rounded;
    value->high = (uint32_t)(rounded >> 32);
}

typedef enum soft_x87_arithmetic {
    SOFT_X87_ADD, SOFT_X87_MUL, SOFT_X87_SUB, SOFT_X87_DIV
} soft_x87_arithmetic;

/* These leaves can raise a software x87 exception. The original exception
 * entry takes the live environment in EBP even when the exception is masked. */
static void divide_soft_x87_records(ef_addr32 left, ef_addr32 right,
                                    ef_addr32 result, ef_addr32 context);
#pragma aux divide_soft_x87_records = \
    "push ebp" "mov ebp,ecx" "call combine_records_efbaf" "pop ebp" \
    parm [eax] [edx] [ebx] [ecx] modify exact [eax edx]

static void widen_soft_x87_double(uint32_t low, uint32_t high, ef_addr32 result,
                                  ef_addr32 context);
#pragma aux widen_soft_x87_double = \
    "push ebp" "mov ebp,ecx" "call double_to_extended_effb4" "pop ebp" \
    parm [eax] [edx] [ebx] [ecx] modify exact [eax edx]

static uint64_t narrow_soft_x87_double(ef_addr32 value, ef_addr32 context);
#pragma aux narrow_soft_x87_double = \
    "push ebp" "mov ebp,ecx" "call soft_extended_to_double_bits_f00b3" "pop ebp" \
    parm [eax] [ecx] value [edx eax] modify exact [eax edx]

static void calculate_soft_x87(soft_x87_arithmetic operation,
                                const soft_x87_value *left,
                                const soft_x87_value *right, soft_x87_value *result)
{
    ef_addr32 a = (ef_addr32)(uintptr_t)left;
    ef_addr32 b = (ef_addr32)(uintptr_t)right;
    ef_addr32 out = (ef_addr32)(uintptr_t)result;

    switch (operation) {
    case SOFT_X87_ADD: combine_records_ef950(a, b, out); break;
    case SOFT_X87_MUL: combine_records_efd84(a, b, out); break;
    case SOFT_X87_SUB: combine_records_negated_ef942(a, b, out); break;
    case SOFT_X87_DIV:
        divide_soft_x87_records(a, b, out,
            (ef_addr32)(uintptr_t)&g_soft_x87_decode_environment);
        break;
    }
}

static int known_soft_x87_precision(ef_addr32 resume)
{
    return resume == 0xee22c || resume == 0xee360 || resume == 0xee39c;
}

static void round_soft_x87_result(soft_x87_decode_environment *env, uint32_t top)
{
    if (env->precision_resume == 0xee360)
        round_soft_x87_slot(&env->slots[top], 40);
    else if (env->precision_resume == 0xee39c)
        round_soft_x87_slot(&env->slots[top], 11);
}

static int apply_soft_x87_arithmetic(soft_x87_decode_environment *env,
                                    ef_addr32 handler, uint32_t top, uint32_t source)
{
    uint32_t destination = top;
    uint32_t left = top, right = source;
    int pop = 0;
    soft_x87_arithmetic operation;

    if (!known_soft_x87_precision(env->precision_resume))
        return 0;

    /* The original pop variants round the new ST(0), regardless of the
     * arithmetic destination. DC and DE also reverse some operand pairs. */
    switch (handler) {
    case 0xef55e: case 0xef5a9: case 0xef67d: case 0xef6c8:
    case 0xef713: case 0xef75e:
        pop = 1;
        /* fall through */
    case 0xef445: case 0xef45a: case 0xef46f: case 0xef484:
    case 0xef499: case 0xef4ae:
        destination = source;
        break;
    }
    switch (handler) {
    case 0xef445: case 0xef55e: operation = SOFT_X87_ADD; break;
    case 0xeeda7: case 0xef45a: case 0xef5a9: operation = SOFT_X87_MUL; break;
    case 0xeede0: case 0xeedf5: case 0xef46f: case 0xef484:
    case 0xef67d: case 0xef6c8:
        operation = SOFT_X87_SUB;
        break;
    case 0xeee0a: case 0xeee1f: case 0xef499: case 0xef4ae:
    case 0xef713: case 0xef75e:
        operation = SOFT_X87_DIV;
        break;
    default:
        return 0;
    }
    switch (handler) {
    case 0xeedf5: case 0xeee1f: case 0xef445: case 0xef45a:
    case 0xef484: case 0xef4ae: case 0xef55e: case 0xef5a9:
    case 0xef6c8: case 0xef75e:
        left = source;
        right = top;
        break;
    }

    calculate_soft_x87(operation, &env->slots[left], &env->slots[right],
                       &env->slots[destination]);
    if (pop) {
        pop_soft_x87_slot(env, top);
        top = (top + 1u) & 7u;
    }
    round_soft_x87_result(env, top);
    return 1;
}

/* The polynomial and quadrant helpers use EBP as the software exception
 * context. Their explicit operand registers still follow their own ABI. */
static void soft_x87_exp2_minus_one(ef_addr32 value, ef_addr32 context);
#pragma aux soft_x87_exp2_minus_one = \
    "push ebp" "mov ebp,edx" "call soft_extended_exp2_minus_one" "pop ebp" \
    parm [eax] [edx] modify exact [eax edx]

static void soft_x87_trig(ef_addr32 value, uint32_t operation, ef_addr32 context);
#pragma aux soft_x87_trig = \
    "push esi" "push ebp" "mov ebp,edx" "mov esi,ecx" \
    "call evaluate_soft_extended_trig_f0aa8" "pop ebp" "pop esi" \
    parm [eax] [ecx] [edx] modify exact [eax]

static void soft_x87_atan2(ef_addr32 y, ef_addr32 x, ef_addr32 context);
#pragma aux soft_x87_atan2 = \
    "push ebp" "mov ebp,ecx" "mov ebx,eax" "call soft_extended_atan2" "pop ebp" \
    parm [eax] [edx] [ecx] modify exact [eax ebx edx]

/* The seed and refinement use a 64-bit dividend and a 32-bit quotient. */
static uint64_t divide_soft_x87_sqrt_word(uint32_t high, uint32_t low,
                                         uint32_t divisor);
#pragma aux divide_soft_x87_sqrt_word = "div ecx" \
    parm [edx] [eax] [ecx] value [edx eax] modify exact [eax edx]

/* 0xf0ec0: Normalize the exponent and refine the high root word before
 * computing the fractional word. Keep the software approximation's rounding. */
static void sqrt_soft_x87_value(soft_x87_value *value)
{
    uint16_t exponent = value->exponent;
    uint32_t high = value->high;
    uint32_t low = value->low;
    uint32_t fraction = 0;
    uint32_t estimate, quotient, sum;
    uint64_t division, rounded;
    int32_t unbiased;

    if ((low | high) == 0) {
        if ((exponent & 0x7fffu) == 0)
            return;
        goto indefinite;
    }
    if (low == 0 && exponent == 0x7fffu)
        return;

    if (exponent >= 0x7fffu) {
        value->high |= 0xc0000000u;
        return;
    }
    if (exponent != 0 && (high & 0x80000000u) == 0)
        goto indefinite;

    unbiased = (int32_t)exponent - 0x3fff;
    value->exponent = (uint16_t)((unbiased >> 1) + 0x3fff);
    if ((unbiased & 1) == 0) {
        fraction = low << 31;
        low = (high << 31) | (low >> 1);
        high >>= 1;
    }

    estimate = 0x80000000u | (high >> 1);
    if (high == 0xffffffffu) {
        if (low == estimate) {
            value->low = value->high = 0xffffffffu;
            return;
        }
        quotient = (uint32_t)divide_soft_x87_sqrt_word(low, fraction, estimate);
        sum = estimate;
    } else {
        for (;;) {
            division = divide_soft_x87_sqrt_word(high, low, estimate);
            quotient = (uint32_t)division;
            if (quotient >= estimate - 1u)
                break;
            estimate = (uint32_t)(((uint64_t)estimate + quotient) >> 1);
        }
        sum = estimate + quotient;
        quotient = (uint32_t)divide_soft_x87_sqrt_word(
            (uint32_t)(division >> 32), fraction, estimate);
    }
    rounded = (((uint64_t)(0x80000000u | (sum >> 1))) << 32)
              | ((sum << 31) | (quotient >> 1));
    rounded += quotient & 1u;
    value->high = (uint32_t)(rounded >> 32);
    value->low = (uint32_t)rounded;
    return;

indefinite:
    value->low = 0;
    value->high = 0xc0000000u;
    value->exponent = 0xffffu;
}

static void scale_soft_x87_value(soft_x87_value *value, const soft_x87_value *scale)
{
    int32_t step = extended_to_int_efeff((ef_addr32)(uintptr_t)scale);
    int32_t exponent = (value->exponent & 0x7fffu) + (int16_t)step;
    uint16_t sign = value->exponent & 0x8000u;

    if (step != (int16_t)step) {
        exponent = scale->exponent & 0x8000u ? -1 : 0x7fff;
    }
    if (exponent < 0)
        value->exponent = 0;
    else if (exponent > 0x7fff)
        value->exponent = sign | 0x7fffu;
    else
        value->exponent = (uint16_t)(sign | exponent);
}

static int apply_soft_x87_special(soft_x87_decode_environment *env,
                                  uint32_t group, uint32_t subopcode,
                                  uint32_t top, uint32_t source)
{
    static const soft_x87_value one = { 0, 0x80000000u, 0x3fff };
    static const uint16_t remainder_conditions[] = {
        0x0000, 0x0200, 0x4000, 0x4200, 0x0100, 0x0300, 0x4100, 0x4300
    };
    soft_x87_value *st0 = &env->slots[top];
    soft_x87_value *next = &env->slots[(top + 1u) & 7u];
    ef_addr32 context = (ef_addr32)(uintptr_t)env;
    ef_addr32 operand = (ef_addr32)(uintptr_t)st0;
    ef_addr32 next_operand = (ef_addr32)(uintptr_t)next;
    uint32_t pushed = (top + 7u) & 7u;
    soft_x87_value *new_st0 = &env->slots[pushed];
    ef_addr32 new_operand = (ef_addr32)(uintptr_t)new_st0;
    soft_x87_value saved;
    uint32_t quotient;

    if (group == 0xf0) {
        if (subopcode <= 1u || subopcode == 3u || subopcode == 5u) {
            if (!known_soft_x87_precision(env->precision_resume))
                return 0;
        }
        switch (subopcode) {
        case 0: /* F2XM1 */
            soft_x87_exp2_minus_one(operand, context);
            break;
        case 1: /* FYL2X */
            pop_soft_x87_slot(env, top);
            log_times_extended_f07cd(operand, next_operand);
            top = (top + 1u) & 7u;
            break;
        case 2: /* FPTAN */
            soft_x87_trig(operand, 1, context);
            set_soft_x87_top(env, pushed);
            set_soft_x87_tag(env, pushed, 0);
            copy_soft_x87_value(new_st0, &one);
            return 1;
        case 3: /* FPATAN */
            pop_soft_x87_slot(env, top);
            soft_x87_atan2(next_operand, operand, context);
            top = (top + 1u) & 7u;
            break;
        case 4: /* FXTRACT */
            set_soft_x87_top(env, pushed);
            set_soft_x87_tag(env, pushed, 0);
            copy_soft_x87_value(new_st0, st0);
            new_st0->exponent = (st0->exponent & 0x8000u) | 0x3fffu;
            /* ORIGINAL BUG: the exponent is passed as an address to the
             * integer reader, and the resulting integer is discarded. */
            extended_to_int_efeff((ef_addr32)(int32_t)((st0->exponent & 0x7fffu) - 0x3fff));
            return 1;
        case 5: /* FPREM1 */
            goto remainder;
        case 6: /* FDECSTP */
            set_soft_x87_top(env, pushed);
            return 1;
        case 7: /* FINCSTP */
            set_soft_x87_top(env, (top + 1u) & 7u);
            return 1;
        }
    } else {
        if (subopcode <= 2u || subopcode >= 6u) {
            if (!known_soft_x87_precision(env->precision_resume))
                return 0;
        }
        switch (subopcode) {
        case 0: /* FPREM */
            goto remainder;
        case 1: /* FYL2XP1 */
            pop_soft_x87_slot(env, top);
            calculate_soft_x87(SOFT_X87_ADD, st0, &one, st0);
            log_times_extended_f07cd(operand, next_operand);
            top = (top + 1u) & 7u;
            break;
        case 2: /* FSQRT */
            sqrt_soft_x87_value(st0);
            break;
        case 3: /* FSINCOS */
            copy_soft_x87_value(&saved, st0);
            soft_x87_trig(operand, 0, context);
            set_soft_x87_top(env, pushed);
            set_soft_x87_tag(env, pushed, 0);
            copy_soft_x87_value(new_st0, &saved);
            soft_x87_trig(new_operand, 2, context);
            return 1;
        case 4: /* FRNDINT */
            round_extended_f023f(operand, env->control & 0x0c00u);
            return 1;
        case 5: /* FSCALE */
            scale_soft_x87_value(st0, next);
            return 1;
        case 6: /* FSIN */
        case 7: /* FCOS */
            soft_x87_trig(operand, subopcode == 6u ? 0u : 2u, context);
            break;
        }
    }
    round_soft_x87_result(env, top);
    return 1;

remainder:
    quotient = ext_div_f05e5(operand, (ef_addr32)(uintptr_t)&env->slots[source]);
    env->status = (uint16_t)((env->status & 0xb8ffu) | remainder_conditions[quotient & 7u]);
    round_soft_x87_result(env, top);
    return 1;
}

static int apply_soft_x87_stack_operation(soft_x87_interrupt_frame *frame,
                                         ef_addr32 handler, uint32_t top,
                                         uint32_t source, uint32_t subopcode)
{
    static const soft_x87_value constants[] = {
        { 0,          0x80000000u, 0x3fff }, /* 1 */
        { 0xcd1b8afeu, 0xd49a784bu, 0x4000 }, /* log2(10) */
        { 0x5c17f0bcu, 0xb8aa3b29u, 0x3fff }, /* log2(e) */
        { 0x2168c235u, 0xc900daa2u, 0x4000 }, /* pi */
        { 0xfbcff799u, 0x9a209a84u, 0x3ffd }, /* log10(2) */
        { 0xd1cf79acu, 0xb17217f7u, 0x3ffe }, /* ln(2) */
        { 0,          0,           0 }
    };
    soft_x87_decode_environment *env = &g_soft_x87_decode_environment;
    soft_x87_value *st0 = &env->slots[top];
    soft_x87_value *st_source = &env->slots[source];
    soft_x87_value saved;
    uint32_t pushed = (top + 7u) & 7u;

    /* Handler identities come from the original opcode table. Instructions
     * that only update the saved state can resume the decode loop directly. */
    switch (handler) {
    case 0xef140:
        return apply_soft_x87_special(env, 0xf0, subopcode, top, source);
    case 0xef24a:
        return apply_soft_x87_special(env, 0xf8, subopcode, top, source);
    case 0xeed60: /* Unimplemented encoding, treated as a no-op. */
    case 0xeed65: /* FNOP group, including reserved encodings. */
        break;
    case 0xeee34: /* FLD ST(i) */
        set_soft_x87_top(env, pushed);
        set_soft_x87_tag(env, pushed, 0);
        copy_soft_x87_value(&env->slots[pushed], st_source);
        break;
    case 0xeee7c: /* FXCH ST(i) leaves the tag word alone. */
        copy_soft_x87_value(&saved, st0);
        copy_soft_x87_value(st0, st_source);
        copy_soft_x87_value(st_source, &saved);
        break;
    case 0xeef25: /* FLD constant */
        if (subopcode < sizeof(constants) / sizeof(constants[0])) {
            set_soft_x87_top(env, pushed);
            set_soft_x87_tag(env, pushed, subopcode == 6u ? 1u : 0u);
            copy_soft_x87_value(&env->slots[pushed], &constants[subopcode]);
        }
        break;
    case 0xeeea4: /* FCHS/FABS/FTST/FXAM */
        switch (subopcode) {
        case 0: st0->exponent ^= 0x8000u; break;
        case 1: st0->exponent &= 0x7fffu; break;
        case 4:
            copy_soft_x87_value(&env->scratch, &constants[6]);
            compare_soft_x87_slots(env, st0, &env->scratch);
            break;
        case 5:
            examine_soft_x87_slot((ef_addr32)(uintptr_t)st0, top * 10u, env);
            break;
        }
        break;
    case 0xeedbc: case 0xef50e: /* FCOM, FUCOM */
        compare_soft_x87_slots(env, st0, st_source);
        break;
    case 0xeedce: case 0xef520: /* FCOMP, FUCOMP */
        compare_soft_x87_slots(env, st0, st_source);
        pop_soft_x87_slot(env, top);
        break;
    case 0xef362: case 0xef5f4: /* FUCOMPP, FCOMPP */
        if (subopcode == 1u) {
            uint32_t next = (top + 1u) & 7u;
            copy_soft_x87_value(&env->scratch, st0);
            pop_soft_x87_slot(env, top);
            compare_soft_x87_slots(env, &env->scratch, &env->slots[next]);
            pop_soft_x87_slot(env, next);
        }
        break;
    case 0xef4c3: /* FFREE */
        set_soft_x87_tag(env, source, 3);
        break;
    case 0xef4e2: case 0xef532: /* FST/FSTP */
        copy_soft_x87_value(st_source, st0);
        set_soft_x87_tag(env, source, 0);
        if (handler == 0xef532)
            pop_soft_x87_slot(env, top);
        break;
    case 0xef3eb: /* FNCLEX/FNINIT */
        if (subopcode == 2u)
            env->status &= 0x7f00u;
        if (subopcode == 3u) {
            env->control = 0x033fu;
            env->status = 0;
            env->tags = 0xffffu;
            env->precision_resume = 0xee22c;
        }
        break;
    case 0xef7a9: /* FNSTSW AX writes the saved EAX in the interrupt frame. */
        if (subopcode == 0u)
            frame->registers[7] = replace_low_word(frame->registers[7], env->status);
        break;
    default:
        return apply_soft_x87_arithmetic(env, handler, top, source);
    }
    return 1;
}

typedef enum soft_x87_memory_format {
    SOFT_X87_SINGLE, SOFT_X87_INT32, SOFT_X87_DOUBLE, SOFT_X87_INT16,
    SOFT_X87_EXTENDED, SOFT_X87_UINT32
} soft_x87_memory_format;

static void load_soft_x87_value(soft_x87_value *value, ef_addr32 source,
                                soft_x87_memory_format format)
{
    ef_addr32 out = (ef_addr32)(uintptr_t)value;
    uint32_t low, high;

    switch (format) {
    case SOFT_X87_SINGLE:
        float_to_extended_f017a(read_soft_x87_operand_dword(source), out);
        break;
    case SOFT_X87_INT32:
        int_to_extended_eff6e((int32_t)read_soft_x87_operand_dword(source), out);
        break;
    case SOFT_X87_DOUBLE:
        low = read_soft_x87_operand_dword(source);
        high = read_soft_x87_operand_dword(source + 4);
        widen_soft_x87_double(low, high, out,
            (ef_addr32)(uintptr_t)&g_soft_x87_decode_environment);
        break;
    case SOFT_X87_INT16:
        int_to_extended_eff6e((int16_t)read_soft_x87_operand_word(source), out);
        break;
    case SOFT_X87_EXTENDED:
        value->low = read_soft_x87_operand_dword(source);
        value->high = read_soft_x87_operand_dword(source + 4);
        value->exponent = read_soft_x87_operand_word(source + 8);
        break;
    case SOFT_X87_UINT32:
        uint_to_extended_eff7f(read_soft_x87_operand_dword(source), out);
        break;
    }
}

static int apply_soft_x87_memory_arithmetic(soft_x87_decode_environment *env,
                                           const soft_x87_dispatch *dispatch,
                                           uint32_t top, uint32_t opcode)
{
    static const ef_addr32 handlers[4][8] = {
        { 0xee589, 0xee5a8, 0xee5c7, 0xee5e3, 0xee5ff, 0xee61e, 0xee63d, 0xee65c },
        { 0xee757, 0xee776, 0xee795, 0xee7b1, 0xee7cd, 0xee7ec, 0xee80b, 0xee82a },
        { 0xee8e3, 0xee906, 0xee929, 0xee949, 0xee969, 0xee98c, 0xee9af, 0xee9d2 },
        { 0xeeb42, 0xeeb63, 0xeeb84, 0xeeba2, 0xeebc0, 0xeebe1, 0xeec02, 0xeec23 }
    };
    static const soft_x87_arithmetic operations[8] = {
        SOFT_X87_ADD, SOFT_X87_MUL, SOFT_X87_ADD, SOFT_X87_ADD,
        SOFT_X87_SUB, SOFT_X87_SUB, SOFT_X87_DIV, SOFT_X87_DIV
    };
    uint32_t operation = dispatch->ebx >> 3;
    int compare = operation == 2 || operation == 3;
    soft_x87_memory_format format = (soft_x87_memory_format)(opcode >> 1);
    soft_x87_value *st0 = &env->slots[top];
    soft_x87_value *operand = &env->scratch;

    if (dispatch->handler != handlers[format][operation] ||
        (!compare && !known_soft_x87_precision(env->precision_resume)))
        return 0;

    select_soft_x87_operand_segment(dispatch->operand_segment);
    load_soft_x87_value(operand, dispatch->esi, format);
    if (compare) {
        compare_soft_x87_slots(env, st0, operand);
        if (operation == 3)
            pop_soft_x87_slot(env, top);
    } else {
        if (operation == 5 || operation == 7)
            calculate_soft_x87(operations[operation], operand, st0, st0);
        else
            calculate_soft_x87(operations[operation], st0, operand, st0);
        round_soft_x87_result(env, top);
    }
    return 1;
}

static void store_soft_x87_value(soft_x87_decode_environment *env,
                                 soft_x87_value *value, ef_addr32 destination,
                                 soft_x87_memory_format format, int pop)
{
    ef_addr32 addr = (ef_addr32)(uintptr_t)value;
    soft_x87_value saved;
    uint64_t bits;
    int32_t integer;

    switch (format) {
    case SOFT_X87_SINGLE:
        write_soft_x87_operand_dword(destination, extended_to_float_f0034(addr));
        break;
    case SOFT_X87_DOUBLE:
        bits = narrow_soft_x87_double(addr, (ef_addr32)(uintptr_t)env);
        write_soft_x87_operand_dword(destination, (uint32_t)bits);
        write_soft_x87_operand_dword(destination + 4, (uint32_t)(bits >> 32));
        break;
    case SOFT_X87_EXTENDED:
        write_soft_x87_operand_dword(destination, value->low);
        write_soft_x87_operand_dword(destination + 4, value->high);
        write_soft_x87_operand_word(destination + 8, value->exponent);
        break;
    case SOFT_X87_INT16:
    case SOFT_X87_INT32:
    case SOFT_X87_UINT32:
        if (!pop)
            copy_soft_x87_value(&saved, value);
        round_extended_f023f(addr, env->control & 0x0c00u);
        integer = format == SOFT_X87_UINT32 ? (int32_t)extended_to_int_eff04(addr)
                                           : extended_to_int_efeff(addr);
        if (format == SOFT_X87_INT16) {
            if (integer != (int16_t)integer)
                integer = 0x8000;
            write_soft_x87_operand_word(destination, (uint16_t)integer);
        } else {
            write_soft_x87_operand_dword(destination, (uint32_t)integer);
        }
        if (!pop)
            copy_soft_x87_value(value, &saved);
        break;
    }
}

/* The environment image is seven dwords, including its reserved words.
 * FSAVE and FRSTOR serialize the physical slots starting at TOP. */
static void transfer_soft_x87_environment(soft_x87_decode_environment *env,
                                          ef_addr32 operand, int load, int slots)
{
    volatile uint32_t *header = (volatile uint32_t *)env;
    int32_t direction = (soft_x87_string_flags() & 0x0400u) ? -1 : 1;
    uint32_t i, top;

    for (i = 0; i < 7; ++i) {
        if (load)
            *header = read_soft_x87_operand_dword(operand);
        else
            write_soft_x87_operand_dword(operand, *header);
        header += direction;
        operand += direction * 4;
    }
    if (!slots)
        return;

    top = (env->status >> 11) & 7u;
    for (i = 0; i < 8; ++i) {
        soft_x87_value *slot = &env->slots[(top + i) & 7u];

        if (direction > 0) {
            if (load)
                load_soft_x87_value(slot, operand, SOFT_X87_EXTENDED);
            else
                store_soft_x87_value(env, slot, operand, SOFT_X87_EXTENDED, 0);
        } else {
            /* The original uses two MOVSD and one MOVSW with the live DF.
             * With DF set, accesses continue below the start of this slot. */
            volatile uint32_t *word = (volatile uint32_t *)slot;
            volatile uint16_t *tail = (volatile uint16_t *)(word - 2);
            if (load) {
                word[0] = read_soft_x87_operand_dword(operand);
                word[-1] = read_soft_x87_operand_dword(operand - 4);
                *tail = read_soft_x87_operand_word(operand - 8);
            } else {
                write_soft_x87_operand_dword(operand, word[0]);
                write_soft_x87_operand_dword(operand - 4, word[-1]);
                write_soft_x87_operand_word(operand - 8, *tail);
            }
        }
        operand += direction * 10;
    }
    if (!load) {
        env->control = 0x033fu;
        env->status = 0;
        env->tags = 0xffffu;
        env->precision_resume = 0xee22c;
    }
}

static int apply_soft_x87_memory_operation(const soft_x87_dispatch *dispatch,
                                          uint32_t top, uint32_t opcode)
{
    soft_x87_decode_environment *env = &g_soft_x87_decode_environment;
    ef_addr32 operand = dispatch->esi;
    soft_x87_memory_format format;
    int pop = 0;
    uint32_t pushed;

    if ((opcode & 1u) == 0)
        return apply_soft_x87_memory_arithmetic(env, dispatch, top, opcode);

    switch (dispatch->handler) {
    case 0xee584: case 0xeecf8:
        select_soft_x87_operand_segment(dispatch->operand_segment);
        return 1;
    case 0xeed37:
        select_soft_x87_operand_segment(dispatch->operand_segment);
        pop_soft_x87_slot(env, top);
        return 1;
    case 0xee6d7: case 0xee735: case 0xeeac2: case 0xeeb09:
        select_soft_x87_operand_segment(dispatch->operand_segment);
        transfer_soft_x87_environment(env, operand,
            dispatch->handler == 0xee6d7 || dispatch->handler == 0xeeac2,
            dispatch->handler == 0xeeac2 || dispatch->handler == 0xeeb09);
        return 1;
    case 0xee6f5:
        select_soft_x87_operand_segment(dispatch->operand_segment);
        env->control = read_soft_x87_operand_word(operand);
        switch (env->control & 0x0300u) {
        case 0x0300: env->precision_resume = 0xee22c; break;
        case 0x0200: env->precision_resume = 0xee39c; break;
        default: env->precision_resume = 0xee360; break;
        }
        return 1;
    case 0xee749: case 0xeeb34:
        select_soft_x87_operand_segment(dispatch->operand_segment);
        write_soft_x87_operand_word(operand,
            dispatch->handler == 0xee749 ? env->control : env->status);
        return 1;
    case 0xee67b: format = SOFT_X87_SINGLE; break;
    case 0xee849: format = SOFT_X87_INT32; break;
    case 0xeea3c: format = SOFT_X87_DOUBLE; break;
    case 0xeec44: format = SOFT_X87_INT16; break;
    case 0xee9f5: format = SOFT_X87_EXTENDED; break;
    case 0xeecfd: format = SOFT_X87_UINT32; break;
    default:
        goto store;
    }
    pushed = (top + 7u) & 7u;
    select_soft_x87_operand_segment(dispatch->operand_segment);
    set_soft_x87_top(env, pushed);
    set_soft_x87_tag(env, pushed, 0);
    load_soft_x87_value(&env->slots[pushed], operand, format);
    return 1;

store:
    switch (dispatch->handler) {
    case 0xee6c6: pop = 1; /* fall through */
    case 0xee6b5: format = SOFT_X87_SINGLE; break;
    case 0xee8bf: pop = 1; /* fall through */
    case 0xee883: format = SOFT_X87_INT32; break;
    case 0xeeaad: pop = 1; /* fall through */
    case 0xeea7a: format = SOFT_X87_DOUBLE; break;
    case 0xeecc8: pop = 1; /* fall through */
    case 0xeec80: format = SOFT_X87_INT16; break;
    case 0xeea8f: pop = 1; format = SOFT_X87_EXTENDED; break;
    case 0xeed3c: pop = 1; format = SOFT_X87_UINT32; break;
    default: return 0;
    }
    select_soft_x87_operand_segment(dispatch->operand_segment);
    store_soft_x87_value(env, &env->slots[top], operand, format, pop);
    if (pop)
        pop_soft_x87_slot(env, top);
    return 1;
}

static void plan_soft_x87_dispatch(soft_x87_interrupt_frame *frame,
                                   soft_x87_dispatch *dispatch);
#pragma aux plan_soft_x87_dispatch parm [eax] [edx] modify exact [eax ecx edx]

static void plan_soft_x87_dispatch(soft_x87_interrupt_frame *frame,
                                   soft_x87_dispatch *dispatch)
{
    ef_addr32 cursor = frame->instruction;
    uint32_t opcode, modrm, key, top;
    uint16_t segment;

next_instruction:
    dispatch->ecx = replace_low_word(dispatch->ecx, frame->data_segment);
    dispatch->edx = replace_low_word(dispatch->edx, frame->stack_segment);
    for (;;) {
        opcode = read_soft_x87_instruction_byte(cursor, frame->code_segment);
        switch (opcode) {
        case 0x26: segment = frame->extra_segment; break;
        case 0x2e: segment = frame->code_segment; break;
        case 0x36: segment = frame->stack_segment; break;
        case 0x3e: segment = frame->data_segment; break;
        case 0x64: segment = (uint16_t)read_soft_x87_fs(); break;
        case 0x65: segment = (uint16_t)read_soft_x87_gs(); break;
        case 0x66: case 0x67: case 0x9b:
            ++cursor;
            continue;
        default:
            goto opcode_found;
        }
        dispatch->ecx = replace_low_word(dispatch->ecx, segment);
        dispatch->edx = dispatch->ecx;
        ++cursor;
    }

opcode_found:
    if ((opcode & 0xf8u) != 0xd8u) {
        dispatch->eax = (dispatch->eax & 0xffffff00u) | opcode;
        dispatch->ebx = (dispatch->ebx & 0xffffff00u) | (opcode & 0xf8u);
        dispatch->esi = cursor;
        dispatch->ebp = (ef_addr32)(uintptr_t)frame;
        dispatch->data_segment = frame->code_segment;
        dispatch->form = SOFT_X87_END;
        return;
    }

    modrm = read_soft_x87_instruction_byte(cursor + 1, frame->code_segment);
    cursor += 2;
    opcode &= 7u;
    key = (modrm & 0x38u) | opcode;
    top = (g_soft_x87_decode_environment.status >> 11) & 7u;
    dispatch->eax = replace_low_word(dispatch->eax, (uint16_t)((modrm << 8) | opcode));
    dispatch->edi = top * 5u;
    dispatch->ebp = (ef_addr32)(uintptr_t)&g_soft_x87_decode_environment;
    if (modrm < 0xc0u) {
        dispatch->esi = decode_soft_x87_operand(frame, dispatch, &cursor, modrm);
        dispatch->operand_segment = (uint16_t)dispatch->ecx;
        dispatch->ebx = key;
        dispatch->handler = read_soft_x87_handler(&g_soft_x87_memory_handlers[key]);
        dispatch->form = SOFT_X87_MEMORY;
        frame->instruction = cursor;
        if (apply_soft_x87_memory_operation(dispatch, top, opcode)) {
            cursor = frame->instruction;
            goto next_instruction;
        }
    } else {
        uint32_t reg = modrm == 0xf8 && opcode == 1 ? 1u : modrm & 7u;
        dispatch->ebx = modrm & 7u;
        dispatch->edx = key;
        dispatch->esi = ((top + reg) & 7u) * 5u;
        dispatch->handler = read_soft_x87_handler(&g_soft_x87_register_handlers[key]);
        dispatch->form = SOFT_X87_REGISTER;
        if (apply_soft_x87_stack_operation(frame, dispatch->handler, top,
                                           (top + reg) & 7u, modrm & 7u)) {
            frame->instruction = cursor;
            goto next_instruction;
        }
    }
    frame->instruction = cursor;
}

/* Select the hardware segments and transfer control with the original
 * interrupt frame still at ESP. The final index doubling sets the flags
 * seen by the existing software x87 handlers. A non-x87 byte returns to
 * the interrupt caller without consuming that byte. */
static void dispatch_soft_x87_frame(void);
#pragma aux dispatch_soft_x87_frame = \
    "push 0" "pushad" "sub esp,8" \
    "mov ax,word ptr cs:g_soft_x87_game_data_selector" "mov ds,ax" \
    "mov [esp],ax" "lea eax,[esp+44]" "mov edx,esp" \
    "call plan_soft_x87_dispatch" \
    "mov ax,[esp]" "mov ds,ax" \
    "cmp dword ptr [esp+4],1" "je memory_operand" "ja register_operand" \
    "lea esp,[esp+8]" "popad" "lea esp,[esp+4]" "cmp bl,0d8h" "ret" \
    "memory_operand:" "mov ax,[esp+2]" "mov es,ax" \
    "lea esp,[esp+8]" "popad" "add edi,edi" "ret" \
    "register_operand:" "lea esp,[esp+8]" "popad" "add edi,edi" "add esi,esi" "ret" \
    parm [] modify exact [eax ebx ecx edx esi edi ebp]

/* 0xee22c: Decode the next x87 instruction in the interrupted stream. */
void decode_soft_x87_next_ee22c(void)
{
    dispatch_soft_x87_frame();
}
#endif
