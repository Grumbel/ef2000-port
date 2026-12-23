/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Allocated blocks filled with zeros. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xe744, 31 bytes. Allocate-and-clear: allocate count bytes via b3db0/b3f58 and zero them. */
ef_addr32 alloc_cleared_e744(uint32_t count)
{
    ef_addr32 block = lookup_id_b3f58((int16_t)take_pool_block_b3db0(count));

    guest_fn_b3fb0(block, 0, count);
    return block;
}

/* 0x984f0, 25 bytes. Allocate size bytes and clear them. */
ef_addr32 alloc_zeroed_984f0(uint32_t size)
{
    ef_addr32 block = arena_take_e29e8(size);

    guest_fn_b3fb0(block, 0, size);
    return block;
}

/* 0x9850c, 63 bytes. The object allocator installed by 0x98558: take SIZE
 * zeroed bytes from the top of the fixed pool at 0x214580, whose remaining
 * size is kept in 0x408580; running out is fatal (message 0x18ad24). */
ef_addr32 pool_alloc_zeroed_9850c(uint32_t size)
{
    ef_addr32 block;

    g_pool_bytes_free -= size;
    if ((int32_t)g_pool_bytes_free < 0)
        guest_callptr1_x(g_gui_error_hook, 0x0018ad24u);
    block = 0x00214580u + g_pool_bytes_free;
    guest_fn_b3fb0(block, 0, size);
    return block;
}

/* 0x9d060, 37 bytes. Allocate a block or abort with the requested size. */
ef_addr32 alloc_or_abort_9d060(uint32_t size)
{
    ef_addr32 block = guest_fn_c3f70(size);

    if (block == 0)
        guest_fatal_arg(0x0018b1b8u, size);
    return block;
}

/* 0xab840, 111 bytes. Bump-allocate a zeroed block from the arena; 0 when it does not fit. */
uint32_t alloc_zeroed_ab840(uint32_t size)
{
    uint32_t top = g_ui_pool_cursor;
    uint32_t base;

    if (size == 0) {
        base = top;
    } else if (top + size > g_ui_pool_end) {
        base = 0;
    } else {
        guest_fn_b3fb0(top, 0, size);
        top = g_ui_pool_cursor + size;
        if (top - g_ui_pool_base > EF_U32(0x00137278u))
            EF_U32(0x00137278u) = top - g_ui_pool_base;
        base = top - size;
    }
    g_ui_pool_cursor = top;
    return base;
}

/* 0xcc744, 34 bytes. Allocate a block for a non-null request, aborting on failure. */
uint32_t alloc_checked_cc744(uint32_t size)
{
    uint32_t block;

    if (size == 0)
        return size;
    block = tail_jump_c3f78(size);
    if (block == 0)
        ui_report_missing_record(0x0018f41cu);
    return block;
}

/* 0xea100, 46 bytes. Allocate and zero a block, aborting on failure. */
uint32_t alloc_zeroed_checked_ea100(uint32_t size)
{
    uint32_t block = guest_fn_c3f70(size);

    if (block == 0)
        guest_fatal_arg(0x001914dcu, size);
    guest_fn_b3fb0(block, 0, size);
    return block;
}

/* 0xeb4a0, 30 bytes. Allocate a block or abort. */
uint32_t alloc_block_checked_eb4a0(uint32_t size)
{
    uint32_t block = guest_fn_c3f70(size);

    if (block == 0)
        ui_report_missing_record(0x001915e4u);
    return block;
}

/* 0x9854c, 11 bytes. Install the 0x984f0 handler. */
void set_handler_9854c(void)
{
    g_allocation_callback = 0x000984f0u;
}

/* 0x98558, 27 bytes. Install allocator entry 0x9850c at 0x12dd9c and
 * pool top 0x1f4000 at 0x408580. */
void install_allocator_hooks(void)
{
    g_allocation_callback = 0x0009850cu;
    g_pool_bytes_free = 0x001f4000u;
}

/* 0xa3b48, 25 bytes. 0xdeb87(0x136dd8, 0xffffffff, 8). */
void fill_block_a3b48(void)
{
    guest_fn_deb87(0x00136dd8u, 0xffffffffu, 8);
}
