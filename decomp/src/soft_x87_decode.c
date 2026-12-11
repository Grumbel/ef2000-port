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

typedef struct soft_x87_decode_environment {
    uint32_t control;
    uint16_t status;
} soft_x87_decode_environment;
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

static void plan_soft_x87_dispatch(soft_x87_interrupt_frame *frame,
                                   soft_x87_dispatch *dispatch);
#pragma aux plan_soft_x87_dispatch parm [eax] [edx] modify exact [eax ecx edx]

static void plan_soft_x87_dispatch(soft_x87_interrupt_frame *frame,
                                   soft_x87_dispatch *dispatch)
{
    ef_addr32 cursor = frame->instruction;
    uint32_t opcode, modrm, key, top;
    uint16_t segment;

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
