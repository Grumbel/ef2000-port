/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define OBJ_LINK_KEY        0x186u  /* dword, signed high word is the linked object */
#define OBJ_LINK_SLOT       0x187u  /* byte, row of g_object_link_record_base */
#define OBJ_POINT_INDEX     0x18bu  /* byte, point within the model row */
#define OBJ_MODEL           0xe9u   /* byte, row of the model origin table */
#define OBJ_PITCH           0x69u   /* double */
#define OBJ_ROLL            0x71u   /* double */
#define OBJ_LIFT            0x71u   /* double of the current object */

#define LINK_ROW_SIZE       25u
#define POINT_ROWS          0x0012a6cdu  /* 73-byte rows of 24-byte points */
#define POINT_ROW_SIZE      73u
#define POINT_SIZE          24u
#define MODEL_ORIGINS       0x001285f5u  /* 229-byte rows starting with a point */
#define MODEL_ROW_SIZE      229u
#define LIFT_SCALE          0x00186822u  /* double */

/* 0x70438, 606 bytes. Place the point the current object's link record
 * selects: look up the linked object (signed high word of +0x186), take
 * the point (+0x18b) of the model row its link slot names, rotate it by
 * the linked object's pitch and roll, subtract the current object's model
 * origin and, from the x part, its squared lift times a scale. When
 * 0x6e1c4 accepts the point, step the chase camera (0.2, 0.05); then
 * update the link to the selected unit (low word of
 * g_grid_secondary_selector, 0x772d0). The game runs this under control
 * word 0x127f (53-bit precision), where spilled intermediates are exact. */
void place_link_point_70438(void)
{
    ef_addr32 cur = g_current_object;
    ef_addr32 obj = lookup_filtered_indexed_object((int16_t)(EF_S32(cur + OBJ_LINK_KEY) >> 16));
    ef_addr32 p;
    ef_addr32 origin;
    double pitch, roll;
    double v[3];

    if (obj == 0)
        return;
    p = POINT_ROWS + (uint32_t)EF_U8(g_object_link_record_base + EF_U8(obj + OBJ_LINK_SLOT) * LINK_ROW_SIZE) * POINT_ROW_SIZE +
        (uint32_t)EF_U8(cur + OBJ_POINT_INDEX) * POINT_SIZE;
    origin = MODEL_ORIGINS + (uint32_t)EF_U8(cur + OBJ_MODEL) * MODEL_ROW_SIZE;
    pitch = EF_F64(obj + OBJ_PITCH);
    roll = EF_F64(obj + OBJ_ROLL);

    v[0] = EF_F64(p + 8u) * guest_fn_b45ac(pitch) * guest_fn_b45ac(roll) + EF_F64(p) * guest_fn_b45a2(pitch) +
           EF_F64(p + 16u) * guest_fn_b45ac(pitch) * guest_fn_b45a2(roll) - EF_F64(origin);
    v[0] = v[0] - guest_fn_b3fd0(EF_F64(cur + OBJ_LIFT)) * EF_F64(LIFT_SCALE);
    v[1] = -guest_fn_b45ac(roll) * EF_F64(p + 16u) + guest_fn_b45a2(roll) * EF_F64(p + 8u) - EF_F64(origin + 8u);
    v[2] = EF_F64(p + 8u) * guest_fn_b45a2(pitch) * guest_fn_b45ac(roll) - guest_fn_b45ac(pitch) * EF_F64(p) +
           EF_F64(p + 16u) * guest_fn_b45a2(pitch) * guest_fn_b45a2(roll) - EF_F64(origin + 16u);
    if (formation_offset_6e1c4((ef_addr32)(uintptr_t)v))
        update_chase_camera_6e3e0(0.2, 0.05);
    check_link_contact_772d0((int16_t)(EF_S32(g_current_object + OBJ_LINK_KEY) >> 16), (int16_t)g_grid_secondary_selector);
}

#define CURRENT_ROUTE_PATH_INDEX 0x209u

static const ef_route_roster_entry *route_roster_entry(uint8_t roster)
{
    return ef_guest_memory_ptr(g_route_roster + (uint32_t)roster * sizeof(ef_route_roster_entry));
}

static const ef_route_path *current_route_path(const ef_route_roster_entry *roster)
{
    uint8_t index = EF_U8(g_current_object + CURRENT_ROUTE_PATH_INDEX);
    return ef_guest_memory_ptr(roster->paths + index * sizeof(ef_route_path));
}

static const ef_tactical_feature_source *route_feature(const ef_route_roster_entry *roster,
                                                        uint8_t feature)
{
    return ef_guest_memory_ptr(roster->features + feature * sizeof(ef_tactical_feature_source));
}

static uint8_t current_route_step_level(ef_addr32 object)
{
    const ef_motion_object *motion = ef_guest_memory_ptr(object);
    return motion->step_level;
}

static int32_t route_endpoint_distance(int32_t length)
{
    int32_t negative_length = (int32_t)(0u - (uint32_t)length);
    return (int32_t)((uint32_t)(negative_length / 2) * 3u) / 4;
}

