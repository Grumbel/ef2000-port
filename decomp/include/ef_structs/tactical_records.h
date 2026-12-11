/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_TACTICAL_RECORDS_H
#define EF_TACTICAL_RECORDS_H

#include "ef_types.h"

/* 0x1a4a0c: a 20-entry, seven-byte ring of campaign-map event markers.
 * Appending starts the marker's animation at frame 0; 0x42004 advances
 * it and clears ENABLED after frame 7. */
typedef struct EF_PACKED ef_tactical_ring_entry {
    uint8_t enabled;
    int16_t x;
    int16_t y;
    uint8_t kind;
    uint8_t frame;    /* animation frame 0..7, see map_event_markers.c */
} ef_tactical_ring_entry;
EF_STATIC_ASSERT(ef_ring_size, sizeof(ef_tactical_ring_entry) == 7);
EF_STATIC_ASSERT(ef_ring_x_off, offsetof(ef_tactical_ring_entry, x) == 1);
EF_STATIC_ASSERT(ef_ring_y_off, offsetof(ef_tactical_ring_entry, y) == 3);
EF_STATIC_ASSERT(ef_ring_kind_off, offsetof(ef_tactical_ring_entry, kind) == 5);
EF_STATIC_ASSERT(ef_ring_frame_off, offsetof(ef_tactical_ring_entry, frame) == 6);

/* An object has 20 three-byte activity slots at +0x19b. The category
 * selector is the byte immediately after the twentieth slot (+0x1d7).
 * Other fields of the object are still unknown and left opaque. */
typedef struct EF_PACKED ef_activity_slot {
    uint8_t code;
    int16_t strength;
} ef_activity_slot;
EF_STATIC_ASSERT(ef_activity_slot_size, sizeof(ef_activity_slot) == 3);
EF_STATIC_ASSERT(ef_activity_slot_strength_off, offsetof(ef_activity_slot, strength) == 1);

typedef struct EF_PACKED ef_activity_object {
    uint8_t unknown_00[0x19b];
    ef_activity_slot slots[20];
    int8_t selected_category;
} ef_activity_object;
EF_STATIC_ASSERT(ef_activity_object_slots_off, offsetof(ef_activity_object, slots) == 0x19b);
EF_STATIC_ASSERT(ef_activity_object_category_off,
                 offsetof(ef_activity_object, selected_category) == 0x1d7);
EF_STATIC_ASSERT(ef_activity_object_min_size, sizeof(ef_activity_object) == 0x1d8);

/* 0x1a7d33: 23-byte records scanned backwards by 0x62548. */
typedef struct EF_PACKED ef_unit_scan_record {
    uint8_t active_code;
    int16_t index;
    uint8_t unknown_03[0x14];
} ef_unit_scan_record;
EF_STATIC_ASSERT(ef_unit_record_size, sizeof(ef_unit_scan_record) == 0x17);
EF_STATIC_ASSERT(ef_unit_record_index_off, offsetof(ef_unit_scan_record, index) == 1);

/* Tactical map layout row and pending renderer line. */
typedef struct EF_PACKED ef_tactical_layout {
    uint8_t prefix[6];
    int16_t indicator_y;
    uint8_t suffix[7];
} ef_tactical_layout;
EF_STATIC_ASSERT(ef_tactical_layout_size, sizeof(ef_tactical_layout) == 15);
EF_STATIC_ASSERT(ef_tactical_layout_indicator_off, offsetof(ef_tactical_layout, indicator_y) == 6);

