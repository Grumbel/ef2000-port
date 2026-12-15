/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <math.h>

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#ifndef EF_DECOMP_NATIVE
extern double g_sink_height_now;
extern double g_sink_height_before;
extern double g_sink_factor_load;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_sink_warning_active;
#endif

static void update_approach_control(void)
{
    double pressure;
    double load;

    if (!g_approach_control_enabled)
        return;

    if (g_approach_minimum_command < g_control_measured_command &&
        !((double)(int32_t)abs_a28f2((int32_t)truncate_9d72c(g_control_sample_angle)) >=
          g_approach_angle_limit)) {
        pressure = g_control_dynamic_pressure * g_control_air_density *
            g_control_reference_area;
        load = g_sink_factor_load * g_control_speed_scale * g_control_load_scale;
        if (!(pressure * g_control_upper_bound >= load) ||
            !(pressure * g_control_upper_force >= load))
            release_sink_warning_109704();
    }

    if (!(g_control_sample_angle >= g_approach_angle_limit) &&
        g_control_sample_angle > g_approach_minimum_angle) {
        pressure = g_control_dynamic_pressure * g_control_air_density *
            g_control_reference_area;
        load = g_sink_factor_load * g_control_speed_scale * g_control_load_scale;
        if (pressure * g_control_upper_bound > load &&
            pressure * g_control_upper_force > load)
            update_approach_autopilot_11fd90();
    }
}

static void blend_attitude_commands(void)
{
    if (g_cancel_pitch_requested && !(g_control_cancel_speed >= g_control_cancel_speed_limit)) {
        if (!(fabs(g_control_pitch_command) > g_control_neutral_band) &&
            !(fabs(g_control_pitch_angle) >= g_control_pitch_capture_limit))
            g_control_pitch_command = -g_control_pitch_angle;
        if (!(fabs(g_control_roll_command) > g_control_neutral_band) &&
            !(fabs(g_control_roll_angle) >= g_control_roll_capture_limit))
            g_control_roll_command = -g_control_roll_angle * g_control_roll_scale;
    }

    if (g_cancel_roll_requested && !(fabs(g_control_roll_command) > g_control_neutral_band) &&
        !(fabs(g_control_roll_angle) >= g_control_roll_capture_limit))
        g_control_roll_command = -g_control_roll_angle * g_control_roll_scale;

    g_control_filtered_lift = (g_control_lift_command - g_control_filtered_lift) *
        g_flight_control_time_step + g_control_filtered_lift;
    g_control_filtered_warning = ((double)g_sink_warning_active - g_control_filtered_warning) *
        g_flight_control_time_step + g_control_filtered_warning;
    g_control_below_height_limit = g_control_height_limit_enabled &&
        !(g_sink_height_before >= g_control_height_limit);
}

static void update_lift_command(void)
{
    if (g_control_lift_enabled) {
        double effective_gain = g_control_lift_gain * g_control_lift_gain_scale;

        g_control_lift_command = ((g_sink_factor_load * g_control_speed_scale * g_control_load_scale) /
            (g_control_dynamic_pressure * g_control_air_density * g_control_reference_area) -
            g_control_lift_offset) / effective_gain;
        g_control_lift_response = g_control_lift_gain_scale *
            (g_control_lift_gain * g_control_lift_command) + g_control_lift_offset;
        g_control_lift_command += ((g_control_measured_lift - g_control_target_lift) *
            g_control_lift_feedback) * effective_gain;
        if (!(1.0 >= g_control_lift_command))
            g_control_lift_command = 1.0;
        if (0.0 > g_control_lift_command)
            g_control_lift_command = 0.0;
    } else {
        g_control_lift_command = 0.0;
    }

    if (g_control_height_limit_enabled) {
        if (g_cancel_roll_requested)
            g_control_lift_command = 0.0;
        else
            g_control_lift_command *= g_control_height_lift_scale;
    }
}

