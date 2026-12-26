/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_FLIGHTS_H
#define EF_STRUCTS_FLIGHTS_H

#include "ef_types.h"

/* What a flight or a single aircraft is doing. The meanings are the texts of
 * the flight information window. */
enum {
    EF_MODE_NONE = 0,
    EF_MODE_CRUISE = 1,
    EF_MODE_DOGFIGHT = 2,
    EF_MODE_INTERCEPT = 3,
    EF_MODE_SEARCH = 4,
    EF_MODE_STRIKE = 5,
    EF_MODE_ATTACK_SITE = 6,
    EF_MODE_TAKE_OFF = 7,
    EF_MODE_WAIT_TO_LAND = 8,
    EF_MODE_LAND = 9,
    EF_MODE_WAIT_FOR_RUNWAY = 10,
    EF_MODE_TAXI = 11,
    EF_MODE_IN_HANGAR = 12,
    EF_MODE_AVOID_COLLISION = 13,
    EF_MODE_REFUEL = 14,
    EF_MODE_WAIT_TO_REFUEL = 15,
    EF_MODE_DOCK = 16,
    EF_MODE_EVADE = 17
};

enum {
    EF_FLIGHT_MISSION_PATROL = 0,             /* combat air patrol */
    EF_FLIGHT_MISSION_STRIKE = 1,
    EF_FLIGHT_MISSION_ESCORT = 2,
    EF_FLIGHT_MISSION_TRANSPORT = 3,
    EF_FLIGHT_MISSION_AWACS = 4,
    EF_FLIGHT_MISSION_TANKER = 5,
    EF_FLIGHT_MISSION_CLOSE_SUPPORT = 6,
    EF_FLIGHT_MISSION_BATTLEFIELD = 7,        /* battlefield air interdiction */
    EF_FLIGHT_MISSION_JSTARS = 8,
    EF_FLIGHT_MISSION_HUNT_SUPPORT = 9,       /* kill AWACS, JSTARS or tankers */
    EF_FLIGHT_MISSION_SEARCH_AND_DESTROY = 10,
    EF_FLIGHT_MISSION_WILD_WEASEL = 11,
    EF_FLIGHT_MISSION_ECM_ESCORT = 12,
    EF_FLIGHT_MISSION_SCRAMBLE = 13
};

enum {
    EF_TARGET_FLIGHT = 0,
    EF_TARGET_SITE = 1,
    EF_TARGET_NONE = 0xff
};

/* A flight: up to four aircraft that fly a list of waypoints together. The
 * table is at g_flights. */
typedef struct EF_PACKED ef_flight_group {
    uint8_t owner;                    /* +0x00, player whose machine runs a network flight */
    uint8_t name[20];                 /* +0x01, callsign and number */
    int16_t side;                     /* +0x15, 0, 1 or 2 */
    int16_t allegiance;               /* +0x17, the mission file's allegiance */
    uint8_t aircraft;                 /* +0x19, type, as in g_fuel_capacities */
    uint8_t mode;                     /* +0x1a, EF_MODE_... */
    uint8_t mission;                  /* +0x1b, EF_FLIGHT_MISSION_... */
    int16_t mission_group;            /* +0x1c, index in g_mission_groups */
    int16_t mission_flight;           /* +0x1e, number within the mission group */
    uint8_t active;                   /* +0x20, its units are simulated one by one, else it moves as a whole */
    uint8_t detected;                  /* +0x21, by the player's side; shown on the tactical display */
    int16_t intercepted_by;           /* +0x22, flight or 0xff */
    int16_t intercept_target;         /* +0x24, flight or ground site, or 0xff */
    uint8_t intercept_kind;           /* +0x26, EF_TARGET_... */
    double intercept_position[3];     /* +0x27, x, y and height of the target */
    uint8_t under_attack;             /* +0x3f, counts down */
    uint8_t unknown_40[8];            /* +0x40 */
    uint8_t search_timer;             /* +0x48 */
    uint8_t radar_on;                 /* +0x49 */
    uint8_t ecm_on;                   /* +0x4a */
    uint8_t unknown_4b;               /* +0x4b */
    uint8_t ecm_power;                /* +0x4c */
    uint8_t unknown_4d;               /* +0x4d */
    uint8_t start_count;              /* +0x4e, aircraft at the start */
    uint8_t count;                    /* +0x4f, aircraft left */
    int16_t units[7];                 /* +0x50, unit ids or 0xff, the leader first */
    uint8_t formation;                /* +0x5e, arrow, combat spread, echelon, line astern */
    uint8_t base;                     /* +0x5f, index in g_route_roster */
    uint8_t runway;                   /* +0x60 */
    double position[3];               /* +0x61, x, y and height in metres; up is negative */
    double speed;                     /* +0x79 */
    double heading;                   /* +0x81, radians */
    uint8_t keep_schedule;            /* +0x89, fly at the speed that arrives on time */
    ef_addr32 waypoints;              /* +0x8a, array of ef_waypoint */
    uint8_t waypoint;                 /* +0x8e, index of the current waypoint */
    uint8_t waypoint_count;           /* +0x8f */
    uint8_t departure;                /* +0x90, 0 taxiing, 1 taking off, 2 away from the base, 0xff parked */
    double last_fuel;                 /* +0x91, when last filled */
    double fuel;                      /* +0x99 */
    uint8_t loadout[20];              /* +0xa1, store class per station */
    ef_addr32 target_points;          /* +0xb5, where each aircraft attacks, or 0 */
    int16_t target;                   /* +0xb9, flight or ground site, or 0xff */
    uint8_t target_kind;              /* +0xbb, EF_TARGET_... */
    uint8_t attack_weapon;            /* +0xbc, store class */
    ef_addr32 attack_route;           /* +0xbd, or 0 */
    double attack_heading;            /* +0xc1 */
    uint8_t unknown_c9;               /* +0xc9 */
} ef_flight_group;

