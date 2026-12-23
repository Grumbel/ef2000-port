/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <math.h>

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define GRAVITY 9.81
#define APPROACH_ANGLE_LIMIT 0.99
#define APPROACH_MINIMUM_ANGLE (-0.99)
#define CONTROL_CANCEL_SPEED_LIMIT 1000.0
#define CONTROL_NEUTRAL_BAND 0.005
#define CONTROL_PITCH_CAPTURE_LIMIT 0.1
#define CONTROL_ROLL_CAPTURE_LIMIT 0.2
#define CONTROL_MINIMUM_SPEED 20.0
#define CONTROL_HEIGHT_LIFT_SCALE 0.75
#define MACH_LIMIT_MARGIN 0.95
#define APPROACH_ALTITUDE_RANGE 1000000.0
#define APPROACH_PITCH_RANGE 3000.0
#define APPROACH_PITCH_UPPER_BOUND 0.7853981634000001
#define APPROACH_PITCH_LOWER_BOUND (-0.7853981634000001)
#define APPROACH_BANK_SCALE 0.9
#define APPROACH_ROLL_UNIT 0.3183098861827565
#define APPROACH_ROLL_SMALL_GAIN 0.15
#define APPROACH_ROLL_LARGE_GAIN 0.1
#define APPROACH_ROLL_OFFSET 0.025
#define APPROACH_RELEASE_HEIGHT 200.0
#define APPROACH_RELEASE_ROLL 0.03
#define APPROACH_RELEASE_RATE 0.04
#define APPROACH_RELEASE_PITCH_RATE 0.05


static void update_approach_control(void)
{
    double pressure;
    double load;

    if (!g_approach_control_enabled)
        return;

    if (0.001 < g_attitude_matrix[2][2] &&
        !((double)(int32_t)abs_a28f2((int32_t)truncate_9d72c(g_attitude_matrix[2][1])) >=
          APPROACH_ANGLE_LIMIT)) {
        pressure = g_air_density * g_airspeed_squared *
            g_wing_area;
        load = g_total_mass * 2.0 * GRAVITY;
        if (!(pressure * g_lift_coefficient_max >= load) ||
            !(pressure * g_load_lift_max >= load))
            release_sink_warning_109704();
    }

    if (!(g_attitude_matrix[2][1] >= APPROACH_ANGLE_LIMIT) &&
        g_attitude_matrix[2][1] > APPROACH_MINIMUM_ANGLE) {
        pressure = g_air_density * g_airspeed_squared *
            g_wing_area;
        load = g_total_mass * 2.0 * GRAVITY;
        if (pressure * g_lift_coefficient_max > load &&
            pressure * g_load_lift_max > load)
            update_approach_autopilot_11fd90();
    }
}

static void blend_attitude_commands(void)
{
    if (g_cancel_pitch_requested && !(g_control_cancel_speed >= CONTROL_CANCEL_SPEED_LIMIT)) {
        if (!(fabs(g_pitch_rate_demand) > CONTROL_NEUTRAL_BAND) &&
            !(fabs(g_pitch_angle) >= CONTROL_PITCH_CAPTURE_LIMIT))
            g_pitch_rate_demand = -g_pitch_angle;
        if (!(fabs(g_roll_rate_demand) > CONTROL_NEUTRAL_BAND) &&
            !(fabs(g_roll_angle) >= CONTROL_ROLL_CAPTURE_LIMIT))
            g_roll_rate_demand = -g_roll_angle * 0.5;
    }

    if (g_cancel_roll_requested && !(fabs(g_roll_rate_demand) > CONTROL_NEUTRAL_BAND) &&
        !(fabs(g_roll_angle) >= CONTROL_ROLL_CAPTURE_LIMIT))
        g_roll_rate_demand = -g_roll_angle * 0.5;

    g_flap = (g_flap_demand - g_flap) *
        g_flight_control_time_step + g_flap;
    g_airbrake_position = ((double)g_model_airbrake_out - g_airbrake_position) *
        g_flight_control_time_step + g_airbrake_position;
    g_nose_steering_active = g_model_on_ground &&
        !(g_ground_speed >= g_nose_steering_speed);
}