static void update_dynamic_forces(void)
{
    double lateral_inverse = 1.0 / (g_control_lateral_gain * g_control_lateral_response);
    double directional_inverse = 1.0 / (g_control_directional_response * g_control_directional_gain);
    double scaled_speed = g_control_speed * g_control_speed_scale;
    double speed_inverse = 1.0 / scaled_speed;
    double trim_inverse = 1.0 / (g_control_trim_gain * g_control_trim_response);
    double pitch_pressure_inverse = 1.0 / (g_control_dynamic_pressure *
        g_control_roll_scale * g_control_air_density * g_control_reference_area *
        g_control_pitch_arm);
    volatile double pitch_moment = g_control_pitch_moment * pitch_pressure_inverse;
    double trim_bias;

    g_control_lateral_demand += (g_control_lateral_base - g_control_lateral_reference) *
        g_control_coupling * lateral_inverse;
    g_control_lateral_demand += lateral_inverse *
        ((g_control_lateral_derivative - g_control_lateral_trim) * g_control_yaw_rate) *
        g_control_yaw_arm * speed_inverse;

    g_control_directional_demand = -g_control_directional_derivative *
        g_control_roll_command * g_control_yaw_arm /
        (scaled_speed * g_control_directional_gain * g_control_directional_response);
    g_control_directional_demand -= ((g_control_cross_gain * g_control_lateral_demand) *
        g_control_lateral_response + g_control_cross_feedback * g_control_coupling) *
        directional_inverse;
    g_control_directional_demand += g_control_yaw_arm * (directional_inverse *
        ((g_control_directional_derivative - g_control_directional_trim) *
         g_control_roll_rate)) * speed_inverse;

    g_control_pitch_bias_copy = g_control_pitch_bias;
    g_control_pitch_demand = -g_control_pitch_feedback * g_control_pitch_command *
        g_control_pitch_arm / (scaled_speed * g_control_trim_gain * g_control_trim_response);
    trim_bias = ((g_control_pitch_rate * g_control_pitch_derivative) * g_control_pitch_arm *
        speed_inverse + (g_control_lift_feedback * g_control_trim_feedback +
        g_control_pitch_bias)) + pitch_moment;
    g_control_pitch_offset = -(pitch_pressure_inverse * g_control_pitch_coupling +
        trim_bias) * trim_inverse;
    g_control_pitch_demand += g_control_pitch_offset;
    g_control_pitch_demand += speed_inverse * ((trim_inverse *
        (g_control_pitch_rate * g_control_pitch_feedback)) * g_control_pitch_arm);
}

static void update_dynamic_limits(void)
{
    volatile double pressure = g_control_dynamic_pressure * g_control_air_density *
        g_control_reference_area;
    volatile double pressure_inverse = 1.0 / pressure;
    double lower_position = g_control_lower_position;
    double upper_position = g_control_upper_position;
    volatile double upper_limit = g_control_upper_bound + g_control_upper_offset;
    double scaled_speed = g_control_speed * g_control_speed_scale;
    double speed_inverse = 1.0 / scaled_speed;
    double load_speed_inverse = 1.0 / (g_control_speed * g_sink_factor_load);
    double trim_inverse = 1.0 / (g_control_trim_gain * g_control_trim_response);
    double load_pitch_gain = g_control_pitch_feedback * g_control_pitch_arm *
        speed_inverse * g_sink_factor_load * g_control_load_scale;

    g_control_upper_force = upper_position * g_control_speed_scale *
        g_sink_factor_load * g_control_load_scale * pressure_inverse;
    g_control_lower_force = lower_position * g_control_speed_scale *
        g_sink_factor_load * g_control_load_scale * pressure_inverse;
    if (g_control_upper_force > upper_limit) {
        upper_position = (upper_limit / (g_sink_factor_load * g_control_speed_scale *
            g_control_load_scale)) * pressure;
        g_control_upper_force = upper_limit;
    }
    if (!(g_control_lower_force >= g_control_lower_bound)) {
        g_control_lower_force = g_control_lower_bound;
        lower_position = (g_control_lower_bound / (g_sink_factor_load *
            g_control_speed_scale * g_control_load_scale)) *
            (g_control_dynamic_pressure * g_control_air_density * g_control_reference_area);
    }

    g_control_lower_pitch_limit = -(((lower_position - g_control_measured_command) *
        load_pitch_gain) * load_speed_inverse) * trim_inverse;
    g_control_upper_pitch_limit = trim_inverse * (-(load_speed_inverse *
        (load_pitch_gain * (upper_position - g_control_measured_command))));
    g_control_roll_response = -g_control_directional_derivative * g_control_roll_scale_input *
        g_control_yaw_arm * speed_inverse / (g_control_directional_gain *
        g_control_directional_response);
    g_control_yaw_response = -(speed_inverse * (g_control_yaw_arm *
        (g_control_lateral_derivative * g_control_yaw_rate)) +
        g_control_lateral_base * g_control_yaw_input) /
        (g_control_lateral_gain * g_control_lateral_response);
    if (!(1.0 >= g_control_yaw_response))
        g_control_yaw_response = 1.0;
    g_control_yaw_response *= 1.0 - g_control_speed * g_control_neutral_band;
    if (0.0 > g_control_yaw_response)
        g_control_yaw_response = 0.0;

    g_control_upper_position_error = (upper_position - g_control_measured_command) *
        g_control_load_scale * (1.0 / g_control_speed);
    g_control_lower_position_error = (1.0 / g_control_speed) *
        (g_control_load_scale * (lower_position - g_control_measured_command));
    g_control_roll_reference = g_control_roll_scale_input;
}