EF_STATIC_ASSERT(ef_flight_size, sizeof(ef_flight_group) == 0xca);
EF_STATIC_ASSERT(ef_flight_owner_off, offsetof(ef_flight_group, owner) == 0x00);
EF_STATIC_ASSERT(ef_flight_name_off, offsetof(ef_flight_group, name) == 0x01);
EF_STATIC_ASSERT(ef_flight_side_off, offsetof(ef_flight_group, side) == 0x15);
EF_STATIC_ASSERT(ef_flight_allegiance_off, offsetof(ef_flight_group, allegiance) == 0x17);
EF_STATIC_ASSERT(ef_flight_aircraft_off, offsetof(ef_flight_group, aircraft) == 0x19);
EF_STATIC_ASSERT(ef_flight_mode_off, offsetof(ef_flight_group, mode) == 0x1a);
EF_STATIC_ASSERT(ef_flight_mission_off, offsetof(ef_flight_group, mission) == 0x1b);
EF_STATIC_ASSERT(ef_flight_mission_group_off, offsetof(ef_flight_group, mission_group) == 0x1c);
EF_STATIC_ASSERT(ef_flight_mission_flight_off, offsetof(ef_flight_group, mission_flight) == 0x1e);
EF_STATIC_ASSERT(ef_flight_active_off, offsetof(ef_flight_group, active) == 0x20);
EF_STATIC_ASSERT(ef_flight_intercepted_by_off, offsetof(ef_flight_group, intercepted_by) == 0x22);
EF_STATIC_ASSERT(ef_flight_intercept_target_off, offsetof(ef_flight_group, intercept_target) == 0x24);
EF_STATIC_ASSERT(ef_flight_intercept_kind_off, offsetof(ef_flight_group, intercept_kind) == 0x26);
EF_STATIC_ASSERT(ef_flight_intercept_position_off, offsetof(ef_flight_group, intercept_position) == 0x27);
EF_STATIC_ASSERT(ef_flight_under_attack_off, offsetof(ef_flight_group, under_attack) == 0x3f);
EF_STATIC_ASSERT(ef_flight_search_timer_off, offsetof(ef_flight_group, search_timer) == 0x48);
EF_STATIC_ASSERT(ef_flight_radar_on_off, offsetof(ef_flight_group, radar_on) == 0x49);
EF_STATIC_ASSERT(ef_flight_ecm_on_off, offsetof(ef_flight_group, ecm_on) == 0x4a);
EF_STATIC_ASSERT(ef_flight_ecm_power_off, offsetof(ef_flight_group, ecm_power) == 0x4c);
EF_STATIC_ASSERT(ef_flight_start_count_off, offsetof(ef_flight_group, start_count) == 0x4e);
EF_STATIC_ASSERT(ef_flight_count_off, offsetof(ef_flight_group, count) == 0x4f);
EF_STATIC_ASSERT(ef_flight_units_off, offsetof(ef_flight_group, units) == 0x50);
EF_STATIC_ASSERT(ef_flight_formation_off, offsetof(ef_flight_group, formation) == 0x5e);
EF_STATIC_ASSERT(ef_flight_base_off, offsetof(ef_flight_group, base) == 0x5f);
EF_STATIC_ASSERT(ef_flight_runway_off, offsetof(ef_flight_group, runway) == 0x60);
EF_STATIC_ASSERT(ef_flight_position_off, offsetof(ef_flight_group, position) == 0x61);
EF_STATIC_ASSERT(ef_flight_speed_off, offsetof(ef_flight_group, speed) == 0x79);
EF_STATIC_ASSERT(ef_flight_heading_off, offsetof(ef_flight_group, heading) == 0x81);
EF_STATIC_ASSERT(ef_flight_keep_schedule_off, offsetof(ef_flight_group, keep_schedule) == 0x89);
EF_STATIC_ASSERT(ef_flight_waypoints_off, offsetof(ef_flight_group, waypoints) == 0x8a);
EF_STATIC_ASSERT(ef_flight_waypoint_off, offsetof(ef_flight_group, waypoint) == 0x8e);
EF_STATIC_ASSERT(ef_flight_waypoint_count_off, offsetof(ef_flight_group, waypoint_count) == 0x8f);
EF_STATIC_ASSERT(ef_flight_departure_off, offsetof(ef_flight_group, departure) == 0x90);
EF_STATIC_ASSERT(ef_flight_last_fuel_off, offsetof(ef_flight_group, last_fuel) == 0x91);
EF_STATIC_ASSERT(ef_flight_fuel_off, offsetof(ef_flight_group, fuel) == 0x99);
EF_STATIC_ASSERT(ef_flight_loadout_off, offsetof(ef_flight_group, loadout) == 0xa1);
EF_STATIC_ASSERT(ef_flight_target_points_off, offsetof(ef_flight_group, target_points) == 0xb5);
EF_STATIC_ASSERT(ef_flight_target_off, offsetof(ef_flight_group, target) == 0xb9);
EF_STATIC_ASSERT(ef_flight_target_kind_off, offsetof(ef_flight_group, target_kind) == 0xbb);
EF_STATIC_ASSERT(ef_flight_attack_weapon_off, offsetof(ef_flight_group, attack_weapon) == 0xbc);
EF_STATIC_ASSERT(ef_flight_attack_route_off, offsetof(ef_flight_group, attack_route) == 0xbd);
EF_STATIC_ASSERT(ef_flight_attack_heading_off, offsetof(ef_flight_group, attack_heading) == 0xc1);

