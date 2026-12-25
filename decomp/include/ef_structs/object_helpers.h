/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_OBJECT_HELPERS_H
#define EF_STRUCTS_OBJECT_HELPERS_H

#include "ef_types.h"

/* Partial packed layout. Unobserved regions remain opaque. */
typedef struct EF_PACKED ef_motion_object {
    uint8_t unknown_00[0x0e];
    int16_t heading_word;             /* +0x0e */
    uint8_t unknown_10[4];
    int32_t index_packed;             /* +0x14, signed high word */
    int16_t network_player;           /* +0x18 */
    uint8_t unknown_1a[2];
    ef_addr32 association;            /* +0x1c */
    int16_t tactical_text_page;       /* +0x20 */
    uint8_t unknown_22[2];
    uint8_t flags;                    /* +0x24 */
    uint8_t motion_flags;             /* +0x25 */
    uint8_t unknown_26[2];
    int16_t flight;            /* +0x28 */
    uint8_t step_level;               /* +0x2a */
    char tactical_label;               /* +0x2b, start of the label */
    uint8_t unknown_2c[0x1d];
    double position[3];               /* +0x49 */
    double route_heading;             /* +0x61 */
    double pitch_angle;               /* +0x69 */
    double roll_angle;                /* +0x71 */
    uint8_t unknown_79[0x18];
    double speed;                     /* +0x91 */
    double climb_rate;                /* +0x99 */
    uint8_t unknown_a1[0x30];
    double gravity_along_path;        /* +0xd1 */
    uint8_t unknown_d9[8];
    double vertical_alignment;        /* +0xe1 */
    uint8_t class_code;               /* +0xe9 */
    uint8_t unknown_ea[0x83];
    uint8_t route_manoeuvre;          /* +0x16d */
    uint8_t runway_phase;
    uint8_t unknown_16f[8];
    double fuel;                      /* +0x177 */
    uint8_t unknown_17f[0x0e];
    uint8_t on_ground;                /* +0x18d */
    uint8_t unknown_18e[2];
    uint8_t engine_damage[2];         /* +0x190 */
    uint8_t afterburner_damage[2];    /* +0x192 */
    uint8_t unknown_194[0x43];
    uint8_t target_route_feature;
    uint8_t unknown_1d8[0x0c];
    ef_addr32 target_route_step;
    uint8_t unknown_1e8[0x21];
    uint8_t route_path;               /* +0x209 */
    uint8_t route_point;              /* +0x20a */
    uint8_t route_entry;              /* +0x20b */
} ef_motion_object;
EF_STATIC_ASSERT(ef_motion_object_runway_phase_off, offsetof(ef_motion_object, runway_phase) == 0x16e);
EF_STATIC_ASSERT(ef_motion_object_route_heading_off, offsetof(ef_motion_object, route_heading) == 0x61);
EF_STATIC_ASSERT(ef_motion_object_route_manoeuvre_off, offsetof(ef_motion_object, route_manoeuvre) == 0x16d);
EF_STATIC_ASSERT(ef_motion_object_route_entry_off, offsetof(ef_motion_object, route_entry) == 0x20b);
EF_STATIC_ASSERT(ef_motion_object_route_path_off, offsetof(ef_motion_object, route_path) == 0x209);
EF_STATIC_ASSERT(ef_motion_object_route_point_off, offsetof(ef_motion_object, route_point) == 0x20a);
EF_STATIC_ASSERT(ef_motion_object_heading_off, offsetof(ef_motion_object, heading_word) == 0x0e);
EF_STATIC_ASSERT(ef_motion_object_index_off, offsetof(ef_motion_object, index_packed) == 0x14);
EF_STATIC_ASSERT(ef_motion_object_network_player_off, offsetof(ef_motion_object, network_player) == 0x18);
EF_STATIC_ASSERT(ef_motion_object_tactical_text_page_off, offsetof(ef_motion_object, tactical_text_page) == 0x20);
EF_STATIC_ASSERT(ef_motion_object_association_off, offsetof(ef_motion_object, association) == 0x1c);
EF_STATIC_ASSERT(ef_motion_object_tactical_label_off, offsetof(ef_motion_object, tactical_label) == 0x2b);
EF_STATIC_ASSERT(ef_motion_object_flags_off, offsetof(ef_motion_object, flags) == 0x24);
EF_STATIC_ASSERT(ef_motion_object_motion_flags_off, offsetof(ef_motion_object, motion_flags) == 0x25);
EF_STATIC_ASSERT(ef_motion_object_climb_rate_off, offsetof(ef_motion_object, climb_rate) == 0x99);
EF_STATIC_ASSERT(ef_motion_object_gravity_along_path_off, offsetof(ef_motion_object, gravity_along_path) == 0xd1);
EF_STATIC_ASSERT(ef_motion_object_grid_row_off, offsetof(ef_motion_object, flight) == 0x28);
EF_STATIC_ASSERT(ef_motion_object_step_off, offsetof(ef_motion_object, step_level) == 0x2a);
EF_STATIC_ASSERT(ef_motion_object_position_off, offsetof(ef_motion_object, position) == 0x49);
EF_STATIC_ASSERT(ef_motion_object_pitch_angle_off, offsetof(ef_motion_object, pitch_angle) == 0x69);
EF_STATIC_ASSERT(ef_motion_object_roll_off, offsetof(ef_motion_object, roll_angle) == 0x71);
EF_STATIC_ASSERT(ef_motion_object_vertical_off, offsetof(ef_motion_object, vertical_alignment) == 0xe1);
EF_STATIC_ASSERT(ef_motion_object_engine_damage_off, offsetof(ef_motion_object, engine_damage) == 0x190);
EF_STATIC_ASSERT(ef_motion_object_afterburner_damage_off, offsetof(ef_motion_object, afterburner_damage) == 0x192);
EF_STATIC_ASSERT(ef_motion_object_on_ground_off, offsetof(ef_motion_object, on_ground) == 0x18d);
EF_STATIC_ASSERT(ef_motion_object_axis_off, offsetof(ef_motion_object, speed) == 0x91);
EF_STATIC_ASSERT(ef_motion_object_class_off, offsetof(ef_motion_object, class_code) == 0xe9);
EF_STATIC_ASSERT(ef_motion_object_limit_off, offsetof(ef_motion_object, fuel) == 0x177);

