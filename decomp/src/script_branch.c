/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_key_wait.h"
#include "ef_mem.h"
#include "ef_globals.h"

typedef struct {
    uint8_t conditional, variable[4], comparison, value[4], subroutine;
    uint8_t reserved[2], target[4];
} ef_script_branch_prefix;

EF_STATIC_ASSERT(script_branch_conditional, offsetof(ef_script_branch_prefix, conditional) == 0);
EF_STATIC_ASSERT(script_branch_variable, offsetof(ef_script_branch_prefix, variable) == 1);
EF_STATIC_ASSERT(script_branch_comparison, offsetof(ef_script_branch_prefix, comparison) == 5);
EF_STATIC_ASSERT(script_branch_value, offsetof(ef_script_branch_prefix, value) == 6);
EF_STATIC_ASSERT(script_branch_subroutine, offsetof(ef_script_branch_prefix, subroutine) == 0x0a);
EF_STATIC_ASSERT(script_branch_target, offsetof(ef_script_branch_prefix, target) == 0x0d);

typedef struct {
    uint8_t message[0x64], variable[0x18], target[0x14];
    uint8_t action[0x0c], comparison[0x0c];
} ef_script_branch_frame;

EF_STATIC_ASSERT(script_branch_frame_variable, offsetof(ef_script_branch_frame, variable) == 0x64);
EF_STATIC_ASSERT(script_branch_frame_target, offsetof(ef_script_branch_frame, target) == 0x7c);
EF_STATIC_ASSERT(script_branch_frame_action, offsetof(ef_script_branch_frame, action) == 0x90);
EF_STATIC_ASSERT(script_branch_frame_comparison, offsetof(ef_script_branch_frame, comparison) == 0x9c);
EF_STATIC_ASSERT(script_branch_frame_size, sizeof(ef_script_branch_frame) == 0xa8);

/* Keep each original DS -> ES string-copy shape and the live DF. */
#ifdef __WATCOMC__
static void branch_copy3(ef_addr32 destination, ef_addr32 source);
#pragma aux branch_copy3 = "movsw" "movsb" parm [edi] [esi] modify [edi esi]
static void branch_copy6(ef_addr32 destination, ef_addr32 source);
#pragma aux branch_copy6 = "movsd" "movsw" parm [edi] [esi] modify [edi esi]
static void branch_copy7(ef_addr32 destination, ef_addr32 source);
#pragma aux branch_copy7 = "movsd" "movsw" "movsb" parm [edi] [esi] modify [edi esi]
static void branch_copy8(ef_addr32 destination, ef_addr32 source);
#pragma aux branch_copy8 = "movsd" "movsd" parm [edi] [esi] modify [edi esi]
static void branch_copy9(ef_addr32 destination, ef_addr32 source);
#pragma aux branch_copy9 = "movsd" "movsd" "movsb" parm [edi] [esi] modify [edi esi]
#else
/* Native: forward DS -> ES copies of 3/6/7/8/9 bytes in guest RAM. */
static void branch_copy(ef_addr32 destination, ef_addr32 source, uint32_t n)
{
    uint32_t i;
    for (i = 0u; i != n; ++i)
        EF_U8(destination + i) = EF_U8(source + i);
}
#define branch_copy3(d, s) branch_copy((d), (s), 3u)
#define branch_copy6(d, s) branch_copy((d), (s), 6u)
#define branch_copy7(d, s) branch_copy((d), (s), 7u)
#define branch_copy8(d, s) branch_copy((d), (s), 8u)
#define branch_copy9(d, s) branch_copy((d), (s), 9u)
#endif

static void take_script_branch(ef_addr32 record, uint32_t prompted)
{
    if (EF_U8(record + 0x0au) == 1u) {
        uint32_t index = (uint32_t)g_script_return_count;

        /* Preserve the two original store orders, including overflow aliasing
         * between the unchecked return table and its count word. */
        if (prompted == 0u) {
            EF_U32(0x00418e38u + index * 4u) = g_script_current_instruction;
            g_script_return_count = (uint16_t)((uint16_t)g_script_return_count + 1u);
        } else {
            uint16_t count = (uint16_t)g_script_return_count;
            ef_addr32 instruction = g_script_current_instruction;

            g_script_return_count = (uint16_t)(count + 1u);
            EF_U32(0x00418e38u + index * 4u) = instruction;
        }
    }
    g_script_pending_branch = EF_U32(record + 0x0du);
}

/* 0xa9130, 794 bytes. EAX=record, preserve all other GPRs, plain RET.
 * Sole direct caller: opcode3 operand at a9f73/a9f76; EAX result unused. */
