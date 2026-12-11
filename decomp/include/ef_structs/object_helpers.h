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
    int16_t world_grid_row;            /* +0x28 */
    uint8_t step_level;               /* +0x2a */
    char tactical_label;               /* +0x2b, start of the label */
    uint8_t unknown_2c[0x1d];
    double position[3];               /* +0x49 */
    double route_heading;             /* +0x61 */
    double minimum_pitch;             /* +0x69 */
    double roll_angle;                /* +0x71 */
    uint8_t unknown_79[0x18];
    double reference_axis_offset;     /* +0x91 */
    double filtered_pitch_response;   /* +0x99 */
    uint8_t unknown_a1[0x30];
    double forward_acceleration;      /* +0xd1 */
    uint8_t unknown_d9[8];
    double vertical_alignment;        /* +0xe1 */
    uint8_t class_code;               /* +0xe9 */
    uint8_t unknown_ea[0x83];
    uint8_t route_manoeuvre;          /* +0x16d */
    uint8_t runway_phase;
    uint8_t unknown_16f[8];
    double current_limit;             /* +0x177 */
    uint8_t unknown_17f[0x0e];
    uint8_t flight_state;             /* +0x18d */
    uint8_t unknown_18e[2];
    uint8_t propulsion_damage[2];      /* +0x190 */
    uint8_t reserve_damage[2];         /* +0x192 */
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
EF_STATIC_ASSERT(ef_motion_object_pitch_response_off, offsetof(ef_motion_object, filtered_pitch_response) == 0x99);
EF_STATIC_ASSERT(ef_motion_object_acceleration_off, offsetof(ef_motion_object, forward_acceleration) == 0xd1);
EF_STATIC_ASSERT(ef_motion_object_grid_row_off, offsetof(ef_motion_object, world_grid_row) == 0x28);
EF_STATIC_ASSERT(ef_motion_object_step_off, offsetof(ef_motion_object, step_level) == 0x2a);
EF_STATIC_ASSERT(ef_motion_object_position_off, offsetof(ef_motion_object, position) == 0x49);
EF_STATIC_ASSERT(ef_motion_object_min_pitch_off, offsetof(ef_motion_object, minimum_pitch) == 0x69);
EF_STATIC_ASSERT(ef_motion_object_roll_off, offsetof(ef_motion_object, roll_angle) == 0x71);
EF_STATIC_ASSERT(ef_motion_object_vertical_off, offsetof(ef_motion_object, vertical_alignment) == 0xe1);
EF_STATIC_ASSERT(ef_motion_object_propulsion_damage_off, offsetof(ef_motion_object, propulsion_damage) == 0x190);
EF_STATIC_ASSERT(ef_motion_object_reserve_damage_off, offsetof(ef_motion_object, reserve_damage) == 0x192);
EF_STATIC_ASSERT(ef_motion_object_flight_state_off, offsetof(ef_motion_object, flight_state) == 0x18d);
EF_STATIC_ASSERT(ef_motion_object_axis_off, offsetof(ef_motion_object, reference_axis_offset) == 0x91);
EF_STATIC_ASSERT(ef_motion_object_class_off, offsetof(ef_motion_object, class_code) == 0xe9);
EF_STATIC_ASSERT(ef_motion_object_limit_off, offsetof(ef_motion_object, current_limit) == 0x177);

EF_STATIC_ASSERT(ef_motion_object_target_route_feature_off, offsetof(ef_motion_object, target_route_feature) == 0x1d7);
EF_STATIC_ASSERT(ef_motion_object_target_route_step_off, offsetof(ef_motion_object, target_route_step) == 0x1e4);

/* Linked scene records and 0x44-byte child slots. */
typedef struct EF_PACKED ef_scene_node {
    uint32_t position[3];
    uint8_t unknown_0c[2];
    uint16_t formation_heading;
    uint8_t unknown_10[4];
    int32_t index_packed;             /* +0x14 */
    uint16_t subkind;                 /* +0x18 */
    uint8_t unknown_1a[4];
    int16_t segment_id;               /* +0x1e, passed to the segment test */
    uint8_t unknown_20[2];
    uint16_t event_state;             /* +0x22 */
    uint8_t unknown_24[0x0c];
    uint8_t state_bits;               /* +0x30 */
    uint8_t unknown_31[5];
    int32_t owner_packed;             /* +0x36 */
    uint8_t kind;                     /* +0x3a */
    uint8_t unknown_3b[0x0d];
    ef_addr32 child_slots;            /* +0x48 */
    uint8_t unknown_4c[4];
    ef_addr32 next;                   /* +0x50 */
} ef_scene_node;
EF_STATIC_ASSERT(ef_scene_position_off, offsetof(ef_scene_node, position) == 0);
EF_STATIC_ASSERT(ef_scene_formation_heading_off, offsetof(ef_scene_node, formation_heading) == 0x0e);
EF_STATIC_ASSERT(ef_scene_index_off, offsetof(ef_scene_node, index_packed) == 0x14);
EF_STATIC_ASSERT(ef_scene_subkind_off, offsetof(ef_scene_node, subkind) == 0x18);
EF_STATIC_ASSERT(ef_scene_segment_id_off, offsetof(ef_scene_node, segment_id) == 0x1e);
EF_STATIC_ASSERT(ef_scene_state_off, offsetof(ef_scene_node, event_state) == 0x22);
EF_STATIC_ASSERT(ef_scene_bits_off, offsetof(ef_scene_node, state_bits) == 0x30);
EF_STATIC_ASSERT(ef_scene_owner_off, offsetof(ef_scene_node, owner_packed) == 0x36);
EF_STATIC_ASSERT(ef_scene_kind_off, offsetof(ef_scene_node, kind) == 0x3a);
EF_STATIC_ASSERT(ef_scene_children_off, offsetof(ef_scene_node, child_slots) == 0x48);
EF_STATIC_ASSERT(ef_scene_next_off, offsetof(ef_scene_node, next) == 0x50);

typedef struct EF_PACKED ef_scene_child {
    uint8_t unknown_00[0x16];
    uint8_t flags;                    /* +0x16 */
    uint8_t unknown_17[2];
    uint8_t category;                /* +0x19 */
    uint8_t unknown_1a[0x26];
    uint16_t unknown_40;
    int16_t target_index;             /* +0x42 */
} ef_scene_child;
EF_STATIC_ASSERT(ef_scene_child_category_off, offsetof(ef_scene_child, category) == 0x19);
EF_STATIC_ASSERT(ef_scene_child_size, sizeof(ef_scene_child) == 0x44);
EF_STATIC_ASSERT(ef_scene_child_flags_off, offsetof(ef_scene_child, flags) == 0x16);
EF_STATIC_ASSERT(ef_scene_child_index_off, offsetof(ef_scene_child, target_index) == 0x42);

#endif
