/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_WEAPON_NAMES_H
#define EF_STRUCTS_WEAPON_NAMES_H

/* Weapons and other stores in mission files, on the pylons of a flight and
 * in combat results (keywords in the table at 0x1335a0, names for the player
 * at 0x133634). A unit in flight uses other numbers (0x12bc94). */
enum {
    EF_WEAPON_NONE = 0,
    EF_WEAPON_AIM_9S = 1,
    EF_WEAPON_ASRAAM = 2,
    EF_WEAPON_AMRAAM = 3,
    EF_WEAPON_S225 = 4,
    EF_WEAPON_APHID = 5,
    EF_WEAPON_ALAMO = 6,
    EF_WEAPON_ARCHER = 7,
    EF_WEAPON_ALARM = 8,
    EF_WEAPON_MAVERICK = 9,
    EF_WEAPON_SEA_EAGLE = 10,
    EF_WEAPON_CRV_7 = 11,
    EF_WEAPON_KILTER = 12,
    EF_WEAPON_S_5 = 13,
    EF_WEAPON_KERRY = 14,
    EF_WEAPON_MOSKIT = 15,
    EF_WEAPON_GBU_12 = 16,
    EF_WEAPON_GBU_16 = 17,
    EF_WEAPON_MK_82 = 18,
    EF_WEAPON_MK_83 = 19,
    EF_WEAPON_DURANDAL = 20,
    EF_WEAPON_BL_755 = 21,
    EF_WEAPON_FAB_250 = 22,
    EF_WEAPON_FAB_500 = 23,
    EF_WEAPON_FAB_250_HD = 24,
    EF_WEAPON_RBK_500 = 25,
    EF_WEAPON_KAB_500 = 26,
    EF_WEAPON_CANNON = 27,
    EF_WEAPON_WING_FUEL = 28,
    EF_WEAPON_CENTRE_FUEL = 29,
    EF_WEAPON_LASER_POD = 30,
    EF_WEAPON_TIALD_POD = 31,
    EF_WEAPON_ECM_POD = 32,
    EF_WEAPON_SA_6 = 33,
    EF_WEAPON_SA_11 = 34,
    EF_WEAPON_PATRIOT = 35,
    EF_WEAPON_RAPIER = 36
};

/* The kinds of load that a flight can carry (0xba0e4 chooses one for a
 * target). */
enum {
    EF_LOAD_STANDARD = 0,            /* targets that ask for nothing special */
    EF_LOAD_BOMBS = 1,
    EF_LOAD_ROCKETS = 2,             /* rockets and Mavericks, for vehicles */
    EF_LOAD_GUIDED_BOMBS = 3,
    EF_LOAD_AIR = 4,
    EF_LOAD_SEA = 5,
    EF_LOAD_ANTI_RADAR = 6,
    EF_LOAD_RUNWAY = 7,
    EF_LOAD_KINDS = 8
};

#endif
