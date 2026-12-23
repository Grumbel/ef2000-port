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

/* A flight of a planned mission. The missions keep an array of them at
 * +0x13; the campaign map shows the one at g_current_map_record. */
typedef struct EF_PACKED ef_mission_flight {
    uint8_t type;                    /* aircraft, vehicle or ship */
    uint8_t count;                   /* +1, number of them */
    uint8_t role;                    /* +2 */
    uint8_t reserved_3[5];
    uint32_t x;                      /* +8, start position */
    uint32_t y;
    uint32_t reserved_10;
    int16_t offset_x;                /* +0x14 */
    int16_t offset_y;
    int16_t reserved_18;
    int16_t reserved_1a;
    int16_t waypoint_count;          /* +0x1c */
    int16_t last_waypoint;           /* +0x1e, the last one it has reached */
    ef_addr32 waypoints;             /* +0x20, array of ef_mission_waypoint */
    uint8_t reserved_24[0x58];
} ef_mission_flight;

EF_STATIC_ASSERT(mission_flight_x_off, offsetof(ef_mission_flight, x) == 8);
EF_STATIC_ASSERT(mission_flight_offset_x_off, offsetof(ef_mission_flight, offset_x) == 0x14);
EF_STATIC_ASSERT(mission_flight_waypoint_count_off, offsetof(ef_mission_flight, waypoint_count) == 0x1c);
EF_STATIC_ASSERT(mission_flight_waypoints_off, offsetof(ef_mission_flight, waypoints) == 0x20);
EF_STATIC_ASSERT(mission_flight_size, sizeof(ef_mission_flight) == 0x7c);

/* The flight at guest address ADDRESS, flight INDEX of the mission MISSION
 * and waypoint INDEX of FLIGHT (a pointer). */
#define EF_MISSION_FLIGHT_AT(address) \
    ((ef_mission_flight *)ef_guest_memory_ptr(address))
#define EF_MISSION_FLIGHT(mission, index) \
    (EF_MISSION_FLIGHT_AT(EF_U32((mission) + 0x13u)) + (index))
#define EF_MISSION_WAYPOINT(flight, index) \
    ((ef_mission_waypoint *)ef_guest_memory_ptr((flight)->waypoints) + (index))

#endif
