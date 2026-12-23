/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Table initialisers. */

/* 0x80d8c, 107 bytes. Take the pool of 200 14-byte records from the arena,
 * load the page TEXT for each and prepare the 256 trail entries. */
void init_smoke_trail_pool(ef_addr32 text)
{
    uint32_t pool = arena_take_e29e8(0xaf0u);
    int32_t i;
    g_placed_pages = pool;
    g_next_placed_page = pool;
    g_oldest_placed_page = pool;
    g_placed_pages_end = pool + 0xaf0u;
    g_placed_pages_empty = 1u;
    for (i = 0; i < 200; i++)
        EF_U16(g_placed_pages + (uint32_t)i * 14u + 0xcu) = (uint16_t)load_page(text);
    init_smoke_trail_entries();
    EF_U32(0x00132adcu) = 0x00080f88u; /* EDX survives the call */
}

/* 0x9cfdc, 110 bytes. Read files through the directory NAME (hooks 0x9cf74
 * and 0x9cfa4), or straight from the archives (0x9cb20 and 0x9cbc4) when
 * NAME is empty. */
void set_resource_directory(ef_addr32 name)
{
    if (name == 0u || EF_U8(name) == 0u) {
        g_resource_size_hook = 0x0009cb20u;
        g_resource_load_hook = 0x0009cbc4u;
        return;
    }
    g_resource_size_hook = 0x0009cf74u;
    g_resource_load_hook = 0x0009cfa4u;
    copy_string_9d749(0x0040d150u, 0x0040d0c0u);
    guest_fn_9ca57(0x0040d150u, 0x0018b1b4u);
    guest_fn_9ca57(0x0040d150u, name);
}
