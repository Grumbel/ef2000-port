/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The ring of shapes placed in the world (0x80d8c allocates it). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/placed_page.h"

enum { KEEP_RANGE = 8000 };

static const ef_placed_page *placed_page(ef_addr32 address)
{
    return (const ef_placed_page *)ef_guest_memory_ptr(address);
}

static ef_addr32 next_placed_page(ef_addr32 address)
{
    address += (uint32_t)sizeof(ef_placed_page);
    return address < g_placed_pages_end ? address : g_placed_pages;
}

/* 0x80df8, 58 bytes. Forget the oldest placed page. */
void drop_oldest_placed_page(void)
{
    ef_addr32 next = next_placed_page(g_oldest_placed_page);

    if (next == g_next_placed_page)
        g_placed_pages_empty = 1;
    g_placed_page_count--;
    g_oldest_placed_page = next;
}

static int oldest_page_expired(void)
{
    const ef_placed_page *oldest = placed_page(g_oldest_placed_page);

    if (record_flag_bit4(oldest->page) != 0)
        return 1;
    return (uint16_t)length_squared_dec90(
               (int16_t)((oldest->x >> 8) - (int16_t)g_player_x),
               (int16_t)((oldest->y >> 8) - (int16_t)g_player_height),
               (int16_t)((oldest->z >> 8) - (int16_t)g_player_y)) > KEEP_RANGE;
}

/* 0x80ec4, 195 bytes. Draw every placed page, then forget the oldest ones
 * that are finished or far away. */
void draw_placed_pages(void)
{
    ef_addr32 address = g_oldest_placed_page;

    if (g_placed_pages_empty != 0)
        return;
    do {
        const ef_placed_page *page = placed_page(address);

        (void)render_page_9e0c4((uint32_t)(int32_t)page->page, (uint32_t)page->x << 8,
                                (uint32_t)page->y << 8, (uint32_t)page->z << 8);
        address = next_placed_page(address);
    } while (address != g_next_placed_page);
    while (g_placed_pages_empty == 0 && oldest_page_expired())
        drop_oldest_placed_page();
}
