/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* One step of the flight model's air data: body velocities, angle of
 * attack and sideslip, airspeeds and Mach number. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))


#define KILO 0.001
#define MINUS_KILO (-0.001)
#define TRACK_MIN_SPEED 5.0
#define DENSITY_RATIO 0.8163265306122449   /* 1 / 1.225 */
#define MACH_LIMIT 6.0


static void update_alpha(void)
{
    double u = g_air_velocity[0];
    double p = g_pitch_rate;
    double pitch_term;
    double yaw_term;
    double alpha;
    double c;
    double s;

    g_angle_of_attack = guest_fn_dc1e9_st(g_air_velocity[2], u);
    pitch_term = g_body_acceleration[0] - p * g_air_velocity[2] +
                 g_yaw_rate * g_air_velocity[1];
    yaw_term = g_body_acceleration[2] - g_roll_rate * g_air_velocity[1] +
               p * g_air_velocity[0];
    alpha = g_angle_of_attack;
    c = cos_b45a2(alpha);
    s = sin_b45ac(alpha);
    g_alpha_rate = (yaw_term * c - pitch_term * s) * (c / g_air_velocity[0]);
    g_sideslip_angle = guest_fn_dc1e9_st(g_air_velocity[1], g_air_velocity[0]);
}

/* 0x000e6990, 706 bytes. Load the inputs, transform the air-relative
 * and ground velocities into the body frame and derive the climb rate,
 * ground track, alpha and its rate, sideslip, airspeeds and Mach number;
 * then advance the clock and update the aero scales and stores. */
void update_air_data_e6990(void)
{
    uint32_t air[6];
    ef_addr32 relative = ef_guest_address(air);
    double sum;
    double horizontal;
    double mach;

    receive_flight_input_e70fc();
    sub_vectors_doubles(relative, ef_guest_address(g_flight_velocity), ef_guest_address(g_wind_velocity));
    matrix_transpose_mul_vector_b4508(ef_guest_address(g_air_velocity), relative, ef_guest_address(g_attitude_matrix));
    matrix_transpose_mul_vector_b4508(ef_guest_address(g_body_velocity), ef_guest_address(g_flight_velocity), ef_guest_address(g_attitude_matrix));
    g_altitude_km = -g_flight_position[2] * KILO;
    if (0.0 > g_altitude_km)
        g_altitude_km = 0.0;
    if ((g_flight_velocity[0] > KILO || !(g_flight_velocity[0] >= MINUS_KILO)) &&
        g_body_velocity[0] > TRACK_MIN_SPEED)
        g_track_angle = guest_fn_dc1e9_st(g_flight_velocity[1], g_flight_velocity[0]);
    g_approach_heading_angle = g_heading_angle;
    g_approach_altitude_angle = g_pitch_angle;
    g_roll_angle_copy = g_roll_angle;
    g_total_mass = g_empty_mass + g_fuel_mass + g_store_mass;
    if (!(1.0 >= guest_fn_b427c_x(g_air_velocity[0]))) {
        update_alpha();
    } else {
        g_angle_of_attack = 0.0;
        g_alpha_rate = 0.0;
        g_sideslip_angle = 0.0;
    }
    update_atmosphere_e6c54();
    sum = g_air_velocity[1] * g_air_velocity[1] + g_air_velocity[0] * g_air_velocity[0] +
          g_air_velocity[2] * g_air_velocity[2];
    g_airspeed_squared = sum;
    g_airspeed = guest_fn_a4470(sum);
    g_equivalent_airspeed =
        guest_fn_a4470(g_air_density * DENSITY_RATIO) * g_airspeed;
    horizontal = g_flight_velocity[1] * g_flight_velocity[1] + g_flight_velocity[0] * g_flight_velocity[0];
    g_ground_speed = guest_fn_a4470(g_flight_velocity[2] * g_flight_velocity[2] + horizontal);
    g_horizontal_speed = guest_fn_a4470(horizontal);
    mach = g_airspeed / g_speed_of_sound;
    g_mach_number = mach;
    if (mach > MACH_LIMIT)
        g_mach_number = 6.0;
    g_flight_time = g_flight_control_time_step + g_flight_time;
    update_aero_coefficients_e6e58();
    burn_fuel_e6d78();
}
