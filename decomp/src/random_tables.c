/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The random generator and tables filled from it. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x685ac, 107 bytes. Fill 300 entries of three words with sums of two random values. */
void fill_random_table_685ac(void)
{
    int16_t i;

    for (i = 0; i < 0x12c; i++) {
        uint32_t entry = (uint32_t)((int32_t)i * 6);
        uint32_t a = step_generator_a45b3();
        uint32_t b = step_generator_a45b3();
        uint32_t c;
        uint32_t d;

        EF_U16(0x001a8590u + entry) = (uint16_t)(a + b);
        c = step_generator_a45b3();
        d = step_generator_a45b3();
        EF_U16(0x001a8592u + entry) = (uint16_t)(c + d);
        a = step_generator_a45b3();
        b = step_generator_a45b3();
        EF_U16(0x001a8594u + entry) = (uint16_t)(a + b);
    }
}

/* 0x7aa3c, 132 bytes. Pick two random table values for the current stream slot. */
void pick_random_pair_7aa3c(void)
{
    uint32_t slot = g_scenery_stream_slot;
    uint32_t first;
    uint32_t second;

    EF_U32(0x001f8e08u + slot * 12u) = g_active_plane_aux;
    first = lookup_id_b3f58((int32_t)(int16_t)take_pool_block_b3db0(0x27100u));
    EF_U32(0x001f8e00u + g_scenery_stream_slot * 12u) = first;
    g_active_plane_low = first;
    second = lookup_id_b3f58((int32_t)(int16_t)take_pool_block_b3db0(0x27100u));
    EF_U32(0x001f8e04u + g_scenery_stream_slot * 12u) = second;
    g_active_plane_high = second;
}

/* 0x81868, 62 bytes. Fill 50 word pairs with generator output. */
void fill_random_pairs_81868(void)
{
    int16_t i;

    for (i = 0; i < 0x32; i++) {
        step_generator_a45b3();
        EF_U16(0x001fca10u + (uint32_t)i * 4u) = EF_U16(0x000a45a6u);
        step_generator_a45b3();
        EF_U16(0x001fca12u + (uint32_t)i * 4u) = EF_U16(0x000a45a6u);
    }
}

/* 0x89bf0, 115 bytes. True when a random value modulo the configured period is within the tick budget. */
uint8_t period_elapsed_89bf0(void)
{
    uint8_t result = 0;
    int16_t period = (int16_t)EF_U8(0x001264e6u + (uint32_t)g_combat_skill_level * 5u);

    if (period != 0) {
        int32_t value = (int32_t)(half_word_9c960() & 0xffffu);

        if (!((value % (int32_t)period) > (int32_t)g_simulation_tick_step))
            result = 1;
    }
    return result;
}

/* 0xa45b3, 49 bytes. Step a 32-bit generator held in two words; reseed when it reaches zero. */
uint32_t step_generator_a45b3(void)
{
    uint32_t add = (uint32_t)EF_U16(0x000a45a6u) + (uint32_t)EF_U16(0x000a45a4u);
    uint16_t new_lo = (uint16_t)add;
    uint16_t new_hi = (uint16_t)((uint32_t)EF_U16(0x000a45a4u) + (uint32_t)new_lo + (add >> 16));

    EF_U16(0x000a45a6u) = new_lo;
    EF_U16(0x000a45a4u) = new_hi;
    if ((uint16_t)(new_hi | new_lo) == 0)
        EF_U32(0x000a45a4u) = 0x31415926u;
    return new_lo;
}

/* 0xb0cfc, 245 bytes. Shuffle pass over a word array: for each iteration pick two random positions and swap them with the xor trick. */
/* ORIGINAL BUG: both positions are chosen as n-1 whenever the random index is below n-1 (always), so the xor swap zeroes the last element instead of shuffling. */
void shuffle_words_b0cfc(ef_addr32 array, int16_t n, uint8_t start, int16_t limit)
{
    int32_t i = (int32_t)start + 1;

    while ((int16_t)i < limit) {
        int32_t last = (int32_t)(int16_t)n - 1;
        int32_t span = last - (int32_t)start;
        int32_t a;
        int32_t b;
        ef_addr32 pa;
        ef_addr32 pb;
        uint16_t t;
        uint16_t u;

        a = (int32_t)((uint16_t)step_generator_a45b3() % span) + start;
        if (last > a)
            a = last;
        else
            a = (int32_t)start + (int32_t)((uint16_t)step_generator_a45b3() % span);
        b = (int32_t)((uint16_t)step_generator_a45b3() % span) + start;
        if (last > b)
            b = last;
        else
            b = (int32_t)start + (int32_t)((uint16_t)step_generator_a45b3() % span);
        pa = array + (uint32_t)(int32_t)(int16_t)a * 2u;
        pb = array + (uint32_t)(int32_t)(int16_t)b * 2u;
        t = (uint16_t)(EF_U16(pa) ^ EF_U16(pb));
        EF_U16(pa) = t;
        u = (uint16_t)(EF_U16(pb) ^ t);
        EF_U16(pb) = u;
        EF_U16(pa) = (uint16_t)(EF_U16(pa) ^ u);
        i++;
    }
}

