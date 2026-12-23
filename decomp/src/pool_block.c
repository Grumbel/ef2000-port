/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"
#ifdef EF_DECOMP_NATIVE
#include "ef_native_config.h"
#endif

#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux guest_callptr1_x parm [eax] [edx] modify [eax ecx edx]
#pragma aux guest_callptr2_x parm [eax] [edx] [ebx] modify [eax ecx edx]
#endif

/* 0xb3db0, 150 bytes. EAX size -> EAX mixed address/handle result;
 * six other registers preserved, plain RET. e74e/bc4f consume signed AX. */
uint32_t take_pool_block_b3db0(uint32_t size)
{
    uint32_t remaining = g_stack_pool_remaining - size;
    uint32_t index;
    uint32_t base;
    uint32_t table;
    uint32_t block;
    uint32_t limit;
    uint16_t next;
    uint16_t handle;

    g_stack_pool_remaining = remaining;
    if ((int32_t)remaining < 32)
        guest_callptr2_x(g_gui_error_hook, 0x0018e760u, size);
    index = g_stack_pool_handle_count;
    base = g_stack_pool_base;
    remaining = g_stack_pool_remaining;
    table = g_stack_pool_handle_table;
    block = base + remaining;
    EF_U32(table + index * 4u) = block;
    next = (uint16_t)(g_stack_pool_handle_count + 1u);
    limit = (uint32_t)g_stack_pool_handle_limit;
    g_stack_pool_handle_count = next;
    if ((int32_t)(uint32_t)next >= (int32_t)limit)
        guest_callptr1_x(g_gui_error_hook, 0x0018e790u);
    fill_bytes_b3fb0(block, 0u, size);
    handle = g_stack_pool_handle_count;
    handle = (uint16_t)(handle + g_stack_pool_handle_bias);
    return (block & 0xffff0000u) | (uint32_t)handle;
}

/* 0xb3e48, priority 0x50 in the Watcom initializer table at 0x195ac0.
 * The call to 0xfa360 is a bare RET. The two fixed-size areas precede
 * the downward-growing pool and its array of four-byte handles. */
void init_stack_pool(void)
{
    uint32_t total;
    g_pool_initialized = 1u;
    g_stack_pool_handle_limit = g_pool_handle_config;
    if (g_stack_pool_handle_limit < 0 || g_stack_pool_handle_limit > 0x7fbc)
        guest_callptr1_x(g_gui_error_hook, 0x0018e7a0u);
    g_stack_pool_capacity = g_pool_size_config;
    if ((int32_t)g_stack_pool_capacity <= 0)
        guest_callptr1_x(g_gui_error_hook, 0x0018e7ccu);

    total = 0x14000u + g_stack_pool_capacity + 4u * (uint32_t)g_stack_pool_handle_limit;
    g_pool_allocation = guest_fn_c3f70(total);
    if (!g_pool_allocation)
        guest_callptr2_x(g_gui_error_hook, 0x0018e7e8u, total);
    g_menu_pool_base = g_pool_allocation;
    g_state_pool_base = g_menu_pool_base + 0x10000u;
    g_stack_pool_base = g_state_pool_base + 0x4000u;
    g_stack_pool_handle_table = g_stack_pool_base + g_stack_pool_capacity;
    push_handler_9c3cf(0x000b3f0cu);
    empty_stack_pool();
}

/* 0xb3f0c, registered by 0xb3e48. Repeated cleanup is harmless. */
void release_stack_pool_b3f0c(void)
{
    if (g_pool_allocation) {
        empty_stack_pool();
        guest_fn_c3f80(g_pool_allocation);
        g_pool_allocation = 0;
        g_stack_pool_handle_table = 0;
        g_stack_pool_base = 0;
        g_menu_pool_base = 0;
        g_state_pool_base = 0;
    }
}

/* 0xb3d60, 6 bytes. Free bytes of the stack pool. */
uint32_t get_stack_pool_remaining(void)
{
    return g_stack_pool_remaining;
}

/* 0xb3f48, 6 bytes. */
uint32_t get_menu_pool_base(void)
{
    return g_menu_pool_base;
}

/* 0xb3f50, 6 bytes. */
uint32_t get_state_pool_base(void)
{
    return g_state_pool_base;
}

/* 0xb3f58, 74 bytes. Look up a 1-based id in the table at [0x41f370] or abort. */
uint32_t lookup_id_b3f58(int16_t id)
{
    uint32_t index = ((uint32_t)(int32_t)id - 1u) & 0xffffu;

    index -= EF_U32(0x00146e2cu);
    if (index < g_stack_pool_handle_count)
        return EF_U32(g_stack_pool_handle_table + index * 4u);
    guest_report_parser_enum_error(0x0018e814u, (uint32_t)(int32_t)id, EF_U32(0x00146e08u));
    return 0;
}

/* 0xb3d68, 9 bytes. */
uint32_t read_counter_b3d68(void)
{
    return g_stack_pool_handle_count;
}

/* 0xb3d74, 57 bytes. Give the stack pool its whole size and all handles
 * back; handle numbers go on from the last ones, or from 0x101 near the end. */
void empty_stack_pool(void)
{
    uint32_t count = EF_U32(0x00146e2cu);
    uint32_t size = (uint32_t)g_stack_pool_handle_limit;

    g_stack_pool_remaining = g_stack_pool_capacity;
    count += size;
    g_stack_pool_handle_count = 0;
    if ((int32_t)(size + count) > 0xfffa)
        count = 0x101;
    EF_U32(0x00146e2cu) = count;
}
