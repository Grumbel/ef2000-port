/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Messages of the radio menu and their timers. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x45ba0, 91 bytes. Reset the 10-entry id table and the four 0x190-byte pages. */
void clear_radio_history(void)
{
    uint32_t offset;
    uint32_t page;

    for (offset = 0x14; offset != 0xc8; offset += 0x14u) {
        EF_U16(0x0012667cu + offset) = 0xff;
        EF_U16(0x0012667eu + offset) = 0xff;
    }
    EF_U16(0x0012667cu + 0xc8u) = 0xff;
    EF_U16(0x0012667eu + 0xc8u) = 0xff;
    for (page = 0; page < 4; page++) {
        uint32_t end = 0x118u + page * 0x190u;

        for (offset = page * 0x190u + 2u; ; offset += 2u) {
            EF_U16(0x001a4baeu + offset) = 0;
            if (offset == end)
                break;
        }
    }
    g_unit_event_cooldown_active = 0;
}

/* 0x46038, 56 bytes. Clear the radio history, the message on screen and the
 * radio menu. */
void reset_radio_messages(void)
{
    clear_radio_history();
    g_roster_draw_cooldown = 0;
    g_message_timer = 0;
    g_radio_menu_ticks = 0;
    close_radio_menu();
    g_message_visible = 0;
}

/* 0x46070, 183 bytes. Shift the nine 20-byte history records down and reset the newest slots. */
void shift_history_46070(void)
{
    uint32_t i;

    for (i = 0; i < 9; i++) {
        uint32_t dest = i * 0x14u;
        uint32_t source = (i + 1u) * 0x14u;

        EF_U16(dest + 0x00126690u) = EF_U16(source + 0x00126690u);
        EF_U16(dest + 0x00126692u) = EF_U16(source + 0x00126692u);
        EF_U32(dest + 0x00126698u) = EF_U32(source + 0x00126698u);
        EF_U32(dest + 0x0012669cu) = EF_U32(source + 0x0012669cu);
        EF_U32(dest + 0x001266a0u) = EF_U32(source + 0x001266a0u);
        EF_U32(dest + 0x00126694u) = EF_U32(source + 0x00126694u);
    }
    EF_U16(0x00126744u) = 0xff;
    EF_U16(0x00126746u) = 0xff;
    EF_U32(0x00126748u) = 0xffffffffu;
    EF_U32(0x0012674cu) = 0;
    EF_U32(0x00126750u) = 0;
    EF_U32(0x00126754u) = 0;
    if (EF_S16(0x00126690u) != 0xff)
        g_message_timer = 0x6e;
}

/* 0x46128, 64 bytes. Retire the entries of the 9-slot table that belong to object. */
void retire_entries_46128(ef_addr32 object)
{
    uint32_t offset;

    if (object == 0)
        return;
    for (offset = 0; offset != 0xb4; offset += 0x14u) {
        if (EF_U16(0x00126692u + offset) == EF_U16(object + 0x16u)) {
            EF_U16(0x00126692u + offset) = 0xff;
            EF_U16(0x00126690u + offset) = 0x85;
        }
    }
}

/* 0x47f48, 83 bytes. Decrease the countdown word, by a third of the frame time when flagged. */
void tick_countdown_47f48(void)
{
    uint16_t elapsed = g_simulation_tick_step;
    if (g_time_accelerated)
        elapsed /= 3;
    g_radio_menu_ticks = (int16_t)(g_radio_menu_ticks - elapsed);
    if (g_radio_menu_ticks < 0)
        close_radio_menu();
}

/* 0x47fbc, 97 bytes. Decrease the second countdown word unless device 0xb is in state 4. */
void tick_countdown_47fbc(void)
{
    if ((sample_channel_is_playing(0x0b) & 0xffu) != 0)
        return;
    if (g_time_accelerated == 0)
        g_message_timer = (uint16_t)(g_message_timer - g_simulation_tick_step);
    else
        g_message_timer = (uint16_t)(g_message_timer - (uint16_t)((int32_t)g_simulation_tick_step / 3));
    if ((int16_t)g_message_timer < 0)
        sync_scene_marker();
}

/* 0x48020, 68 bytes. Advance the tick counter at 0x126658 by the frame time (a third in slow mode). */
void advance_ticks_48020(void)
{
    uint16_t ticks = g_message_timer;

    if (g_time_accelerated == 0)
        ticks = (uint16_t)(ticks + g_simulation_tick_step);
    else
        ticks = (uint16_t)((int16_t)ticks + (int32_t)(g_simulation_tick_step / 3u));
    g_message_timer = ticks;
}

/* 0x48064, 179 bytes. Advance the countdowns and age the four 140-entry timer tables. */
void update_timers_48064(void)
{
    uint16_t frame = g_simulation_tick_step;
    uint16_t changed = 0;
    int16_t table;

    if (g_radio_menu_open)
        tick_countdown_47f48();
    if (g_message_visible != 0)
        tick_countdown_47fbc();
    frame = g_simulation_tick_step;
    if (g_unit_event_cooldown_active != 0) {
        for (table = 1; table < 4; table++) {
            int16_t i;

            for (i = 0; i < 0x8c; i++) {
                ef_addr32 cell = (ef_addr32)((int32_t)i * 2 + (int32_t)table * 0x190);

                if ((int16_t)EF_U16(cell + 0x001a4bb0u) > 0) {
                    int32_t step = (int16_t)EF_U16(cell + 0x001a4bb0u);

                    if (step > (int32_t)frame)
                        step = (int32_t)frame;
                    EF_U16(cell + 0x001a4bb0u) = (uint16_t)((int16_t)EF_U16(cell + 0x001a4bb0u) - step);
                    changed = 1;
                }
            }
        }
    }
    g_unit_event_cooldown_active = changed != 0;
    g_simulation_tick_step = frame;
}

/* 0x48ae8, 140 bytes. Classify an entry: 0/1 for ordinary, 2 for kind 2, logs unknown kinds. */
uint32_t classify_entry_48ae8(int16_t unit_id, int16_t entry)
{
    uint8_t kind = EF_U8(0x00126a62u + (uint32_t)((int32_t)entry * 7));
    ef_addr32 unit;
    ef_flight_group *record;

    if (kind == 2)
        return 2;
    if (kind != 0) {
        guest_fn_cd12e(0x00184730u, kind, (uint32_t)(int32_t)entry);
        return 0;
    }
    unit = lookup_filtered_indexed_object((int32_t)unit_id);
    if (unit == 0)
        return 0;
    record = EF_FLIGHT_GROUP(EF_UNIT(unit)->flight);
    if (EF_FLIGHT_MEMBER_IS(record, 0, unit_id))
        return 0;
    return 1;
}

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* 0x45b60, 50 bytes. Double value of an object, reporting an error when its check fails. */
double object_double_value_45b60(ef_addr32 object)
{
    if (guest_callptr_eax_ret_x(EF_U32(0x00126650u), (uint32_t)object) == 0)
        guest_report_parser_enum_error(0x00184654u, EF_U32(0x00126634u + EF_U32(object) * 4u), EF_U32(object + 4u));
    return EF_F64(object + 0x18u);
}