/* The flight with this (signed) index. */
#define EF_FLIGHT_GROUP(index) ((ef_flight_group *)ef_guest_memory_ptr( \
    g_flights + (uint32_t)((int32_t)(index) * (int32_t)sizeof(ef_flight_group))))

/* Whether member N of FLIGHT is UNIT, an int16_t. The original compares the
 * zero-extended id with the sign-extended unit, so a negative unit never
 * matches; written out, because OpenWatcom reduces the plain comparison to
 * 16 bits. */
#define EF_FLIGHT_MEMBER_IS(flight, n, unit) ((unit) >= 0 && (flight)->units[n] == (unit))

/* Kinds of waypoints. The cockpit shows 3 to 7 as P, I, T, L and R. */
enum {
    EF_WAYPOINT_MOVE = 1,
    EF_WAYPOINT_PATROL = 2,
    EF_WAYPOINT_PATROL_LOOP = 3,
    EF_WAYPOINT_INGRESS = 4,
    EF_WAYPOINT_TARGET = 5,
    EF_WAYPOINT_LAND = 6,
    EF_WAYPOINT_REFUEL = 7
};

typedef struct EF_PACKED ef_waypoint {
    int32_t x;                        /* in map units of 8 feet */
    int32_t y;
    double height;                    /* metres, up is negative; 0 for none */
    int16_t time[3];                  /* hour, minute, second; -1 for none */
    int16_t time_ticks;               /* +0x16 */
    uint8_t kind;                     /* EF_WAYPOINT_... */
} ef_waypoint;

EF_STATIC_ASSERT(waypoint_height_off, offsetof(ef_waypoint, height) == 8);
EF_STATIC_ASSERT(waypoint_time_off, offsetof(ef_waypoint, time) == 0x10);
EF_STATIC_ASSERT(waypoint_kind_off, offsetof(ef_waypoint, kind) == 0x18);
EF_STATIC_ASSERT(waypoint_size, sizeof(ef_waypoint) == 25);

