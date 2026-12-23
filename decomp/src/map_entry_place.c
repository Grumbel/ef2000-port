/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_structs/map_entry.h"
#include "ef_mem.h"

/* -200..199 from the low word of half_word_9c960. */
static int32_t random_jitter(void)
{
    return (int32_t)(uint16_t)half_word_9c960() % 400 - 200;
}

/* 0x90ac4, 357 bytes. In play mode (g_flight_world_active) place
 * ID at (X, Z, Y) in the first map entry whose state bits 0 or 1 are
 * set: clear its words, clock and state bits, give it a random jitter,
 * its slot number, the grid marker and score 100, then run the page
 * text, page and entry opens for its kind, step the script store and,
 * in grid mode, send the entry (0x573d0). */
void place_map_entry_90ac4(int16_t id, int32_t x, int32_t z, int32_t y)
{
    int16_t slot;

    if (g_flight_world_active == 0u)
        return;
    for (slot = 0; slot < EF_MAP_ENTRY_COUNT; ++slot) {
        ef_map_entry *e = (ef_map_entry *)ef_guest_memory_ptr(EF_MAP_ENTRY_TABLE + (uint32_t)slot * sizeof(ef_map_entry));

        if ((e->flags & 3u) == 0u)
            continue;
        e->x = x;
        e->z = z;
        e->y = y;
        e->words[0] = 0;
        e->words[1] = 0;
        e->words[2] = 0;
        e->flags &= 0xf8u;
        e->clock = 0u;
        e->jitter[0] = random_jitter();
        e->clock = 0u;
        e->jitter[1] = random_jitter();
        e->index = slot;
        e->id = id;
        e->marker = g_local_player;
        e->score = 100u;
        run_page_text_9e508(e->kind, 0u);
        select_page_9e3f8((uint32_t)(int32_t)e->kind);
        open_entry_cd150(e->kind);
        script_store_step_cd20c(0u);
        if (g_network_game != 0u)
            send_table_entry_573d0(slot, 1u);
        return;
    }
}

/* 0x90a70, 84 bytes. Mark the forty 48-byte entries at 0x211af0 as free and
 * load the page "para1" for each. */
void init_parachutes(void)
{
    int32_t i;
    for (i = 0; i < 0x28; ++i) {
        uint32_t offset = (uint32_t)i * 0x30u;
        EF_U8(offset + 0x00211b14u) = (uint8_t)((EF_U8(offset + 0x00211b14u) | 2u) & 0xfau);
        EF_U16(offset + 0x00211b10u) = (uint16_t)load_page(0x0018ab28u);
        select_page_9e3f8(EF_S32(offset + 0x00211b0eu) >> 16);
    }
}
