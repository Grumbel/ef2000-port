/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The start of a flight: the game fills the start record (0x4332c8), the
 * flight model takes it. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define MODEL_DEFAULT 2u
#define MODEL_KIND_3 3u

/* Unit fields. */
#define OBJ_FLAGS 0x24u
#define FLAG_GEAR_DOWN 0x40u
#define OBJ_FLAGS2 0x25u
#define FLAG2_AIRBRAKE 0x01u
#define FLAG2_DRAG_CHUTE 0x20u
#define OBJ_TYPE 0xe9u
#define OBJ_FUEL 0x177u

#define THROTTLE_IN_FLIGHT 0.85
#define THROTTLE_ON_GROUND 0.6

/* 0x00079d18, 719 bytes. Start a flight at POSITION (3 doubles) with the
 * given attitude angles, SPEED and FUEL: fill the start record (0x4332c8)
 * the flight model takes with its next inputs. MODE 1 (forced in a linked
 * session) runs the engines at 85% throttle unless KEEP_ENGINES, 60% on
 * the ground; MODE 0 starts with the engines off. The player's aircraft
 * supplies the kind of model, the fuel, the drag chute, the airbrake and
 * the gear. */
void start_flight_79d18(ef_addr32 position, double heading, double pitch, double roll,
                        double speed, double fuel, uint32_t on_ground, uint32_t mode,
                        uint32_t keep_engines)
{
    ef_addr32 aircraft;
    uint8_t type;
    unsigned i;

    for (i = 0; i < 3u; ++i)
        g_player_position[i] = EF_F64(position + i * 8u);
    g_fuel_remaining = fuel;
    g_player_heading_angle = heading;
    g_player_pitch_angle = pitch;
    g_player_roll_angle = roll;
    g_flight_start.on_ground = (uint8_t)on_ground;
    g_flight_start.heading = heading;
    g_flight_start.pitch = pitch;
    g_flight_start.roll = roll;
    for (i = 0; i < 3u; ++i)
        g_flight_start.position[i] = g_player_position[i];
    g_flight_start.speed = speed;
    g_landing_gear_down = (uint8_t)on_ground != 0u ? 1u : 0u;
    g_flight_start.realism_option_6 = g_realism_option_6;
    g_flight_start.wet_runway = g_realism_option_2;
    g_flight_start.unused_option_03 = g_unused_flight_option_1;
    g_flight_start.unused_option_05 = g_unused_flight_option_2;
    g_flight_start.realism_option_3 = g_realism_option_3;
    g_flight_start.gear_damage = g_gear_damage_enabled;
    g_flight_start.unused_option_08 = g_unused_flight_option_3;
    if (g_linked_session != 0u)
        mode = 1u;
    if ((uint8_t)mode == 1u) {
        if ((uint8_t)keep_engines == 0u) {
            g_left_engine_running = 1u;
            g_right_engine_running = 1u;
            g_player_throttle = THROTTLE_IN_FLIGHT;
        }
        if ((uint8_t)on_ground != 0u)
            g_player_throttle = THROTTLE_ON_GROUND;
    }
    if ((uint8_t)mode == 0u) {
        g_left_engine_running = 0u;
        g_right_engine_running = 0u;
        g_player_throttle = 0.0;
    }
    g_player_afterburner = 0.0;
    g_flight_start.pending = 1u;
    g_flight_start.model_kind = MODEL_DEFAULT;
    aircraft = lookup_filtered_indexed_object(g_watched_unit);
    if (aircraft != 0u) {
        type = EF_U8(aircraft + OBJ_TYPE);
        if (type == 0u)
            g_flight_start.model_kind = MODEL_DEFAULT;
        else if (type == 0x20u || type == 0x22u || type == 0x23u)
            g_flight_start.model_kind = MODEL_KIND_3;
        g_fuel_remaining = EF_F64(aircraft + OBJ_FUEL);
        if ((EF_U8(aircraft + OBJ_FLAGS2) & FLAG2_DRAG_CHUTE) != 0u) {
            g_drag_chute_fitted = 1u;
            g_drag_chute_released = 0u;
        } else {
            g_drag_chute_fitted = 0u;
        }
        g_player_airbrake_out = (EF_U8(aircraft + OBJ_FLAGS2) & FLAG2_AIRBRAKE) != 0u ? 1u : 0u;
        g_landing_gear_down = (EF_U8(aircraft + OBJ_FLAGS) & FLAG_GEAR_DOWN) != 0u ? 1u : 0u;
    }
    publish_view_799d4();
    for (i = 0; i < 3u; ++i) {
        g_player_external_force[i] = 0.0;
        g_player_external_moment[i] = 0.0;
    }
    g_flight_start.drag_chute_fitted = g_drag_chute_fitted;
}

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
void start_flight_model_e740c(void)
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
    g_model_autopilot_target[0] = g_flight_position[0];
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
    g_model_autopilot_target[1] = g_flight_position[1];
    g_model_airbrake_out = 0u;
    g_model_autopilot_target[2] = g_flight_position[2];
    g_model_drag_chute_fitted = g_flight_start.drag_chute_fitted;
    g_model_autopilot_engaged = 0u;
    g_model_autopilot_mode = 0u;
}
