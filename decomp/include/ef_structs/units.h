/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_UNITS_H
#define EF_STRUCTS_UNITS_H

#include "ef_types.h"

/* A unit is one aircraft in the world. g_indexed_object_table holds the
 * addresses, lookup_filtered_indexed_object finds one by its id. The game's
 * own debug page (debug_object_page.c) prints most fields with a label. */

#define EF_UNIT_STORES 20
#define EF_UNIT_GUN 19              /* its store holds the rounds of the gun */
#define EF_UNIT_NO_STORE 20         /* selected_store: none */

/* ef_unit.flags */
enum {
    EF_UNIT_CRIPPLED = 0x02,
    EF_UNIT_DYING = 0x04,
    EF_UNIT_FREE = 0x08,            /* gone, the record may be used again */
    EF_UNIT_EXPLODED = 0x10
};

/* ef_unit.flags2 */
enum {
    EF_UNIT2_PROBE_OUT = 0x04,
    EF_UNIT2_AIRBRAKE_OUT = 0x80
};

typedef struct EF_PACKED ef_unit_store {
    uint8_t weapon;                   /* +0x0, store class, 0 when empty */
    int16_t count;                    /* +0x1 */
} ef_unit_store;

typedef struct EF_PACKED ef_unit {
    int32_t x;                        /* +0x00, position in steps of 2.4384 / 256 m */
    int32_t y;                        /* +0x04, height, up is negative */
    int32_t z;                        /* +0x08 */
    uint16_t pitch_word;              /* +0x0c, angles, 0x8000 is pi */
    uint16_t heading_word;            /* +0x0e */
    uint16_t roll_word;               /* +0x10 */
    int32_t speed_word;               /* +0x12, speed for the renderer, 16.16 */
    int16_t id;                       /* +0x16, index in g_indexed_object_table, or 0xff */
    uint16_t owner;                   /* +0x18, machine that flies it, 0xff: nobody */
    uint16_t unknown_1a;              /* +0x1a */
    ef_addr32 missile;                /* +0x1c, missile that flies at it, or 0 */
    int16_t page;                     /* +0x20, page of its shape */
    uint16_t wreck_timer;             /* +0x22 */
    uint8_t flags;                    /* +0x24, EF_UNIT_... */
    uint8_t flags2;                   /* +0x25, EF_UNIT2_... */
    uint8_t flags3;                   /* +0x26 */
    uint8_t unknown_27;               /* +0x27 */
    int16_t flight;                   /* +0x28, index in g_flights, or 0xff */
    uint8_t member;                   /* +0x2a, place in the flight, 0 leads */
    char name[20];                    /* +0x2b */
    ef_addr32 name_entry;             /* +0x3f */
    int16_t wingman;                  /* +0x43, unit, or 0xff */
    uint16_t unknown_45;              /* +0x45 */
    int16_t campaign_unit;            /* +0x47 */
    double position[3];               /* +0x49, metres */
    double heading;                   /* +0x61, radians */
    double pitch;                     /* +0x69 */
    double roll;                      /* +0x71 */
    double rates[3];                  /* +0x79 */
    double speed;                     /* +0x91, metres per second */
    double speed2;                    /* +0x99, along the second column of the matrix */
    double matrix[3][3];              /* +0xa1, body to world */
    uint8_t aircraft;                 /* +0xe9 */
    uint8_t unknown_ea[64];           /* +0xea */
    uint8_t radar_mode;               /* +0x12a */
    int16_t radar_contacts[8];        /* +0x12b, units, or 0xff */
    int16_t radar_candidate;          /* +0x13b */
    uint8_t radar_state;              /* +0x13d */
    uint8_t radar_index;              /* +0x13e */
    uint8_t jammed;                   /* +0x13f */
    uint8_t ecm_power;                /* +0x140 */
    uint8_t ecm_on;                   /* +0x141 */
    uint8_t ecm_cursor;               /* +0x142, unit that is tested next */
    int16_t radar_lock;               /* +0x143, unit, or 0xff */
    uint8_t unknown_145;              /* +0x145 */
    int16_t target;                   /* +0x146, unit, or 0xff */
    double target_angle;              /* +0x148 */
    double tracking;                  /* +0x150, how well it tracks its target */
    int16_t threat;                   /* +0x158, unit that tracks it, or 0xff */
    double threat_tracking;           /* +0x15a, how well that one tracks it */
    double pass_heading;              /* +0x162, heading at the start of a gun pass */
    int16_t ground_target;            /* +0x16a, scene node, or 0xff */
    uint8_t mode;                     /* +0x16c, EF_MODE_... */
    uint8_t dogfight_mode;            /* +0x16d */
    uint8_t stage;                    /* +0x16e, step within the mode */
    double demanded_height;           /* +0x16f */
    double fuel;                      /* +0x177 */
    double airbrake;                  /* +0x17f, 0 to 1 */
    uint8_t tanker_row;               /* +0x187, row of g_object_link_record_base; on a wreck the explosions left */
    int16_t tanker;                   /* +0x188, unit, or 0xff */
    uint8_t attached;                 /* +0x18a, drinks from the tanker */
    uint8_t hose;                     /* +0x18b */
    uint8_t hose_slot;                /* +0x18c */
    uint8_t on_ground;                /* +0x18d */
    uint8_t damage[12];               /* +0x18e, percent per part */
    uint8_t text_variant;             /* +0x19a, which of two damage texts */
    ef_unit_store stores[EF_UNIT_STORES]; /* +0x19b */
    int8_t selected_store;            /* +0x1d7, or EF_UNIT_NO_STORE */
    int16_t chaff;                    /* +0x1d8 */
    int16_t flares;                   /* +0x1da */
    double indicator;                 /* +0x1dc */
    int32_t attack_x;                 /* +0x1e4 */
    int32_t aim_offset[3];            /* +0x1e8, target point of this aircraft */
    int32_t unknown_1f4[3];           /* +0x1f4, set to 0 with it */
    uint8_t unknown_200;              /* +0x200 */
    uint32_t attack_y;                /* +0x201 */
    uint32_t attack_height;           /* +0x205 */
    uint8_t taxiway;                  /* +0x209, or 0xff */
    uint8_t taxi_counter;             /* +0x20a */
    uint8_t apron;                    /* +0x20b, or 0xff */
    uint8_t apron_slot;               /* +0x20c */
    int16_t panel_strip;              /* +0x20d */
    uint8_t unknown_20f[32];          /* +0x20f */
    uint8_t panel_shown;              /* +0x22f */
    uint32_t panel_source;            /* +0x230 */
    uint16_t clock;                   /* +0x234, time of the last position */
    uint16_t clock_total;             /* +0x236, ticks flown without news */
} ef_unit;