/* 0xf60, 32 bytes. Zero returns 0; otherwise a 15-bit guest random value
 * (low word, via 0x9c960) modulo the signed divisor. */
int32_t random_modulo(int32_t divisor)
{
    if (divisor == 0)
        return 0;
    return (int32_t)(uint16_t)guest_random_word() % divisor;
}

/* 0xa9fc, 69 bytes. Pick the height of a mission against the player (0x28, 0x46, 0x78 or 0xc8) from a random number modulo 4. */
uint32_t random_height_a9fc(void)
{
    switch ((half_word_9c960() & 0xffffu) % 4u) {
    case 0: return 0x28u;
    case 1: return 0x46u;
    case 3: return 0xc8u;
    default: return 0x78u;
    }
}

/* 0xaa6c, 85 bytes. Pick a code (9..14) from a random number modulo 10. */
uint32_t random_code_aa6c(void)
{
    switch ((half_word_9c960() & 0xffffu) % 10u) {
    case 0: case 1: return 0xcu;
    case 2: case 3: return 0xbu;
    case 4: return 0x9u;
    case 5: return 0xdu;
    case 8: case 9: return 0xau;
    default: return 0xeu;
    }
}

/* 0xaaec, 61 bytes. Pick 3, 6 or 9 from a random number modulo 10. */
uint32_t random_step_aaec(void)
{
    switch ((half_word_9c960() & 0xffffu) % 10u) {
    case 0: case 1: case 5: return 3u;
    case 2: case 3: case 8: case 9: return 6u;
    default: return 9u;
    }
}

/* 0x3ce04, 37 bytes. Fill the dword table at 0x1a3150..0x1a3554 (EDX steps
 * 4..0x408) with (0x2fdb result & 0x1ff) - 0x100. */
void fill_random_offsets(void)
{
    uint32_t offset = 0;
    do {
        int32_t value = (int32_t)(random_lcg() & 0x1ffu);
        offset += 4;
        EF_S32(0x001a314cu + offset) = value - 0x100;
    } while (offset != 0x408);
}

/* The five functions below index a dword table with the 16-bit selector word
 * divided by a constant. */
/* 0x77b20, 36 bytes. */
uint32_t random_table_77b20(void) { return EF_U32(0x0012a934u + (uint32_t)(guest_read_selector_word() / 0x666u) * 4u); }
/* 0x77b44, 36 bytes. */
uint32_t random_table_77b44(void) { return EF_U32(0x0012a9d4u + (uint32_t)(guest_read_selector_word() / 0x333u) * 4u); }
/* 0x77b68, 36 bytes. */
uint32_t random_table_77b68(void) { return EF_U32(0x0012ab14u + (uint32_t)(guest_read_selector_word() / 0x1c3u) * 4u); }
/* 0x77b8c, 36 bytes. */
uint32_t random_table_77b8c(void) { return EF_U32(0x0012ad58u + (uint32_t)(guest_read_selector_word() / 0x1745u) * 4u); }
/* 0x77bb0, 36 bytes. */
uint32_t random_table_77bb0(void) { return EF_U32(0x0012ad84u + (uint32_t)(guest_read_selector_word() / 0x3fffu) * 4u); }

/* 0x9c960, 19 bytes. */
uint32_t half_word_9c960(void)
{
    return (step_generator_a45b3() & 0xffffu) >> 1;
}

/* 0xa45a8, 11 bytes. Reseed the generator. */
void reseed_generator_a45a8(void)
{
    EF_U32(0x000a45a4u) = 0x31415926u;
}
