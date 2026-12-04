/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define GRID_RECORD_SIZE 0xca
#define CELL_FLIGHT 0xb5        /* target flight record pointer */
#define CELL_FLIGHT_MODE 0xbc
#define CELL_FLIGHT_SPEED 0xc1  /* double */
#define FLIGHT_WAYPOINTS 0x18   /* int16 x, y, z offsets, 6 bytes each */
#define WAYPOINT_SIZE 6
#define OBJ_CELL 0x26           /* cell index in the high half */
#define OBJ_WAYPOINT 0x2a
#define WAYPOINT_SCALE 0x18678au /* 2.4384 */
#define NULL_FLIGHT_MESSAGE 0x186774u /* "Null Target Flight %d" */

static ef_addr32 current_cell_record(void)
{
	return EF_U32(0x0019bb58u) + (uint32_t)(EF_S32(g_current_object + OBJ_CELL) >> 16) * GRID_RECORD_SIZE;
}

/* Fly the current object towards the active waypoint of its cell's
   target flight: the waypoint is the flight origin plus the scaled
   waypoint offset, on the terrain height there. */
void fly_to_target_waypoint_6f504(void)
{
	double point[3];
	ef_addr32 flight, waypoint, cell;
	double scale;

	if (EF_U32(current_cell_record() + CELL_FLIGHT) == 0)
		guest_fatal_arg(NULL_FLIGHT_MESSAGE, (uint32_t)(EF_S32(g_current_object + OBJ_CELL) >> 16));

	flight = EF_U32(current_cell_record() + CELL_FLIGHT);
	point[0] = word_to_scaled_b4230(EF_S16(flight));
	point[1] = word_to_scaled_b4230(EF_S16(flight + 2));
	point[2] = 0.0;

	waypoint = flight + FLIGHT_WAYPOINTS + (uint32_t)EF_U8(g_current_object + OBJ_WAYPOINT) * WAYPOINT_SIZE;
	scale = EF_F64(WAYPOINT_SCALE);
	point[0] = EF_S16(waypoint) * scale + point[0];
	point[1] = EF_S16(waypoint + 2) * scale + point[1];
	point[2] = lookup_scaled_cell_7b040((ef_addr32)(uintptr_t)point);

	cell = current_cell_record();
	guest_fn_6f758((ef_addr32)(uintptr_t)point, EF_U8(cell + CELL_FLIGHT_MODE), EF_F64(cell + CELL_FLIGHT_SPEED));
}

#define FLIGHT_ADDRESS(object) ((ef_addr32)(uintptr_t)(object))

static void build_flight_turn_frame(void)
{
    cross_product_doubles(FLIGHT_ADDRESS(g_flight_turn_cross),
                          FLIGHT_ADDRESS(g_flight_forward_direction),
                          FLIGHT_ADDRESS(g_flight_target_direction));
    normalize_vector_b4424(FLIGHT_ADDRESS(g_flight_turn_axis),
                           FLIGHT_ADDRESS(g_flight_turn_cross));
    cross_product_doubles(FLIGHT_ADDRESS(g_flight_bank_axis),
                          FLIGHT_ADDRESS(g_flight_turn_axis),
                          FLIGHT_ADDRESS(g_flight_forward_direction));
    g_flight_bank = atan2_b4620(g_flight_bank_axis[2], g_flight_turn_axis[2]);
    build_flight_rotation_88e98(g_flight_heading, g_flight_pitch, g_flight_bank,
                                FLIGHT_ADDRESS(g_flight_turn_matrix));
    matrix_vector_88e50(FLIGHT_ADDRESS(g_flight_local_target_delta),
                        FLIGHT_ADDRESS(g_flight_target_delta),
                        FLIGHT_ADDRESS(g_flight_turn_matrix));
}

