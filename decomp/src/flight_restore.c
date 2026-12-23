/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Starting a flight in the flight model. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define GRAVITY 9.81
#define HALF 0.5

/* A wheel position in body axes: 0 along, 1 across, 2 down. */
static double wheel_axis(const uint32_t *position, int axis)
{
    return ((const double *)position)[axis];
}

/* 0x000e740c, 698 bytes. Take the start record (0x4332c8) into the flight
 * model: set up the kind of model (3 and 4 have their own geometry, others
 * use 0x10c1b0), take the position and the angles, rebuild the attitude,
 * fly along the nose with the start speed and, for a start on the ground,
 * set the height at which the struts carry the weight. The rates, the
 * controls and the autopilot are reset. */
void restore_flight_state_e740c(void)
{
    double weight;
    double nose_x;
    double inverse;
    double main_load;
    double nose_height;
    double main_height;
    double main_x;

    g_flight_start.pending = 0u;
    g_flight_model_kind = g_flight_start.model_kind;
    if (g_flight_start.model_kind == 3u)
        initialize_flight_model3_10a580();
    else if (g_flight_start.model_kind == 4u)
        initialize_flight_model4_10b4e0();
    else
        initialize_default_flight_geometry_10c1b0();
    g_flight_position[0] = g_flight_start.position[0];
    g_flight_position[1] = g_flight_start.position[1];
    g_flight_position[2] = g_flight_start.position[2];
    g_flight_attitude_mode = 0u;
    g_heading_angle = g_flight_start.heading;
    g_pitch_angle = g_flight_start.pitch;
    g_roll_angle = g_flight_start.roll;
    update_attitude_matrix_e9c00();
    g_flight_velocity[0] = g_attitude_matrix[0][0] * g_flight_start.speed;
    g_flight_velocity[1] = g_attitude_matrix[1][0] * g_flight_start.speed;
    g_flight_velocity[2] = g_attitude_matrix[2][0] * g_flight_start.speed;
    if (g_flight_start.on_ground != 0u) {
        nose_x = wheel_axis(g_nose_wheel_position, 0);
        main_x = -wheel_axis(g_left_wheel_position, 0);
        weight = (g_empty_mass + g_fuel_mass + g_store_mass) * GRAVITY;
        inverse = 1.0 / (nose_x + main_x);
        main_load = weight * nose_x * inverse;
        main_height = wheel_axis(g_left_wheel_position, 2) - main_load / g_wheel_springs[1] * HALF;
        nose_height = wheel_axis(g_nose_wheel_position, 2) - (weight - main_load) / g_wheel_springs[0];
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
    g_model_unused_control = 0.0;
    g_elevator_limit_down = -1.0;
    g_elevator_limit_up = 1.0;
    g_aileron_limit = 1.0;
    g_sideslip_angle = 0.0;
    g_rudder_limit = 1.0;
    g_approach_target_position[1] = g_flight_position[1];
    g_model_airbrake_out = 0u;
    g_approach_target_position[2] = g_flight_position[2];
    g_model_drag_chute_fitted = g_flight_start.drag_chute_fitted;
    g_approach_control_enabled = 0u;
    g_approach_mode = 0u;
}
