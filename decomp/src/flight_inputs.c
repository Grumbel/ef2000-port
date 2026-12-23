/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The inputs of the flight model of the player's aircraft: the game fills
 * the input record (0x433840) each frame, the model takes it. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define OBJ_DAMAGE 0x195u
#define DESTROYED 100u

/* 0x000791e0, 835 bytes. Fill the flight model's input record. The
 * controls and engines keep their last state once the campaign has ended;
 * the autopilot lets go of a destroyed aircraft. The forces and moments
 * gathered since the last frame are handed over and cleared. */
void send_flight_input_791e0(void)
{
    ef_addr32 aircraft;
    unsigned i;

    aircraft = lookup_filtered_indexed_object(g_watched_unit);
    if (g_campaign_ended == 0u) {
        g_flight_input.throttle = g_player_throttle;
        g_flight_input.reheat = g_player_afterburner;
        g_flight_input.roll_stick = g_player_roll_input;
        g_flight_input.pitch_stick = g_player_pitch_input;
        g_flight_input.rudder_pedal = g_player_rudder;
        g_flight_input.left_brake = g_player_left_brake;
        g_flight_input.right_brake = g_player_right_brake;
        g_flight_input.tanker_distance = g_tanker_distance;
        g_flight_input.gear_down = g_landing_gear_down;
        g_flight_input.arrestor_cable_present = g_player_cable_present;
        g_flight_input.left_engine = g_left_engine_running;
        g_flight_input.right_engine = g_right_engine_running;
        g_flight_input.airbrake_out = g_player_airbrake_out;
        g_flight_input.brakes_set = g_brakes_forced;
        g_flight_input.drag_chute_open = g_drag_chute_open;
        g_flight_input.level_attitude = g_level_attitude_command;
        g_flight_input.level_wings = g_level_wings_command;
        if (aircraft != 0u && EF_U8(aircraft + OBJ_DAMAGE) >= DESTROYED)
            g_flight_input.autopilot = 0u;
        else
            g_flight_input.autopilot = g_autopilot_engaged;
        g_flight_input.autopilot_heading = g_autopilot_heading;
        g_flight_input.autopilot_mode = g_autopilot_mode;
        g_flight_input.autopilot_height = g_autopilot_height;
        g_flight_input.target_speed = g_autopilot_speed;
        g_flight_input.autopilot_target[0] = g_autopilot_target_x;
        g_flight_input.autopilot_target[1] = g_autopilot_target_y;
        g_flight_input.autopilot_target[2] = g_autopilot_target_z;
    }
    g_flight_input.plane_index = (int16_t)g_player_plane_index;
    g_flight_input.ground_height = 0.0;
    g_flight_input.hold_elevator_trim = 1u;
    g_flight_input.hold_flap_demand = 1u;
    g_flight_input.unused_f9 = 0u;
    g_flight_input.frozen = g_flight_frozen;
    g_flight_input.elevator_trim = g_player_elevator_trim;
    g_flight_input.base_contact_blocked = g_base_contact_blocked;
    g_flight_input.linked_session = g_linked_session;
    for (i = 0; i < 3u; ++i) {
        g_flight_input.wind[i] = g_wind[i];
        g_flight_input.unused[i] = g_player_unused_inputs[i];
        g_flight_input.external_force[i] = g_player_external_force[i];
        g_player_external_force[i] = 0.0;
        g_flight_input.external_moment[i] = g_player_external_moment[i];
        g_player_external_moment[i] = 0.0;
    }
    g_flight_input.fuel_mass = g_fuel_remaining;
    g_flight_input.flap_demand = g_player_flap_demand;
    g_flight_input.store_mass = g_player_store_mass;
    g_flight_input.store_drag = g_player_store_drag;
    g_flight_input.minimum_pitch = g_terrain_pitch_limit;
}

/* 0x000e70fc, 784 bytes. Take the input record into the flight model.
 * The autopilot keeps its throttle, the fly-by-wire control its flap
 * demand and elevator trim. A pending start finally puts the aircraft at
 * its start position. */