static void update_lift_command(void)
{
    if (g_automatic_flaps) {
        double effective_gain = g_lift_per_flap * g_full_flap_angle;

        g_flap_demand = ((g_total_mass * 2.0 * GRAVITY) /
            (g_air_density * g_airspeed_squared * g_wing_area) -
            g_zero_alpha_lift) / effective_gain;
        g_control_lift_response = g_full_flap_angle *
            (g_lift_per_flap * g_flap_demand) + g_zero_alpha_lift;
        g_flap_demand += ((g_fbw_lift_per_alpha - g_lift_per_alpha) *
            g_angle_of_attack) * effective_gain;
        if (!(1.0 >= g_flap_demand))
            g_flap_demand = 1.0;
        if (0.0 > g_flap_demand)
            g_flap_demand = 0.0;
    } else {
        g_flap_demand = 0.0;
    }

    if (g_model_on_ground) {
        if (g_cancel_roll_requested)
            g_flap_demand = 0.0;
        else
            g_flap_demand *= CONTROL_HEIGHT_LIFT_SCALE;
    }
}

static void update_dynamic_forces(void)
{
    double lateral_inverse = 1.0 / (g_yaw_per_rudder * g_full_rudder_angle);
    double directional_inverse = 1.0 / (g_full_aileron_angle * g_roll_per_aileron);
    double scaled_speed = g_airspeed * 2.0;
    double speed_inverse = 1.0 / scaled_speed;
    double trim_inverse = 1.0 / (g_pitch_per_elevator * g_full_elevator_angle);
    double pitch_pressure_inverse = 1.0 / (g_air_density *
        0.5 * g_airspeed_squared * g_wing_area *
        g_wing_chord);
    volatile double pitch_moment = g_thrust_moment[1] * pitch_pressure_inverse;
    double trim_bias;

    g_rudder += (g_fbw_yaw_per_sideslip - g_yaw_per_sideslip) *
        g_sideslip_angle * lateral_inverse;
    g_rudder += lateral_inverse *
        ((g_fbw_yaw_per_yaw_rate - g_yaw_per_yaw_rate) * g_yaw_rate) *
        g_wing_span * speed_inverse;

    g_aileron = -g_fbw_roll_per_roll_rate *
        g_roll_rate_demand * g_wing_span /
        (scaled_speed * g_roll_per_aileron * g_full_aileron_angle);
    g_aileron -= ((g_roll_per_rudder * g_rudder) *
        g_full_rudder_angle + g_roll_per_sideslip * g_sideslip_angle) *
        directional_inverse;
    g_aileron += g_wing_span * (directional_inverse *
        ((g_fbw_roll_per_roll_rate - g_roll_per_roll_rate) *
         g_roll_rate)) * speed_inverse;

    g_fbw_zero_alpha_pitch = g_zero_alpha_pitch;
    g_elevator = -g_fbw_pitch_per_pitch_rate * g_pitch_rate_demand *
        g_wing_chord / (scaled_speed * g_pitch_per_elevator * g_full_elevator_angle);
    trim_bias = ((g_pitch_rate * g_pitch_per_pitch_rate) * g_wing_chord *
        speed_inverse + (g_angle_of_attack * g_pitch_per_alpha +
        g_zero_alpha_pitch)) + pitch_moment;
    g_elevator_offset = -(pitch_pressure_inverse * g_ground_moment[1] +
        trim_bias) * trim_inverse;
    g_elevator += g_elevator_offset;
    g_elevator += speed_inverse * ((trim_inverse *
        (g_pitch_rate * g_fbw_pitch_per_pitch_rate)) * g_wing_chord);
}

