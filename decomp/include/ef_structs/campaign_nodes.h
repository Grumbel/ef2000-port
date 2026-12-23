/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_CAMPAIGN_NODES_H
#define EF_STRUCTS_CAMPAIGN_NODES_H

#include "ef_types.h"
#include "ef_structs/mission_flights.h"

/* A target area: an airfield, port, bridge, town and so on, with the parts
 * that can be hit (list g_campaign_targets). Read from norway.trg; the
 * campaign files (SSNAME) hold its side, supply and the health of the parts. */
typedef struct EF_PACKED ef_campaign_target_area {
    ef_addr32 previous;
    ef_addr32 next;                  /* +4 */
    uint8_t reserved_8;
    uint8_t side;                    /* +9, that of the territory it is in */
    uint8_t country;                 /* +0xa, by the map at 0x13474a */
    uint8_t type;                    /* +0xb, EF_TARGET_... */
    ef_addr32 name;                  /* +0xc */
    ef_addr32 shape_name;            /* +0x10, the page with its shapes */
    uint16_t angle;                  /* +0x14, 0, 90, 180 or 270 */
    ef_mission_position position;    /* +0x16 */
    int16_t grid_cell;               /* +0x28, in a grid of 10 by 10 */
    int16_t part_count;              /* +0x2a */
    ef_addr32 parts;                 /* +0x2c, array of ef_mission_target */
    uint8_t mission_count;           /* +0x30, missions planned against it */
    uint8_t reserved_31;
    int16_t supply;                  /* +0x32 */
    int16_t supply_used;             /* +0x34, half the supply at first */
    uint16_t active;                 /* +0x36, a base can be used */
} ef_campaign_target_area;
EF_STATIC_ASSERT(ef_campaign_target_type_off, offsetof(ef_campaign_target_area, type) == 0xb);
EF_STATIC_ASSERT(ef_campaign_target_position_off, offsetof(ef_campaign_target_area, position) == 0x16);
EF_STATIC_ASSERT(ef_campaign_target_parts_off, offsetof(ef_campaign_target_area, parts) == 0x2c);
EF_STATIC_ASSERT(ef_campaign_target_supply_off, offsetof(ef_campaign_target_area, supply) == 0x32);
EF_STATIC_ASSERT(ef_campaign_target_size, sizeof(ef_campaign_target_area) == 0x38);

/* The state of a unit, mission or flight. The names are those of the campaign
 * files (table at 0x13336c). */
enum {
    EF_STATUS_OK = 0,
    EF_STATUS_DEAD = 1,
    EF_STATUS_CRIPPLED = 2,
    EF_STATUS_DISABLED = 3,
    EF_STATUS_DAMAGED = 4,
    EF_STATUS_NO_RESULT = 5,
    EF_STATUS_UNKNOWN = 6,
    EF_STATUS_RESERVED = 7,
    EF_STATUS_ABORT = 8,
    EF_STATUS_COMPLETE = 9
};

/* The pilot of a unit, 22 bytes (PIL in the campaign files). */
typedef struct EF_PACKED ef_campaign_pilot {
    ef_addr32 name;
    uint8_t position;                /* +4, place in the flight */
    uint8_t reserved_5[4];
    uint8_t missions;                /* +9, number of missions he is planned for */
    int16_t results;                 /* +0xa, weapon results of his */
    int16_t plane_results;           /* +0xc, those against aircraft */
    int16_t area_results;            /* +0xe, those against target areas */
    int16_t plane_score;
    int16_t combined_score;
    int16_t results_band;            /* +0x14, results / 10 + 1 */
} ef_campaign_pilot;
EF_STATIC_ASSERT(ef_campaign_pilot_results_off, offsetof(ef_campaign_pilot, results) == 0xa);
EF_STATIC_ASSERT(ef_campaign_pilot_size, sizeof(ef_campaign_pilot) == 0x16);

/* A mobile unit: one aircraft, ship or ground vehicle (MOB in the campaign
 * files, list g_campaign_mobiles). It can be planned for up to four
 * missions. */
