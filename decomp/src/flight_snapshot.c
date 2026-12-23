/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The game's inputs to the flight model of the player's aircraft: filling
 * the input record (0x433840) each frame. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define OBJ_DAMAGE 0x195u
#define DESTROYED 100u

/* 0x000791e0, 835 bytes. Fill the flight model's input record. The
 * controls and engines keep their last state once the campaign has ended;
 * the autopilot lets go of a destroyed aircraft. The forces and moments
 * gathered since the last frame are handed over and cleared. */
void record_flight_snapshot_791e0(void)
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
        g_flight_input.cancel_speed = g_cockpit_tracking_range;
        g_flight_input.gear_down = g_landing_gear_down;
        g_flight_input.arrestor_cable_present = g_player_cable_present;
        g_flight_input.left_engine = g_left_engine_running;
        g_flight_input.right_engine = g_right_engine_running;
        g_flight_input.airbrake_out = g_player_airbrake_out;
        g_flight_input.brakes_set = g_brakes_forced;
        g_flight_input.drag_chute_open = g_drag_chute_open;
        g_flight_input.cancel_pitch = g_cockpit_tracking_active;
        g_flight_input.cancel_roll = g_cancel_roll_command;
        if (aircraft != 0u && EF_U8(aircraft + OBJ_DAMAGE) >= DESTROYED)
            g_flight_input.autopilot = 0u;
        else
            g_flight_input.autopilot = g_autopilot_engaged;
        g_flight_input.autopilot_bearing = g_autopilot_heading;
        g_flight_input.autopilot_mode = g_autopilot_mode;
        g_flight_input.autopilot_height = g_grid_displayed_slot_height;
        g_flight_input.target_speed = g_autopilot_speed;
        g_flight_input.autopilot_target[0] = g_cockpit_view_target_x;
        g_flight_input.autopilot_target[1] = g_cockpit_view_target_y;
        g_flight_input.autopilot_target[2] = g_cockpit_view_target_z;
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