EF_STATIC_ASSERT(ef_motion_object_target_route_feature_off, offsetof(ef_motion_object, target_route_feature) == 0x1d7);
EF_STATIC_ASSERT(ef_motion_object_target_route_step_off, offsetof(ef_motion_object, target_route_step) == 0x1e4);

/* A ground unit in the scene, a vehicle or a ship. The nodes are numbered from
 * 0x2001 on and linked from g_scene_head. */
typedef struct EF_PACKED ef_scene_node {
    int32_t position[3];             /* 256 for a map unit of 8 feet */
    int16_t pitch;                   /* +0x0c */
    uint16_t heading;                /* +0x0e */
    int16_t roll;                    /* +0x10 */
    int32_t speed;                   /* +0x12 */
    int16_t number;                  /* +0x16 */
    uint16_t owner;                  /* +0x18, player whose machine runs it */
    uint8_t unknown_1a[2];
    ef_addr32 attacker;              /* +0x1c */
    int16_t shape;                   /* +0x20, page of its shape */
    uint16_t event_state;            /* +0x22 */
    int16_t turn;                    /* +0x24, change of the heading per tick */
    int16_t hits;                    /* +0x26 */
    uint8_t unknown_28[8];
    uint8_t flags;                   /* +0x30, EF_SCENE_NODE_* */
    uint8_t unknown_31;
    int16_t campaign_unit;           /* +0x32 */
    ef_addr32 site_record;           /* +0x34, its ef_ground_site */
    int16_t site;                    /* +0x38, number of that site */
    uint8_t type;                    /* +0x3a, index into the ground unit types */
    uint8_t place;                   /* +0x3b, place in the site */
    uint8_t fired;                   /* +0x3c */
    uint8_t unknown_3d;
    int16_t side;                    /* +0x3e */
    uint8_t unknown_40[8];
    ef_addr32 turrets;               /* +0x48, ef_scene_child */
    ef_addr32 previous;              /* +0x4c */
    ef_addr32 next;                  /* +0x50 */
    int32_t place_offset[3];         /* +0x54, from the unit it follows */
} ef_scene_node;
#define EF_SCENE_NODE_DESTROYED 0x01u
#define EF_SCENE_NODE_GONE      0x02u
EF_STATIC_ASSERT(ef_scene_heading_off, offsetof(ef_scene_node, heading) == 0x0e);
EF_STATIC_ASSERT(ef_scene_number_off, offsetof(ef_scene_node, number) == 0x16);
EF_STATIC_ASSERT(ef_scene_attacker_off, offsetof(ef_scene_node, attacker) == 0x1c);
EF_STATIC_ASSERT(ef_scene_shape_off, offsetof(ef_scene_node, shape) == 0x20);
EF_STATIC_ASSERT(ef_scene_flags_off, offsetof(ef_scene_node, flags) == 0x30);
EF_STATIC_ASSERT(ef_scene_site_off, offsetof(ef_scene_node, site) == 0x38);
EF_STATIC_ASSERT(ef_scene_side_off, offsetof(ef_scene_node, side) == 0x3e);
EF_STATIC_ASSERT(ef_scene_turrets_off, offsetof(ef_scene_node, turrets) == 0x48);
EF_STATIC_ASSERT(ef_scene_next_off, offsetof(ef_scene_node, next) == 0x50);
EF_STATIC_ASSERT(ef_scene_node_size, sizeof(ef_scene_node) == 0x60);

#define EF_SCENE_NODE(address) ((ef_scene_node *)ef_guest_memory_ptr(address))

/* A turret or launcher of a ground unit. */
typedef struct EF_PACKED ef_scene_child {
    int32_t position[3];
    int16_t aim;                      /* +0x0c */
    int16_t heading;                  /* +0x0e */
    uint8_t unknown_10[6];
    uint8_t flags;                    /* +0x16, 4: fired */
    uint8_t unknown_17[2];
    uint8_t weapon;                  /* +0x19, weapon type */
    uint8_t unknown_1a[2];
    int16_t rounds;                  /* +0x1c */
    uint8_t unknown_1e[0x22];
    uint16_t unknown_40;
    int16_t target_index;             /* +0x42 */
} ef_scene_child;
EF_STATIC_ASSERT(ef_scene_child_weapon_off, offsetof(ef_scene_child, weapon) == 0x19);
EF_STATIC_ASSERT(ef_scene_child_size, sizeof(ef_scene_child) == 0x44);
EF_STATIC_ASSERT(ef_scene_child_flags_off, offsetof(ef_scene_child, flags) == 0x16);
EF_STATIC_ASSERT(ef_scene_child_index_off, offsetof(ef_scene_child, target_index) == 0x42);

#endif
