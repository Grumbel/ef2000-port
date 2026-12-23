/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Integrating the flight model's body rates into the attitude angles. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define HALF 0.5
#define RATE_FLOOR (-100000.0)

/* 0x000d6090, 679 bytes. Advance the position by the velocity and half
 * the acceleration unless paused or frozen, up to 100 km high. Then turn
 * the body rates of the middle of the step into angle rates: with a steep
 * nose for the spin, tilt and precession angles, otherwise for heading,
 * pitch and roll (kept when frozen), and rebuild the attitude matrix. */
void integrate_attitude_d6090(void)
{
    double rate[3];
    double s;
    double c;
    double u;
    double t;
    double sec;

    if (g_attitude_frozen == 0u && g_flight_model_frozen == 0u) {
        g_flight_position[0] = g_flight_velocity[0] * g_flight_control_time_step -
                              g_world_acceleration[0] * g_flight_control_time_step * g_flight_control_time_step * HALF +
                              g_flight_position[0];
        g_flight_position[1] = g_flight_velocity[1] * g_flight_control_time_step -
                              g_world_acceleration[1] * g_flight_control_time_step * g_flight_control_time_step * HALF +
                              g_flight_position[1];
        g_flight_position[2] = g_flight_velocity[2] * g_flight_control_time_step -
                              g_world_acceleration[2] * g_flight_control_time_step * g_flight_control_time_step * HALF +
                              g_flight_position[2];
        if (!(g_flight_position[2] >= RATE_FLOOR)) {
            g_flight_position[2] = -100000.0;
        }
    }
    rate[0] = g_roll_rate - g_roll_acceleration * g_flight_control_time_step * HALF;
    rate[1] = g_pitch_rate - g_pitch_acceleration * g_flight_control_time_step * HALF;
    rate[2] = g_yaw_rate - g_yaw_acceleration * g_flight_control_time_step * HALF;
    if (g_flight_attitude_mode == 1u) {
        c = cos_b45a2(g_steep_spin_angle);
        s = sin_b45ac(g_steep_spin_angle);
        u = rate[1] * c + rate[0] * s;
        g_steep_precession_rate = u / sin_b45ac(g_steep_tilt_angle);
        g_steep_tilt_rate = rate[0] * c - rate[1] * s;
        t = rate[2] - u / tan_b45fa(g_steep_tilt_angle);
        g_steep_spin_rate = t;
        g_steep_spin_angle = t * g_flight_control_time_step + g_steep_spin_angle;
        g_steep_tilt_angle = g_steep_tilt_rate * g_flight_control_time_step + g_steep_tilt_angle;
        g_steep_precession_angle = g_flight_control_time_step * g_steep_precession_rate + g_steep_precession_angle;
    } else {
        s = sin_b45ac(g_roll_angle);
        c = cos_b45a2(g_roll_angle);
        sec = 1.0 / cos_b45a2(g_pitch_angle);
        g_heading_angle_rate = rate[1] * s * sec + rate[2] * c * sec;
        g_pitch_angle_rate = rate[1] * c - rate[2] * s;
        t = tan_b45fa(g_pitch_angle);
        g_roll_angle_rate = rate[0] + rate[1] * s * t + rate[2] * c * t;
        if (g_flight_model_frozen == 0u) {
            g_heading_angle = g_heading_angle_rate * g_flight_control_time_step + g_heading_angle;
            g_pitch_angle = g_pitch_angle_rate * g_flight_control_time_step + g_pitch_angle;
            g_roll_angle = g_flight_control_time_step * g_roll_angle_rate + g_roll_angle;
        }
    }
    update_attitude_matrix_e9c00();
}