static void use_fixed_control_geometry(void)
{
    volatile double pressure_without_area = g_control_air_density * g_control_dynamic_pressure;
    double pressure_inverse = 1.0 / (g_control_reference_area * pressure_without_area);
    volatile double pitch_moment = g_control_pitch_moment /
        (g_control_dynamic_pressure * g_control_roll_scale * g_control_air_density *
         g_control_reference_area * g_control_pitch_arm);
    double lift_per_speed = ((g_control_pitch_arm * g_control_pitch_derivative) /
        (g_control_speed_scale * g_control_speed)) * g_sink_factor_load * g_control_load_scale;
    double load_speed_inverse = 1.0 / (g_control_speed * g_sink_factor_load);
    double trim_inverse = 1.0 / (g_control_trim_gain * g_control_trim_response);
    double trim_bias = g_control_pitch_bias + pitch_moment;
    double trim_feedback = 1.0 / g_control_measured_lift;

    g_control_pitch_offset = g_control_fixed_pitch;
    g_control_pitch_demand = g_control_fixed_pitch_bias + g_control_pitch_offset;
    g_control_upper_force = g_control_upper_position * g_control_speed_scale *
        g_sink_factor_load * g_control_load_scale * pressure_inverse;
    g_control_lower_force = pressure_inverse * (g_control_lower_position * g_control_speed_scale *
        g_sink_factor_load * g_control_load_scale);
    g_control_lower_pitch_limit =
        -((g_control_lower_position * lift_per_speed) * load_speed_inverse +
          (((g_control_lower_force - g_control_force_reference) * g_control_trim_feedback) *
           trim_feedback + trim_bias)) * trim_inverse - g_control_pitch_offset;
    g_control_upper_pitch_limit =
        trim_inverse * (-(load_speed_inverse * (lift_per_speed * g_control_upper_position) +
          (trim_bias + trim_feedback * ((g_control_upper_force - g_control_force_reference) *
                                      g_control_trim_feedback)))) - g_control_pitch_offset;
    g_control_attitude_held = 0u;
    g_control_previous_dynamic_mode = 0u;
    g_control_roll_response = 1.0;
}

static double limit_demand(double demand)
{
    if (!(demand >= g_control_minimum_demand))
        return -1.0;
    if (!(1.0 >= demand))
        return 1.0;
    return demand;
}

static void check_control_sink_warning(void)
{
    if (g_control_sink_check && g_control_sink_angle_limit > g_control_sink_angle) {
        double previous_height = g_sink_height_now;

        g_sink_height_now = g_control_sink_scale * g_control_sink_angle *
            g_control_sink_height_scale;
        update_sink_warning_10958c();
        g_sink_height_now = previous_height;
    }
}

