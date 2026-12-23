/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Restoring the flight model from a saved aircraft state. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define SAVED_POSITION 0x004332d2u     /* 3 doubles */
#define SAVED_SPEED 0x004332eau
#define SAVED_ANGLES 0x004332f2u    /* 3 doubles */
/* Wheel positions in body axes: x along, z down. */
#define WHEEL_X(wheel) EF_F64(ef_guest_address(wheel))
#define WHEEL_Z(wheel) EF_F64(ef_guest_address(wheel) + 16u)
#define GRAVITY 9.81
#define HALF 0.5

static void copy_double(ef_addr32 dst, ef_addr32 src)
{
    EF_U32(dst) = EF_U32(src);
    EF_U32(dst + 4u) = EF_U32(src + 4u);
}

/* 0x000e740c, 698 bytes. Restore the flight model: select the model
 * (0x43330b; 3 and 4 have their own geometry setup, others use 0x10c1b0),
 * copy the saved position and attitude angles, rebuild the attitude, fly
 * along the nose with the saved speed and, for a start on the ground, set
 * the height at which the struts carry the weight. The remaining rates and
 * the control and damping state are reset. */
void restore_flight_state_e740c(void)
{
    double weight;
    double nose_x;
    double inverse;
    double main_load;
    double nose_height;
    double main_height;
    double main_x;

    g_flight_restore_pending = 0u;
    g_flight_model_kind = g_saved_flight_model;
    if (g_saved_flight_model == 3u)
        initialize_flight_model3_10a580();
    else if (g_saved_flight_model == 4u)
        initialize_flight_model4_10b4e0();
    else
        initialize_default_flight_geometry_10c1b0();
    copy_double(ef_guest_address(g_flight_position), SAVED_POSITION);
    copy_double(ef_guest_address(&g_flight_position[1]), SAVED_POSITION + 8u);
    g_flight_attitude_mode = 0u;
    copy_double(ef_guest_address(&g_flight_position[2]), SAVED_POSITION + 16u);
    copy_double(ef_guest_address(&g_heading_angle), SAVED_ANGLES);
    copy_double(ef_guest_address(&g_pitch_angle), SAVED_ANGLES + 8u);
    copy_double(ef_guest_address(&g_roll_angle), SAVED_ANGLES + 16u);
    update_attitude_matrix_e9c00();
    g_flight_velocity[0] = g_attitude_matrix[0][0] * EF_F64(SAVED_SPEED);
    g_flight_velocity[1] = g_attitude_matrix[1][0] * EF_F64(SAVED_SPEED);
    g_flight_velocity[2] = g_attitude_matrix[2][0] * EF_F64(SAVED_SPEED);
    if (g_saved_on_ground != 0u) {
        nose_x = WHEEL_X(g_nose_wheel_position);
        main_x = -WHEEL_X(g_left_wheel_position);
        weight = (g_empty_mass + g_fuel_mass + g_store_mass) * GRAVITY;
        inverse = 1.0 / (nose_x + main_x);
        main_load = weight * nose_x * inverse;
        main_height = WHEEL_Z(g_left_wheel_position) - main_load / g_wheel_springs[1] * HALF;
        nose_height = WHEEL_Z(g_nose_wheel_position) - (weight - main_load) / g_wheel_springs[0];
        g_flight_position[2] = g_ground_height - (main_height + main_x * ((nose_height - main_height) * inverse));
        g_model_gear_down = 1u;
    }
    g_roll_rate = 0.0;
    g_pitch_rate = 0.0;
    g_yaw_rate = 0.0;
    if (g_model_on_ground != 0u)
        g_engine_spool = 0.0;
    g_approach_target_position[0] = g_flight_position[0];
    g_reheat_level = 0.0;
    g_elevator = 0.0;
    g_aileron = 0.0;
    g_rudder = 0.0;
    g_pilot_aileron = 0.0;
    g_pilot_elevator = 0.0;
    g_pilot_rudder = 0.0;
    EF_F64(0x004329f0u) = 0.0;
    g_elevator_limit_down = -1.0; /* -1.0 */
    g_elevator_limit_up = 1.0; /* 1.0 */
    g_aileron_limit = 1.0;
    g_sideslip_angle = 0.0;
    g_rudder_limit = 1.0;
    g_approach_target_position[1] = g_flight_position[1];
    g_model_airbrake_out = 0u;
    g_approach_target_position[2] = g_flight_position[2];
    g_model_drag_chute_fitted = g_saved_drag_chute_fitted;
    g_approach_control_enabled = 0u;
    g_approach_mode = 0u;
}
