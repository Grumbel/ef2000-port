/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_MISSION_FLIGHTS_H
#define EF_STRUCTS_MISSION_FLIGHTS_H

#include "ef_types.h"

/* What a flight does at a waypoint of the mission plan. The names are those
 * of the campaign files (table at 0x132c2c). */
enum {
    EF_ACTION_NONE = 0,
    EF_ACTION_TAKE_OFF = 1,
    EF_ACTION_LANDING = 2,
    EF_ACTION_INGRESS = 3,
    EF_ACTION_EGRESS = 4,
    EF_ACTION_REFUEL = 5,
    EF_ACTION_PATROL = 6,
    EF_ACTION_PATROL_LOOP = 7,
    EF_ACTION_STRIKE_TARGET = 8,
    EF_ACTION_STRIKE_THEN_TURN = 9,
    EF_ACTION_UNLOAD = 10,
    EF_ACTION_LOAD = 11,
    EF_ACTION_PASS = 12,
    EF_ACTION_STANDBY = 13,
    EF_ACTION_SCAN_TO_LOCK = 14,
    EF_ACTION_SCAN_TO_FIRE = 15,
    EF_ACTION_LAUNCH = 16,
    EF_ACTION_UNPLACED = 17,
    EF_ACTION_PLACED = 18
};

/* A waypoint of the mission plan. The position is a map cell and an offset
 * within the cell. The world uses ef_waypoint instead. */
typedef struct EF_PACKED ef_mission_waypoint {
    uint32_t x;
    uint32_t y;
    int16_t offset_x;
    int16_t offset_y;
    int16_t height;
    int16_t slot;                    /* +0x0e, take-off or landing slot */
    int16_t hour;
    int16_t minute;
    int16_t second;
    int16_t speed;                   /* +0x16 */
    uint8_t action;                  /* EF_ACTION_... */
} ef_mission_waypoint;

EF_STATIC_ASSERT(mission_waypoint_height_off, offsetof(ef_mission_waypoint, height) == 0x0c);
EF_STATIC_ASSERT(mission_waypoint_hour_off, offsetof(ef_mission_waypoint, hour) == 0x10);
EF_STATIC_ASSERT(mission_waypoint_speed_off, offsetof(ef_mission_waypoint, speed) == 0x16);
EF_STATIC_ASSERT(mission_waypoint_size, sizeof(ef_mission_waypoint) == 25);

/* A map position of the mission plan: cells and an offset within the cell.
 * The campaign files write it as six numbers. */
typedef struct EF_PACKED ef_mission_position {
    uint32_t x;
    uint32_t y;
    uint32_t height;
    int16_t offset_x;
    int16_t offset_y;
    int16_t offset_height;
} ef_mission_position;

EF_STATIC_ASSERT(mission_position_size, sizeof(ef_mission_position) == 18);

/* One target of a strike flight, 21 bytes; every aircraft has its own. */
typedef struct EF_PACKED ef_mission_target {
    uint8_t kind;                    /* name table 0x132fb4 */
    ef_addr32 name;                  /* +1, string or 0 */
    uint8_t reserved_5[2];
    int16_t x;                       /* +7, offset within the target area */
    int16_t y;
    int16_t height;
    int16_t reserved_d;
    int16_t reserved_f;
    uint16_t heading;                /* +0x11, degrees */
    uint8_t reserved_13[2];
} ef_mission_target;

EF_STATIC_ASSERT(mission_target_x_off, offsetof(ef_mission_target, x) == 7);
EF_STATIC_ASSERT(mission_target_heading_off, offsetof(ef_mission_target, heading) == 0x11);
EF_STATIC_ASSERT(mission_target_size, sizeof(ef_mission_target) == 21);

/* A flight of a planned mission. The missions keep an array of them at
 * +0x13; the campaign map shows the one at g_current_map_record. */