void execute_script_branch_a9130(ef_addr32 record)
{
    uint8_t key;
    ef_script_branch_frame frame;
    ef_addr32 local = ef_guest_address(&frame);
    ef_addr32 target;
    uint32_t index;
    uint8_t mode;

    if (EF_U8(record) == 0u) {
        take_script_branch(record, 0u);
        return;
    }
    if (EF_U8(record + 5u) == 0u && g_script_condition_automatic != 0u) {
        script_if_equal_a8f80(record);
        return;
    }
    if (EF_U8(record + 5u) == 1u && g_script_condition_automatic != 0u) {
        script_if_not_equal_a8fcc(record);
        return;
    }
    if (EF_U8(record + 5u) == 3u && g_script_condition_automatic != 0u) {
        script_if_not_greater_a9014(record);
        return;
    }
    guest_callptr_eaxedx_x(g_resource_load_hook, 0x0018d698u, 0x00464060u);
    toggle_page_dc250();
    clear_buffer_dc2c0();
    copy_string_9d749(local + 0x64u, EF_U32(record + 1u) + 9u);
    mode = EF_U8(record + 5u);
    switch (mode) {
    case 0: branch_copy3(local + 0x9cu, 0x0018d6d4u); break;
    case 1: branch_copy3(local + 0x9cu, 0x0018d6d8u); break;
    case 2: branch_copy3(local + 0x9cu, 0x0018d6dcu); break;
    case 3: branch_copy3(local + 0x9cu, 0x0018d6e0u); break;
    case 4: EF_U16(local + 0x9cu) = EF_U16(0x0018d6e4u); break;
    case 5: EF_U16(local + 0x9cu) = EF_U16(0x0018d6e8u); break;
    default: break; /* Original leaves this local buffer unwritten. */
    }
    if (EF_U8(record + 0x0au) == 0u)
        branch_copy6(local + 0x90u, 0x0018d6ecu);
    else
        branch_copy7(local + 0x90u, 0x0018d6f4u);

    target = EF_U32(record + 0x0du);
    switch (EF_U8(target)) {
    case 0: case 1: case 6:
        copy_string_9d749(local + 0x7cu, EF_U32(target + 9u));
        break;
    case 2: branch_copy9(local + 0x7cu, 0x0018d6fcu); break;
    case 3: branch_copy9(local + 0x7cu, 0x0018d708u); break;
    case 5: branch_copy8(local + 0x7cu, 0x0018d714u); break;
    case 8: branch_copy8(local + 0x7cu, 0x0018d71cu); break;
    case 15: branch_copy8(local + 0x7cu, 0x0018d724u); break;
    default: break; /* Original leaves this local buffer unwritten. */
    }
    guest_sprintf_a4342(local, 0x0018d72cu,
                       local + 0x64u, local + 0x9cu, EF_U32(record + 6u));
    strcat_9ca57(local, local + 0x90u);
    strcat_9ca57(local, local + 0x7cu);
    index = 0u;
    /* Re-evaluate strlen each iteration, as in the original. */
    while (index < strlen_ds(local)) {
        uint32_t c = EF_U8(local + index);

        index++;
        EF_U8(local + index - 1u) = (uint8_t)to_upper_ascii((int32_t)c);
    }
    draw_text_f29ec(0xffu, 0u, 0u, local);
    draw_text_f23ac(0xffu, 0, 10, 0x0018d740u);
    guest_sprintf_a4342(local, 0x0018d764u,
                       EF_U32(lookup_key_a7ec4(local + 0x64u)));
    draw_text_f23ac(0xffu, 0, 20, local);
    toggle_page_dc250();
    apply_palette_d663c(0x00464060u);
    g_key_scancode = 0u;
    do {
        key = poll_key_scancode();
    } while (key != 0x39u && key != 0x1cu);
    if (key == 0x39u)
        take_script_branch(record, 1u);
    set_black_palette_d65e8();
}

/* 0xa905c, 122 bytes. Latch the target of an incoming order message. */
void latch_order_target_a905c(ef_addr32 message)
{
    uint8_t kind;
    uint8_t sub;

    if (g_parser_state_1371ff != 0) {
        g_parser_state_137200 = 1;
        return;
    }
    if (EF_U8(0x001371ecu) == 0)
        return;
    kind = EF_U8(message);
    if (kind == 1 || kind != 0)
        return;
    sub = EF_U8(message + 1u);
    if (sub == 0) {
        g_parser_saved_order_target = EF_U16(message + 2u);
        EF_U8(0x001371f0u) = 1;
        return;
    }
    if (sub == 1) {
        EF_U8(0x001371f0u) = kind;
        g_parser_saved_order_target = 0xffffu;
    }
}