typedef struct EF_PACKED ef_tactical_line {
    uint16_t color;
    int16_t x0;
    int16_t y0;
    int16_t x1;
    int16_t y1;
} ef_tactical_line;
EF_STATIC_ASSERT(ef_tactical_line_size, sizeof(ef_tactical_line) == 10);
EF_STATIC_ASSERT(ef_tactical_line_color_off, offsetof(ef_tactical_line, color) == 0);
EF_STATIC_ASSERT(ef_tactical_line_x0_off, offsetof(ef_tactical_line, x0) == 2);
EF_STATIC_ASSERT(ef_tactical_line_y0_off, offsetof(ef_tactical_line, y0) == 4);
EF_STATIC_ASSERT(ef_tactical_line_x1_off, offsetof(ef_tactical_line, x1) == 6);
EF_STATIC_ASSERT(ef_tactical_line_y1_off, offsetof(ef_tactical_line, y1) == 8);

typedef struct EF_PACKED map_display_box {
    int16_t x, y, width, height;
    int8_t background_slot;
    uint8_t overlays;
} map_display_box;
EF_STATIC_ASSERT(map_display_box_size, sizeof(map_display_box) == 10);
EF_STATIC_ASSERT(map_display_box_slot, offsetof(map_display_box, background_slot) == 8);
EF_STATIC_ASSERT(map_display_box_overlays, offsetof(map_display_box, overlays) == 9);

typedef struct EF_PACKED ef_tactical_ring_offset {
    int16_t x;
    int16_t y;
} ef_tactical_ring_offset;
EF_STATIC_ASSERT(ef_tactical_ring_offset_size, sizeof(ef_tactical_ring_offset) == 4);
EF_STATIC_ASSERT(ef_tactical_ring_offset_y, offsetof(ef_tactical_ring_offset, y) == 2);

typedef struct EF_PACKED ef_tactical_feature_source {
    int32_t tile_x;
    int32_t tile_y;
    int32_t offset_x;
    int32_t offset_y;
    int32_t length;
    int32_t width;
    double heading;
    uint8_t reserved_20[4];
    int8_t route_direction;            /* +0x24 */
    uint8_t reserved_25[19];
} ef_tactical_feature_source;
EF_STATIC_ASSERT(ef_tactical_feature_route_direction_off, offsetof(ef_tactical_feature_source, route_direction) == 0x24);
EF_STATIC_ASSERT(ef_tactical_feature_source_size, sizeof(ef_tactical_feature_source) == 56);
EF_STATIC_ASSERT(ef_tactical_feature_tile_y_off, offsetof(ef_tactical_feature_source, tile_y) == 4);
EF_STATIC_ASSERT(ef_tactical_feature_offset_x_off, offsetof(ef_tactical_feature_source, offset_x) == 8);
EF_STATIC_ASSERT(ef_tactical_feature_offset_y_off, offsetof(ef_tactical_feature_source, offset_y) == 12);
EF_STATIC_ASSERT(ef_tactical_feature_length_off, offsetof(ef_tactical_feature_source, length) == 16);
EF_STATIC_ASSERT(ef_tactical_feature_width_off, offsetof(ef_tactical_feature_source, width) == 20);
EF_STATIC_ASSERT(ef_tactical_feature_heading_off, offsetof(ef_tactical_feature_source, heading) == 24);