typedef struct EF_PACKED ef_campaign_mobile {
    ef_addr32 previous;
    ef_addr32 next;                  /* +4 */
    uint8_t reserved_8;
    uint16_t assigned;               /* +9, planned for a mission */
    uint8_t kind;                    /* +0xb, EF_MISSION_KIND_... */
    uint8_t type;                    /* +0xc, aircraft, ship or vehicle */
    uint8_t status;                  /* +0xd, EF_STATUS_... */
    uint8_t side;                    /* +0xe */
    ef_addr32 name;                  /* +0xf */
    uint16_t number;                 /* +0x13, index in the list */
    uint8_t health;                  /* +0x15, percent */
    uint8_t repair;                  /* +0x16, crippled, repaired by the next event */
    uint16_t mission_count;          /* +0x17 */
    int16_t missions[4];             /* +0x19, mission numbers or -1 */
    int16_t flights[4];              /* +0x21, the flights in these missions */
    int16_t positions[4];            /* +0x29, the places in these flights */
    int16_t base;                    /* +0x31, number of the base or -1 */
    int16_t reserved_33[4];
    ef_mission_position position;    /* +0x3b */
    ef_addr32 pilot;                 /* +0x4d, ef_campaign_pilot */
    int16_t weapon_load;             /* +0x51, by its type and target; half of it
                                      * counts as weapon results */
    uint16_t reserved_53;
} ef_campaign_mobile;
EF_STATIC_ASSERT(ef_campaign_mobile_assigned_off, offsetof(ef_campaign_mobile, assigned) == 9);
EF_STATIC_ASSERT(ef_campaign_mobile_number_off, offsetof(ef_campaign_mobile, number) == 0x13);
EF_STATIC_ASSERT(ef_campaign_mobile_missions_off, offsetof(ef_campaign_mobile, missions) == 0x19);
EF_STATIC_ASSERT(ef_campaign_mobile_base_off, offsetof(ef_campaign_mobile, base) == 0x31);
EF_STATIC_ASSERT(ef_campaign_mobile_position_off, offsetof(ef_campaign_mobile, position) == 0x3b);
EF_STATIC_ASSERT(ef_campaign_mobile_pilot_off, offsetof(ef_campaign_mobile, pilot) == 0x4d);
EF_STATIC_ASSERT(ef_campaign_mobile_size, sizeof(ef_campaign_mobile) == 0x55);

/* A take-off or landing slot of a base (TIMESLOT in the campaign files). */
typedef struct EF_PACKED ef_campaign_slot {
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t action;                  /* EF_ACTION_..., none if it is free */
    uint8_t mission_type;            /* EF_MISSION_... */
    int16_t mission;
    int16_t flight;
} ef_campaign_slot;
EF_STATIC_ASSERT(ef_campaign_slot_mission_off, offsetof(ef_campaign_slot, mission) == 5);
EF_STATIC_ASSERT(ef_campaign_slot_size, sizeof(ef_campaign_slot) == 9);

/* An airfield, port or other base (BASE in the campaign files, list
 * g_campaign_bases). It is made from the target area at its position. The
 * four lists hold a byte for each type of unit. */
