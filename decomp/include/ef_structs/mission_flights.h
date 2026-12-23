/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_MISSION_FLIGHTS_H
#define EF_STRUCTS_MISSION_FLIGHTS_H

#include "ef_types.h"

/* The type of a mission. The names are those of the campaign files (table at
 * 0x132e6c). */
enum {
    EF_MISSION_NONE = 0,
    EF_MISSION_INTC = 1,
    EF_MISSION_CAP = 2,
    EF_MISSION_CAS = 3,
    EF_MISSION_RESCAP = 4,
    EF_MISSION_AWACS_KILL = 5,
    EF_MISSION_AF_KILL = 6,
    EF_MISSION_SEAD = 7,
    EF_MISSION_WILD_WEASEL = 8,
    EF_MISSION_NCONV_KILL = 9,
    EF_MISSION_INTERD = 10,
    EF_MISSION_ANTI_ARMOUR = 11,
    EF_MISSION_BATTLEFIELD_AIR_INTERD = 12,
    EF_MISSION_LAND_SUPPLY = 13,
    EF_MISSION_SEA_SUPPLY = 14,
    EF_MISSION_AWACS_PATROL = 15,
    EF_MISSION_REFUELLER_PATROL = 16,
    EF_MISSION_JSTARS_PATROL = 17,
    EF_MISSION_JSTARS_KILL = 18,
    EF_MISSION_REFUELLER_KILL = 19,
    EF_MISSION_AIR_DEFENSE = 20,
    EF_MISSION_CAPTURE_BASE = 21,
    EF_MISSION_CARRIER = 22,
    EF_MISSION_SEA_KILL = 23,
    EF_MISSION_LAND_KILL = 24,
    EF_MISSION_FERRY = 25,
    EF_MISSION_SCRAMBLE = 26,
    EF_MISSION_ANTI_PLAYER_AA = 27,
    EF_MISSION_ANTI_PLAYER_SA = 28,
    EF_MISSION_ANTI_PLAYER_SAS = 29
};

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

/* The kinds of target areas and of their parts, named after the table at
 * 0x132fb4. The last two are no targets but free places in an area where
 * an air defence unit can stand; ports and dams do not use the reserved
 * ones. */
