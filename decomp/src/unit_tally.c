/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x36-byte records of g_combat_results. */
#define RESULT_SIZE           0x36u
#define RESULT_OUTCOME        0x0cu  /* int16: 1 = destroyed */
#define RESULT_DAMAGE         0x0eu  /* int16, percent */
#define RESULT_CATEGORY       0x10u  /* int16: 0 aircraft, 1 and 2 mobile, 3 static target */
#define RESULT_TARGET_SIDE    0x16u
#define RESULT_TARGET_GROUP   0x18u
#define RESULT_TARGET_MEMBER  0x1au
#define RESULT_TARGET_SLOT    0x1cu  /* int16, group word of the target's flight; 1 is no kill */
#define RESULT_IN_ZONE        0x1eu  /* int16, nonzero for a hit inside the target zone */
#define RESULT_MAP_X          0x20u  /* int16 */
#define RESULT_MAP_Y          0x22u  /* int16, 400 at the top */
#define RESULT_SHOOTER_SIDE   0x30u
#define RESULT_SHOOTER_GROUP  0x32u
#define RESULT_SHOOTER_MEMBER 0x34u

/* Parser buffer entries (0x2c bytes at +0x0a, count word +0x04). */
#define PARSED_ENTRY_SIZE   0x2cu
#define PARSED_KIND_STATIC    2u
#define PARSED_STRENGTH     0x2bu

#define CONNECTION_MODE_MAP 3u
#define MAP_GRID            0x00134d8au /* 40 x 40 bytes, 10 map units per cell */
#define MAP_GRID_COLUMNS    0x28
#define MAP_GRID_COVERED    1u

static int16_t result_word(ef_addr32 rec, uint32_t field)
{
    return EF_S16(rec + field);
}

static int target_on_covered_cell(ef_addr32 rec)
{
    int32_t row = (0x190 - (int32_t)result_word(rec, RESULT_MAP_Y)) / 10;
    int32_t col = (int32_t)result_word(rec, RESULT_MAP_X) / 10;

    return EF_U8(MAP_GRID + (uint32_t)(row * MAP_GRID_COLUMNS + col)) == MAP_GRID_COVERED;
}

static void inc_word(ef_addr32 p)
{
    EF_U16(p) = (uint16_t)(EF_U16(p) + 1u);
}

/* 0x11560, 527 bytes. EAX side, EDX group, EBX member, ECX air kill count,
 * then the stack pointers loss count, damage percentage, additional kill
 * count and lost flag (all int16); callee cleans 16 bytes. Scan the combat
 * results: destroyed aircraft of (side, group) add to the losses, and the
 * member itself sets the lost flag and g_tally_member_lost. Of the hits
 * scored by (side, group, member), destroyed aircraft are air kills,
 * destroyed mobile and static targets outside the target zone (static ones
 * in connection mode 3 only on a covered map cell) are additional kills,
 * and damage to static targets inside the zone adds to the percentage.
 * Type-2 mission goals add their percentage too; with any present the sum
 * is averaged over them. The percentage is capped at 100. The loss and air
 * kill counts are not cleared first. */
void tally_unit_records_11560(int32_t side_in, int32_t group_in, int32_t member_in, ef_addr32 kills,
                              ef_addr32 losses, ef_addr32 percent, ef_addr32 additional, ef_addr32 lost)
{
    int16_t side = (int16_t)side_in;
    int16_t group = (int16_t)group_in;
    int16_t member = (int16_t)member_in;
    int16_t parsed = 0;
    int16_t i;

    g_tally_member_lost = 0;
    EF_U16(percent) = 0;
    EF_U16(additional) = 0;
    EF_U16(lost) = 0;
    for (i = 0; (int32_t)i < (int32_t)g_combat_result_count; ++i) {
        ef_addr32 rec = g_combat_results + (uint32_t)((int32_t)i * (int32_t)RESULT_SIZE);
        int16_t category;
        int destroyed;

        if (result_word(rec, RESULT_TARGET_SIDE) == side && result_word(rec, RESULT_TARGET_GROUP) == group &&
            result_word(rec, RESULT_OUTCOME) == 1) {
            inc_word(losses);
            if (result_word(rec, RESULT_TARGET_MEMBER) == member) {
                g_tally_member_lost = 1;
                EF_U16(lost) = 1;
            }
        }
        if (result_word(rec, RESULT_SHOOTER_SIDE) != side || result_word(rec, RESULT_SHOOTER_GROUP) != group ||
            result_word(rec, RESULT_SHOOTER_MEMBER) != member)
            continue;

        category = result_word(rec, RESULT_CATEGORY);
        if (category == 3 && result_word(rec, RESULT_IN_ZONE) != 0)
            EF_U16(percent) = (uint16_t)(EF_U16(percent) + EF_U16(rec + RESULT_DAMAGE));
        destroyed = result_word(rec, RESULT_OUTCOME) == 1;
        if (category == 0 && destroyed && result_word(rec, RESULT_TARGET_SLOT) != 1)
            inc_word(kills);
        if ((category == 2 || category == 1) && destroyed && result_word(rec, RESULT_IN_ZONE) == 0)
            inc_word(additional);
        if (category == 3 && result_word(rec, RESULT_IN_ZONE) == 0 && destroyed &&
            (g_frontend_connection_mode != CONNECTION_MODE_MAP || target_on_covered_cell(rec)))
            inc_word(additional);
    }

    if (g_current_mission != 0) {
        int16_t k;

        for (k = 0; k < EF_S16(g_current_mission + 4u); ++k) {
            ef_addr32 e = EF_U32(g_current_mission + 0xau) + (uint32_t)((int32_t)k * (int32_t)PARSED_ENTRY_SIZE);

            if (EF_U8(e) == PARSED_KIND_STATIC) {
                ++parsed;
                EF_U16(percent) = (uint16_t)(EF_U16(percent) + EF_U8(e + PARSED_STRENGTH));
            }
        }
        if (parsed != 0)
            EF_U16(percent) = (uint16_t)((int32_t)EF_S16(percent) / (int32_t)parsed);
    }
    if (EF_S16(percent) > 100)
        EF_U16(percent) = 100;
}