/* 0x706dc, 568 bytes. Resolve the current path point or feature endpoint. */
void calculate_route_point_706dc(ef_addr32 out, uint8_t roster, uint8_t point)
{
    double *coordinates = ef_guest_memory_ptr(out);
    const ef_route_roster_entry *entry = route_roster_entry(roster);
    const ef_route_path *path = current_route_path(entry);
    volatile double scaled_offset;
    volatile double feature_offset;
    const ef_tactical_feature_source *feature;
    uint8_t feature_index;
    ef_addr32 object;

    if (point != 10) {
        const ef_route_point *offset = ef_guest_memory_ptr(
            (ef_addr32)(uintptr_t)path + offsetof(ef_route_path, points) +
            (uint32_t)point * sizeof(*offset));

        scaled_offset = offset->x * g_route_coordinate_scale;
        coordinates[0] = guest_fn_b4230(entry->origin_x) + scaled_offset;
        entry = route_roster_entry(roster);
        path = current_route_path(entry);
        offset = ef_guest_memory_ptr(
            (ef_addr32)(uintptr_t)path + offsetof(ef_route_path, points) +
            (uint32_t)point * sizeof(*offset));
        scaled_offset = offset->y * g_route_coordinate_scale;
        coordinates[1] = guest_fn_b4230(entry->origin_y) + scaled_offset;
        return;
    }

    feature_index = path->feature_index;
    feature = route_feature(entry, feature_index);
    feature_offset = (route_endpoint_distance(feature->length) +
                     g_route_feature_offsets[current_route_step_level(g_current_object)][0]) *
                     guest_fn_b45a2(feature->heading);
    scaled_offset = feature->offset_y * g_route_coordinate_scale;
    entry = route_roster_entry(roster);
    feature = route_feature(entry, feature_index);
    object = g_current_object;
    coordinates[0] = (guest_fn_b4230(entry->origin_x) + scaled_offset + feature_offset) -
                     guest_fn_b45ac(feature->heading) *
                     g_route_feature_offsets[current_route_step_level(object)][1];

    feature = route_feature(entry, feature_index);
    feature_offset = (route_endpoint_distance(feature->length) +
                     g_route_feature_offsets[current_route_step_level(object)][0]) *
                     guest_fn_b45ac(feature->heading);
    scaled_offset = feature->offset_x * g_route_coordinate_scale;
    entry = route_roster_entry(roster);
    feature = route_feature(entry, feature_index);
    coordinates[1] = (guest_fn_b4230(entry->origin_y) + scaled_offset + feature_offset) +
                     guest_fn_b45a2(feature->heading) *
                     g_route_feature_offsets[current_route_step_level(g_current_object)][1];
}

/* 0x78c0, 465 bytes. Select the nearest route point for the given feature
 * and direction, retaining the first qualifying point at equal distance. */
void select_nearest_route_point_78c0(uint32_t unit, uint32_t roster, uint32_t feature,
                                    uint32_t direction, uint32_t first_point, uint32_t path_list)
{
    ef_addr32 object_address = lookup_filtered_indexed_object((int16_t)unit);
    ef_motion_object *object;
    const ef_route_roster_entry *entry;
    const ef_route_path_list *list;
    volatile double origin_x;
    volatile double origin_y;
    double best_distance = 0.0;
    uint8_t best_path = 0xffu;
    uint8_t slot;

    if (object_address == 0)
        return;

    object = ef_guest_memory_ptr(object_address);
    entry = route_roster_entry((uint8_t)roster);
    origin_x = word_to_scaled_b4230(entry->origin_x);
    origin_y = word_to_scaled_b4230(entry->origin_y);
    list = ef_guest_memory_ptr(entry->path_lists + (uint8_t)path_list * sizeof(*list));

    for (slot = 0; slot < sizeof(list->path_numbers); ++slot) {
        uint8_t path_index = (uint8_t)(list->path_numbers[slot] - 1u);
        const ef_route_path *path;
        uint8_t point;

        if (path_index >= 200u)
            continue;
        path = ef_guest_memory_ptr(entry->paths + path_index * sizeof(*path));
        for (point = (uint8_t)first_point; point < 10u; ++point) {
            double coordinates[2];
            volatile double distance;

            coordinates[0] = path->points[point].x * g_route_search_offset_scale + origin_x;
            coordinates[1] = path->points[point].y * g_route_search_offset_scale + origin_y;
            distance = distance_2d_b415c((ef_addr32)(uintptr_t)coordinates,
                                         (ef_addr32)(uintptr_t)object->position);
            if (path->direction != 0 && (!(distance >= best_distance) || best_path == 0xffu) &&
                path->feature_index == (uint8_t)feature &&
                path->direction == route_feature(entry, (uint8_t)feature)->route_direction *
                    (int8_t)direction) {
                best_path = path_index;
                best_distance = distance;
                object->route_path = path_index;
                object->route_point = point;
            }
        }
    }
}
