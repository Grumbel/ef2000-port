/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The table of the players in a network game. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x540d0, 64 bytes. Restart the tracked pair and map row cursors and load
 * the page "ejected" once. */
void reset_tracked_pairs(void)
{
    uint16_t cached = EF_U16(0x001a5c1eu);

    g_tracked_pair_cursor = 0;
    EF_U8(0x001a5c20u) = 0;
    g_map_row_refresh_index = 0;
    g_tracked_pair_refresh_index = 0;
    if (cached == 0)
        EF_U16(0x001a5c1eu) = (uint16_t)load_page(0x00185b9cu);
}

/* 0x54210, 98 bytes. Cycle a frame counter every other tick and pass the frame to 0x8f4c. */
void cycle_frame_54210(void)
{
    uint8_t frame;

    if ((uint16_t)g_table_slot_count == 0)
        return;
    EF_U8(0x00127da1u) = (uint8_t)(EF_U8(0x00127da1u) + EF_U8(0x00127d92u));
    if (EF_U8(0x00127da1u) <= 1)
        return;
    EF_U8(0x00127da1u) = (uint8_t)(EF_U8(0x00127da1u) - 1u);
    frame = (uint8_t)(EF_U8(0x001a5c20u) + 1u);
    EF_U8(0x001a5c20u) = frame;
    if (!((int16_t)frame < g_table_slot_count))
        EF_U8(0x001a5c20u) = 0;
    update_table_slots_8f4c(EF_U8(0x001a5c20u));
}

/* 0x54410, 174 bytes. Give every unit its owner at the start: on the host
 * the player's unit belongs to the host and the others to nobody (0xff), on
 * a client all to player 0. Clear the owners of the flights and the owner
 * counters. */
void reset_unit_owners(void)
{
    int16_t i;
    int16_t owner_count;

    for (i = 0; i < 0x898; i++) {
        ef_addr32 unit = lookup_filtered_indexed_object((int32_t)i);

        if (unit == 0)
            continue;
        if (g_local_player == 0) {
            if (EF_U16(unit + 0x16u) == (uint16_t)g_watched_unit)
                EF_U16(unit + 0x18u) = g_local_player;
            else
                EF_U16(unit + 0x18u) = 0xff;
        } else {
            EF_U16(unit + 0x18u) = 0;
        }
    }
    owner_count = g_unit_count;
    if (owner_count > 0) {
        int16_t j = 0;

        do {
            EF_FLIGHT_GROUP(j)->owner = 0;
            j++;
        } while (j < g_unit_count);
    }
    for (i = 0; i < 8; i++) {
        EF_U16(0x001a6388u + (uint32_t)i * 2u) = 0;
        EF_U16(0x001a6378u + (uint32_t)i * 2u) = 0;
    }
}

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* 0x544f8, 170 bytes. Copy six owner words into each 0x1b-byte entry of the table at 0x1a5c2e. */
void refresh_owner_entries_544f8(void)
{
    uint8_t i;

    if (g_network_player_count == 0)
        return;
    for (i = 0; i < g_network_player_count; i++) {
        ef_addr32 entry = 0x001a5c2eu + (uint32_t)i * 0x1bu;
        ef_addr32 unit = lookup_filtered_indexed_object((int16_t)EF_U16(entry + 2u));

        if (unit != 0) {
            ef_flight_group *owner = EF_FLIGHT_GROUP(EF_S16(unit + 0x28u));

            EF_F64(entry + 5u) = owner->position[0];
            EF_F64(entry + 0xdu) = owner->position[1];
            EF_F64(entry + 0x15u) = owner->position[2];
        }
    }
}

/* 0x58028, 107 bytes. Rebuild the bit mask of the slots 1..count-1. */
void rebuild_slot_mask_58028(void)
{
    int16_t count;
    int16_t i;
    uint32_t mask = 0;

    EF_U8(0x00135799u) = 0;
    clear_scene_word_latches();
    clear_score_counters();
    count = g_dialog_active_index_count;
    for (i = 1; i < count; i++)
        mask |= 1u << (uint8_t)i;
    g_scoreboard_cooldown = 0;
    g_scoreboard_timer = 0;
    g_dialog_active_index_count = (uint16_t)count;
    g_player_slot_mask = (uint16_t)mask;
}

/* 0x544c0, 0x35 bytes. AH is an 8-bit counter; AL scans byte indices. */
void count_external_grid_markers(void)
{
    uint8_t total = 0;
    uint8_t i;
    for (i = 0; i < g_network_player_count; ++i) {
        if (g_grid_external_probes[i].unknown_04 != 0) { ++total; }
    }
    g_network_players_ready = total;
}
