/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Parser buffer entries (0x2c bytes at +0x0a, count word +0x04). */
#define PARSED_ENTRY_SIZE   0x2cu
#define PARSED_KIND_STATIC    2u
#define PARSED_STRENGTH     0x2bu

#define CONNECTION_MODE_MAP 3u
#define MAP_GRID_COLUMNS    0x28
#define MAP_GRID_COVERED    1u

static int target_on_covered_cell(const ef_combat_result *rec)
{
    int32_t row = (0x190 - (int32_t)rec->y) / 10;
    int32_t col = (int32_t)rec->x / 10;

    return g_campaign_territory[row * MAP_GRID_COLUMNS + col] == MAP_GRID_COVERED;
}

static void inc_word(ef_addr32 p)
{
    EF_U16(p) = (uint16_t)(EF_U16(p) + 1u);
}

/* 0x11560, 527 bytes. Count what the combat results say about UNIT of FLIGHT
 * of MISSION into int16_t variables. LOSSES counts the lost aircraft of the
 * flight; LOST and g_tally_member_lost tell whether UNIT is one of them. KILLS
 * counts the aircraft it shot down, ADDITIONAL the other targets it destroyed
 * that are not a goal of the mission; in the campaign a target area has to be
 * on a marked cell of the map. PERCENT is the damage to the goals, together
 * with the percentages of the mission's goals of kind 2 and averaged over
 * them, at most 100. KILLS and LOSSES are not cleared first. */
void tally_pilot_results(int32_t mission_in, int32_t flight_in, int32_t unit_in, ef_addr32 kills,
                         ef_addr32 losses, ef_addr32 percent, ef_addr32 additional, ef_addr32 lost)
{
    int16_t mission = (int16_t)mission_in;
    int16_t flight = (int16_t)flight_in;
    int16_t unit = (int16_t)unit_in;
    int16_t parsed = 0;
    int16_t i;

    g_tally_member_lost = 0;
    EF_U16(percent) = 0;
    EF_U16(additional) = 0;
    EF_U16(lost) = 0;
    for (i = 0; (int32_t)i < (int32_t)g_combat_result_count; ++i) {
        const ef_combat_result *rec = EF_COMBAT_RESULT(i);
        int16_t kind;
        int destroyed;

        if (rec->target_mission == mission && rec->target_flight == flight &&
            rec->outcome == EF_STATUS_DEAD) {
            inc_word(losses);
            if (rec->target_unit == unit) {
                g_tally_member_lost = 1;
                EF_U16(lost) = 1;
            }
        }
        if (rec->shooter_mission != mission || rec->shooter_flight != flight ||
            rec->shooter_unit != unit)
            continue;

        kind = rec->target_kind;
        if (kind == EF_RESULT_AREA && rec->on_goal != 0)
            EF_U16(percent) = (uint16_t)(EF_U16(percent) + rec->damage);
        destroyed = rec->outcome == EF_STATUS_DEAD;
        if (kind == EF_RESULT_PLANE && destroyed && rec->target_side != 1)
            inc_word(kills);
        if ((kind == EF_RESULT_GROUND || kind == EF_RESULT_SHIP) && destroyed && rec->on_goal == 0)
            inc_word(additional);
        if (kind == EF_RESULT_AREA && rec->on_goal == 0 && destroyed &&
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
