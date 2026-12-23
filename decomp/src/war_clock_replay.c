/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Catching up with the campaign clock. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Original 0xc630 (311 bytes). Fast-forward the simulation by the minutes
 * elapsed since the stored clock: for every elapsed step run the three
 * per-table update loops, then rebuild the derived state. */
void replay_elapsed_steps_c630(void)
{
    int32_t steps, step;
    int16_t i, count;
    int32_t secs;

    secs = clock_words_to_seconds(ef_guest_address(g_reference_clock));
    steps = (int32_t)g_campaign_start_minutes - secs / 60;
    if (steps > 0) {
        store_runtime_control_word(0x0bb8u);
        for (step = 0; (int16_t)step < steps; step++) {
            i = 0;
            if (g_unit_count > 0) {
                do {
                    step_grid_cell_2e740((int32_t)i, 60.0, 1u);
                    i++;
                    if (i == 0xff) i++;
                } while (i < g_unit_count);
            }
            i = 0;
            if (g_map_row_count > 0) {
                do {
                    update_follower_37eac((int16_t)i, 60.0, 1u);
                    i++;
                    if (i == 0xff) i++;
                } while (i < g_map_row_count);
            }
            i = 0;
            if (g_table_slot_count > 0) {
                do {
                    update_table_slots_8f4c((uint32_t)(uint8_t)i);
                    count = g_table_slot_count;
                    i++;
                } while (i < count);
            }
            i = 0;
            while (i < (int32_t)g_tracked_pair_count) {
                int32_t off = (int32_t)i * 5;
                int32_t v = (int16_t)EF_U16(g_tracked_pairs + (uint32_t)off + 1u);
                i++;
                update_tracked_pair_759c(v);
            }
            advance_clock_ticks_407c4(ef_guest_address(g_reference_clock), 0x0bb8);
        }
        store_runtime_control_word(0u);
    }
    guest_fn_d290_w();
    clear_word_tables_92f0();
    guest_fn_d68c_x();
}