void receive_flight_input_e70fc(void)
{
    uint8_t by_wire;
    uint8_t start;
    unsigned i;

    if (g_model_autopilot_engaged == 0u)
        g_throttle_demand = g_flight_input.throttle;
    by_wire = g_fly_by_wire;
    for (i = 0; i < 3u; ++i)
        g_wind_velocity[i] = g_flight_input.wind[i];
    g_model_gear_down = g_flight_input.gear_down;
    g_elevator_trim_held = g_flight_input.hold_elevator_trim;
    g_flap_demand_held = g_flight_input.hold_flap_demand;
    if (by_wire == 0u) {
        if (g_flap_demand_held == 0u)
            g_flap_demand = g_flight_input.flap_demand;
        if (g_elevator_trim_held == 0u)
            g_elevator_trim = g_flight_input.elevator_trim;
    }
    g_rudder_pedal = g_flight_input.rudder_pedal;
    g_model_left_brake = g_flight_input.left_brake;
    g_model_right_brake = g_flight_input.right_brake;
    g_reheat_level = g_flight_input.reheat;
    g_fuel_mass = g_flight_input.fuel_mass;
    g_model_tanker_distance = g_flight_input.tanker_distance;
    g_model_autopilot_heading = g_flight_input.autopilot_heading;
    g_model_autopilot_height = g_flight_input.autopilot_height;
    g_target_speed = g_flight_input.target_speed;
    g_left_engine_output = (double)g_flight_input.left_engine;
    g_right_engine_output = (double)g_flight_input.right_engine;
    g_model_airbrake_out = g_flight_input.airbrake_out;
    g_model_drag_chute_open = g_flight_input.drag_chute_open;
    g_model_brakes_set = g_flight_input.brakes_set;
    g_arrestor_cable_present = g_flight_input.arrestor_cable_present;
    g_arrestor_hook_down = g_flight_input.arrestor_hook_down;
    g_flight_model_frozen = g_flight_input.frozen;
    g_model_level_attitude = g_flight_input.level_attitude;
    g_model_level_wings = g_flight_input.level_wings;
    g_model_autopilot_engaged = g_flight_input.autopilot;
    g_model_autopilot_mode = g_flight_input.autopilot_mode;
    if (g_model_autopilot_engaged != 0u) {
        for (i = 0; i < 3u; ++i)
            g_model_autopilot_target[i] = g_flight_input.autopilot_target[i];
    }
    start = g_flight_start.pending;
    g_ground_height = g_flight_input.ground_height;
    g_roll_stick = g_flight_input.roll_stick;
    g_pitch_stick = g_flight_input.pitch_stick;
    for (i = 0; i < 3u; ++i) {
        g_external_force[i] = g_flight_input.external_force[i];
        g_external_moment[i] = g_flight_input.external_moment[i];
    }
    g_model_minimum_pitch = g_flight_input.minimum_pitch;
    g_store_mass = g_flight_input.store_mass;
    g_model_unused_input_1 = g_flight_input.unused[0];
    g_model_unused_input_2 = g_flight_input.unused[1];
    g_model_unused_input_3 = g_flight_input.unused[2];
    g_store_drag = g_flight_input.store_drag;
    g_model_base_contact_blocked = g_flight_input.base_contact_blocked;
    g_model_linked_session = g_flight_input.linked_session;
    g_wet_runway = g_flight_start.wet_runway;
    g_model_realism_option_6 = g_flight_start.realism_option_6;
    g_model_unused_option_1 = g_flight_start.unused_option_03;
    g_model_unused_option_2 = g_flight_start.unused_option_05;
    g_model_realism_option_3 = g_flight_start.realism_option_3;
    g_model_gear_damage = g_flight_start.gear_damage;
    g_model_unused_flag = g_flight_input.unused_f9;
    if (start != 0u)
        start_flight_model_e740c();
}

static uint8_t read8(ef_addr32 address)
{
    return *(const uint8_t *)ef_guest_memory_ptr(address);
}

static uint16_t read16(ef_addr32 address)
{
    return (uint16_t)((uint16_t)read8(address) |
                      ((uint16_t)read8(address + 1u) << 8));
}

static void write8(ef_addr32 address, uint8_t value)
{
    *(uint8_t *)ef_guest_memory_ptr(address) = value;
}

static void write16(ef_addr32 address, uint16_t value)
{
    write8(address, (uint8_t)value);
    write8(address + 1u, (uint8_t)(value >> 8));
}

/* 0xd530, 29 bytes: copy three unrelated packed guest settings. */
void copy_runtime_input_state(ef_addr32 word_a, ef_addr32 word_b,
                              ef_addr32 byte_c)
{
    write16(word_a, read16(0x00197696));
    write16(word_b, read16(0x0019bb5e));
    write8(byte_c, read8(0x00121e8c));
}
