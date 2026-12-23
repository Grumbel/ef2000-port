/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Motion of the 40 practice-target entries (0x30 bytes at 0x211af0). */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define TARGET_COUNT 0x28
#define TARGET_BASE 0x00211af0u
#define TARGET_SIZE 0x30u

#define SWING_LIMIT 0x76c
#define SWING_SPAN 0x8fc

#define T32(i, off) EF_S32(TARGET_BASE + (uint32_t)((int32_t)(i) * TARGET_SIZE) + (off))
#define T16(i, off) EF_U16(TARGET_BASE + (uint32_t)((int32_t)(i) * TARGET_SIZE) + (off))
#define T8(i, off) EF_U8(TARGET_BASE + (uint32_t)((int32_t)(i) * TARGET_SIZE) + (off))

/* 0x90c6c, 739 bytes. In play mode (byte 0x125847), move every live
 * target (flags +0x24 bits 0 and 1 clear) of the current group (word
 * +0x18 = byte 0x1a666b) by its velocity (+0x26, +0x12, +0x2a per 50
 * frame ticks), turn heading +0xe and swing the bank word +0x10 towards
 * +-0x76c (+0x12 is the climb rate that picks the side; reaching an end
 * flips it). The fuse word +0x22 counts down: on expiry the target starts
 * climbing (0x276) and page 3 of its record (+0x20) runs, and armed targets
 * gain climb (0x90c2c). A target below the ground cell height is put on it
 * and marked hit (flag bit 0), with page 4, or the record entry, a store
 * step and page 5 once the cursor word reaches 100. In network play the
 * entry is sent (0x573d0). */
void move_targets_90c6c(void)
{
    int16_t i;

    if (g_flight_world_active == 0)
        return;
    for (i = 0; i < TARGET_COUNT; i++) {
        int32_t ticks;
        int32_t bank;
        int32_t ground;

        if ((T8(i, 0x24u) & 2u) != 0 || (T8(i, 0x24u) & 1u) != 0)
            continue;
        if (T16(i, 0x18u) != (uint16_t)g_local_player)
            continue;
        ticks = (int32_t)g_simulation_tick_step;
        T32(i, 0u) += T32(i, 0x26u) * ticks / 50;
        T32(i, 4u) += T32(i, 0x12u) * ticks / 50;
        T32(i, 8u) += T32(i, 0x2au) * ticks / 50;
        T16(i, 0xeu) = (uint16_t)((int16_t)T16(i, 0xeu) + T32(i, 0x26u) * ticks / 10);
        bank = (int16_t)T16(i, 0x10u);
        if (T32(i, 0x12u) != 0) {
            if (bank >= 0) {
                if (bank >= SWING_LIMIT) {
                    T32(i, 0x12u) = 0;
                    T16(i, 0x10u) = SWING_LIMIT;
                } else {
                    T16(i, 0x10u) = (uint16_t)(bank + (SWING_SPAN - bank) * ticks / 100);
                }
            } else {
                T16(i, 0x10u) = (uint16_t)(bank + (bank + SWING_SPAN) * ticks / 100);
            }
        } else if (bank > 0) {
            T16(i, 0x10u) = (uint16_t)(bank - (SWING_SPAN - bank) * ticks / 100);
        } else if (bank <= -SWING_LIMIT) {
            T32(i, 0x12u) = 1;
            T16(i, 0x10u) = (uint16_t)-SWING_LIMIT;
        } else {
            T16(i, 0x10u) = (uint16_t)(bank - (bank + SWING_SPAN) * ticks / 100);
        }
        if ((int16_t)T16(i, 0x22u) > 0) {
            int32_t fuse = (int16_t)T16(i, 0x22u);
            int32_t step = (int32_t)g_simulation_tick_step;

            if (fuse - step < 0)
                step = fuse;
            T16(i, 0x22u) = (uint16_t)((int16_t)T16(i, 0x22u) - step);
            if ((int16_t)T16(i, 0x22u) <= 0) {
                T32(i, 0x12u) = 0x276;
                run_page_text_9e508((int16_t)T16(i, 0x20u), 3u);
            } else {
                raise_gauge_90c2c(i);
            }
        } else if ((T8(i, 0x24u) & 4u) != 0) {
            raise_gauge_90c2c(i);
        }
        ground = -1 - (int32_t)(cell_distance_at_7b16c(0u, T32(i, 0u) >> 8, T32(i, 8u) >> 8) << 8);
        if (ground < T32(i, 4u)) {
            T32(i, 4u) = ground;
            if ((int16_t)cursor_table_word() < 100) {
                run_page_text_9e508((int16_t)T16(i, 0x20u), 4u);
            } else {
                open_entry_cd150((int16_t)T16(i, 0x20u));
                script_store_step_cd20c(0u);
                run_page_text_9e508((int16_t)T16(i, 0x20u), 5u);
            }
            T8(i, 0x24u) |= 1u;
        }
        if (g_network_game != 0)
            send_table_entry_573d0(i, 0);
    }
}

/* 0x90c2c, 64 bytes. Raise a 48-byte record's gauge by 0x41a, capped at 0x1400. */
void raise_gauge_90c2c(int16_t index)
{
    ef_addr32 address = 0x00211b02u + (uint32_t)((int32_t)index * 48);
    int32_t value = EF_S32(address);

    if (value < 0x1400) {
        value += 0x41a;
        EF_S32(address) = value;
        if (value > 0x1400)
            EF_S32(address) = 0x1400;
    }
}
