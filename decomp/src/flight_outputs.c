/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The results of the flight model of the player's aircraft: the model fills
 * the output record (0x4330d9) after a step, the game takes it. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_autopilot.h"
#include "ef_globals.h"

/* 0xe4340, 1034 bytes. Fill the output record from the flight model once a
 * step is done (read back by the game with 0x7957c). The surface angles are
 * the positions times their full deflection; the equivalent airspeed goes
 * through the checked square root 0xa4470. */
void send_flight_output_e4340(void)
{
    unsigned i;

    for (i = 0; i < 3u; ++i) {
        g_flight_output.position[i] = g_flight_position[i];
        g_flight_output.acceleration[i] = g_body_acceleration[i];
        g_flight_output.velocity[i] = g_flight_velocity[i];
        g_flight_output.attitude[i][0] = g_attitude_matrix[i][0];
        g_flight_output.attitude[i][1] = g_attitude_matrix[i][1];
        g_flight_output.attitude[i][2] = g_attitude_matrix[i][2];
    }
    g_flight_output.body_rates[0] = g_roll_rate;
    g_flight_output.body_rates[1] = g_pitch_rate;
    g_flight_output.body_rates[2] = g_yaw_rate;
    g_flight_output.heading = g_heading_angle;
    g_flight_output.pitch = g_pitch_angle;
    g_flight_output.roll = g_roll_angle;
    g_flight_output.airspeed = g_airspeed;
    g_flight_output.airspeed_squared = g_airspeed_squared;
    g_flight_output.ground_speed = g_ground_speed;
    g_flight_output.equivalent_airspeed = g_airspeed * guest_fn_a4470(g_air_density / g_sea_level_density);
    g_flight_output.angle_of_attack = g_angle_of_attack;
    g_flight_output.sideslip = g_sideslip_angle;
    g_flight_output.normal_load = g_normal_load;
    g_flight_output.mach_number = g_mach_number;
    g_flight_output.fuel_mass = g_fuel_mass;
    g_flight_output.fuel_flow = g_fuel_flow;
    g_flight_output.engine_spool = g_engine_spool;
    g_flight_output.left_engine = g_left_engine_output;
    g_flight_output.right_engine = g_right_engine_output;
    g_flight_output.nose_wheel_angle = g_nose_wheel_angle;
    g_flight_output.airbrake_position = g_airbrake_position;
    g_flight_output.airbrake_fitted = g_airbrake_fitted;
    g_flight_output.drag_chute_fitted = g_model_drag_chute_fitted;
    g_flight_output.gear_down = g_model_gear_down;
    g_flight_output.on_ground = g_model_on_ground;
    g_flight_output.brakes_set = g_model_brakes_set;
    g_flight_output.nose_steering = g_nose_steering_active;
    g_flight_output.airbrake_out = g_model_airbrake_out;
    g_flight_output.drag_chute_open = g_model_drag_chute_open;
    g_flight_output.arrestor_hook_down = g_arrestor_hook_down;
    g_flight_output.arrestor_cable_present = g_arrestor_cable_present;
    g_flight_output.level_attitude = g_model_level_attitude;
    g_flight_output.level_wings = g_model_level_wings;
    g_flight_output.autopilot = g_model_autopilot_engaged;
    g_flight_output.autopilot_mode = g_model_autopilot_mode;
    g_flight_output.frozen = g_flight_model_frozen;
    g_flight_output.elevator_angle = g_elevator * g_full_elevator_angle;
    g_flight_output.aileron_angle = g_aileron * g_full_aileron_angle;
    g_flight_output.rudder_angle = g_rudder * g_full_rudder_angle;
    g_flight_output.flap_angle = g_flap * g_full_flap_angle;
    g_flight_output.nose_strut = g_nose_strut_travel;
    g_flight_output.left_strut = g_left_strut_travel;
    g_flight_output.right_strut = g_right_strut_travel;
    g_flight_output.reheat = g_reheat_level;
    g_flight_output.autopilot_height = g_model_autopilot_height;
    g_flight_output.target_speed = g_target_speed;
}

/* fistp of an already truncated value. */
static int32_t store_integer(double x);
#pragma aux store_integer = "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [eax] modify exact [eax]
#ifdef EF_DECOMP_NATIVE
static int32_t store_integer(double x)
{
    return (int32_t)__builtin_rint(x);
}
#endif

static uint8_t truncated_byte(double value)
{
    return (uint8_t)store_integer(truncate_9d72c(value));
}

#define GEAR_LIMIT_SPEED 150.0

/* 0x0007957c, 1111 bytes. Take the flight model's results over into the
 * player's globals and publish the cockpit view. The gear is pulled up
 * (0x18118) above 150 m/s. The fuel stays as it is while 0x125846 is 1. An
 * autopilot the model has given up is switched off, except by the auto level key. */
