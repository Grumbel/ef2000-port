/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#include <stddef.h>

typedef struct {
    uint8_t reserved[0x195];
    uint8_t damage;
    uint8_t reserved_196[4];
    uint8_t pitch_trim_up;
} ef_control_aircraft;

typedef char ef_control_damage_offset[(offsetof(ef_control_aircraft, damage) == 0x195) ? 1 : -1];
typedef char ef_control_trim_offset[(offsetof(ef_control_aircraft, pitch_trim_up) == 0x19a) ? 1 : -1];

static void update_throttle(void)
{
    if (!g_left_engine_running && !g_right_engine_running) {
        g_player_afterburner = 0.0;
        g_player_throttle = 0.0;
        return;
    }

    if (g_player_throttle < 0.6)
        g_player_throttle = 0.6;
    if (!g_throttle_keys_inhibited) {
        double step = (double)g_simulation_tick_step * 0.001;

        if (g_key_throttle_increase)
            g_player_throttle += step;
        if (g_key_throttle_decrease) {
            g_player_throttle -= step;
            if (g_player_throttle < 0.6)
                g_player_throttle = 0.6;
        }
        if (g_player_throttle > 1.0)
            g_player_throttle = 1.0;

        if (g_key_afterburner_increase) {
            g_player_afterburner += 0.1;
            if (g_player_afterburner > 1.0)
                g_player_afterburner = 1.0;
        }
        if (g_player_afterburner > 0.0 && g_key_afterburner_decrease) {
            g_player_afterburner += -0.1;
            if (g_player_afterburner < 0.0)
                g_player_afterburner = 0.0;
        }
    }

    if (g_player_afterburner > 0.0)
        g_player_throttle = 1.0;
}

static double keyboard_axis(double value, double gain, double elapsed,
                            uint16_t negative, uint16_t positive)
{
    if (negative) {
        value = (-1.0 - value) * gain * elapsed + value;
        return value < -1.0 ? -1.0 : value;
    }
    if (positive) {
        value = (1.0 - value) * gain * elapsed + value;
        return value > 1.0 ? 1.0 : value;
    }
    return 0.0;
}

static void update_rudder(void)
{
    if (g_rudder_hold_mode == 0) {
        if (g_key_rudder_left) {
            g_player_rudder -= (1.0 + g_player_rudder) * g_keyboard_rudder_gain;
            if (g_player_rudder < -1.0)
                g_player_rudder = -1.0;
        } else if (g_key_rudder_right) {
            g_player_rudder = (1.0 - g_player_rudder) * g_keyboard_rudder_gain +
                              g_player_rudder;
            if (g_player_rudder > 1.0)
                g_player_rudder = 1.0;
        } else {
            g_player_rudder *= 0.8;
        }
        g_saved_player_rudder = g_player_rudder;
    } else if (g_rudder_hold_mode == 3) {
        g_player_rudder = g_saved_player_rudder;
    }
}

static double brake_demand(double amount, uint16_t pressed)
{
    return pressed ? (1.0 - amount) * 0.2 + amount : amount * 0.8;
}

/* 0x819b0, 1607 bytes. Read the player's controls into the flight model.
 * Keyboard demands slew toward the pressed direction. Mouse mode uses
 * relative motion and adds pitch trim when the flight state requests it. */
void update_player_controls_819b0(void)
{
    ef_addr32 address = lookup_filtered_indexed_object(g_watched_unit);
    const ef_control_aircraft *aircraft = ef_guest_memory_ptr(address);

    if (!address)
        return;

    if (aircraft->damage >= 100) {
        if (!g_control_failure_kick) {
            g_control_failure_kick = 1;
            g_player_pitch_input += ((uint16_t)half_word_9c960() % 9 - 4.0) * 0.1;
            g_player_roll_input += ((uint16_t)half_word_9c960() % 5 - 2.0) * 0.01;
        }
        return;
    }

    g_keyboard_pitch_gain = 1.0;
    g_keyboard_roll_gain = 0.19;
    g_keyboard_rudder_gain = 0.2;
    update_throttle();

    if (g_flight_control_mode == 0) {
        g_player_pitch_input = keyboard_axis(g_player_pitch_input,
                                             g_keyboard_pitch_gain, g_control_elapsed,
                                             g_key_pitch_down, g_key_pitch_up);
        g_player_roll_input = keyboard_axis(g_player_roll_input,
                                            g_keyboard_roll_gain, 1.0,
                                            g_key_roll_left, g_key_roll_right);
    } else if (g_flight_control_mode == 1) {
        g_player_pitch_input = (double)g_mouse_motion_y * 0.001953125;
        g_player_roll_input = (double)g_mouse_motion_x * 0.001953125;
    }

    update_rudder();
    g_player_left_brake = brake_demand(g_player_left_brake, g_key_left_brake);
    g_player_right_brake = brake_demand(g_player_right_brake, g_key_right_brake);
    if (g_brakes_forced) {
        g_player_right_brake = 1.0;
        g_player_left_brake = 1.0;
    }

    if (g_flight_control_mode == 1 && g_player_damage >= 0.75) {
        g_player_roll_input *= 0.5;
        g_player_pitch_input *= 0.75;
        g_player_roll_input += aircraft->pitch_trim_up ? 0.1 : -0.1;
    }
    if (g_time_accelerated) {
        g_player_roll_input *= g_flight_control_mode == 1 ? 0.25 : 0.2;
        g_player_pitch_input *= 0.5;
        g_player_rudder *= 0.5;
    }
}

/* 0x8828c, 34 bytes. Clear three bytes 0x12d7aa..ac and word 0x20f196. */
void clear_input_state_block(void)
{
    g_missile_warning = 0;
    g_missile_warning_radar = 0;
    g_missile_warning_infrared = 0;
    EF_U16(0x0020f196u) = 0;
}