/* 0x118b60, 2869 bytes. Update approach assistance and the per-frame
 * control response, using saved demands below the minimum speed. */
void update_flight_control_response_118b60(void)
{
    update_approach_control();
    blend_attitude_commands();
    if (!(g_control_speed >= g_control_minimum_speed)) {
        g_control_directional_demand = g_control_saved_directional_demand;
        g_control_pitch_demand = g_control_saved_pitch_demand;
        g_control_filtered_lift = 0.0;
        g_control_lateral_demand = g_control_saved_lateral_demand;
        return;
    }

    if (g_control_dynamic_mode) {
        update_lift_command();
        update_dynamic_forces();
        update_dynamic_limits();
    } else {
        use_fixed_control_geometry();
    }

    g_control_pitch_demand = limit_demand(g_control_pitch_demand);
    g_control_directional_demand = limit_demand(g_control_directional_demand);
    g_control_lateral_demand = limit_demand(g_control_lateral_demand);
    check_control_sink_warning();
    g_cancel_pitch_requested = 0u;
    g_cancel_roll_requested = 0u;
}

enum {
    APPROACH_TARGET = 0,
    APPROACH_FIXED_RANGE = 1,
    APPROACH_TRACK_HEIGHT = 2,
    APPROACH_KEEP_COMMANDS = 3,
    APPROACH_LEVEL_AND_RELEASE = 4,
};

static void update_approach_target(void)
{
    if (g_approach_mode == APPROACH_TARGET) {
        g_approach_distance = distance_2d_b415c(
            ef_guest_address(g_approach_aircraft_position),
            ef_guest_address(g_approach_target_position)) * g_approach_distance_scale;
    }

    if (g_approach_mode == APPROACH_TARGET || g_approach_mode == APPROACH_TRACK_HEIGHT) {
        g_approach_bearing = guest_fn_dc1e9_st(
            g_approach_target_position[1] - g_approach_aircraft_position[1],
            g_approach_target_position[0] - g_approach_aircraft_position[0]);
    }

    if (g_approach_mode == APPROACH_TRACK_HEIGHT) {
        g_approach_reference_height = g_approach_target_position[2];
        g_approach_altitude_angle = guest_fn_dc1e9_st(
            g_approach_target_position[2] - g_approach_aircraft_position[2],
            g_approach_altitude_range);
    }

    if (g_approach_mode == APPROACH_TRACK_HEIGHT || g_approach_mode == APPROACH_FIXED_RANGE)
        g_approach_distance = 1000.0;
}

static double clamp_approach_ratio(double value)
{
    if (!(1.0 >= value))
        value = 1.0;
    if (!(value >= g_approach_minimum_ratio))
        value = -1.0;
    return value;
}

static double approach_bank_limit(double force)
{
    double available = g_control_dynamic_pressure * g_control_air_density *
        g_control_reference_area * force;
    double required = g_sink_factor_load * g_approach_weight_scale * g_approach_gravity;

    return acos_neg_e7df4(clamp_approach_ratio(required / available)) * g_approach_bank_scale;
}

static double approach_target_bank(void)
{
    volatile double limit = approach_bank_limit(g_control_upper_bound);
    double bearing_error;
    double turn_component;
    double bank;

    if (!(g_control_upper_force >= g_control_upper_bound))
        limit = approach_bank_limit(g_control_upper_force);
    bearing_error = wrap_angle_b42f0(g_approach_bearing - g_approach_heading);
    turn_component = sin_b45ac(bearing_error * g_approach_gain) *
        g_control_upper_position_error * g_sink_height_before;
    bank = guest_fn_dc1e9_st(turn_component, g_approach_gravity);
    if (bank > limit)
        bank = limit;
    if (!(bank >= -limit))
        bank = -limit;
    return bank;
}