/* Waypoint INDEX of FLIGHT, and the one it flies to now. */
#define EF_WAYPOINT(flight, index) \
    ((ef_waypoint *)ef_guest_memory_ptr((flight)->waypoints) + (index))
#define EF_CURRENT_WAYPOINT(flight) EF_WAYPOINT(flight, (flight)->waypoint)

/* A mission group: up to eight flights that carry out a mission together.
 * The table is at g_mission_groups. */
typedef struct EF_PACKED ef_mission_group {
    uint8_t ground_based;
    int16_t flights[8];              /* 0xff for none */
} ef_mission_group;
EF_STATIC_ASSERT(ef_mission_group_size, sizeof(ef_mission_group) == 0x11);
EF_STATIC_ASSERT(ef_mission_group_flights_off, offsetof(ef_mission_group, flights) == 1);

/* Flight weapon table. The stage list precedes the names and shape
 * handles loaded at 0x87700. The target class at 0x12bc94 is part
 * of the same row. */
typedef struct EF_PACKED ef_weapon_type {
    ef_addr32 stages;                /* +0x00 */
    ef_addr32 name;                  /* +0x04 */
    ef_addr32 short_name;            /* +0x08 */
    ef_addr32 pylon_name;            /* +0x0c */
    ef_addr32 shape_name;            /* +0x10 */
    ef_addr32 page_name;             /* +0x14 */
    ef_addr32 alternate_names[3];    /* +0x18 */
    uint16_t pylon_shape;            /* +0x24 */
    uint16_t shape;                  /* +0x26 */
    int16_t page;                    /* +0x28 */
    uint16_t alternate_shapes[3];    /* +0x2a */
    uint8_t target_class;            /* +0x30, 1 air, 2 ground, 4 nothing */
    uint8_t unknown_31[2];           /* +0x31 */
    uint8_t guidance;                /* +0x33, 4 = none */
    uint8_t unknown_34;              /* +0x34 */
    double mass;                     /* +0x35 */
    uint8_t unknown_3d[2];           /* +0x3d */
    int32_t range;                   /* +0x3f, in map units of 8 feet */
    uint8_t smoke;                   /* +0x43 */
    float drag;                      /* +0x44 */
    uint8_t unknown_48;              /* +0x48 */
    double load_limit;               /* +0x49 */
    double alternate_drag;           /* +0x51 */
    double drag_coefficient;         /* +0x59 */
    double turn_coefficient;         /* +0x61 */
    double thrust;                   /* +0x69 */
    double seeker_angle;             /* +0x71, degrees */
    uint8_t unknown_79[0x18];        /* +0x79 */
} ef_weapon_type;
EF_STATIC_ASSERT(ef_weapon_type_stages_off, offsetof(ef_weapon_type, stages) == 0x00);
EF_STATIC_ASSERT(ef_weapon_type_name_off, offsetof(ef_weapon_type, name) == 0x04);
EF_STATIC_ASSERT(ef_weapon_type_short_name_off, offsetof(ef_weapon_type, short_name) == 0x08);
EF_STATIC_ASSERT(ef_weapon_type_pylon_name_off, offsetof(ef_weapon_type, pylon_name) == 0x0c);
EF_STATIC_ASSERT(ef_weapon_type_shape_name_off, offsetof(ef_weapon_type, shape_name) == 0x10);
EF_STATIC_ASSERT(ef_weapon_type_page_name_off, offsetof(ef_weapon_type, page_name) == 0x14);
EF_STATIC_ASSERT(ef_weapon_type_alternate_names_off, offsetof(ef_weapon_type, alternate_names) == 0x18);
EF_STATIC_ASSERT(ef_weapon_type_pylon_shape_off, offsetof(ef_weapon_type, pylon_shape) == 0x24);
EF_STATIC_ASSERT(ef_weapon_type_shape_off, offsetof(ef_weapon_type, shape) == 0x26);
EF_STATIC_ASSERT(ef_weapon_type_page_off, offsetof(ef_weapon_type, page) == 0x28);
EF_STATIC_ASSERT(ef_weapon_type_alternate_shapes_off, offsetof(ef_weapon_type, alternate_shapes) == 0x2a);
EF_STATIC_ASSERT(ef_weapon_type_target_class_off, offsetof(ef_weapon_type, target_class) == 0x30);
EF_STATIC_ASSERT(ef_weapon_type_unknown_31_off, offsetof(ef_weapon_type, unknown_31) == 0x31);
EF_STATIC_ASSERT(ef_weapon_type_guidance_off, offsetof(ef_weapon_type, guidance) == 0x33);
EF_STATIC_ASSERT(ef_weapon_type_unknown_34_off, offsetof(ef_weapon_type, unknown_34) == 0x34);
EF_STATIC_ASSERT(ef_weapon_type_mass_off, offsetof(ef_weapon_type, mass) == 0x35);
EF_STATIC_ASSERT(ef_weapon_type_unknown_3d_off, offsetof(ef_weapon_type, unknown_3d) == 0x3d);
EF_STATIC_ASSERT(ef_weapon_type_range_off, offsetof(ef_weapon_type, range) == 0x3f);
EF_STATIC_ASSERT(ef_weapon_type_smoke_off, offsetof(ef_weapon_type, smoke) == 0x43);
EF_STATIC_ASSERT(ef_weapon_type_drag_off, offsetof(ef_weapon_type, drag) == 0x44);
EF_STATIC_ASSERT(ef_weapon_type_unknown_48_off, offsetof(ef_weapon_type, unknown_48) == 0x48);
EF_STATIC_ASSERT(ef_weapon_type_load_limit_off, offsetof(ef_weapon_type, load_limit) == 0x49);
EF_STATIC_ASSERT(ef_weapon_type_alternate_drag_off, offsetof(ef_weapon_type, alternate_drag) == 0x51);
EF_STATIC_ASSERT(ef_weapon_type_drag_coefficient_off, offsetof(ef_weapon_type, drag_coefficient) == 0x59);
EF_STATIC_ASSERT(ef_weapon_type_turn_coefficient_off, offsetof(ef_weapon_type, turn_coefficient) == 0x61);
EF_STATIC_ASSERT(ef_weapon_type_thrust_off, offsetof(ef_weapon_type, thrust) == 0x69);
EF_STATIC_ASSERT(ef_weapon_type_seeker_angle_off, offsetof(ef_weapon_type, seeker_angle) == 0x71);
EF_STATIC_ASSERT(ef_weapon_type_unknown_79_off, offsetof(ef_weapon_type, unknown_79) == 0x79);
EF_STATIC_ASSERT(ef_weapon_type_size, sizeof(ef_weapon_type) == 0x91);