/* 0x89fbc, 542 bytes. Turn the flight vector toward the target. */
void steer_flight_vector_89fbc(void)
{
    volatile double density_scale;
    volatile double load;
    double direction;
    double available_turn;

    build_flight_turn_frame();
    direction = g_flight_local_target_delta[1] < 0.0 ? -1.0 : 1.0;

    density_scale = g_flight_density * g_flight_turn_scale;
    /* The initial rate uses the unrounded density product. The load
     * comparison below uses the copy the guest stores as a double. */
    g_flight_turn_rate = (g_flight_density * g_flight_turn_scale) *
                        g_flight_speed * g_flight_turn_coefficient / g_flight_mass;
    available_turn = square_double_b3fd0(g_flight_speed) * density_scale *
                     g_flight_turn_coefficient;
    load = g_flight_load_limit * g_flight_gravity;
    /* Unordered x87 comparisons also select the load-limited rate. */
    if (!((g_flight_load_limit * g_flight_gravity) * g_flight_mass > available_turn))
        g_flight_turn_rate = load / g_flight_speed;

    g_flight_turn_step = g_flight_turn_rate * g_flight_frame_time;
    if (g_flight_turn_step > g_flight_turn_limit)
        g_flight_turn_step = g_flight_turn_limit;

    g_flight_local_velocity[0] = guest_fn_b45a2(g_flight_turn_step) * g_flight_speed;
    g_flight_local_velocity[2] = 0.0;
    g_flight_local_velocity[1] = guest_fn_b45ac(g_flight_turn_step) * direction * g_flight_speed;
    matrix_vector_88f6c(FLIGHT_ADDRESS(g_flight_world_velocity),
                        FLIGHT_ADDRESS(g_flight_local_velocity),
                        FLIGHT_ADDRESS(g_flight_turn_matrix));

    if (g_ui_active_record_scan_latch == 0)
        g_flight_world_velocity[2] = g_flight_gravity * g_flight_frame_time +
                                     g_flight_world_velocity[2];
    g_flight_heading = atan2_b4620(g_flight_world_velocity[1], g_flight_world_velocity[0]);
}

typedef struct EF_PACKED flight_step_record {
    uint8_t reserved_00[0x18];
    uint8_t type;
    uint8_t reserved_19[0x17];
    ef_addr32 target;
    uint8_t reserved_34[0x0c];
    int16_t selection_ticks;
    uint8_t reserved_42[9];
    ef_addr32 owner;
    uint8_t reserved_4f[7];
    uint16_t target_index;
    uint8_t climb_state;
    uint8_t alternate_target;
    uint8_t suppress_steering;
} flight_step_record;

EF_STATIC_ASSERT(flight_step_type_off, offsetof(flight_step_record, type) == 0x18);
EF_STATIC_ASSERT(flight_step_target_off, offsetof(flight_step_record, target) == 0x30);
EF_STATIC_ASSERT(flight_step_ticks_off, offsetof(flight_step_record, selection_ticks) == 0x40);
EF_STATIC_ASSERT(flight_step_owner_off, offsetof(flight_step_record, owner) == 0x4b);
EF_STATIC_ASSERT(flight_step_index_off, offsetof(flight_step_record, target_index) == 0x56);
EF_STATIC_ASSERT(flight_step_climb_off, offsetof(flight_step_record, climb_state) == 0x58);
EF_STATIC_ASSERT(flight_step_alternate_off, offsetof(flight_step_record, alternate_target) == 0x59);
EF_STATIC_ASSERT(flight_step_suppress_off, offsetof(flight_step_record, suppress_steering) == 0x5a);

static void update_flight_step_speed(flight_step_record *record)
{
    volatile double density_scale;
    double acceleration;

    if (record->type == 14 && g_flight_pitch > g_flight_climb_pitch_threshold) {
        record->climb_state = 0;
        if (g_flight_speed > g_flight_climb_speed_threshold)
            g_flight_speed += g_flight_climb_speed_adjustment;
        return;
    }

    density_scale = g_flight_density * g_flight_drag_scale;
    acceleration = (g_ui_active_record_scan_latch * g_flight_thrust -
        square_double_b3fd0(g_flight_speed) * density_scale * g_flight_drag_coefficient) /
        g_flight_mass;
    g_flight_acceleration = acceleration;
    g_flight_speed = acceleration * g_flight_frame_time + g_flight_speed;
}

