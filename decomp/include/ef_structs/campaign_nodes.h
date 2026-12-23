/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_CAMPAIGN_NODES_H
#define EF_STRUCTS_CAMPAIGN_NODES_H

#include "ef_types.h"
#include "ef_structs/mission_flights.h"

typedef struct EF_PACKED ef_campaign_target_area {
    uint8_t unknown_00[9];
    uint8_t kind;
    uint8_t unknown_0a[0x20];
    uint16_t value;
    ef_addr32 carriers;
    uint8_t unknown_30[2];
    uint16_t status;
} ef_campaign_target_area;
EF_STATIC_ASSERT(ef_campaign_target_kind_off, offsetof(ef_campaign_target_area, kind) == 9);
EF_STATIC_ASSERT(ef_campaign_target_value_off, offsetof(ef_campaign_target_area, value) == 0x2a);
EF_STATIC_ASSERT(ef_campaign_target_carriers_off, offsetof(ef_campaign_target_area, carriers) == 0x2c);
EF_STATIC_ASSERT(ef_campaign_target_status_off, offsetof(ef_campaign_target_area, status) == 0x32);

typedef struct EF_PACKED ef_campaign_carrier {
    uint8_t unknown_00[5];
    uint8_t value;
    uint8_t unknown_06[15];
} ef_campaign_carrier;
EF_STATIC_ASSERT(ef_campaign_carrier_size, sizeof(ef_campaign_carrier) == 21);
EF_STATIC_ASSERT(ef_campaign_carrier_value_off, offsetof(ef_campaign_carrier, value) == 5);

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

/* The types of target area that are a base (name table 0x132fb4). */
enum {
    EF_BASE_AIRFIELD = 0x31,
    EF_BASE_PORT = 0x49
};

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
    uint8_t type;                    /* +0xc, EF_BASE_... or another area type */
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

/* The mobile unit or base at guest address ADDRESS, and slot INDEX of the base BASE. */
#define EF_MOBILE(address) ((ef_campaign_mobile *)ef_guest_memory_ptr(address))
#define EF_PILOT(address) ((ef_campaign_pilot *)ef_guest_memory_ptr(address))
#define EF_BASE(address) ((ef_campaign_base *)ef_guest_memory_ptr(address))
#define EF_BASE_SLOT(base, index) \
    ((ef_campaign_slot *)ef_guest_memory_ptr(EF_BASE(base)->slots) + (index))

typedef struct EF_PACKED ef_campaign_side {
    uint8_t unknown_00[9];
    int16_t count;
    uint8_t kind;
    ef_addr32 first;
    ef_addr32 second;
    ef_addr32 third;
    ef_addr32 types;
    uint16_t words[9];
    uint8_t flags[3];
} ef_campaign_side;
EF_STATIC_ASSERT(ef_campaign_side_size, sizeof(ef_campaign_side) == 0x31);
EF_STATIC_ASSERT(ef_campaign_side_count_off, offsetof(ef_campaign_side, count) == 9);
EF_STATIC_ASSERT(ef_campaign_side_kind_off, offsetof(ef_campaign_side, kind) == 0xb);
EF_STATIC_ASSERT(ef_campaign_side_first_off, offsetof(ef_campaign_side, first) == 0xc);
EF_STATIC_ASSERT(ef_campaign_side_second_off, offsetof(ef_campaign_side, second) == 0x10);
EF_STATIC_ASSERT(ef_campaign_side_third_off, offsetof(ef_campaign_side, third) == 0x14);
EF_STATIC_ASSERT(ef_campaign_side_types_off, offsetof(ef_campaign_side, types) == 0x18);
EF_STATIC_ASSERT(ef_campaign_side_words_off, offsetof(ef_campaign_side, words) == 0x1c);
EF_STATIC_ASSERT(ef_campaign_side_flags_off, offsetof(ef_campaign_side, flags) == 0x2e);

typedef struct EF_PACKED ef_campaign_node_list {
    ef_addr32 head;
    ef_addr32 tail;
} ef_campaign_node_list;
EF_STATIC_ASSERT(ef_campaign_node_list_size, sizeof(ef_campaign_node_list) == 8);
EF_STATIC_ASSERT(ef_campaign_node_list_tail_off, offsetof(ef_campaign_node_list, tail) == 4);

#endif