void receive_flight_output_7957c(void)
{
    double heading;
    double roll;
    unsigned i;

    g_player_on_ground = g_flight_output.on_ground;
    for (i = 0; i < 3u; ++i) {
        g_player_acceleration[i] = g_flight_output.acceleration[i];
        g_player_velocity[i] = g_flight_output.velocity[i];
    }
    g_tactical_climb_rate = g_flight_output.velocity[2];
    g_player_equivalent_airspeed = g_flight_output.equivalent_airspeed;
    g_player_ground_speed = g_flight_output.ground_speed;
    if (g_player_ground_speed > GEAR_LIMIT_SPEED && g_landing_gear_down != 0u)
        toggle_landing_gear_18118();
    /* The pitch is still that of the last frame. */
    g_player_horizontal_speed = cos_b45a2(g_player_pitch_angle) * g_flight_output.ground_speed;
    for (i = 0; i < 3u; ++i)
        g_player_position[i] = g_flight_output.position[i];
    g_player_flap_angle = g_flight_output.flap_angle;
    g_player_elevator_angle = g_flight_output.elevator_angle;
    g_player_aileron_angle = g_flight_output.aileron_angle;
    g_player_rudder_angle = g_flight_output.rudder_angle;
    g_player_nose_wheel_angle = truncated_byte(g_flight_output.nose_wheel_angle);
    g_player_nose_strut = g_flight_output.nose_strut;
    g_player_left_strut = g_flight_output.left_strut;
    g_player_right_strut = g_flight_output.right_strut;
    heading = g_flight_output.heading;
    roll = g_flight_output.roll;
    g_player_heading_copy_1 = heading;
    g_player_heading_copy_2 = heading;
    g_player_roll_copy = roll;
    g_player_angle_of_attack = g_flight_output.angle_of_attack;
    g_player_pitch_angle = g_flight_output.pitch;
    g_player_heading_angle = heading;
    g_player_roll_angle = roll;
    for (i = 0; i < 3u; ++i)
        g_player_body_rates[i] = g_flight_output.body_rates[i];
    g_player_pitch_copy = g_player_pitch_angle;
    g_load_factor = g_flight_output.normal_load;
    if (g_frontend_connection_mode != 1u)
        g_fuel_remaining = g_flight_output.fuel_mass;
    g_player_fuel_flow = g_flight_output.fuel_flow;
    g_tactical_mach = g_flight_output.mach_number;
    g_player_airbrake_out = g_flight_output.airbrake_out;
    g_engine_power = g_flight_output.engine_spool;
    g_player_afterburner = g_flight_output.reheat;
    g_player_airbrake_fitted = g_flight_output.airbrake_fitted;
    g_player_airbrake_position = g_flight_output.airbrake_position;
    g_drag_chute_open = g_flight_output.drag_chute_open;
    g_left_engine_running = truncated_byte(g_flight_output.left_engine);
    g_player_hook_down = g_flight_output.arrestor_hook_down;
    g_right_engine_running = truncated_byte(g_flight_output.right_engine);
    g_flight_frozen = g_flight_output.frozen;
    g_level_attitude_command = g_flight_output.level_attitude;
    g_level_wings_command = g_flight_output.level_wings;
    if (g_flight_output.autopilot == 0u && g_autopilot_engaged != 0u &&
        g_autopilot_mode != AUTOPILOT_AUTO_LEVEL)
        g_autopilot_engaged = 0u;
    g_autopilot_height = g_flight_output.autopilot_height;
    g_player_attitude_00 = g_flight_output.attitude[0][0];
    g_player_attitude_01 = g_flight_output.attitude[0][1];
    g_player_attitude_02 = g_flight_output.attitude[0][2];
    g_player_attitude_10 = g_flight_output.attitude[1][0];
    g_player_attitude_11 = g_flight_output.attitude[1][1];
    g_player_attitude_12 = g_flight_output.attitude[1][2];
    g_player_attitude_20 = g_flight_output.attitude[2][0];
    g_player_attitude_21 = g_flight_output.attitude[2][1];
    g_player_attitude_22 = g_flight_output.attitude[2][2];
    publish_view_799d4();
}

/* 0xe474c, 56 bytes. Store two arguments and run the shutdown call chain. */
void store_args_and_shutdown_e474c(uint32_t stack_a,
                                   uint32_t stack_b)
{
    EF_U32(0x004330d0u) = stack_a;
    EF_U32(0x004330d4u) = stack_b;
    guest_fn_e6990_w();
    guest_fn_109440_w();
    total_forces_1098f0();
    guest_fn_109a80_w();
    guest_fn_109b20_w();
    guest_fn_d6090_w();
    guest_fn_e4340_w();
}