static void update_dynamic_limits(void)
{
    volatile double pressure = g_air_density * g_airspeed_squared *
        g_wing_area;
    volatile double pressure_inverse = 1.0 / pressure;
    double lower_position = g_load_factor_min;
    double upper_position = g_load_factor_max;
    volatile double upper_limit = g_lift_coefficient_max + g_slat_lift;
    double scaled_speed = g_airspeed * 2.0;
    double speed_inverse = 1.0 / scaled_speed;
    double load_speed_inverse = 1.0 / (g_airspeed * g_total_mass);
    double trim_inverse = 1.0 / (g_pitch_per_elevator * g_full_elevator_angle);
    double load_pitch_gain = g_fbw_pitch_per_pitch_rate * g_wing_chord *
        speed_inverse * g_total_mass * GRAVITY;

    g_load_lift_max = upper_position * 2.0 *
        g_total_mass * GRAVITY * pressure_inverse;
    g_load_lift_min = lower_position * 2.0 *
        g_total_mass * GRAVITY * pressure_inverse;
    if (g_load_lift_max > upper_limit) {
        upper_position = (upper_limit / (g_total_mass * 2.0 *
            GRAVITY)) * pressure;
        g_load_lift_max = upper_limit;
    }
    if (!(g_load_lift_min >= g_lift_coefficient_min)) {
        g_load_lift_min = g_lift_coefficient_min;
        lower_position = (g_lift_coefficient_min / (g_total_mass *
            2.0 * GRAVITY)) *
            (g_air_density * g_airspeed_squared * g_wing_area);
    }

    g_elevator_limit_down = -(((lower_position - g_attitude_matrix[2][2]) *
        load_pitch_gain) * load_speed_inverse) * trim_inverse;
    g_elevator_limit_up = trim_inverse * (-(load_speed_inverse *
        (load_pitch_gain * (upper_position - g_attitude_matrix[2][2]))));
    g_aileron_limit = -g_fbw_roll_per_roll_rate * g_max_roll_rate *
        g_wing_span * speed_inverse / (g_roll_per_aileron *
        g_full_aileron_angle);
    g_rudder_limit = -(speed_inverse * (g_wing_span *
        (g_fbw_yaw_per_yaw_rate * g_yaw_rate)) +
        g_fbw_yaw_per_sideslip * g_max_sideslip) /
        (g_yaw_per_rudder * g_full_rudder_angle);
    if (!(1.0 >= g_rudder_limit))
        g_rudder_limit = 1.0;
    g_rudder_limit *= 1.0 - g_airspeed * CONTROL_NEUTRAL_BAND;
    if (0.0 > g_rudder_limit)
        g_rudder_limit = 0.0;

    g_pitch_rate_max = (upper_position - g_attitude_matrix[2][2]) *
        GRAVITY * (1.0 / g_airspeed);
    g_pitch_rate_min = (1.0 / g_airspeed) *
        (GRAVITY * (lower_position - g_attitude_matrix[2][2]));
    g_roll_rate_limit = g_max_roll_rate;
}

static void use_fixed_control_geometry(void)
{
    volatile double pressure_without_area = g_airspeed_squared * g_air_density;
    double pressure_inverse = 1.0 / (g_wing_area * pressure_without_area);
    volatile double pitch_moment = g_thrust_moment[1] /
        (g_air_density * 0.5 * g_airspeed_squared *
         g_wing_area * g_wing_chord);
    double lift_per_speed = ((g_wing_chord * g_pitch_per_pitch_rate) /
        (2.0 * g_airspeed)) * g_total_mass * GRAVITY;
    double load_speed_inverse = 1.0 / (g_airspeed * g_total_mass);
    double trim_inverse = 1.0 / (g_pitch_per_elevator * g_full_elevator_angle);
    double trim_bias = g_zero_alpha_pitch + pitch_moment;
    double trim_feedback = 1.0 / g_fbw_lift_per_alpha;

    g_elevator_offset = g_elevator_trim;
    g_elevator = g_pilot_elevator + g_elevator_offset;
    g_load_lift_max = g_load_factor_max * 2.0 *
        g_total_mass * GRAVITY * pressure_inverse;
    g_load_lift_min = pressure_inverse * (g_load_factor_min * 2.0 *
        g_total_mass * GRAVITY);
    g_elevator_limit_down =
        -((g_load_factor_min * lift_per_speed) * load_speed_inverse +
          (((g_load_lift_min - g_flap_zero_alpha_lift) * g_pitch_per_alpha) *
           trim_feedback + trim_bias)) * trim_inverse - g_elevator_offset;
    g_elevator_limit_up =
        trim_inverse * (-(load_speed_inverse * (lift_per_speed * g_load_factor_max) +
          (trim_bias + trim_feedback * ((g_load_lift_max - g_flap_zero_alpha_lift) *
                                      g_pitch_per_alpha)))) - g_elevator_offset;
    g_control_attitude_held = 0u;
    g_control_previous_dynamic_mode = 0u;
    g_aileron_limit = 1.0;
}

