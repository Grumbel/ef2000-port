/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The clock and the timed texts. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x78934, 153 bytes. Unless 0x127da8 is set: count the timer 0x1f8d58 down by the step 0x127d92 (clearing it above 0xdc), format the hour-like value (0x12583c + 0x12b054 wrapped into 0..23) and the word at 0x12583e with the format 0x12f4a1, print it at (15, 10, 110) and set 0x127b1a. */
void draw_clock_text_78934(void)
{
    uint8_t buf[0x20];
    int16_t v;
    if (g_linked_session != 0u)
        return;
    g_skip_screen = (uint8_t)(g_skip_screen - EF_U8(0x00127d92u));
    if (g_skip_screen > 0xdcu)
        g_skip_screen = 0u;
    v = (int16_t)(g_mission_hour + g_local_hour_offset);
    while (v > 0x17)
        v = (int16_t)(v - 0x18);
    while (v < 0)
        v = (int16_t)(v + 0x18);
    guest_sprintf_a4342((uint32_t)(uintptr_t)buf, 0x0012f4a1u, (uint32_t)(int32_t)v, (uint32_t)(int32_t)(int16_t)g_mission_minute);
    g_tactical_text_shadow = 1u;
    draw_shadowed_text_48c90(15u, 10u, 0x6eu, (uint32_t)(uintptr_t)buf);
}

/* 0x78a0c, 155 bytes. For each of the 8 slots (0x7a bytes at 0x1f8930, countdown word at +0x78): count it down by the frame step 0x127d92 (clamped to the remaining value), uppercase its name text, mark 0x127b1a and print the name at (15, 10, 0x55 + 10 * slot); a non-positive counter is reset to 0. */
void update_slot_texts_78a0c(void)
{
    uint8_t slot;
    for (slot = 0u; slot < 8u; slot++) {
        uint32_t rec = (uint32_t)slot * 0x7au;
        if ((int16_t)EF_U16(0x001f89a8u + rec) > 0) {
            int32_t c = (int32_t)(int16_t)EF_U16(0x001f89a8u + rec);
            int32_t step = (int32_t)g_simulation_tick_step;
            uint32_t text = 0x001f8930u + rec;
            if (step >= c)
                step = c;
            EF_U16(0x001f89a8u + rec) = (uint16_t)(c - step);
            uppercase_string(text);
            g_tactical_text_shadow = 1u;
            draw_shadowed_text_48c90(15u, 10u, (uint32_t)(int32_t)(int16_t)(0x55u + (uint32_t)slot * 10u), text);
        } else {
            EF_U16(0x001f89a8u + rec) = 0u;
        }
    }
}

/* 0x78e1c, 288 bytes. Draw the mission clock at (10, 0xbe) in colour 15: in mode 1 (byte 0x125846) the time is taken from the record at 0x1379c4 (its two words minus the epoch words 0x12583e/0x125840/0x1379a2, borrowing a minute when the seconds go negative, zero when the result is negative) and formatted as "0 h m" with 0x187b40, otherwise the hour is the word 0x12583c + 0x12b054 wrapped into 0..23 and formatted with the words 0x12583e and 0x125840. With the blink flag 0x1a3647 set the blink counter 0x12aeb4 appends 0x187b50 after its first tick (reset to -10 above 10). */
void draw_mission_clock_78e1c(void)
{
    char buf[0x14];
    uint32_t b = (uint32_t)(uintptr_t)buf;
    if (g_frontend_connection_mode == 1u) {
        uint16_t hour = 0u;
        uint16_t minute = 0u;
        uint32_t rec = g_current_mission;
        if (rec != 0u && ((int16_t)EF_U16(rec) > 0 || (int16_t)EF_U16(rec + 2u) > 0)) {
            hour = (uint16_t)(EF_U16(rec) - (g_mission_minute - (uint16_t)g_campaign_minute));
            minute = (uint16_t)(EF_U16(rec + 2u) - g_mission_second);
            if ((int16_t)minute < 0) {
                minute = (uint16_t)(minute + 0x3cu);
                hour--;
            }
            if ((int16_t)hour < 0) {
                hour = 0u;
                minute = 0u;
            }
        }
        guest_fn_a4342_va(b, 0x00187b40u, 0u, (int32_t)(int16_t)hour, (int32_t)(int16_t)minute);
    } else {
        int16_t h = (int16_t)(g_mission_hour + g_local_hour_offset);
        while (h > 0x17)
            h = (int16_t)(h - 0x18);
        while (h < 0)
            h = (int16_t)(h + 0x18);
        guest_fn_a4342_va(b, 0x00187b40u, (int32_t)h, (int32_t)(int16_t)g_mission_minute, (int32_t)(int16_t)g_mission_second);
    }
    if (g_time_accelerated != 0u) {
        if ((int16_t)EF_U16(0x0012aeb4u) > 10) {
            EF_U16(0x0012aeb4u) = 0xfff6u;
        } else {
            if ((int16_t)EF_U16(0x0012aeb4u) > 0)
                strcat_9ca57(b, 0x00187b50u);
            EF_U16(0x0012aeb4u)++;
        }
    }
    g_tactical_text_shadow = 1u;
    draw_shadowed_text_48c90(15u, 10, 0xbe, b);
}

/* 0x4fdf4, 89 bytes. Add a float of minutes to a minutes/seconds pair, carrying seconds. */
void add_float_time_4fdf4(ef_addr32 minutes, ef_addr32 seconds, float amount)
{
    int32_t whole = (int32_t)amount;
    double frac = (double)amount - (double)(int16_t)whole;
    int32_t add = (int32_t)(frac * (double)60.0f);
    int16_t s = (int16_t)(EF_U16(seconds) + add);

    EF_U16(seconds) = (uint16_t)s;
    if (s > 0x3b) {
        EF_U16(minutes) = (uint16_t)(EF_U16(minutes) + 1);
        EF_U16(seconds) = (uint16_t)(EF_U16(seconds) - 0x3c);
    }
    EF_U16(minutes) = (uint16_t)(EF_U16(minutes) + (uint16_t)whole);
}
