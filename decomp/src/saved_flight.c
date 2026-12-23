/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The flight model's results for the game: taking them from the output
 * record (0x4330d9). */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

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
#define AUTOPILOT_MODE_4 4u

/* 0x0007957c, 1111 bytes. Take the flight model's results over into the
 * player's globals and publish the cockpit view. The gear is pulled up
 * (0x18118) above 150 m/s. The fuel stays as it is while 0x125846 is 1. An
 * autopilot the model has given up is switched off, except in mode 4. */
void load_saved_flight_7957c(void)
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
        toggle_hint_flag_18118();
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
    g_cockpit_tracking_active = g_flight_output.cancel_pitch;
    g_cancel_roll_command = g_flight_output.cancel_roll;
    if (g_flight_output.autopilot == 0u && g_autopilot_engaged != 0u &&
        g_autopilot_mode != AUTOPILOT_MODE_4)
        g_autopilot_engaged = 0u;
    g_grid_displayed_slot_height = g_flight_output.autopilot_height;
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