typedef struct EF_PACKED ef_campaign_base {
    ef_addr32 previous;
    ef_addr32 next;                  /* +4 */
    uint8_t reserved_8;
    int16_t number;                  /* +9, index in the list */
    uint8_t side;                    /* +0xb */
    uint8_t type;                    /* +0xc, EF_TARGET_... */
    ef_addr32 name;                  /* +0xd */
    ef_mission_position position;    /* +0x11 */
    int16_t supply;                  /* +0x23, less one for every unit sent out */
    int16_t supply_used;             /* +0x25, half the supply at first */
    double weight;                   /* +0x27, share of the enemy bases in range */
    uint8_t reserved_2f;
    int16_t unit_types;              /* +0x30, size of the next two lists */
    uint8_t unit_count;              /* +0x32, aircraft and ships, at most 0x31 */
    ef_addr32 units;                 /* +0x33, aircraft or ships of each type */
    ef_addr32 units_used;            /* +0x37, those out on missions */
    int16_t ground_types;            /* +0x3b */
    uint8_t ground_count;            /* +0x3d */
    ef_addr32 ground_units;          /* +0x3e */
    ef_addr32 ground_units_used;     /* +0x42 */
    int16_t runways;                 /* +0x46, usable runways or docks */
    int16_t slot_count;              /* +0x48 */
    ef_addr32 slots;                 /* +0x4a, array of ef_campaign_slot */
    uint16_t stance;                 /* +0x4e, from its side; 1 without and 2 with
                                      * an enemy airfield near it */
    int16_t active;                  /* +0x50 */
    uint8_t is_virtual;              /* +0x52, not made from a target area */
} ef_campaign_base;
EF_STATIC_ASSERT(ef_campaign_base_number_off, offsetof(ef_campaign_base, number) == 9);
EF_STATIC_ASSERT(ef_campaign_base_position_off, offsetof(ef_campaign_base, position) == 0x11);
EF_STATIC_ASSERT(ef_campaign_base_supply_off, offsetof(ef_campaign_base, supply) == 0x23);
EF_STATIC_ASSERT(ef_campaign_base_weight_off, offsetof(ef_campaign_base, weight) == 0x27);
EF_STATIC_ASSERT(ef_campaign_base_unit_types_off, offsetof(ef_campaign_base, unit_types) == 0x30);
EF_STATIC_ASSERT(ef_campaign_base_ground_types_off, offsetof(ef_campaign_base, ground_types) == 0x3b);
EF_STATIC_ASSERT(ef_campaign_base_slots_off, offsetof(ef_campaign_base, slots) == 0x4a);
EF_STATIC_ASSERT(ef_campaign_base_size, sizeof(ef_campaign_base) == 0x53);

/* The target area, mobile unit, pilot or base at guest address ADDRESS, part
 * INDEX of the target area AREA and slot INDEX of the base BASE. */
#define EF_AREA(address) ((ef_campaign_target_area *)ef_guest_memory_ptr(address))
#define EF_AREA_PART(area, index) \
    ((ef_mission_target *)ef_guest_memory_ptr(EF_AREA(area)->parts) + (index))
#define EF_PART(address) ((ef_mission_target *)ef_guest_memory_ptr(address))
#define EF_MOBILE(address) ((ef_campaign_mobile *)ef_guest_memory_ptr(address))
#define EF_PILOT(address) ((ef_campaign_pilot *)ef_guest_memory_ptr(address))
#define EF_BASE(address) ((ef_campaign_base *)ef_guest_memory_ptr(address))
#define EF_BASE_SLOT(base, index) \
    ((ef_campaign_slot *)ef_guest_memory_ptr(EF_BASE(base)->slots) + (index))

/* The sides of a campaign (names in the table at 0x132f5c). Only the first
 * six have a record. */
enum {
    EF_SIDE_NATO = 0,
    EF_SIDE_RUSSIAN = 1,
    EF_SIDE_SWEDISH = 2,
    EF_SIDE_FINNISH = 3,
    EF_SIDE_BALTIC = 4,
    EF_SIDE_DANISH = 5,
    EF_SIDE_NORWEGIAN = 6,
    EF_SIDE_US = 7,
    EF_SIDE_UK = 8,
    EF_SIDE_DISPUTED = 9,
    EF_SIDE_NONE = 10                /* NO_ALLEGIANCE */
};

/* What a side does about its enemies, see side_plans_mission_type. The game
 * tells apart 0 (no such missions), 1 (close air support at most), 2 (all
 * missions) and 3 (as 1). */
enum { EF_STANCE_ATTACK = 2 };

/* A side of the campaign (list g_campaign_sides). The first three arrays hold
 * a signed byte for each side: below 0 for an enemy, 0 for a neutral side,
 * above 0 for a friend. A changed relation lasts until its timer runs out. */
