/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The campaign map moves time forward one minute after the other. A minute
 * is prepared in one frame, then a third of all units is moved in each of
 * the next frames. The table at 0x126620, indexed by g_campaign_step_state,
 * holds the function for the current state (1: prepare, 2: move). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

enum {
    LAST_MINUTE = 59,
    LAST_HOUR = 23,
    CONTROL_SKIP = 3000,
    TICKS_PER_MINUTE = 3000,
    FRAMES_PER_STEP = 3,
    TRACKED_PAIR_SIZE = 5,
    STATE_PREPARE = 1
};
#define SECONDS_PER_STEP 60.0
/* hours, minutes, seconds, ticks */
#define MISSION_CLOCK_WORD(i) (((uint16_t *)g_reference_clock)[i])

static int32_t batch_size(int32_t total)
{
    return total / FRAMES_PER_STEP + 1;
}

static int32_t batch_end(int32_t next, int32_t batch, int32_t total)
{
    return next + batch < total ? next + batch : total;
}

/* 0x42b88, 273 bytes. Set the mission clock to the campaign minute, move
 * the campaign clock on and start over with the first units. */
void prepare_campaign_minute(void)
{
    MISSION_CLOCK_WORD(0) = (uint16_t)g_campaign_hour;
    MISSION_CLOCK_WORD(1) = (uint16_t)g_campaign_minute;
    MISSION_CLOCK_WORD(2) = 0;
    MISSION_CLOCK_WORD(3) = 0;
    g_campaign_minute++;
    if (g_campaign_minute > LAST_MINUTE) {
        g_campaign_minute -= LAST_MINUTE + 1;
        g_campaign_hour++;
        if (g_campaign_hour > LAST_HOUR) {
            g_campaign_hour = 0;
            g_campaign_day++;
        }
    }
    reset_radio_messages();
    store_runtime_control_word(CONTROL_SKIP);
    g_step_next_unit = 0;
    g_step_next_follower = 0;
    g_step_next_table = 0;
    g_step_next_pair = 0;
    g_step_unit_batch = batch_size(g_unit_count);
    g_step_follower_batch = batch_size(g_map_row_count);
    g_step_table_batch = batch_size(g_table_slot_count);
    g_step_pair_batch = batch_size(g_tracked_pair_count);
    g_campaign_step_state++;
    g_runtime_input_byte_c = 0;
}

/* 0x42c9c, 105 bytes. All units have moved: end the minute. */
void finish_campaign_minute(void)
{
    advance_clock_ticks_407c4(ef_guest_address(g_reference_clock), TICKS_PER_MINUTE);
    store_runtime_control_word(0);
    if (g_campaign_minute > LAST_MINUTE) {
        g_campaign_minute = 0;
        g_campaign_hour++;
        if (g_campaign_hour > LAST_HOUR) {
            g_campaign_hour = 0;
            g_campaign_day++;
        }
    }
    g_map_markers_changed = 1;
    g_campaign_step_state = STATE_PREPARE;
}

/* 0x42d08, 387 bytes. Move the next batch of units, followers, tables and
 * tracked pairs. */
void move_campaign_units(void)
{
    int32_t next, end;

    if (g_unit_count > g_step_next_unit) {
        end = batch_end(g_step_next_unit, g_step_unit_batch, g_unit_count);
        for (next = g_step_next_unit; next < end; next++)
            step_grid_cell_2e740((int16_t)next, SECONDS_PER_STEP, 1u);
        g_step_next_unit = next;
    }
    if (g_map_row_count > g_step_next_follower) {
        end = batch_end(g_step_next_follower, g_step_follower_batch, g_map_row_count);
        for (next = g_step_next_follower; next < end; next++)
            update_follower_37eac((int16_t)next, SECONDS_PER_STEP, 1u);
        g_step_next_follower = next;
    }
    if (g_table_slot_count > g_step_next_table) {
        end = batch_end(g_step_next_table, g_step_table_batch, g_table_slot_count);
        for (next = g_step_next_table; next < end; next++)
            update_table_slots_8f4c((uint8_t)next);
        g_step_next_table = next;
    }
    if (g_tracked_pair_count > g_step_next_pair) {
        end = batch_end(g_step_next_pair, g_step_pair_batch, g_tracked_pair_count);
        for (next = g_step_next_pair; next < end; next++)
            update_tracked_pair_759c(EF_S16(g_tracked_pairs + (uint32_t)(next * TRACKED_PAIR_SIZE) + 1u));
        g_step_next_pair = next;
    }
    if (g_unit_count <= g_step_next_unit && g_map_row_count <= g_step_next_follower &&
        g_table_slot_count <= g_step_next_table && g_tracked_pair_count <= g_step_next_pair)
        finish_campaign_minute();
}

/* 0x42e8c, 238 bytes. Show the end of the campaign, "warwon" or "warlost" of
 * campaign.cg, when it is decided; otherwise finish the pending camera move. */
void show_campaign_result(void)
{
    if (g_campaign_goal_one != 0) {
        guest_fn_a4c84_w();
        guest_fn_cbc9b_w(0x00184534u);
        guest_fn_ac7a8_w(0x00184540u);
        return;
    }
    if (g_campaign_goal_two != 0) {
        guest_fn_a4c84_w();
        guest_fn_cbc9b_w(0x00184534u);
        guest_fn_ac7a8_w(0x00184548u);
        return;
    }
    if (g_campaign_step_state == 0)
        return;
    if (g_flightinfo_toggle == 0) {
        guest_callptr0_x(EF_U32(0x00126620u + (uint32_t)g_campaign_step_state * 4u));
        if (g_selected_flight != -1)
            show_flight_info_421c0();
    }
    if ((uint16_t)g_campaign_hour == (uint16_t)g_flight_window_x && (uint16_t)g_campaign_minute == (uint16_t)g_flight_window_y) {
        g_selected_flight = 0xffff;
        guest_fn_aca88_w();
        apply_a4b80_a4db0(0x00184550u);
        apply_a4b80_a4db0(0x001844a4u);
        g_campaign_step_state = 0;
        guest_fn_d290_w();
        return_to_campaign_ba5c();
        guest_fn_a6018_w(0x001843f0u);
        guest_fn_aca94_w();
        guest_fn_a4d90_w(0x00184558u);
    }
}
