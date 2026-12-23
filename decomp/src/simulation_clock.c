/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_guest_memory.h"
#include "ef_structs/clock.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Shared returns need no separate C boundary: restore the entry's preserved
 * registers through its ABI, then return normally.
 * 0x407c4, 94 bytes including the shared return at 0x40770.
 * EAX is preserved; only EDX is scratch. Every field update wraps at 16 bits.
 * ORIGINAL BUG: ticks carry only above 50, leaving an exact 50 unnormalized.
 * Other fields are normalized only when the preceding field carries. */
ef_addr32 advance_clock_ticks_407c4(ef_addr32 clock, int32_t delta)
{
    ef_clock *time = (ef_clock *)ef_guest_memory_ptr(clock);
    time->ticks = (uint16_t)(time->ticks + (uint16_t)delta);
    while ((int16_t)time->ticks > 50) {
        time->seconds = (uint16_t)(time->seconds + 1u);
        time->ticks = (uint16_t)(time->ticks - 50u);
        while ((int16_t)time->seconds > 59) {
            time->seconds = (uint16_t)(time->seconds - 60u);
            time->minutes = (uint16_t)(time->minutes + 1u);
            while ((int16_t)time->minutes > 59) {
                time->minutes = (uint16_t)(time->minutes - 60u);
                time->hours = (uint16_t)(time->hours + 1u);
                while ((int16_t)time->hours > 23)
                    time->hours = (uint16_t)(time->hours - 24u);
            }
        }
    }
    return clock;
}

/* 0x40870, 77 bytes. Rate between two clock readings and a distance, minus a divided distance. */
double clock_rate_difference_40870(uint32_t a, ef_addr32 b, uint32_t c, double divisor)
{
    double base = (double)clock_words_to_seconds(0x0012583cu);
    double later = (double)clock_words_to_seconds(a);
    double x = later - base;

    return x - distance_2d_b415c(b, c) / divisor;
}

static uint16_t read_word(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

/* 0x40774, 0x36 bytes. The three words are signed. The Watcom arithmetic
 * computes a*3600+b*60+c, wrapping at 32 bits rather than saturating. */
int32_t clock_words_to_seconds(ef_addr32 clock)
{
    const uint8_t *p = (const uint8_t *)ef_guest_memory_ptr(clock);
    uint32_t a = (uint32_t)(int32_t)(int16_t)read_word(p);
    uint32_t b = (uint32_t)(int32_t)(int16_t)read_word(p + 2);
    uint32_t c = (uint32_t)(int32_t)(int16_t)read_word(p + 4);
    return (int32_t)(a * 3600u + b * 60u + c);
}

/* 0x40820, 0x4e bytes. The clock and argument are three signed little-endian
 * words. The original compares the most significant word first and writes
 * only AL, leaving the higher 24 EAX bits intact. */
uint8_t reference_clock_reaches(ef_addr32 guest_clock)
{
    const uint8_t *value = (const uint8_t *)ef_guest_memory_ptr(guest_clock);
    unsigned i;
    for (i = 0; i < 3; ++i) {
        int16_t left = (int16_t)((uint16_t)g_reference_clock[2 * i] |
                                 ((uint16_t)g_reference_clock[2 * i + 1] << 8));
        int16_t right = (int16_t)((uint16_t)value[2 * i] |
                                  ((uint16_t)value[2 * i + 1] << 8));
        if (left > right) { return 1; }
        if (left < right) { return 0; }
    }
    return 1;
}
