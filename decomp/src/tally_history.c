/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Running tally histories. Each history is three 20-entry int16 tables
 * (0x28 bytes apart) with a fill count; once full, it scrolls by one. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define HISTORY_LENGTH 0x13 /* last index; 20 entries */

#define CURRENT(off) ((int16_t)EF_U16(0x0040ce70u + (off)))
#define BASELINE(off) ((int16_t)EF_U16(0x0040cf78u + (off)))

/* Fill count of a history: grow while short of the end, else scroll. */
static void advance_history(ef_addr32 count, ef_addr32 tables)
{
    if ((int16_t)EF_U16(count) < HISTORY_LENGTH)
        EF_U16(count) = (uint16_t)(EF_U16(count) + 1u);
    else
        shift_tables_9bb64(tables);
}

static void store_entry(ef_addr32 table, int16_t index, int16_t value)
{
    EF_U16(table + (uint32_t)((int32_t)index * 2)) = (uint16_t)value;
}

/* 0x9b8a0, 707 bytes. Append the differences between the current tallies
 * (0x40ce70) and the baseline (0x40cf78) to the histories: half of
 * groups 0 and 1 (0x40cf00 and 0x40cd80), group 2 unscaled (0x40ce88),
 * and a quarter of the three-group sums (0x40cdf8). The sum history
 * never scrolls; it only stops growing. */
void record_tally_history_9b8a0(void)
{
    int16_t i;
    int16_t total;

    advance_history(0x0040d02cu, 0x0040cf00u);
    advance_history(0x0040d026u, 0x0040cd80u);
    advance_history(0x0040d02eu, 0x0040ce88u);
    if (g_tally_history_count < HISTORY_LENGTH)
        g_tally_history_count = (uint16_t)((uint16_t)g_tally_history_count + 1u);

    i = (int16_t)EF_U16(0x0040d02cu);
    store_entry(0x0040cf00u, i, (int16_t)(((int32_t)CURRENT(0) - BASELINE(0)) / 2));
    store_entry(0x0040cf28u, i, (int16_t)(((int32_t)CURRENT(2) - BASELINE(2)) / 2));
    store_entry(0x0040cf50u, i, (int16_t)(((int32_t)CURRENT(4) - BASELINE(4)) / 2));
    i = (int16_t)EF_U16(0x0040d026u);
    store_entry(0x0040cd80u, i, (int16_t)(((int32_t)CURRENT(0xc) - BASELINE(0xc)) / 2));
    store_entry(0x0040cda8u, i, (int16_t)(((int32_t)CURRENT(0xe) - BASELINE(0xe)) / 2));
    store_entry(0x0040cdd0u, i, (int16_t)(((int32_t)CURRENT(0x10) - BASELINE(0x10)) / 2));
    i = (int16_t)EF_U16(0x0040d02eu);
    store_entry(0x0040ce88u, i, (int16_t)(CURRENT(0x12) - BASELINE(0x12)));
    store_entry(0x0040ceb0u, i, (int16_t)(CURRENT(0x14) - BASELINE(0x14)));
    store_entry(0x0040ced8u, i, (int16_t)(CURRENT(0x16) - BASELINE(0x16)));
    i = g_tally_history_count;
    total = (int16_t)((CURRENT(0) + CURRENT(0xc) + CURRENT(0x12)) -
                      (BASELINE(0) + BASELINE(0xc) + BASELINE(0x12)));
    store_entry(0x0040cdf8u, i, (int16_t)(total / 4));
    total = (int16_t)((CURRENT(2) + CURRENT(0xe) + CURRENT(0x14)) -
                      (BASELINE(2) + BASELINE(0xe) + BASELINE(0x14)));
    store_entry(0x0040ce20u, i, (int16_t)(total / 4));
    total = (int16_t)((CURRENT(4) + CURRENT(0x10) + CURRENT(0x16)) -
                      (BASELINE(4) + BASELINE(0x10) + BASELINE(0x16)));
    store_entry(0x0040ce48u, i, (int16_t)(total / 4));
}

/* 0x9bb64, 64 bytes. Shift the three 20-entry word tables of a record down by one. */
void shift_tables_9bb64(ef_addr32 record)
{
    int16_t i;

    for (i = 1; i < 0x14; i++) {
        uint32_t offset = (uint32_t)(int32_t)i * 2u;

        EF_U16(record + offset - 2u) = EF_U16(record + offset);
        EF_U16(record + offset + 0x26u) = EF_U16(record + offset + 0x28u);
        EF_U16(record + offset + 0x4eu) = EF_U16(record + offset + 0x50u);
    }
}