/* 0xab0dc, 149 bytes. Visit every kind-0xe node of every group and notify its three links. */
void notify_group_links_ab0dc(uint32_t target)
{
    ef_addr32 group = g_parser_group_head;
    int16_t group_index = 0;

    while ((int32_t)group_index < (int32_t)g_parser_group_count) {
        ef_addr32 node = EF_U32(group + 8u);
        int16_t i = 0;

        while ((int32_t)i < (int32_t)EF_U16(group + 0xcu)) {
            if (EF_U8(node) == 0x0e) {
                ef_addr32 info = EF_U32(node + 9u);

                guest_fn_ab0b0(target, EF_U32(info + 0x1eu));
                if (EF_U32(info + 0x22u) != 0)
                    guest_fn_ab0b0(target, EF_U32(info + 0x22u));
                if (EF_U32(info + 0x26u) != 0)
                    guest_fn_ab0b0(target, EF_U32(info + 0x26u));
            }
            i++;
            node = EF_U32(node + 1u);
        }
        group_index++;
        group = EF_U32(group);
    }
    guest_fn_ab060(target);
}

/* 0xa9640, 81 bytes. Compare the signed value at 0x418708[index] with value using operator op (1 ==, 2 !=, 3 >, 4 <, 5 >=, 6 <=); returns 1 when it holds, else 0. */
uint32_t compare_variable_a9640(uint32_t index, uint32_t op, int32_t value)
{
    int32_t v = (int32_t)EF_U32(0x00418708u + index * 4u);
    switch ((uint16_t)(op - 1u)) {
    case 0: return v == value;
    case 1: return v != value;
    case 2: return v > value;
    case 3: return v < value;
    case 4: return v >= value;
    case 5: return v <= value;
    default: return 0u;
    }
}

/* Common tail of the three script comparison handlers. */
static void script_branch_taken(ef_addr32 op)
{
    if (EF_U8(op + 0xau) == 1) {
        EF_U32(0x00418e38u + (uint32_t)g_script_return_count * 4u) = g_script_current_instruction;
        g_script_return_count = (uint16_t)((uint16_t)g_script_return_count + 1u);
    }
    g_script_pending_branch = EF_U32(op + 0xdu);
}

/* 0xa8f80, 73 bytes. Branch when the variable equals the operand. */
void script_if_equal_a8f80(ef_addr32 op)
{
    int32_t value = EF_S32(lookup_key_a7ec4(EF_U32(op + 1u) + 9u));
    if (value == EF_S32(op + 6u))
        script_branch_taken(op);
}

/* 0xa8fcc, 71 bytes. Branch when the variable differs. */
void script_if_not_equal_a8fcc(ef_addr32 op)
{
    int32_t value = EF_S32(lookup_key_a7ec4(EF_U32(op + 1u) + 9u));
    if (value != EF_S32(op + 6u))
        script_branch_taken(op);
}

/* 0xa9014, 71 bytes. Branch when the variable is not greater than the operand. */
void script_if_not_greater_a9014(ef_addr32 op)
{
    int32_t value = EF_S32(lookup_key_a7ec4(EF_U32(op + 1u) + 9u));
    if (!(value > EF_S32(op + 6u)))
        script_branch_taken(op);
}

/* 0xa944c, 28 bytes. Decrement word 0x4194ac; dword 0x4191dc = table
 * 0x418e38[signed high word of dword 0x4194aa]. */
void pop_table_entry_4191dc(void)
{
    g_script_return_count = (uint16_t)((uint16_t)g_script_return_count - 1u);
    g_script_current_instruction = EF_U32(0x00418e38u + (uint32_t)(g_script_return_count * 4));
}

/* 0xa9468, 40 bytes. Random 16-bit value times signed SI, divided by 65536
 * rounding toward zero (the SBB sequence). */
int32_t random_scaled(int16_t scale)
{
    int32_t product = (int32_t)((uint32_t)guest_read_selector_word() * (uint32_t)(int32_t)scale);
    return product / 65536;
}

/* 0xa983c, 60 bytes. Apply a set/add/subtract operation to a guest value. */
void apply_operation_a983c(ef_addr32 op)
{
    ef_addr32 target = lookup_key_a7ec4(EF_U32(op) + 9u);

    switch (EF_U8(op + 4u)) {
    case 0:
        EF_U32(target) = EF_U32(op + 5u);
        break;
    case 1:
        EF_U32(target) += EF_U32(op + 5u);
        break;
    case 2:
        EF_U32(target) -= EF_U32(op + 5u);
        break;
    default:
        break;
    }
}
