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

typedef struct EF_PACKED {
    int16_t x;
    int16_t y;
    double heading;
    uint8_t payload[13];
} ef_taxi_entry;

EF_STATIC_ASSERT(taxi_entry_size, sizeof(ef_taxi_entry) == 25);
EF_STATIC_ASSERT(taxi_entry_heading_off, offsetof(ef_taxi_entry, heading) == 4);
EF_STATIC_ASSERT(taxi_feature_direction_off,
                 offsetof(ef_tactical_feature_source, route_direction) == 0x24);

enum {
    TAXI_RETURN = 9,
    TAXI_OUTBOUND = 10,
    TAXI_FEATURE_END = 10,
    TAXI_ENTRY = 0xff
};

static ef_motion_object *taxi_object(void)
{
    return ef_guest_memory_ptr(g_current_object);
}

static const ef_world_grid_cell *taxi_grid_cell(void)
{
    return ef_guest_memory_ptr(g_world_grid_base +
        (uint32_t)(int32_t)taxi_object()->world_grid_row * sizeof(ef_world_grid_cell));
}

static ef_addr32 taxi_point_address(const double point[2])
{
    return (ef_addr32)(uintptr_t)point;
}

/* Keep the linked feature's trigonometric results in their original
 * extended format until they are multiplied by the route offsets. */
#ifdef __WATCOMC__
typedef struct {
    uint8_t bytes[10];
} TaxiExtended;

static void taxi_store_extended(TaxiExtended *out, double value);
static double taxi_scale_extended(const TaxiExtended *value, const double *scale);

#pragma aux taxi_store_extended = "fstp tbyte ptr [eax]" \
    parm [eax] [8087] modify exact []
#pragma aux taxi_scale_extended = "fld tbyte ptr [eax]" "fmul qword ptr [edx]" \
    parm [eax] [edx] value [8087] modify exact []
#else
typedef long double TaxiExtended;

static void taxi_store_extended(TaxiExtended *out, double value)
{
    *out = value;
}

static double taxi_scale_extended(const TaxiExtended *value, const double *scale)
{
    return *value * *scale;
}
#endif

static void taxi_linked_feature_point(double point[2], const ef_motion_object *linked,
                                      double heading)
{
    TaxiExtended sine, negative_sine, cosine;
    uint8_t level;

    taxi_store_extended(&sine, sin_b45ac(heading));
    taxi_store_extended(&cosine, cos_b45a2(heading));
    negative_sine = sine;
#ifdef __WATCOMC__
    negative_sine.bytes[9] ^= 0x80u;
#else
    negative_sine = -sine;
#endif
    level = taxi_object()->step_level;
    point[0] = ((taxi_scale_extended(&negative_sine, &g_route_feature_offsets[level][1]) +
                 taxi_scale_extended(&cosine, &g_route_feature_offsets[level][0])) +
                linked->position[0]) -
               (taxi_scale_extended(&negative_sine, &g_route_feature_offsets[0][1]) +
                taxi_scale_extended(&cosine, &g_route_feature_offsets[0][0]));
    point[1] = ((taxi_scale_extended(&cosine, &g_route_feature_offsets[level][1]) +
                 taxi_scale_extended(&sine, &g_route_feature_offsets[level][0])) +
                linked->position[1]) -
               (taxi_scale_extended(&sine, &g_route_feature_offsets[0][0]) +
                taxi_scale_extended(&cosine, &g_route_feature_offsets[0][1]));
}

static double taxi_feature_heading(double point[2], uint8_t roster, uint8_t feature_index,
                                   const ef_world_grid_cell *cell)
{
    int16_t unit = (int16_t)(cell->indexed_object_packed >> 16);
    ef_addr32 linked_address = lookup_filtered_indexed_object(unit);
    const ef_route_roster_entry *entry = route_roster_entry(roster);
    const ef_tactical_feature_source *feature = route_feature(entry, feature_index);
    int16_t origin_x = entry->origin_x;
    int16_t origin_y = entry->origin_y;
    double heading = feature->heading;

    if (feature->route_direction != 1)
        heading = wrap_angle_b42f0(heading + g_taxi_reverse_angle);

    if (taxi_object()->step_level != 0 && linked_address != 0 &&
        (uint8_t)apply_slot_7dec((int16_t)(taxi_grid_cell()->indexed_object_packed >> 16),
                                 roster, feature_index) != 0) {
        taxi_linked_feature_point(point, ef_guest_memory_ptr(linked_address), heading);
    } else {
        int32_t half_length;
        volatile double rounded_cosine = cos_b45a2(heading);
        volatile double rounded_sine = sin_b45ac(heading);
        volatile double along;
        volatile double offset;
        double origin;

        feature = route_feature(route_roster_entry(roster), feature_index);
        half_length = (int32_t)(0u - (uint32_t)feature->length) / 2;
        along = (half_length * g_taxi_half_length_scale +
                 g_route_feature_offsets[taxi_object()->step_level][0]) * rounded_cosine;
        offset = feature->offset_y * g_taxi_coordinate_scale;
        origin = word_to_scaled_b4230(origin_x);

        point[0] = ((origin + offset) + along) -
                   rounded_sine * g_route_feature_offsets[taxi_object()->step_level][1];

        feature = route_feature(route_roster_entry(roster), feature_index);
        half_length = (int32_t)(0u - (uint32_t)feature->length) / 2;
        along = (half_length * g_taxi_half_length_scale +
                 g_route_feature_offsets[taxi_object()->step_level][0]) * rounded_sine;
        offset = feature->offset_x * g_taxi_coordinate_scale;
        origin = word_to_scaled_b4230(origin_y);
        point[1] = ((origin + offset) + along) +
                   rounded_cosine * g_route_feature_offsets[taxi_object()->step_level][1];
    }
    return heading;
}

