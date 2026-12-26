/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Triggers, timers and limits checked during a mission. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x3cd9c, 101 bytes. Convert the 11-bit fixed-point cursor and probe the cell under it. */
void probe_cursor_cell_3cd9c(void)
{
    int32_t y = g_mission_start_x / 2048;
    int32_t x = g_mission_start_y / 2048;

    EF_U8(0x001a361eu) = 0;
    if (g_start_landed != 0) {
        int16_t found = (int16_t)read_plane_cell(0, (int32_t)(int16_t)y, (int32_t)(int16_t)x);

        if (found == -1)
            return;
        if ((int16_t)record_type_value_a17e8(found) != 0x32)
            return;
    }
    EF_U16(0x001a35eeu) = 0xffffu;
}

/* 0x3ce30, 61 bytes. Count down the timer at 0x1a35ac, firing 151c4 when it runs out. */
void tick_timer_3ce30(void)
{
    int32_t timer = (int32_t)g_mission_timer;

    if (timer > 0 && timer - (int32_t)g_simulation_tick_step <= 0)
        guest_fn_151c4(EF_LOCALIZED(0x0012fc88u));
    g_mission_timer = g_mission_timer - g_simulation_tick_step;
}

/* 0x3da24, 92 bytes. Are all entries of the table at 0x12b268 satisfied? */
uint8_t all_entries_ready_3da24(void)
{
    uint16_t count = (uint16_t)g_trigger_count;
    uint16_t ready = 0;
    uint16_t i;

    if (count == 0)
        return 0;
    for (i = 0; (int16_t)i < (int16_t)count; i++) {
        if ((record_flag_bit4(EF_S16(0x0012b268u + (uint32_t)i * 0x1au)) & 0xffu) != 0)
            ready++;
    }
    return ready == (uint16_t)g_trigger_count;
}

/* 0x3dbf0, 189 bytes. Report the player's unit as out of the map when its
 * cell lies outside 2..0x18d in either direction. */
void check_player_leaves_map(void)
{
    int32_t id = g_watched_unit;
    int16_t x;
    int16_t y;

    if (id == 0xff)
        return;
    if (lookup_filtered_indexed_object(id) == 0)
        return;
    x = (int16_t)(g_player_x >> 11);
    y = (int16_t)(g_player_y >> 11);
    if (x <= 0x18d && y <= 0x18d && x >= 2 && y >= 2)
        return;
    if (g_time_accelerated != 0)
        g_time_accelerated = 0;
    configure_navigation_record(EF_LOCALIZED(0x00130e15u));
    if (x < 0x18e && y < 0x18e && x >= 1 && y >= 1)
        return;
    EF_U8(0x001a3623u) = 1;
    if (g_network_game != 0) {
        configure_scene_feature(0xff);
        return;
    }
    g_flight_finished = 1;
}

/* 0x3dccc, 56 bytes. Blacken the palette, step the four video pages and set
 * the flight palette (or the alternate one). */
void fade_in_flight_palette(void)
{
    uint32_t i;

    set_black_palette_d65e8();
    for (i = 0; i < 4; i++) {
        guest_fn_dc2c0_x(0, i);
        guest_fn_dc280_x(0, i + 1);
    }
    apply_palette_d663c(g_alternate_palette_active == 0 ? 0x001f74e0u : 0x00425190u);
}

/* 0x3ce70, 149 bytes. Resolve the terrain cell of every 11-byte entry that has none yet. */
void resolve_entry_cells_3ce70(void)
{
    int16_t i;

    for (i = 0; i < (int16_t)g_semaphore_count; i++) {
        ef_addr32 entry = 0x001a57d1u + (uint32_t)((int32_t)i * 11);

        if (EF_U8(entry + 9u) == 0) {
            int32_t cell = (int16_t)find_cell_8b9e8(EF_U8(entry), EF_U8(entry + 1u));

            if (cell == -1)
                cell = (int16_t)read_plane_cell(0, EF_U8(entry), EF_U8(entry + 1u));
            if (cell == -1)
                guest_report_parser_enum_error(0x001837e8u, (uint32_t)((int32_t)i + 1), 0);
            EF_U16(entry + 6u) = (uint16_t)cell;
        }
    }
}

/* 0x3cf08, 137 bytes. Fire due timed events from the 11-byte table at 0x1a57d0. */
void run_timed_events_3cf08(void)
{
    int16_t i;
    for (i = 0; i < (int16_t)g_semaphore_count; ++i) {
        ef_addr32 e = 0x001a57d0u + (uint32_t)(int32_t)i * 11u;
        if (EF_U8(e + 9u) == 0 && g_mission_elapsed_ticks > EF_U32(e + 3u)) {
            if (EF_U8(e + 0xau) != 0)
                EF_U16(0x00159130u) = (uint16_t)(EF_U16(0x00159130u) ^ EF_U8(e));
            else
                run_page_text_9e508(EF_S32(e + 5u) >> 16, EF_U8(e));
            EF_U8(e + 9u) = 1;
        }
    }
}

/* 0x3db9c, 84 bytes. Fire due events from the 9-byte table at 0x1a5a28. */
void run_timed_events_3db9c(void)
{
    int16_t i;
    for (i = 0; i < (int16_t)g_message_count; ++i) {
        ef_addr32 e = 0x001a5a28u + (uint32_t)(int32_t)i * 9u;
        if (EF_U8(e + 8u) == 0 && g_mission_elapsed_ticks >= EF_U32(e)) {
            guest_fn_151c4(EF_U32(e + 4u));
            EF_U8(e + 8u) = (uint8_t)(EF_U8(e + 8u) + 1u);
        }
    }
}