static double limit_demand(double demand)
{
    if (!(demand >= -1.0))
        return -1.0;
    if (!(1.0 >= demand))
        return 1.0;
    return demand;
}

static void check_control_sink_warning(void)
{
    if (g_mach_limit_enabled && g_mach_number > g_mach_limit) {
        double previous_height = g_target_speed;

        g_target_speed = g_speed_of_sound * g_mach_limit *
            MACH_LIMIT_MARGIN;
        update_sink_warning_10958c();
        g_target_speed = previous_height;
    }
}

/* 0x118b60, 2869 bytes. Update approach assistance and the per-frame
 * control response, using saved demands below the minimum speed. */
void update_flight_control_response_118b60(void)
{
    update_approach_control();
    blend_attitude_commands();
    if (!(g_airspeed >= CONTROL_MINIMUM_SPEED)) {
        g_aileron = g_roll_stick;
        g_elevator = g_pitch_stick;
        g_flap = 0.0;
        g_rudder = g_rudder_pedal;
        return;
    }

    if (g_fly_by_wire) {
        update_lift_command();
        update_dynamic_forces();
        update_dynamic_limits();
    } else {
        use_fixed_control_geometry();
    }

    g_elevator = limit_demand(g_elevator);
    g_aileron = limit_demand(g_aileron);
    g_rudder = limit_demand(g_rudder);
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
            ef_guest_address(g_flight_position),
            ef_guest_address(g_approach_target_position)) * 0.001;
    }

    if (g_approach_mode == APPROACH_TARGET || g_approach_mode == APPROACH_TRACK_HEIGHT) {
        g_approach_bearing = guest_fn_dc1e9_st(
            g_approach_target_position[1] - g_flight_position[1],
            g_approach_target_position[0] - g_flight_position[0]);
    }

    if (g_approach_mode == APPROACH_TRACK_HEIGHT) {
        g_approach_reference_height = g_approach_target_position[2];
        g_approach_altitude_angle = guest_fn_dc1e9_st(
            g_approach_target_position[2] - g_flight_position[2],
            APPROACH_ALTITUDE_RANGE);
    }

    if (g_approach_mode == APPROACH_TRACK_HEIGHT || g_approach_mode == APPROACH_FIXED_RANGE)
        g_approach_distance = 1000.0;
}

static double clamp_approach_ratio(double value)
{
    if (!(1.0 >= value))
        value = 1.0;
    if (!(value >= -1.0))
        value = -1.0;
    return value;
}

static double approach_bank_limit(double force)
{
    double available = g_air_density * g_airspeed_squared *
        g_wing_area * force;
    double required = g_total_mass * 2.0 * GRAVITY;

    return acos_neg_e7df4(clamp_approach_ratio(required / available)) * APPROACH_BANK_SCALE;
}