static double taxi_path_heading(double point[2], uint8_t roster)
{
    double previous[2];
    const ef_motion_object *object = taxi_object();

    calculate_route_point_706dc(taxi_point_address(point), roster, object->route_point);
    object = taxi_object();
    previous[0] = object->position[0];
    previous[1] = object->position[1];
    if (object->route_manoeuvre == TAXI_OUTBOUND && object->route_point != 0)
        calculate_route_point_706dc(taxi_point_address(previous), roster, object->route_point - 1);

    object = taxi_object();
    if (object->route_manoeuvre == TAXI_RETURN && object->route_point < 9)
        calculate_route_point_706dc(taxi_point_address(previous), roster, object->route_point + 1);

    return atan2_b4620(point[1] - previous[1], point[0] - previous[0]);
}

static void taxi_check_return_entry(uint8_t roster)
{
    double entry[2];
    double point[2];
    ef_addr32 position;
    volatile double entry_distance;

    scaled_entry_point_7ca8(taxi_point_address(entry), roster, taxi_object()->route_entry);
    calculate_route_point_706dc(taxi_point_address(point), roster, taxi_object()->route_point);
    position = g_current_object + offsetof(ef_motion_object, position);
    if (distance_2d_b415c(position, taxi_point_address(entry)) >= g_taxi_entry_radius)
        return;

    position = g_current_object + offsetof(ef_motion_object, position);
    entry_distance = distance_2d_b415c(position, taxi_point_address(entry));
    position = g_current_object + offsetof(ef_motion_object, position);
    if (distance_2d_b415c(position, taxi_point_address(point)) > entry_distance) {
        g_route_along_track = 0.0;
        taxi_object()->route_point = 0;
    }
}

/* 0x70a58, 1523 bytes. Steer along the selected taxi route or line up with
 * its feature, then advance the route or return to its entry. */
void steer_taxi_route_70a58(void)
{
    const ef_world_grid_cell *cell = taxi_grid_cell();
    const ef_motion_object *object = taxi_object();
    uint8_t roster = cell->heading_entry;
    const ef_route_roster_entry *entry = route_roster_entry(roster);
    uint8_t feature = current_route_path(entry)->feature_index;
    double point[2];
    volatile double heading;
    uint8_t route_point;

    switch (object->route_point) {
    case TAXI_FEATURE_END:
        heading = taxi_feature_heading(point, roster, feature, cell);
        break;
    case TAXI_ENTRY: {
        const ef_taxi_entry *entries;

        scaled_entry_point_7ca8(taxi_point_address(point), roster, object->route_entry);
        entries = ef_guest_memory_ptr(route_roster_entry(roster)->path_lists);
        heading = wrap_angle_b42f0(entries[taxi_object()->route_entry].heading + g_taxi_reverse_angle);
        break;
    }
    default:
        heading = taxi_path_heading(point, roster);
        break;
    }

    steer_onto_line_70914(taxi_point_address(point), heading);
    if (taxi_object()->route_manoeuvre == TAXI_RETURN)
        taxi_check_return_entry(roster);

    object = taxi_object();
    if ((object->route_point == TAXI_FEATURE_END &&
          !(guest_fn_b427c_x(g_route_cross_track) >= g_taxi_cross_track_limit) &&
          !(guest_fn_b427c_x(taxi_object()->route_heading - heading) >= g_taxi_heading_limit) &&
          taxi_object()->step_level == 0) ||
        !(g_route_along_track >= g_taxi_along_track_limit)) {
        switch (taxi_object()->route_manoeuvre) {
        case TAXI_OUTBOUND:
            ++taxi_object()->route_point;
            break;
        case TAXI_RETURN:
            --taxi_object()->route_point;
            break;
        default:
            guest_callptr3_x(g_gui_error_hook, (ef_addr32)(uintptr_t)g_taxi_manoeuvre_error,
                             taxi_object()->route_manoeuvre, (int16_t)g_grid_secondary_selector);
            break;
        }

        route_point = taxi_object()->route_point;
        if (route_point == TAXI_FEATURE_END + 1)
            transition_indexed_object_state((int16_t)g_grid_secondary_selector, 10);
        else if (route_point == 0xfe)
            transition_indexed_object_state((int16_t)g_grid_secondary_selector, 12);
    }
}
