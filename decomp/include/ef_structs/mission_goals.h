/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_MISSION_GOALS_H
#define EF_STRUCTS_MISSION_GOALS_H

#include "ef_types.h"

/* What the player has to do in a mission (CONDITION in the mission files,
 * names in the table at 0x132d1c). */
enum {
    EF_GOAL_LANDED = 0,              /* stand on the ground, engines off */
    EF_GOAL_TAKEN_OFF = 1,           /* be in the air, higher than 40 */
    EF_GOAL_KILLED = 2,              /* destroy a part of a flight or group */
    EF_GOAL_TARGET = 3,              /* destroy the target area */
    EF_GOAL_NO_AMMO = 4,             /* the mission fails without these stores */
    EF_GOAL_REFUEL = 5               /* have been on the tanker */
};

typedef struct EF_PACKED ef_mission_goal {
    uint8_t kind;                    /* EF_GOAL_... */
    union EF_PACKED {
        struct EF_PACKED {
            int16_t mission;         /* +1, index in g_mission_groups */
            int16_t flight;          /* +3, number within the mission */
            int16_t percent;         /* +5, share that has to be destroyed */
        } killed;
        int16_t stores[21];          /* +1, NO_AMMO: 1 for the gun, then station
                                      * numbers or -1 */
    } of;
    uint8_t done;                    /* +0x2b, percent */
} ef_mission_goal;
EF_STATIC_ASSERT(ef_mission_goal_of_off, offsetof(ef_mission_goal, of) == 1);
EF_STATIC_ASSERT(ef_mission_goal_done_off, offsetof(ef_mission_goal, done) == 0x2b);
EF_STATIC_ASSERT(ef_mission_goal_size, sizeof(ef_mission_goal) == 0x2c);

/* The goals of a mission (COMPLETION in the mission files). */
typedef struct EF_PACKED ef_mission_goals {
    int16_t minutes;                 /* time to survive */
    int16_t seconds;                 /* +2 */
    int16_t count;                   /* +4 */
    uint16_t ends_mission;           /* +6, end the mission once decided */
    int16_t percent;                 /* +8, share of all targets to destroy */
    ef_addr32 goals;                 /* +0xa, array of ef_mission_goal */
} ef_mission_goals;
EF_STATIC_ASSERT(ef_mission_goals_goals_off, offsetof(ef_mission_goals, goals) == 0xa);
EF_STATIC_ASSERT(ef_mission_goals_size, sizeof(ef_mission_goals) == 0xe);

/* The goals of the current mission and goal INDEX of them. */
#define EF_MISSION_GOALS ((ef_mission_goals *)ef_guest_memory_ptr(g_mission_goals))
#define EF_MISSION_GOAL(index) \
    ((ef_mission_goal *)ef_guest_memory_ptr(EF_MISSION_GOALS->goals) + (index))

#endif