static void update_approach_pitch(double requested)
{
    double change = requested - g_approach_flight_path_angle;
    double feedforward;

    if (g_approach_horizontal_range > g_approach_distance_scale)
        feedforward = fabs((sin_b45ac(g_control_roll_angle) * g_approach_gravity) *
            guest_fn_b45fa(g_control_roll_angle) / g_sink_height_before);
    else
        feedforward = 0.0;

    if (requested > g_approach_flight_path_angle)
        change = change * g_approach_weight_scale / cos_b45a2(g_control_roll_angle);
    else
        change *= cos_b45a2(g_control_roll_angle);

    g_approach_pitch_output = change + feedforward;
    g_approach_pitch_output -= g_control_pitch_rate * g_approach_gain;
    if (g_approach_pitch_output > g_control_upper_position_error)
        g_approach_pitch_output = g_control_upper_position_error;
    if (!(g_approach_pitch_output >= g_control_lower_position_error))
        g_approach_pitch_output = g_control_lower_position_error;
}

static void update_approach_roll(double requested)
{
    double error = wrap_angle_b42f0(requested - g_control_roll_angle);
    double magnitude = fabs(error);
    double proportional;
    double offset = 0.0;

    g_approach_bank_error = error;
    if (magnitude > g_approach_gain && g_approach_mode != APPROACH_TRACK_HEIGHT) {
        offset = (error / magnitude) * g_approach_roll_offset;
        proportional = g_approach_roll_large_gain;
    } else {
        proportional = g_approach_roll_small_gain;
    }
    g_approach_roll_output = error * g_approach_weight_scale * g_approach_roll_unit *
        proportional * g_control_roll_reference + offset;
}

static void update_approach_warning(void)
{
    if (g_approach_mode == APPROACH_LEVEL_AND_RELEASE) {
        if (!(g_sink_height_before >= g_approach_release_height)) {
            double previous_height = g_sink_height_now;

            g_sink_height_now = 1000.0;
            release_sink_warning_109704();
            g_sink_height_now = previous_height;
        }

        if (!(fabs(g_control_roll_angle) >= g_approach_release_roll) &&
            !(fabs(g_control_roll_rate) >= g_approach_release_rate) &&
            !(fabs(g_approach_flight_path_angle) >= g_approach_release_rate) &&
            !(fabs(g_control_pitch_rate) >= g_approach_release_pitch_rate))
            g_approach_control_enabled = 0u;
    } else {
        if (!(g_sink_height_before >= g_sink_height_now))
            release_sink_warning_109704();
        if (g_sink_height_before > g_sink_height_now)
            update_sink_warning_10958c();
    }
}

/* 0x11fd90, 1703 bytes. Derive and limit the approach-assist pitch
 * and bank commands and update the sink-warning state. */
void update_approach_autopilot_11fd90(void)
{
    double pitch;
    double bank;

    update_approach_target();
    pitch = -guest_fn_dc1e9_st(g_approach_reference_height -
        g_approach_aircraft_position[2], g_approach_pitch_range);
    if (pitch > g_approach_pitch_upper_bound)
        pitch = 0.7853981634000001;
    if (!(pitch >= g_approach_pitch_lower_bound))
        pitch = -0.7853981634000001;

    g_approach_flight_path_angle = -guest_fn_deb1a_x(clamp_approach_ratio(
        g_approach_vertical_speed / g_sink_height_before));
    if (g_approach_mode == APPROACH_LEVEL_AND_RELEASE) {
        pitch = 0.0;
        bank = 0.0;
    } else {
        bank = approach_target_bank();
    }

    if (!(pitch >= g_approach_minimum_pitch))
        pitch = g_approach_minimum_pitch;
    if (g_approach_horizontal_range < 0.0 || g_sink_height_before <= 1.0) {
        g_approach_pitch_output = 0.0;
        bank = 0.0;
    } else {
        update_approach_pitch(pitch);
    }

    update_approach_roll(bank);
    update_approach_warning();
    if (g_approach_mode != APPROACH_KEEP_COMMANDS) {
        g_control_roll_command = g_approach_roll_output;
        g_control_pitch_command = g_approach_pitch_output;
        g_control_lateral_demand = 0.0;
    }
}