typedef struct EF_PACKED ef_campaign_side {
    ef_addr32 previous;
    ef_addr32 next;                  /* +4 */
    uint8_t reserved_8;
    int16_t count;                   /* +9, number of sides */
    uint8_t side;                    /* +0xb, EF_SIDE_... */
    ef_addr32 relations;             /* +0xc, EF_RELATION_... */
    ef_addr32 relation_timers;       /* +0x10, campaign events left */
    ef_addr32 normal_relations;      /* +0x14 */
    ef_addr32 target_missions;       /* +0x18, int16_t[24], missions planned
                                      * against an area of each kind */
    int16_t reserved_1c[9];
    uint8_t stance;                  /* +0x2e, EF_STANCE_... */
    uint8_t reserved_2f[2];
} ef_campaign_side;
EF_STATIC_ASSERT(ef_campaign_side_size, sizeof(ef_campaign_side) == 0x31);
EF_STATIC_ASSERT(ef_campaign_side_count_off, offsetof(ef_campaign_side, count) == 9);
EF_STATIC_ASSERT(ef_campaign_side_side_off, offsetof(ef_campaign_side, side) == 0xb);
EF_STATIC_ASSERT(ef_campaign_side_relations_off, offsetof(ef_campaign_side, relations) == 0xc);
EF_STATIC_ASSERT(ef_campaign_side_missions_off, offsetof(ef_campaign_side, target_missions) == 0x18);
EF_STATIC_ASSERT(ef_campaign_side_stance_off, offsetof(ef_campaign_side, stance) == 0x2e);

enum { EF_RELATION_ENEMY = -100, EF_RELATION_NEUTRAL = 0, EF_RELATION_FRIEND = 100 };

/* The routes from a base to a target area (BNA in navig.nav, list
 * g_campaign_navigation), 0x24 bytes. The offsets of its position are the map
 * cell of the target area. */
typedef struct EF_PACKED ef_campaign_navigation {
    ef_addr32 previous;
    ef_addr32 next;                  /* +4 */
    uint8_t reserved_8;
    ef_mission_position position;    /* +9, of the base */
    uint8_t kind;                    /* +0x1b */
    int16_t grid_cell;               /* +0x1c, in a grid of 10 by 10 */
    int16_t route_count;             /* +0x1e */
    ef_addr32 routes;                /* +0x20, array of ef_navigation_route */
} ef_campaign_navigation;
EF_STATIC_ASSERT(ef_campaign_navigation_kind_off, offsetof(ef_campaign_navigation, kind) == 0x1b);
EF_STATIC_ASSERT(ef_campaign_navigation_size, sizeof(ef_campaign_navigation) == 0x24);

/* A choice of paths, 10 bytes (NCO in navig.nav). */
typedef struct EF_PACKED ef_navigation_route {
    int16_t reserved_0[2];
    int16_t path_count;              /* +4 */
    ef_addr32 paths;                 /* +6, array of ef_navigation_path */
} ef_navigation_route;
EF_STATIC_ASSERT(ef_navigation_route_size, sizeof(ef_navigation_route) == 10);

/* One path, 6 bytes (NRO in navig.nav). */
typedef struct EF_PACKED ef_navigation_path {
    int16_t point_count;
    ef_addr32 points;                /* +2, array of ef_mission_waypoint */
} ef_navigation_path;
EF_STATIC_ASSERT(ef_navigation_path_size, sizeof(ef_navigation_path) == 6);

#define EF_SIDE(address) ((ef_campaign_side *)ef_guest_memory_ptr(address))
#define EF_NAVIGATION(address) ((ef_campaign_navigation *)ef_guest_memory_ptr(address))
#define EF_NAVIGATION_ROUTE(navigation, index) \
    ((ef_navigation_route *)ef_guest_memory_ptr(EF_NAVIGATION(navigation)->routes) + (index))
#define EF_NAVIGATION_PATH(route, index) \
    ((ef_navigation_path *)ef_guest_memory_ptr((route)->paths) + (index))

typedef struct EF_PACKED ef_campaign_node_list {
    ef_addr32 head;
    ef_addr32 tail;
} ef_campaign_node_list;
EF_STATIC_ASSERT(ef_campaign_node_list_size, sizeof(ef_campaign_node_list) == 8);
EF_STATIC_ASSERT(ef_campaign_node_list_tail_off, offsetof(ef_campaign_node_list, tail) == 4);

#endif
