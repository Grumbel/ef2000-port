/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_GROUND_SITES_H
#define EF_STRUCTS_GROUND_SITES_H

#include "ef_types.h"

/* A ground site is a group of up to ten vehicles or ships that move together,
 * the counterpart of a flight (ef_flight_group). The original's messages call
 * it a group ("MakeGroup()"). Positions are in map units of 8 feet; in the
 * scene they are 256 times as large. */

#define EF_SITE_UNITS 10

/* 0x45 bytes each at g_ground_sites, g_ground_site_count of them. */
typedef struct EF_PACKED ef_ground_site {
    uint8_t in_scene;                /* 1 while a player is near and the units drive themselves */
    uint8_t intercepted_by;          /* +0x01, low byte of the flight number, 0xff for none */
    uint8_t known;                   /* +0x02, shown on the maps of the other sides */
    int16_t made_mission;            /* +0x03, mission and flight as make_ground_site() got them */
    int16_t made_flight;             /* +0x05 */
    int32_t position_y;              /* +0x07 */
    int32_t position_height;         /* +0x0b */
    int32_t position_x;              /* +0x0f */
    uint8_t active;                  /* +0x13, 0 when all units are lost */
    uint16_t heading;                /* +0x14 */
    int16_t route;                   /* +0x16, index into g_site_routes */
    ef_addr32 waypoint;              /* +0x18, ef_site_waypoint it goes to */
    uint8_t type;                    /* +0x1c, vehicle, or ship from EF_SITE_SHIPS on */
    int16_t side;                    /* +0x1d, 0 to 2 */
    int16_t campaign_side;           /* +0x1f, 0 to 5 */
    int16_t mission;                 /* +0x21, in the campaign */
    int16_t flight;                  /* +0x23 */
    uint8_t formation;               /* +0x25, index into g_scene_formation_slots */
    int16_t start_count;             /* +0x26, units at the start */
    int16_t units[EF_SITE_UNITS];    /* +0x28, numbers of the ef_scene_node, 0 for none */
    int32_t unknown_3c;
    ef_addr32 next;                  /* +0x40 */
    uint8_t owner;                   /* +0x44, player whose machine runs it */
} ef_ground_site;
EF_STATIC_ASSERT(ef_ground_site_size, sizeof(ef_ground_site) == 0x45);
EF_STATIC_ASSERT(ef_ground_site_y_off, offsetof(ef_ground_site, position_y) == 0x07);
EF_STATIC_ASSERT(ef_ground_site_active_off, offsetof(ef_ground_site, active) == 0x13);
EF_STATIC_ASSERT(ef_ground_site_waypoint_off, offsetof(ef_ground_site, waypoint) == 0x18);
EF_STATIC_ASSERT(ef_ground_site_side_off, offsetof(ef_ground_site, side) == 0x1d);
EF_STATIC_ASSERT(ef_ground_site_mission_off, offsetof(ef_ground_site, mission) == 0x21);
EF_STATIC_ASSERT(ef_ground_site_formation_off, offsetof(ef_ground_site, formation) == 0x25);
EF_STATIC_ASSERT(ef_ground_site_units_off, offsetof(ef_ground_site, units) == 0x28);
EF_STATIC_ASSERT(ef_ground_site_next_off, offsetof(ef_ground_site, next) == 0x40);

/* The ground site with this (signed) index. */
#define EF_GROUND_SITE(index) ((ef_ground_site *)ef_guest_memory_ptr( \
    g_ground_sites + (uint32_t)((int32_t)(index) * (int32_t)sizeof(ef_ground_site))))

/* A waypoint of a ground site. g_site_routes has the first one of each route. */
typedef struct EF_PACKED ef_site_waypoint {
    int32_t y;
    int32_t height;
    int32_t x;
    uint8_t timed;                   /* +0x0c, 1: wait there until leave_time */
    int32_t leave_time;              /* +0x0d, seconds, -1 to stay */
    ef_addr32 previous;              /* +0x11 */
    ef_addr32 next;                  /* +0x15 */
} ef_site_waypoint;
EF_STATIC_ASSERT(ef_site_waypoint_leave_time_off, offsetof(ef_site_waypoint, leave_time) == 0x0d);
EF_STATIC_ASSERT(ef_site_waypoint_next_off, offsetof(ef_site_waypoint, next) == 0x15);
EF_STATIC_ASSERT(ef_site_waypoint_size, sizeof(ef_site_waypoint) == 0x19);

#define EF_SITE_WAYPOINT(address) ((ef_site_waypoint *)ef_guest_memory_ptr(address))

/* What a type of ground unit can do, 0xa4 bytes each at 0x12380c. */
typedef struct EF_PACKED ef_unit_turret {
    uint8_t weapon;                  /* weapon type, 1 for none */
    int16_t rounds;                  /* +0x01 */
    uint8_t unknown_03[0x1b];
} ef_unit_turret;
EF_STATIC_ASSERT(ef_unit_turret_size, sizeof(ef_unit_turret) == 0x1e);

typedef struct EF_PACKED ef_ground_unit_type {
    ef_addr32 name;                  /* its shape */
    uint8_t unknown_04;
    int16_t turn_rate;               /* +0x05 */
    int16_t speed;                   /* +0x07 */
    int32_t height_step;             /* +0x09, each unit of a site stands this much higher */
    uint8_t turret_count;            /* +0x0d */
    ef_unit_turret turrets[5];       /* +0x0e */
} ef_ground_unit_type;
EF_STATIC_ASSERT(ef_ground_unit_type_speed_off, offsetof(ef_ground_unit_type, speed) == 0x07);
EF_STATIC_ASSERT(ef_ground_unit_type_turrets_off, offsetof(ef_ground_unit_type, turrets) == 0x0e);
EF_STATIC_ASSERT(ef_ground_unit_type_size, sizeof(ef_ground_unit_type) == 0xa4);
#define EF_GROUND_UNIT_TYPE(type) (&((ef_ground_unit_type *)ef_guest_memory_ptr(0x0012380cu))[type])

#endif
