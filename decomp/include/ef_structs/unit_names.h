/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_UNIT_NAMES_H
#define EF_STRUCTS_UNIT_NAMES_H

/* The types of units in the campaign. */

/* Aircraft (names in the table at 0x132dd0). */
enum {
    EF_PLANE_EF2000 = 0x00,
    EF_PLANE_F14 = 0x01,
    EF_PLANE_F15 = 0x02,
    EF_PLANE_F16 = 0x03,
    EF_PLANE_F18 = 0x04,
    EF_PLANE_F22 = 0x05,
    EF_PLANE_JAS39 = 0x06,
    EF_PLANE_HARRIER = 0x07,
    EF_PLANE_SEA_HARRIER = 0x08,
    EF_PLANE_SU27 = 0x09,
    EF_PLANE_SU33 = 0x0a,
    EF_PLANE_SU35 = 0x0b,
    EF_PLANE_MIG21 = 0x0c,
    EF_PLANE_MIG27 = 0x0d,
    EF_PLANE_MIG29 = 0x0e,
    EF_PLANE_MIG31 = 0x0f,
    EF_PLANE_F117 = 0x10,
    EF_PLANE_F111 = 0x11,
    EF_PLANE_TORNADO = 0x12,
    EF_PLANE_TU16 = 0x13,
    EF_PLANE_TU26 = 0x14,
    EF_PLANE_SU34 = 0x15,
    EF_PLANE_A10 = 0x16,
    EF_PLANE_SU25 = 0x17,
    EF_PLANE_C130 = 0x18,
    EF_PLANE_C17 = 0x19,
    EF_PLANE_AN225 = 0x1a,
    EF_PLANE_IL76 = 0x1b,
    EF_PLANE_AH1 = 0x1c,
    EF_PLANE_CH47 = 0x1d,
    EF_PLANE_MI26 = 0x1e,
    EF_PLANE_MI24 = 0x1f,
    EF_PLANE_R767 = 0x20,
    EF_PLANE_IL78M = 0x21,
    EF_PLANE_J767 = 0x22,
    EF_PLANE_E767 = 0x23,
    EF_PLANE_A50 = 0x24
};

/* Ground units (table at 0x1334f4). */
enum {
    EF_VEHICLE_BEDFORD_1 = 0x00,
    EF_VEHICLE_BEDFORD_2 = 0x01,
    EF_VEHICLE_BMP_1 = 0x02,
    EF_VEHICLE_CHALLENGER = 0x03,
    EF_VEHICLE_D_30 = 0x04,
    EF_VEHICLE_JUG_1 = 0x05,
    EF_VEHICLE_JUG_2 = 0x06,
    EF_VEHICLE_JUG_3 = 0x07,
    EF_VEHICLE_VULCAN = 0x08,
    EF_VEHICLE_M198 = 0x09,
    EF_VEHICLE_MLRS = 0x0a,
    EF_VEHICLE_MOBRIDGE = 0x0b,
    EF_VEHICLE_M110 = 0x0c,
    EF_VEHICLE_M1973 = 0x0d,
    EF_VEHICLE_PATRIOT_1 = 0x0e,
    EF_VEHICLE_PATRIOT_2 = 0x0f,
    EF_VEHICLE_PONTOON = 0x10,
    EF_VEHICLE_RAPIER = 0x11,
    EF_VEHICLE_RM70 = 0x12,
    EF_VEHICLE_ROLAND = 0x13,
    EF_VEHICLE_MARCONI_S373 = 0x14,
    EF_VEHICLE_MARCONI_S723 = 0x15,
    EF_VEHICLE_SA_6 = 0x16,
    EF_VEHICLE_SA_11 = 0x17,
    EF_VEHICLE_T80 = 0x18,
    EF_VEHICLE_WARRIOR = 0x19,
    EF_VEHICLE_SHILKA = 0x1a
};

/* Ships (table at 0x133440). A ground site (ef_ground_site) numbers them
 * after the vehicles, from EF_SITE_SHIPS on. */
enum {
    EF_SHIP_INVINCIBLE = 0x00,
    EF_SHIP_NIMITZ = 0x01,
    EF_SHIP_KUZNETSOV = 0x02,
    EF_SHIP_TYPE_42 = 0x03,
    EF_SHIP_UDALOY = 0x04,
    EF_SHIP_LEANDER = 0x05,
    EF_SHIP_NEUSTRASHIMY = 0x06,
    EF_SHIP_KIROV = 0x07,
    EF_SHIP_SLAVA = 0x08,
    EF_SHIP_AKULA = 0x09,
    EF_SHIP_VANGUARD = 0x0a,
    EF_SHIP_OIL_TANKER = 0x0b,
    EF_SHIP_SUPPLY_SHIP = 0x0c
};

enum { EF_SITE_SHIPS = 0x1b };

#endif
