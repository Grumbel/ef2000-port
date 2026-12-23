/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The flight model's results for the game: filling the output record
 * (0x4330d9). */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0xe4340, 1034 bytes. Fill the output record from the flight model once a
 * step is done (read back by the game with 0x7957c). The surface angles are
 * the positions times their full deflection; the equivalent airspeed goes
 * through the checked square root 0xa4470. */
void save_flight_e4340(void)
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
	g_flight_output.cancel_pitch = g_cancel_pitch_requested;
	g_flight_output.cancel_roll = g_cancel_roll_requested;
	g_flight_output.autopilot = g_approach_control_enabled;
	g_flight_output.autopilot_mode = g_approach_mode;
	g_flight_output.frozen = g_flight_model_frozen;
	g_flight_output.elevator_angle = g_elevator * g_full_elevator_angle;
	g_flight_output.aileron_angle = g_aileron * g_full_aileron_angle;
	g_flight_output.rudder_angle = g_rudder * g_full_rudder_angle;
	g_flight_output.flap_angle = g_flap * g_full_flap_angle;
	g_flight_output.nose_strut = g_nose_strut_travel;
	g_flight_output.left_strut = g_left_strut_travel;
	g_flight_output.right_strut = g_right_strut_travel;
	g_flight_output.reheat = g_reheat_level;
	g_flight_output.autopilot_height = g_approach_reference_height;
	g_flight_output.target_speed = g_target_speed;
}