/* A player of a network game, 27 bytes each at 0x1a5c30. The record holds the
 * unit that player flies and where it was last seen. */
typedef struct EF_PACKED ef_network_player {
    int16_t unit;                    /* or 0xff */
    uint8_t ready;                   /* +0x02 */
    double position[3];              /* +0x03 */
} ef_network_player;
EF_STATIC_ASSERT(ef_network_player_size, sizeof(ef_network_player) == 0x1b);
EF_STATIC_ASSERT(ef_network_player_position_off, offsetof(ef_network_player, position) == 3);

/* A flak burst, 22 bytes; twenty of them at 0x19b980. */
typedef struct EF_PACKED ef_flak_burst {
    int16_t position[3];
    int16_t page;                    /* +0x06, page shown now */
    int16_t pages[5];                /* +0x08, pages to choose from */
    ef_addr32 next;                  /* +0x12 */
} ef_flak_burst;
EF_STATIC_ASSERT(ef_flak_burst_next_off, offsetof(ef_flak_burst, next) == 0x12);
EF_STATIC_ASSERT(ef_flak_burst_size, sizeof(ef_flak_burst) == 0x16);

/* The fuel an aircraft type carries, part of its 0xe5-byte type record
 * from +0x71 on (0x1285d5). */
typedef struct EF_PACKED ef_fuel_capacity {
    double internal_fuel;
    double centreline_tank;
    double wing_tank;
    double other_wing_tank;          /* +0x18 */
    uint8_t unknown_20[0xc5];
} ef_fuel_capacity;
EF_STATIC_ASSERT(ef_fuel_capacity_size, sizeof(ef_fuel_capacity) == 0xe5);
EF_STATIC_ASSERT(ef_fuel_capacity_centreline_off, offsetof(ef_fuel_capacity, centreline_tank) == 0x08);
EF_STATIC_ASSERT(ef_fuel_capacity_wing_off, offsetof(ef_fuel_capacity, wing_tank) == 0x10);
EF_STATIC_ASSERT(ef_fuel_capacity_other_wing_off, offsetof(ef_fuel_capacity, other_wing_tank) == 0x18);

#endif
