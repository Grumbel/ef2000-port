/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"
#ifdef EF_DECOMP_NATIVE
#include "ef_native_config.h"
#define g_pool_handle_config EF_S32(0x001264dcu)
#define g_pool_size_config EF_U32(0x001264d8u)
#define g_pool_allocation EF_U32(0x00146e0cu)
#define g_stack_pool_capacity EF_U32(0x00146e14u)
#define g_menu_pool_base EF_U32(0x00146e18u)
#define g_state_pool_base EF_U32(0x00146e1cu)
#define g_pool_initialized EF_U8(0x001631ecu)
#define g_stack_pool_handle_limit EF_S32(0x00146e10u)
#define g_stack_pool_base EF_U32(0x00146e28u)
#define g_stack_pool_handle_table EF_U32(0x0041f370u)
#endif

#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
#pragma aux guest_callptr1_x parm [eax] [edx] modify [eax ecx edx]
#pragma aux guest_callptr2_x parm [eax] [edx] [ebx] modify [eax ecx edx]
#endif

/* 0xb3db0, 150 bytes. EAX size -> EAX mixed address/handle result;
 * six other registers preserved, plain RET. e74e/bc4f consume signed AX. */
uint32_t take_pool_block_b3db0(uint32_t size)
{
    uint32_t remaining = EF_U32(0x00146e20u) - size;
    uint32_t index;
    uint32_t base;
    uint32_t table;
    uint32_t block;
    uint32_t limit;
    uint16_t next;
    uint16_t handle;

    EF_U32(0x00146e20u) = remaining;
    if ((int32_t)remaining < 32)
        guest_callptr2_x(EF_U32(0x00132a74u), 0x0018e760u, size);
    index = EF_U16(0x00146e24u);
    base = EF_U32(0x00146e28u);
    remaining = EF_U32(0x00146e20u);
    table = EF_U32(0x0041f370u);
    block = base + remaining;
    EF_U32(table + index * 4u) = block;
    next = (uint16_t)(EF_U16(0x00146e24u) + 1u);
    limit = EF_U32(0x00146e10u);
    EF_U16(0x00146e24u) = next;
    if ((int32_t)(uint32_t)next >= (int32_t)limit)
        guest_callptr1_x(EF_U32(0x00132a74u), 0x0018e790u);
    fill_bytes_b3fb0(block, 0u, size);
    handle = EF_U16(0x00146e24u);
    handle = (uint16_t)(handle + EF_U16(0x00146e2cu));
    return (block & 0xffff0000u) | (uint32_t)handle;
}

/* 0xb3e48, priority 0x50 in the Watcom initializer table at 0x195ac0.
 * The call to 0xfa360 is a bare RET. The two fixed-size areas precede
 * the downward-growing pool and its array of four-byte handles. */
void init_stack_pool_b3e48(void)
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
    update_ring_b3d74();
}

/* 0xb3f0c, registered by 0xb3e48. Repeated cleanup is harmless. */
void release_stack_pool_b3f0c(void)
{
    if (g_pool_allocation) {
        update_ring_b3d74();
        guest_fn_c3f80(g_pool_allocation);
        g_pool_allocation = 0;
        g_stack_pool_handle_table = 0;
        g_stack_pool_base = 0;
        g_menu_pool_base = 0;
        g_state_pool_base = 0;
    }
}