enum {
    EF_TARGET_EWR_SITE = 0x0,
    EF_TARGET_GLOBES = 0x1,
    EF_TARGET_DISHES = 0x2,
    EF_TARGET_DIRECTIONAL_RADAR = 0x3,
    EF_TARGET_CONTROL_BUILDING = 0x4,
    EF_TARGET_C4_TYPE = 0x5,
    EF_TARGET_HQ_BUILDING = 0x6,
    EF_TARGET_COMMAND_VEHICLE = 0x7,
    EF_TARGET_COMMAND_BUNKER = 0x8,
    EF_TARGET_COMMS_BUILDING = 0x9,
    EF_TARGET_GLOBE_ARRAY = 0xa,
    EF_TARGET_SUPPLY_DUMP = 0xb,
    EF_TARGET_ACCESS_ROAD = 0xc,
    EF_TARGET_HARDENED_WAREHOUSE = 0xd,
    EF_TARGET_CAMOUFLAGED_WAREHOUSE = 0xe,
    EF_TARGET_SMALL_WAREHOUSE = 0xf,
    EF_TARGET_LARGE_WAREHOUSE = 0x10,
    EF_TARGET_MUNITIONS_BUILDING = 0x11,
    EF_TARGET_STACKED_CONTAINERS = 0x12,
    EF_TARGET_CHOKE_POINT = 0x13,
    EF_TARGET_ROAD_RAIL_BRIDGE = 0x14,
    EF_TARGET_ROAD_BRIDGE = 0x15,
    EF_TARGET_RAIL_BRIDGE = 0x16,
    EF_TARGET_ROAD_TUNNEL = 0x17,
    EF_TARGET_RAIL_TUNNEL = 0x18,
    EF_TARGET_BRIDGING_VEHICLES = 0x19,
    EF_TARGET_ROAD_JUNCTION = 0x1a,
    EF_TARGET_RAIL_CROSSING = 0x1b,
    EF_TARGET_SHELTERED_TERMINUS = 0x1c,
    EF_TARGET_POLITICAL_INDUSTRIAL = 0x1d,
    EF_TARGET_TILE_ROOF_BUILDING = 0x1e,
    EF_TARGET_MULTI_STOREY_OFFICES = 0x1f,
    EF_TARGET_SMALL_FACTORY = 0x20,
    EF_TARGET_LARGE_FACTORY = 0x21,
    EF_TARGET_POWER_STATION_TOWERS = 0x22,
    EF_TARGET_FACTORY_CHIMNEYS = 0x23,
    EF_TARGET_TOWN_BUILDING = 0x24,
    EF_TARGET_CITY_BUILDING = 0x25,
    EF_TARGET_POL_TYPE = 0x26,
    EF_TARGET_OIL_REFINERY = 0x27,
    EF_TARGET_OIL_CONTAINERS = 0x28,
    EF_TARGET_PUMPING_STATION = 0x29,
    EF_TARGET_OILRIGS = 0x2a,
    EF_TARGET_POWER_STATION = 0x2b,
    EF_TARGET_CYLINDRICAL_VESSELS = 0x2c,
    EF_TARGET_CONNECTING_PIPE = 0x2d,
    EF_TARGET_NUCLEAR_POWER_BUILDING = 0x2e,
    EF_TARGET_COOLING_TOWER = 0x2f,
    EF_TARGET_MINERAL_BURN_BUILDING = 0x30,
    EF_TARGET_AIRFIELD = 0x31,
    EF_TARGET_HAS2 = 0x32,
    EF_TARGET_HANGAR8 = 0x33,
    EF_TARGET_HANGAR4 = 0x34,
    EF_TARGET_CONTROL_TOWER = 0x35,
    EF_TARGET_APRON = 0x36,
    EF_TARGET_RUNWAY = 0x37,
    EF_TARGET_DISPERSED = 0x38,
    EF_TARGET_AIR_DEFENSE = 0x39,
    EF_TARGET_SA_6 = 0x3a,
    EF_TARGET_SA_11 = 0x3b,
    EF_TARGET_PATRIOT = 0x3c,
    EF_TARGET_RAPIER = 0x3d,
    EF_TARGET_MARCONI_S723 = 0x3e,
    EF_TARGET_MARCONI_S373 = 0x3f,
    EF_TARGET_M_163_VULCAN = 0x40,
    EF_TARGET_ZSU_23_4_SHILKA = 0x41,
    EF_TARGET_T80 = 0x42,
    EF_TARGET_BRIDGING_VEHICLE = 0x43,
    EF_TARGET_ARTILLERY_UNIT = 0x44,
    EF_TARGET_GROUND_FORCE = 0x45,
    EF_TARGET_TROOPS = 0x46,
    EF_TARGET_ECM_FORCE = 0x47,
    EF_TARGET_MOBILE_BRIDGE = 0x48,
    EF_TARGET_PORT = 0x49,
    EF_TARGET_FORTIFIED_MARINER = 0x4a,
    EF_TARGET_QUAY = 0x4b,
    EF_TARGET_POL_PLATFORM = 0x4c,
    EF_TARGET_DOCKSIDE_CRANE = 0x4d,
    EF_TARGET_DRY_DOCK = 0x4e,
    EF_TARGET_DAM = 0x4f,
    EF_TARGET_DAM_SLUICE_CONTROL = 0x50,
    EF_TARGET_DAM_GENERATION_PLANT = 0x51,
    EF_TARGET_TENT = 0x52,
    EF_TARGET_POLITICAL_BUILDING = 0x53,
    EF_TARGET_HOSPITAL = 0x54,
    EF_TARGET_CHURCH = 0x55,
    EF_TARGET_OIL_AND_SUPPLY_DUMP = 0x56,
    EF_TARGET_TRIPLE_A = 0x57,
    EF_TARGET_SAM_SITE = 0x58,
    EF_TARGET_SUPPLY_UNIT = 0x59,
    EF_TARGET_TRUCK = 0x5a,
    EF_TARGET_BMP_1 = 0x5b,
    EF_TARGET_CHALLENGER = 0x5c,
    EF_TARGET_D_30 = 0x5d,
    EF_TARGET_M198 = 0x5e,
    EF_TARGET_MLRS = 0x5f,
    EF_TARGET_M110 = 0x60,
    EF_TARGET_M1973 = 0x61,
    EF_TARGET_RM70 = 0x62,
    EF_TARGET_ROLAND = 0x63,
    EF_TARGET_WARRIOR = 0x64,
    EF_TARGET_AWACS_TYPE = 0x65,
    EF_TARGET_JSTARS_TYPE = 0x66,
    EF_TARGET_REFUELLER_TYPE = 0x67,
    EF_TARGET_AA_TYPE = 0x68,
    EF_TARGET_NAVY_GROUP = 0x69,
    EF_TARGET_RESERVED_SITE = 0xfe,
    EF_TARGET_DEFENCE_SITE = 0xff
};

