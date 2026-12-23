/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Random orientations and the counters behind them. */

#include "ef_abi.h"
#include "ef_globals.h"

/* 0xb038c, 92 bytes. Random orientation words at 0x41f32e (mod 3), 0x41f32c (mod 360) and 0x41f32a (mod 46). */
void randomize_orientation_b038c(void)
{
    g_campaign_orientation_kind = (uint16_t)((int32_t)(half_word_9c960() & 0xffffu) % 3);
    g_campaign_orientation_heading = (uint16_t)((int32_t)(half_word_9c960() & 0xffffu) % 0x168);
    g_campaign_orientation_spread = (uint16_t)((int32_t)(half_word_9c960() & 0xffffu) % 0x2e);
}

/* 0xb03e8, 26 bytes. Clear three words 0x13799e, 0x1379a0 and 0x1379a2. */
void clear_words_13799e(void)
{
    g_campaign_day = 0;
    g_campaign_hour = 0;
    g_campaign_minute = 0;
}

/* 0xb0404, 68 bytes. Advance the 16-bit counters at 0x13799c..0x1379a2. */
void advance_counters_b0404(void)
{
    int32_t a = g_campaign_hour;
    int32_t b;
    int32_t next = a < 0x10 ? a + 8 : 0;

    g_campaign_hour = (uint16_t)next;
    b = g_campaign_day;
    if ((uint16_t)next == 0)
        b++;
    g_campaign_day = (uint16_t)b;
    g_campaign_minute = 0;
}

/* 0xb0448, 136 bytes. As 0xb038c but offset by the previous values (high words of the neighbouring dwords). */
void perturb_orientation_b0448(void)
{
    int32_t value;
    g_campaign_orientation_kind = (uint16_t)((int32_t)(half_word_9c960() & 0xffffu) % 3);
    value = (int32_t)(half_word_9c960() & 0xffffu) % 0x2d + g_campaign_orientation_heading;
    g_campaign_orientation_heading = (uint16_t)(value % 0x168);
    value = (int32_t)(half_word_9c960() & 0xffffu) % 10 + g_campaign_orientation_spread;
    g_campaign_orientation_spread = (uint16_t)(value % 0x2d);
}