typedef struct EF_PACKED ef_tactical_feature_segment {
    int32_t start_x;
    int32_t start_z;
    int32_t start_y;
    int32_t end_x;
    int32_t end_z;
    int32_t end_y;
    int16_t side_x;
    int16_t side_y;
    int32_t origin_x;
    int32_t origin_y;
    int16_t half_width;
    int16_t half_length;
    int16_t heading;
} ef_tactical_feature_segment;
EF_STATIC_ASSERT(ef_tactical_feature_segment_size, sizeof(ef_tactical_feature_segment) == 42);
EF_STATIC_ASSERT(ef_tactical_feature_start_z_off, offsetof(ef_tactical_feature_segment, start_z) == 4);
EF_STATIC_ASSERT(ef_tactical_feature_start_y_off, offsetof(ef_tactical_feature_segment, start_y) == 8);
EF_STATIC_ASSERT(ef_tactical_feature_end_x_off, offsetof(ef_tactical_feature_segment, end_x) == 12);
EF_STATIC_ASSERT(ef_tactical_feature_end_z_off, offsetof(ef_tactical_feature_segment, end_z) == 16);
EF_STATIC_ASSERT(ef_tactical_feature_end_y_off, offsetof(ef_tactical_feature_segment, end_y) == 20);
EF_STATIC_ASSERT(ef_tactical_feature_side_x_off, offsetof(ef_tactical_feature_segment, side_x) == 24);
EF_STATIC_ASSERT(ef_tactical_feature_side_y_off, offsetof(ef_tactical_feature_segment, side_y) == 26);
EF_STATIC_ASSERT(ef_tactical_feature_origin_x_off, offsetof(ef_tactical_feature_segment, origin_x) == 28);
EF_STATIC_ASSERT(ef_tactical_feature_origin_y_off, offsetof(ef_tactical_feature_segment, origin_y) == 32);
EF_STATIC_ASSERT(ef_tactical_feature_half_width_off, offsetof(ef_tactical_feature_segment, half_width) == 36);
EF_STATIC_ASSERT(ef_tactical_feature_half_length_off, offsetof(ef_tactical_feature_segment, half_length) == 38);
EF_STATIC_ASSERT(ef_tactical_feature_segment_heading_off, offsetof(ef_tactical_feature_segment, heading) == 40);

typedef struct EF_PACKED ef_route_roster_entry {
    ef_addr32 callsign;
    ef_addr32 callsign_speech;
    int16_t origin_y;
    uint8_t reserved_0a[2];
    int16_t origin_x;
    uint8_t reserved_0e[8];
    ef_addr32 features;
    ef_addr32 paths;
    ef_addr32 path_lists;
} ef_route_roster_entry;
EF_STATIC_ASSERT(ef_route_roster_size, sizeof(ef_route_roster_entry) == 34);
EF_STATIC_ASSERT(ef_route_roster_callsign_off, offsetof(ef_route_roster_entry, callsign) == 0);
EF_STATIC_ASSERT(ef_route_roster_callsign_speech_off, offsetof(ef_route_roster_entry, callsign_speech) == 4);
EF_STATIC_ASSERT(ef_route_roster_y_off, offsetof(ef_route_roster_entry, origin_y) == 8);
EF_STATIC_ASSERT(ef_route_roster_x_off, offsetof(ef_route_roster_entry, origin_x) == 12);
EF_STATIC_ASSERT(ef_route_roster_features_off, offsetof(ef_route_roster_entry, features) == 22);
EF_STATIC_ASSERT(ef_route_roster_paths_off, offsetof(ef_route_roster_entry, paths) == 26);

EF_STATIC_ASSERT(ef_route_roster_lists_off, offsetof(ef_route_roster_entry, path_lists) == 30);

typedef struct EF_PACKED ef_route_path_list {
    uint8_t reserved_00[15];
    uint8_t path_numbers[10];          /* One-based, zero means absent */
} ef_route_path_list;
EF_STATIC_ASSERT(ef_route_path_list_size, sizeof(ef_route_path_list) == 25);
EF_STATIC_ASSERT(ef_route_path_list_paths_off, offsetof(ef_route_path_list, path_numbers) == 15);

typedef struct EF_PACKED ef_route_point {
    int16_t x;
    int16_t y;
} ef_route_point;
typedef struct EF_PACKED ef_route_path {
    uint8_t feature_index;
    int8_t direction;
    ef_route_point points[10];
} ef_route_path;
EF_STATIC_ASSERT(ef_route_point_size, sizeof(ef_route_point) == 4);
EF_STATIC_ASSERT(ef_route_point_y_off, offsetof(ef_route_point, y) == 2);
EF_STATIC_ASSERT(ef_route_path_size, sizeof(ef_route_path) == 42);
EF_STATIC_ASSERT(ef_route_path_direction_off, offsetof(ef_route_path, direction) == 1);
EF_STATIC_ASSERT(ef_route_path_points_off, offsetof(ef_route_path, points) == 2);

#endif