static double approach_target_bank(void)
{
    volatile double limit = approach_bank_limit(g_lift_coefficient_max);
    double bearing_error;
    double turn_component;
    double bank;

    if (!(g_load_lift_max >= g_lift_coefficient_max))
        limit = approach_bank_limit(g_load_lift_max);
    bearing_error = wrap_angle_b42f0(g_approach_bearing - g_approach_heading_angle);
    turn_component = sin_b45ac(bearing_error * 0.5) *
        g_pitch_rate_max * g_ground_speed;
    bank = guest_fn_dc1e9_st(turn_component, GRAVITY);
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

    if (g_approach_horizontal_range > 0.001)
        feedforward = fabs((sin_b45ac(g_roll_angle) * GRAVITY) *
            tan_b45fa(g_roll_angle) / g_ground_speed);
    else
        feedforward = 0.0;

    if (requested > g_approach_flight_path_angle)
        change = change * 2.0 / cos_b45a2(g_roll_angle);
    else
        change *= cos_b45a2(g_roll_angle);

    g_approach_pitch_output = change + feedforward;
    g_approach_pitch_output -= g_pitch_rate * 0.5;
    if (g_approach_pitch_output > g_pitch_rate_max)
        g_approach_pitch_output = g_pitch_rate_max;
    if (!(g_approach_pitch_output >= g_pitch_rate_min))
        g_approach_pitch_output = g_pitch_rate_min;
}

static void update_approach_roll(double requested)
{
    double error = wrap_angle_b42f0(requested - g_roll_angle);
    double magnitude = fabs(error);
    double proportional;
    double offset = 0.0;

    g_approach_bank_error = error;
    if (magnitude > 0.5 && g_approach_mode != APPROACH_TRACK_HEIGHT) {
        offset = (error / magnitude) * APPROACH_ROLL_OFFSET;
        proportional = APPROACH_ROLL_LARGE_GAIN;
    } else {
        proportional = APPROACH_ROLL_SMALL_GAIN;
    }
    g_approach_roll_output = error * 2.0 * APPROACH_ROLL_UNIT *
        proportional * g_roll_rate_limit + offset;
}

static void update_approach_warning(void)
{
    if (g_approach_mode == APPROACH_LEVEL_AND_RELEASE) {
        if (!(g_ground_speed >= APPROACH_RELEASE_HEIGHT)) {
            double previous_height = g_target_speed;

            g_target_speed = 1000.0;
            release_sink_warning_109704();
            g_target_speed = previous_height;
        }

        if (!(fabs(g_roll_angle) >= APPROACH_RELEASE_ROLL) &&
            !(fabs(g_roll_rate) >= APPROACH_RELEASE_RATE) &&
            !(fabs(g_approach_flight_path_angle) >= APPROACH_RELEASE_RATE) &&
            !(fabs(g_pitch_rate) >= APPROACH_RELEASE_PITCH_RATE))
            g_approach_control_enabled = 0u;
    } else {
        if (!(g_ground_speed >= g_target_speed))
            release_sink_warning_109704();
        if (g_ground_speed > g_target_speed)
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
        g_flight_position[2], APPROACH_PITCH_RANGE);
    if (pitch > APPROACH_PITCH_UPPER_BOUND)
        pitch = 0.7853981634000001;
    if (!(pitch >= APPROACH_PITCH_LOWER_BOUND))
        pitch = -0.7853981634000001;

    g_approach_flight_path_angle = -guest_fn_deb1a_x(clamp_approach_ratio(
        g_flight_velocity[2] / g_ground_speed));
    if (g_approach_mode == APPROACH_LEVEL_AND_RELEASE) {
        pitch = 0.0;
        bank = 0.0;
    } else {
        bank = approach_target_bank();
    }

    if (!(pitch >= g_approach_minimum_pitch))
        pitch = g_approach_minimum_pitch;
    if (g_approach_horizontal_range < 0.0 || g_ground_speed <= 1.0) {
        g_approach_pitch_output = 0.0;
        bank = 0.0;
    } else {
        update_approach_pitch(pitch);
    }

    update_approach_roll(bank);
    update_approach_warning();
    if (g_approach_mode != APPROACH_KEEP_COMMANDS) {
        g_roll_rate_demand = g_approach_roll_output;
        g_pitch_rate_demand = g_approach_pitch_output;
        g_rudder = 0.0;
    }
}
