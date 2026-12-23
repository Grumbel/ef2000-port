/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0x9a624, 213 bytes. Count every combat result of the player's side as a
 * ground kill, an air kill or an event and add up the totals. */
void count_combat_results(void)
{
    uint32_t index = 0u;
    ef_addr32 rec;
    uint32_t classification;
    uint16_t kind;
    uint16_t total;
    uint16_t term;

    while ((int32_t)(int16_t)index < (int32_t)g_combat_result_count) {
        rec = g_combat_results
            + (uint32_t)(int32_t)(int16_t)index * 54u;
        if ((EF_S32(rec + 10u) >> 16) == 1) {
            classification = classify_target_flags_9a6fc(rec);
            kind = EF_U16(rec + 16u);
            if (kind == 0u)
                count_ground_kill_9a8b4(rec, (uint32_t)(int32_t)(int16_t)classification);
            else if (kind == 1u || kind == 2u)
                count_air_kill_9a998(rec);
            else if (kind == 3u)
                count_event_9aa78((int16_t)classification);
        }
        index++;
    }
    for (index = 0u; index < 4u; index++) {
        total = g_event_totals[0];
        term = EF_U16(0x0040d00eu + index * 2u);
        g_event_totals[0] = (uint16_t)(total + term);
        total = g_event_totals[1];
        term = EF_U16(0x0040d016u + index * 2u);
        g_event_totals[1] = (uint16_t)(total + term);
        total = g_event_totals[2];
        term = EF_U16(0x0040d01eu + index * 2u);
        g_event_totals[2] = (uint16_t)(total + term);
    }
    uncount_side_tallies_9b780();
    guest_fn_9b8a0();
}

#ifdef EF_DECOMP_NATIVE
#define g_event_tally_rows (*(uint16_t (*)[3][4])ef_guest_memory_ptr(0x0040d00eu))
#define g_dead_object_tally_dialog ((const char *)ef_guest_memory_ptr(0x0018b0e4u))
#else
extern uint16_t g_event_tally_rows[3][4];
extern const char g_dead_object_tally_dialog[11];
#endif

/* 0x98bec. Refresh the dead-object tallies displayed by the dialog. */
uint32_t open_directplay_settings_98bec(void)
{
    char value[8];
    char widget_name[4];
    ef_addr32 value_buffer = ef_guest_address(value);
    ef_addr32 widget_buffer = ef_guest_address(widget_name);
    ef_addr32 root;
    uint32_t row, category;

    clear_dead_object_tallies();
    count_combat_results();
    root = find_named_or_abort_a46cc(ef_guest_address(g_dead_object_tally_dialog));
    for (row = 0u; row < 4u; ++row) {
        for (category = 0u; category < 3u; ++category) {
            ef_addr32 widget;

            signed_to_digits_cbd0f((int16_t)g_event_tally_rows[category][row],
                                   value_buffer, 10u);
            signed_to_digits_cbd0f((int32_t)(category * 4u + row + 1u),
                                   widget_buffer, 10u);
            widget = find_widget_checked_a78bc(root, widget_buffer);
            show_widget_a7588(widget, value_buffer);
        }
    }
    return row;
}