EF_STATIC_ASSERT(ef_unit_store_size, sizeof(ef_unit_store) == 3);
EF_STATIC_ASSERT(ef_unit_size, sizeof(ef_unit) == 0x238);
EF_STATIC_ASSERT(ef_unit_speed_word_off, offsetof(ef_unit, speed_word) == 0x12);
EF_STATIC_ASSERT(ef_unit_missile_off, offsetof(ef_unit, missile) == 0x1c);
EF_STATIC_ASSERT(ef_unit_flight_off, offsetof(ef_unit, flight) == 0x28);
EF_STATIC_ASSERT(ef_unit_member_off, offsetof(ef_unit, member) == 0x2a);
EF_STATIC_ASSERT(ef_unit_name_off, offsetof(ef_unit, name) == 0x2b);
EF_STATIC_ASSERT(ef_unit_campaign_unit_off, offsetof(ef_unit, campaign_unit) == 0x47);
EF_STATIC_ASSERT(ef_unit_position_off, offsetof(ef_unit, position) == 0x49);
EF_STATIC_ASSERT(ef_unit_speed_off, offsetof(ef_unit, speed) == 0x91);
EF_STATIC_ASSERT(ef_unit_matrix_off, offsetof(ef_unit, matrix) == 0xa1);
EF_STATIC_ASSERT(ef_unit_aircraft_off, offsetof(ef_unit, aircraft) == 0xe9);
EF_STATIC_ASSERT(ef_unit_radar_mode_off, offsetof(ef_unit, radar_mode) == 0x12a);
EF_STATIC_ASSERT(ef_unit_radar_lock_off, offsetof(ef_unit, radar_lock) == 0x143);
EF_STATIC_ASSERT(ef_unit_target_off, offsetof(ef_unit, target) == 0x146);
EF_STATIC_ASSERT(ef_unit_threat_off, offsetof(ef_unit, threat) == 0x158);
EF_STATIC_ASSERT(ef_unit_ground_target_off, offsetof(ef_unit, ground_target) == 0x16a);
EF_STATIC_ASSERT(ef_unit_mode_off, offsetof(ef_unit, mode) == 0x16c);
EF_STATIC_ASSERT(ef_unit_fuel_off, offsetof(ef_unit, fuel) == 0x177);
EF_STATIC_ASSERT(ef_unit_tanker_row_off, offsetof(ef_unit, tanker_row) == 0x187);
EF_STATIC_ASSERT(ef_unit_damage_off, offsetof(ef_unit, damage) == 0x18e);
EF_STATIC_ASSERT(ef_unit_stores_off, offsetof(ef_unit, stores) == 0x19b);
EF_STATIC_ASSERT(ef_unit_selected_store_off, offsetof(ef_unit, selected_store) == 0x1d7);
EF_STATIC_ASSERT(ef_unit_attack_x_off, offsetof(ef_unit, attack_x) == 0x1e4);
EF_STATIC_ASSERT(ef_unit_taxiway_off, offsetof(ef_unit, taxiway) == 0x209);
EF_STATIC_ASSERT(ef_unit_panel_strip_off, offsetof(ef_unit, panel_strip) == 0x20d);
EF_STATIC_ASSERT(ef_unit_clock_total_off, offsetof(ef_unit, clock_total) == 0x236);

#define EF_UNIT(address) ((ef_unit *)ef_guest_memory_ptr(address))

/* An int16_t field read as uint16_t. OpenWatcom compares (uint16_t)field with
 * a sign-extended value in 16 bits, so that 0xffff equals -1; a load through
 * the unsigned type keeps the comparison of the original. */
#define EF_UNIT_ID(address, field) \
    (*(uint16_t *)ef_guest_memory_ptr((address) + offsetof(ef_unit, field)))

#endif
