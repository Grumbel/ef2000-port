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

static int apply_soft_x87_arithmetic(soft_x87_decode_environment *env,
                                    ef_addr32 handler, uint32_t top, uint32_t source)
{
    uint32_t destination = top;
    uint32_t left = top, right = source;
    int pop = 0;
    soft_x87_arithmetic operation;
    ef_addr32 a, b, out;
    ef_addr32 resume = env->precision_resume;

    if (resume != 0xee22c && resume != 0xee360 && resume != 0xee39c)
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

    a = (ef_addr32)(uintptr_t)&env->slots[left];
    b = (ef_addr32)(uintptr_t)&env->slots[right];
    out = (ef_addr32)(uintptr_t)&env->slots[destination];
    switch (operation) {
    case SOFT_X87_ADD: combine_records_ef950(a, b, out); break;
    case SOFT_X87_MUL: combine_records_efd84(a, b, out); break;
    case SOFT_X87_SUB: combine_records_negated_ef942(a, b, out); break;
    case SOFT_X87_DIV: combine_records_efbaf(a, b, out); break;
    }
    if (pop) {
        pop_soft_x87_slot(env, top);
        top = (top + 1u) & 7u;
    }
    if (resume == 0xee360)
        round_soft_x87_slot(&env->slots[top], 40);
    else if (resume == 0xee39c)
        round_soft_x87_slot(&env->slots[top], 11);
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
