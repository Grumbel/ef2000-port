/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The memory arena. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xe29a0, 72 bytes. Allocate the arena on first use, register its release hook, then reset it. */
void init_arena_e29a0(void)
{
    if (g_arena_base == 0) {
        g_arena_size = EF_U32(0x001264d4u);
        g_arena_base = guest_fn_c3f70(EF_U32(0x001264d4u));
        if (g_arena_base == 0)
            guest_fatal_arg(0x00190880u, g_arena_size);
        guest_fn_9c3cf(0xe2a50u);
    }
    guest_fn_e2a1c();
}

/* 0xe29e8, 50 bytes. Take bytes from the arena without a header; abort when it runs out. */
uint32_t arena_take_e29e8(uint32_t bytes)
{
    int32_t left = (int32_t)(g_arena_free_bytes - bytes);

    g_arena_free_bytes = (uint32_t)left;
    if (left >= 0)
        return g_arena_cursor + (uint32_t)left;
    guest_report_parser_enum_error(0x001908a4u, bytes + (uint32_t)left, bytes);
    return 0;
}

/* 0xe2a94, 94 bytes. Allocate a block with a 4-byte size header from the arena. */
uint32_t arena_alloc_e2a94(uint32_t bytes)
{
    uint32_t total = bytes + 4u;
    int32_t left = (int32_t)(g_arena_free_bytes - total);
    uint32_t block;

    g_arena_free_bytes = (uint32_t)left;
    if (left < 0)
        guest_fatal_arg(0x001908bcu, total);
    block = g_arena_cursor;
    EF_U32(block) = total;
    g_arena_cursor = block + total;
    g_arena_live_bytes = g_arena_live_bytes + total;
    g_arena_taken_bytes = g_arena_taken_bytes + total;
    return block + 4u;
}

/* 0xe2af4, 95 bytes. Free a block of the arena; the arena resets when the last block is freed. */
void arena_free_e2af4(uint32_t block)
{
    uint32_t total;
    uint32_t live;

    if (g_arena_live_bytes == 0)
        ui_report_missing_record(0x001908ccu);
    total = EF_U32(block - 4u);
    live = g_arena_live_bytes - total;
    g_arena_live_bytes = live;
    if (live == 0) {
        uint32_t used = g_arena_taken_bytes;

        g_arena_taken_bytes = 0;
        g_arena_free_bytes = g_arena_free_bytes + used;
        g_arena_cursor = g_arena_cursor - used;
    }
}

/* 0xe2b54, 6 bytes. Free bytes of the arena. */
uint32_t arena_free_bytes(void)
{
    return g_arena_free_bytes;
}