static void steer_flight_step(flight_step_record *record, ef_addr32 address)
{
    ef_addr32 target = record->target;
    uint8_t mode;

    if (indexed_object_is_canonical(target) && EF_U8(target + 0x141u) != 0 &&
        guest_random_word() % (600 / g_simulation_tick_step + 1) == 6 &&
        EF_S16(target + 0x28u) == g_active_grid_index)
        record->suppress_steering = 1;

    if ((EF_U8(target + 0x24u) & 8u) != 0 || record->target == 0 ||
        record->suppress_steering != 0 ||
        (indexed_object_is_canonical(record->target) && record->target_index == 0xff)) {
        project_aim_vector_89f50();
        return;
    }

    build_flight_direction_88fb4(FLIGHT_ADDRESS(g_flight_forward_direction),
                                 g_flight_heading, g_flight_pitch);
    subtract_scene_vectors(FLIGHT_ADDRESS(g_flight_target_delta),
                           FLIGHT_ADDRESS(g_flight_world_position),
                           FLIGHT_ADDRESS(g_flight_target_position));
    if (normalize_vector_b4424(FLIGHT_ADDRESS(g_flight_target_direction),
                               FLIGHT_ADDRESS(g_flight_target_delta))) {
        g_flight_turn_limit = guest_fn_88ff8_x(FLIGHT_ADDRESS(g_flight_forward_direction),
                                             FLIGHT_ADDRESS(g_flight_target_direction));
    }
    if (!(g_flight_turn_limit >= g_flight_min_steering_angle)) {
        project_aim_vector_89f50();
        return;
    }

    if (record->alternate_target != 0)
        try_take_target_89ac0(address);
    else
        lock_on_target_899d8(address);

    mode = g_flight_model_rows[(uint32_t)record->type * 145u];
    if ((mode == 1 || mode == 3) && record->alternate_target == 0 &&
        indexed_object_is_canonical(record->target) && g_flight_speed != 0.0)
        update_best_direction_8a1dc(address);

    steer_flight_vector_89fbc();
}

/* 0x8a318, 956 bytes. Advance a flight object's speed, heading and position. */
void step_flight_object_8a318(ef_addr32 address)
{
    flight_step_record *record = ef_guest_memory_ptr(address);
    ef_addr32 owner = record->owner;
    double pitch_ratio = 0.0;

    if (owner != 0 && (record->type == 10 || record->type == 11) &&
        g_watched_unit != EF_S16(owner + 0x16u))
        record->suppress_steering = 1;

    record->selection_ticks = (int16_t)(record->selection_ticks - g_simulation_tick_step);
    if (record->selection_ticks <= 0)
        refresh_record_selection(address);
    load_flight_model_89c64(address);

    update_flight_step_speed(record);
    if (g_preview_approach_phase != 0)
        step_approach_897c4(address);
    if (record->type == 8)
        damp_heading_89478();

    steer_flight_step(record, address);
    g_flight_speed = vector_length_b4364(FLIGHT_ADDRESS(g_flight_world_velocity));
    if (g_flight_speed != 0.0)
        pitch_ratio = -g_flight_world_velocity[2] / g_flight_speed;
    if (!(pitch_ratio <= 1.0))
        pitch_ratio = 1.0;
    if (!(pitch_ratio >= g_flight_min_pitch_ratio))
        pitch_ratio = -1.0;
    g_flight_pitch = guest_fn_deb1a_x(pitch_ratio);

    g_flight_world_position[0] += g_flight_world_velocity[0] * g_flight_frame_time;
    g_flight_world_position[1] += g_flight_world_velocity[1] * g_flight_frame_time;
    g_flight_world_position[2] += g_flight_world_velocity[2] * g_flight_frame_time;
    scale_vector_to_ints_88d90(address, FLIGHT_ADDRESS(g_flight_world_position));
    write_flight_angles_88ddc(address, g_flight_pitch, g_flight_heading, g_flight_speed);

    if (record->target != 0 && EF_U32(g_last_transform_child + 4u) == 0x80000000u)
        record->suppress_steering = 0;
}