typedef struct EF_PACKED ef_mission_flight {
    uint8_t type;                    /* aircraft, vehicle or ship */
    uint8_t count;                   /* +1, number of them */
    uint8_t role;                    /* +2 */
    uint8_t status;                  /* +3, OK, DEAD, CRIPPLED ... */
    uint8_t reserved_4[4];
    ef_mission_position start;       /* +8 */
    int16_t speed;                   /* +0x1a, from the speed of the type */
    int16_t waypoint_count;          /* +0x1c */
    int16_t last_waypoint;           /* +0x1e, the last one it has reached */
    ef_addr32 waypoints;             /* +0x20, array of ef_mission_waypoint */
    ef_addr32 diversion;             /* +0x24, name of the diversion base */
    ef_mission_position diversion_position; /* +0x28 */
    uint8_t area_kind;               /* +0x3a, name table 0x132fb4 */
    ef_addr32 area_name;             /* +0x3b, string or 0 */
    ef_mission_position area;        /* +0x3f, position of the target area */
    ef_addr32 targets;               /* +0x51, array of ef_mission_target or 0 */
    uint8_t pylons[20];              /* +0x55, store on each pylon */
    ef_addr32 pilots;                /* +0x69, 22 bytes for each aircraft or 0 */
    uint8_t target_family;           /* +0x6d, 0 plane, 1 ship, 2 ground, 0xff none */
    int16_t target_mission;          /* +0x6e, mission and flight it acts on */
    int16_t target_flight;
    int16_t reserved_72;
    ef_addr32 attack_route;          /* +0x74 */
    ef_addr32 unit_numbers;          /* +0x78, a word for each aircraft */
} ef_mission_flight;

EF_STATIC_ASSERT(mission_flight_status_off, offsetof(ef_mission_flight, status) == 0x3);
EF_STATIC_ASSERT(mission_flight_start_off, offsetof(ef_mission_flight, start) == 0x8);
EF_STATIC_ASSERT(mission_flight_speed_off, offsetof(ef_mission_flight, speed) == 0x1a);
EF_STATIC_ASSERT(mission_flight_waypoint_count_off, offsetof(ef_mission_flight, waypoint_count) == 0x1c);
EF_STATIC_ASSERT(mission_flight_waypoints_off, offsetof(ef_mission_flight, waypoints) == 0x20);
EF_STATIC_ASSERT(mission_flight_area_kind_off, offsetof(ef_mission_flight, area_kind) == 0x3a);
EF_STATIC_ASSERT(mission_flight_area_off, offsetof(ef_mission_flight, area) == 0x3f);
EF_STATIC_ASSERT(mission_flight_targets_off, offsetof(ef_mission_flight, targets) == 0x51);
EF_STATIC_ASSERT(mission_flight_pylons_off, offsetof(ef_mission_flight, pylons) == 0x55);
EF_STATIC_ASSERT(mission_flight_pilots_off, offsetof(ef_mission_flight, pilots) == 0x69);
EF_STATIC_ASSERT(mission_flight_target_mission_off, offsetof(ef_mission_flight, target_mission) == 0x6e);
EF_STATIC_ASSERT(mission_flight_attack_route_off, offsetof(ef_mission_flight, attack_route) == 0x74);
EF_STATIC_ASSERT(mission_flight_unit_numbers_off, offsetof(ef_mission_flight, unit_numbers) == 0x78);
EF_STATIC_ASSERT(mission_flight_size, sizeof(ef_mission_flight) == 0x7c);

/* The flight at guest address ADDRESS, flight INDEX of the mission MISSION,
 * and waypoint and target INDEX of FLIGHT (a pointer). */
#define EF_MISSION_FLIGHT_AT(address) \
    ((ef_mission_flight *)ef_guest_memory_ptr(address))
#define EF_MISSION_FLIGHT(mission, index) \
    (EF_MISSION_FLIGHT_AT(EF_U32((mission) + 0x13u)) + (index))
#define EF_MISSION_WAYPOINT(flight, index) \
    ((ef_mission_waypoint *)ef_guest_memory_ptr((flight)->waypoints) + (index))
#define EF_MISSION_TARGET(flight, index) \
    ((ef_mission_target *)ef_guest_memory_ptr((flight)->targets) + (index))

#endif
