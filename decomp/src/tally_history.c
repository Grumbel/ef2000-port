/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Running tally histories. Each history is three 20-entry int16 tables
 * (0x28 bytes apart) with a fill count; once full, it scrolls by one. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define HISTORY_LAST 19 /* last index of a history */

/* What side SIDE has lost of KIND in this event. */
#define LOSS(kind, side) ((int16_t)g_units_left[kind][side] - (int16_t)g_units_before[kind][side])

/* Next row of a history: one further until the end, then the history scrolls. */
static void advance_history(int16_t *last, ef_addr32 history)
{
    if (*last < HISTORY_LAST)
        ++*last;
    else
        scroll_loss_history(history);
}

/* All losses of side SIDE, in quarters. */
static int16_t quarter_of_losses(int side)
{
    int16_t total = (int16_t)(LOSS(EF_RESULT_PLANE, side) + LOSS(EF_RESULT_GROUND, side) + LOSS(EF_RESULT_AREA, side));

    return (int16_t)(total / 4);
}

/* 0x9b8a0, 707 bytes. Append the losses of the event, as numbers below 0, to
 * the histories: half of the aircraft and of the ground units, the target
 * areas, and a quarter of their sum. The history of the sum never scrolls;
 * it only stops growing. */
void record_tally_history(void)
{
    int side;

    advance_history(&g_plane_history_count, ef_guest_address(g_plane_loss_history));
    advance_history(&g_ground_history_count, ef_guest_address(g_ground_loss_history));
    advance_history(&g_area_history_count, ef_guest_address(g_area_loss_history));
    if (g_tally_history_count < HISTORY_LAST)
        g_tally_history_count++;

    for (side = 0; side < 3; side++)
        g_plane_loss_history[side][g_plane_history_count] = (int16_t)(LOSS(EF_RESULT_PLANE, side) / 2);
    for (side = 0; side < 3; side++)
        g_ground_loss_history[side][g_ground_history_count] = (int16_t)(LOSS(EF_RESULT_GROUND, side) / 2);
    for (side = 0; side < 3; side++)
        g_area_loss_history[side][g_area_history_count] = (int16_t)LOSS(EF_RESULT_AREA, side);
    for (side = 0; side < 3; side++)
        g_total_loss_history[side][g_tally_history_count] = quarter_of_losses(side);
}

/* 0x9bb64, 64 bytes. Shift the three 20-entry word tables of a record down by one. */
void scroll_loss_history(ef_addr32 record)
{
    int16_t i;

    for (i = 1; i < 0x14; i++) {
        uint32_t offset = (uint32_t)(int32_t)i * 2u;

        EF_U16(record + offset - 2u) = EF_U16(record + offset);
        EF_U16(record + offset + 0x26u) = EF_U16(record + offset + 0x28u);
        EF_U16(record + offset + 0x4eu) = EF_U16(record + offset + 0x50u);
    }
}
