/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Allocated blocks filled with zeros. */

#include "ef_abi.h"
#include "ef_globals.h"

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