/* A part of a target area, 21 bytes. A strike flight keeps copies of them
 * as its targets, one for every aircraft. */
typedef struct EF_PACKED ef_mission_target {
    uint8_t kind;                    /* EF_TARGET_... */
    ef_addr32 name;                  /* +1, string or 0 */
    uint8_t health;                  /* +5, percent */
    uint8_t value;                   /* +6, by its kind, 0 if it is no target */
    int16_t x;                       /* +7, offset within the target area */
    int16_t y;
    int16_t height;
    int16_t reserved_d;
    int16_t reserved_f;
    uint16_t heading;                /* +0x11, degrees */
    uint8_t reserved_13;
    uint8_t uses;                    /* +0x14, flights planned against it */
} ef_mission_target;

EF_STATIC_ASSERT(mission_target_health_off, offsetof(ef_mission_target, health) == 5);
EF_STATIC_ASSERT(mission_target_x_off, offsetof(ef_mission_target, x) == 7);
EF_STATIC_ASSERT(mission_target_heading_off, offsetof(ef_mission_target, heading) == 0x11);
EF_STATIC_ASSERT(mission_target_size, sizeof(ef_mission_target) == 21);

/* A flight of a planned mission. The missions keep an array of
 * them; the campaign map shows the one at g_current_map_record. */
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

/* What the flights of a mission are; the first word after MISSION in the
 * campaign files. */
enum {
    EF_MISSION_KIND_PLANE = 0,
    EF_MISSION_KIND_SHIP = 1,
    EF_MISSION_KIND_GROUND = 2       /* GBASED */
};

/* A mission of the campaign, 27 bytes. They form the list g_campaign_groups;
 * other code calls them groups. */
typedef struct EF_PACKED ef_mission {
    ef_addr32 previous;
    ef_addr32 next;                  /* +4 */
    uint8_t reserved_8;
    uint8_t kind;                    /* +9, EF_MISSION_KIND_... */
    uint8_t type;                    /* +0xa, EF_MISSION_... */
    uint8_t side;                    /* +0xb, NATO, RUSSIAN ... */
    uint8_t status;                  /* +0xc, OK, DEAD ... */
    uint8_t reserved_d;
    int16_t base;                    /* +0xe, index of the air base or -1 */
    int16_t number;                  /* +0x10, index in the list */
    uint8_t flight_count;            /* +0x12 */
    ef_addr32 flights;               /* +0x13, array of ef_mission_flight */
    uint16_t has_awacs;              /* +0x17, an AWACS patrol is on the list */
    uint16_t has_jstars;             /* +0x19, a JSTARS patrol is on the list */
} ef_mission;

EF_STATIC_ASSERT(mission_kind_off, offsetof(ef_mission, kind) == 9);
EF_STATIC_ASSERT(mission_base_off, offsetof(ef_mission, base) == 0xe);
EF_STATIC_ASSERT(mission_number_off, offsetof(ef_mission, number) == 0x10);
EF_STATIC_ASSERT(mission_flights_off, offsetof(ef_mission, flights) == 0x13);
EF_STATIC_ASSERT(mission_has_awacs_off, offsetof(ef_mission, has_awacs) == 0x17);
EF_STATIC_ASSERT(mission_size, sizeof(ef_mission) == 0x1b);

/* The mission or flight at guest address ADDRESS, flight INDEX of the mission MISSION,
 * and waypoint and target INDEX of FLIGHT (a pointer). */
#define EF_MISSION(address) ((ef_mission *)ef_guest_memory_ptr(address))
#define EF_MISSION_FLIGHT_AT(address) \
    ((ef_mission_flight *)ef_guest_memory_ptr(address))
#define EF_MISSION_FLIGHT(mission, index) \
    (EF_MISSION_FLIGHT_AT(EF_MISSION(mission)->flights) + (index))
#define EF_MISSION_WAYPOINT(flight, index) \
    ((ef_mission_waypoint *)ef_guest_memory_ptr((flight)->waypoints) + (index))
#define EF_MISSION_TARGET(flight, index) \
    ((ef_mission_target *)ef_guest_memory_ptr((flight)->targets) + (index))

#endif
