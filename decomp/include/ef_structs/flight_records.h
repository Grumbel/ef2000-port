/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_FLIGHT_RECORDS_H
#define EF_STRUCTS_FLIGHT_RECORDS_H

#include "ef_types.h"

/* The three packed records through which the game and the flight model of
 * the player's aircraft talk to each other. Lengths are metres, angles
 * radians, masses kilograms; world z points down. */

/* 0x4330d9, written by the model (0xe4340), read by the game (0x7957c). */
typedef struct EF_PACKED ef_flight_output {
    uint8_t airbrake_fitted;
    uint8_t drag_chute_fitted;
    double position[3];
    uint8_t unknown_01a[24];
    double acceleration[3];        /* body axes */
    double velocity[3];            /* world axes */
    double body_rates[3];          /* roll, pitch, yaw rate */
    double heading;
    double pitch;
    double roll;
    double attitude[3][3];         /* body to world */
    double airspeed;
    double airspeed_squared;
    double ground_speed;
    double equivalent_airspeed;
    double angle_of_attack;
    double sideslip;
    uint8_t unknown_10a[8];
    double mach_number;
    double fuel_mass;
    double fuel_flow;
    double normal_load;
    double engine_spool;
    double left_engine;            /* 0 when off */
    double right_engine;
    uint8_t unknown_14a[16];
    double flap_angle;
    uint8_t unknown_162[8];
    double elevator_angle;
    double aileron_angle;
    double rudder_angle;
    double nose_strut;             /* how far the wheels are pressed in */
    double left_strut;
    double right_strut;
    uint8_t gear_down;
    uint8_t arrestor_cable_present;
    uint8_t arrestor_hook_down;
    uint8_t on_ground;
    uint8_t brakes_set;
    uint8_t nose_steering;
    double nose_wheel_angle;
    uint8_t airbrake_out;
    double airbrake_position;
    uint8_t drag_chute_open;
    double reheat;
    uint8_t level_attitude;
    uint8_t level_wings;
    uint8_t autopilot;
    uint8_t autopilot_mode;
    uint8_t unknown_1be[8];
    double autopilot_height;
    double target_speed;
    uint8_t unknown_1d6[24];
    uint8_t frozen;
} ef_flight_output;
EF_STATIC_ASSERT(ef_flight_output_acceleration, offsetof(ef_flight_output, acceleration) == 0x32);
EF_STATIC_ASSERT(ef_flight_output_attitude, offsetof(ef_flight_output, attitude) == 0x92);
EF_STATIC_ASSERT(ef_flight_output_mach, offsetof(ef_flight_output, mach_number) == 0x112);
EF_STATIC_ASSERT(ef_flight_output_flap, offsetof(ef_flight_output, flap_angle) == 0x15a);
EF_STATIC_ASSERT(ef_flight_output_gear, offsetof(ef_flight_output, gear_down) == 0x19a);
EF_STATIC_ASSERT(ef_flight_output_reheat, offsetof(ef_flight_output, reheat) == 0x1b2);
EF_STATIC_ASSERT(ef_flight_output_height, offsetof(ef_flight_output, autopilot_height) == 0x1c6);
EF_STATIC_ASSERT(ef_flight_output_frozen, offsetof(ef_flight_output, frozen) == 0x1ee);

/* 0x4332c8, the start of a flight: written by the game (0x79d18), taken by
 * the model with the next inputs while PENDING is set (0xe740c). */
typedef struct EF_PACKED ef_flight_start {
    uint8_t pending;
    uint8_t realism_option_6;
    uint8_t wet_runway;            /* realism option 2 */
    uint8_t unused_option_03;
    uint8_t unknown_04;
    uint8_t unused_option_05;
    uint8_t realism_option_3;
    uint8_t gear_damage;
    uint8_t unused_option_08;
    uint8_t drag_chute_fitted;
    double position[3];
    double speed;
    double heading;
    double pitch;
    double roll;
    uint8_t on_ground;
    uint8_t model_kind;            /* g_flight_model_kind */
} ef_flight_start;
EF_STATIC_ASSERT(ef_flight_start_position, offsetof(ef_flight_start, position) == 0x0a);
EF_STATIC_ASSERT(ef_flight_start_size, sizeof(ef_flight_start) == 0x44);

/* 0x433840, written by the game each frame (0x791e0), read by the model
 * (0xe70fc). */
typedef struct EF_PACKED ef_flight_input {
    int16_t plane_index;
    uint8_t unknown_02;
    uint8_t gear_down;
    uint8_t arrestor_cable_present;
    uint8_t arrestor_hook_down;    /* never written */
    uint8_t brakes_set;
    double left_brake;
    double right_brake;
    double throttle;
    uint8_t left_engine;
    uint8_t right_engine;
    double reheat;
    double fuel_mass;
    double store_drag;
    double store_mass;
    double unused[3];              /* copied into the model, never read */
    uint8_t unknown_59[24];
    double roll_stick;
    double pitch_stick;
    double rudder_pedal;
    double flap_demand;
    double elevator_trim;
    uint8_t airbrake_out;
    uint8_t drag_chute_open;
    uint8_t level_attitude;
    double tanker_distance;
    uint8_t level_wings;
    uint8_t autopilot;
    uint8_t autopilot_mode;
    double autopilot_heading;
    double autopilot_height;
    double target_speed;
    double autopilot_target[3];
    uint8_t hold_flap_demand;      /* the model keeps its own flap demand */
    uint8_t hold_elevator_trim;    /* and its own trim */
    double ground_height;
    double wind[3];
    uint8_t unused_f9;
    double minimum_pitch;          /* terrain following */
    double external_force[3];      /* hits and recoil */
    double external_moment[3];
    uint8_t frozen;
    uint8_t base_contact_blocked;
    uint8_t linked_session;
} ef_flight_input;
EF_STATIC_ASSERT(ef_flight_input_throttle, offsetof(ef_flight_input, throttle) == 0x17);
EF_STATIC_ASSERT(ef_flight_input_unused, offsetof(ef_flight_input, unused) == 0x41);
EF_STATIC_ASSERT(ef_flight_input_stick, offsetof(ef_flight_input, roll_stick) == 0x71);
EF_STATIC_ASSERT(ef_flight_input_airbrake, offsetof(ef_flight_input, airbrake_out) == 0x99);
EF_STATIC_ASSERT(ef_flight_input_ground, offsetof(ef_flight_input, ground_height) == 0xd9);
EF_STATIC_ASSERT(ef_flight_input_size, sizeof(ef_flight_input) == 0x135);

#endif
