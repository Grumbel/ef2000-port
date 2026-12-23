/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_COMBAT_RESULTS_H
#define EF_STRUCTS_COMBAT_RESULTS_H

#include "ef_types.h"
#include "ef_structs/mission_flights.h"

/* What was hit. The first three are the EF_MISSION_KIND_... of the unit. */
enum {
    EF_RESULT_PLANE = EF_MISSION_KIND_PLANE,
    EF_RESULT_SHIP = EF_MISSION_KIND_SHIP,
    EF_RESULT_GROUND = EF_MISSION_KIND_GROUND,
    EF_RESULT_AREA = 3               /* STATIC, a target area */
};

/* The weapons that readers of the combat results tell apart (names in the
 * table at 0x133634). */
enum {
    EF_WEAPON_AIM_9S = 1,
    EF_WEAPON_ASRAAM = 2,
    EF_WEAPON_AMRAAM = 3,
    EF_WEAPON_S225 = 4,
    EF_WEAPON_ALARM = 8,
    EF_WEAPON_SEA_EAGLE = 10,
    EF_WEAPON_CANNON = 27,
    EF_WEAPON_SA_6 = 33,
    EF_WEAPON_SA_11 = 34,
    EF_WEAPON_PATRIOT = 35,
    EF_WEAPON_RAPIER = 36
};

/* The result of a hit, or of a weapon without one (array g_combat_results,
 * the "collision array" of the original's error text). The numbers of
 * missions and flights are indices of g_campaign_groups and its flights. */
typedef struct EF_PACKED ef_combat_result {
    uint8_t reserved_0[9];
    uint8_t weapon;                  /* +9, EF_WEAPON_... */
    int16_t shooter_kind;            /* +0xa, EF_RESULT_...; never set, so a plane */
    int16_t outcome;                 /* +0xc, EF_STATUS_... of the target */
    int16_t damage;                  /* +0xe, percent */
    int16_t target_kind;             /* +0x10, EF_RESULT_... */
    int16_t target_area;             /* +0x12, index in g_campaign_targets */
    int16_t target_part;             /* +0x14, part of that area */
    int16_t target_mission;          /* +0x16, -1 for a target area */
    int16_t target_flight;           /* +0x18 */
    int16_t target_unit;             /* +0x1a, number of the unit in the campaign,
                                      * its place in the flight without one */
    int16_t target_side;             /* +0x1c */
    int16_t on_goal;                 /* +0x1e, a target of the shooter's mission */
    int16_t x;                       /* +0x20, map position */
    int16_t y;
    uint8_t reserved_24[6];
    int16_t day;                     /* +0x2a */
    int16_t hour;
    int16_t minute;
    int16_t shooter_mission;         /* +0x30, -1 without a shooter */
    int16_t shooter_flight;          /* +0x32 */
    int16_t shooter_unit;            /* +0x34, as target_unit */
} ef_combat_result;
EF_STATIC_ASSERT(ef_combat_result_weapon_off, offsetof(ef_combat_result, weapon) == 9);
EF_STATIC_ASSERT(ef_combat_result_outcome_off, offsetof(ef_combat_result, outcome) == 0xc);
EF_STATIC_ASSERT(ef_combat_result_target_kind_off, offsetof(ef_combat_result, target_kind) == 0x10);
EF_STATIC_ASSERT(ef_combat_result_target_unit_off, offsetof(ef_combat_result, target_unit) == 0x1a);
EF_STATIC_ASSERT(ef_combat_result_x_off, offsetof(ef_combat_result, x) == 0x20);
EF_STATIC_ASSERT(ef_combat_result_day_off, offsetof(ef_combat_result, day) == 0x2a);
EF_STATIC_ASSERT(ef_combat_result_shooter_off, offsetof(ef_combat_result, shooter_mission) == 0x30);
EF_STATIC_ASSERT(ef_combat_result_size, sizeof(ef_combat_result) == 0x36);

/* What became of a flight or a group of ships in the flown mission. */
enum {
    EF_FLIGHT_LOST = 0,
    EF_FLIGHT_UNDER_WAY = 1,
    EF_FLIGHT_IN_HANGAR = 2          /* back at a base */
};

/* The report on one flight that the campaign goes on with (array
 * g_flight_reports). */
typedef struct EF_PACKED ef_flight_report {
    uint8_t state;                   /* EF_FLIGHT_... */
    int16_t waypoint;                /* +1, the last one it passed */
    int16_t mission;                 /* +3 */
    int16_t flight;                  /* +5 */
    int16_t base;                    /* +7, planes only */
    ef_mission_position position;    /* +9, without the offsets */
} ef_flight_report;
EF_STATIC_ASSERT(ef_flight_report_position_off, offsetof(ef_flight_report, position) == 9);
EF_STATIC_ASSERT(ef_flight_report_size, sizeof(ef_flight_report) == 0x1b);

/* Result INDEX of the array at guest address RESULTS and of g_combat_results. */
#define EF_RESULT_AT(results, index) ((ef_combat_result *)ef_guest_memory_ptr(results) + (index))
#define EF_COMBAT_RESULT(index) EF_RESULT_AT(g_combat_results, index)
#define EF_FLIGHT_REPORT_AT(reports, index) ((ef_flight_report *)ef_guest_memory_ptr(reports) + (index))

#endif
