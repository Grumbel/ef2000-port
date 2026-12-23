/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

typedef struct EF_PACKED ef_input_repeat_action {
    ef_addr32 callback;
    int16_t interval;
    int16_t remaining;
    uint8_t held;
} ef_input_repeat_action;

EF_STATIC_ASSERT(ef_input_repeat_action_size, sizeof(ef_input_repeat_action) == 9);

#define VIEW_NUDGE_FLAGS EF_U8(0x002144aau)
#define F64(a) (*(const double *)ef_guest_memory_ptr(a))

/* 0x1c53c, 9 bytes. Clear the repeat latch and the high byte of AX. */
uint32_t dispatch_clear_latch_1c53c(uint32_t index)
{
    g_input_button_was_held = 0u;
    return index & 0xffff00ffu;
}

/* Preserve the callback's register-in/register-out interface. EDX is the
 * byte index to write back and CH is the secondary action's new held flag. */
uint64_t invoke_input_repeat_action(ef_addr32 callback, uint32_t index,
                                    uint32_t ecx, uint32_t ebx, uint32_t ticks);
#ifdef __WATCOMC__
#pragma aux invoke_input_repeat_action = \
    "push eax" "mov eax,edx" "call dword ptr [esp]" "add esp,4" "mov eax,ecx" \
    parm [eax] [edx] [ecx] [ebx] [esi] value [edx eax] \
    modify exact [eax ebx ecx edx esi]
#endif

static void tick_input_repeat_actions(uint16_t ticks)
{
    ef_input_repeat_action *main_actions = ef_guest_memory_ptr(0x00122ca4u);
    ef_input_repeat_action *secondary_actions = ef_guest_memory_ptr(0x00122d34u);
    uint8_t active = (uint8_t)((EF_U8(0x00198414u) & 4u) | (EF_U8(0x00198416u) & 2u)
                            | (EF_U8(0x00198418u) & 1u) | (EF_U8(0x0019841au) & 8u)) ^ 15u;
    int primary;
    unsigned i;
    ef_addr32 table;
    ef_input_repeat_action *action;
    uint64_t result;

    for (i = 0; i < 16; ++i) {
        int16_t a = main_actions[i].remaining;
        int16_t b = secondary_actions[i].remaining;
        main_actions[i].remaining = a > 0 ? (int16_t)(a - ticks) : 0;
        secondary_actions[i].remaining = b > 0 ? (int16_t)(b - ticks) : 0;
    }
    for (i = 0; i < 16; ++i) {
        if (i != active) {
            main_actions[i].held = 0u;
            secondary_actions[i].held = 0u;
        }
    }

    g_input_button_was_held = 0u;
    primary = (g_joystick_flags & 8u) != 0u;
    table = primary ? 0x00122ca4u : 0x00122d34u;
    action = (primary ? main_actions : secondary_actions) + active;
    g_simulation_tick_step = ticks;
    if (action->remaining > 0)
        return;

    g_input_button_was_held = action->held;
    result = invoke_input_repeat_action(action->callback, (uint32_t)active * sizeof(*action),
                                        primary ? 0u : 0x100u,
                                        primary ? (uint16_t)action->remaining : active, ticks);
    action = ef_guest_memory_ptr(table + (uint32_t)(result >> 32));
    action->held = primary ? 1u : (uint8_t)(result >> 8);
    action->remaining = action->interval;
}

static void update_analog_flight_input(void)
{
    float axis;
    double demand;

    if (!g_left_engine_running && !g_right_engine_running) {
        g_player_throttle = 0.0;
    } else if (store_inverse_ratio_d6cac(ef_guest_address(&axis))) {
        demand = (double)axis * 0.4 + 0.6;
        g_player_throttle = demand > 1.0 ? 1.0 : demand;
    } else if ((g_joystick_flags & 2u) != 0u && g_throttle_axis_high > g_throttle_axis_low) {
        int32_t capped = g_stick_position_y;
        if (capped > g_throttle_axis_high)
            capped = g_throttle_axis_high;
        if (g_player_throttle >= 0.6) {
            int32_t span = g_throttle_axis_high - g_throttle_axis_low;
            g_player_throttle = 1.0 - ((int16_t)capped - g_throttle_axis_low) * 0.4 / span;
        }
        if (g_player_throttle > 1.0)
            g_player_throttle = 1.0;
    }

    if (read_axis_d6b80(ef_guest_address(&axis))) {
        g_saved_player_rudder = axis;
        g_rudder_hold_mode = 3u;
    } else if ((g_joystick_flags & 4u) != 0u && g_rudder_axis_span != 0 && g_rudder_axis_centre != 0) {
        int32_t offset = (int32_t)((uint32_t)(int32_t)g_rudder_axis_centre - (uint32_t)(int32_t)g_gameport_axes[2].average);
        demand = offset / (g_rudder_axis_span * 1.3);
        if (demand < -1.0)
            demand = -1.0;
        g_saved_player_rudder = demand > 1.0 ? 1.0 : demand;
        g_rudder_hold_mode = 3u;
    }
}

static void update_joystick_hat(void)
{
    uint32_t handle;

    if (store_handle_if_enabled(ef_guest_address(&handle))) {
        static const uint8_t masks[] = { 0xf8u, 0xf0u, 0xf4u, 0xf1u };
        static const uint8_t flags[] = { 8u, 2u, 4u, 1u };
        if (scene_words_differ())
            return;
        if (handle >= 1u && handle <= 4u) {
            VIEW_NUDGE_FLAGS = (VIEW_NUDGE_FLAGS & masks[handle - 1u]) | flags[handle - 1u];
            ++g_hat_repeat_count;
        } else {
            VIEW_NUDGE_FLAGS &= 0xf0u;
            g_hat_repeat_count = 0u;
        }
    } else {
        double angle;
        int16_t position;
        uint8_t flag = 0u;
        if ((g_joystick_flags & 16u) == 0u || scene_words_differ())
            return;
        angle = ((double)(int32_t)g_gameport_axis_four_first_sample - g_throttle_axis_low)
                * 45.0f
                / (g_throttle_axis_high - g_throttle_axis_low);
        position = (int16_t)(int32_t)truncate_9d72c(angle);
        if (position >= 7 && position <= 13)
            flag = 2u;
        else if (position >= 17 && position <= 24)
            flag = 8u;
        else if (position >= 28 && position <= 35)
            flag = 1u;
        else if (position >= -1 && position <= 4)
            flag = 4u;
        if (flag != 0u) {
            VIEW_NUDGE_FLAGS |= flag;
            ++g_hat_repeat_count;
        } else {
            g_hat_repeat_count = 0u;
        }
    }

    if ((int32_t)g_hat_repeat_count > 6) {
        nudge_view_orientation_91df4();
        g_hat_repeat_count = 0u;
    }
}

void dispatch_flight_input_1c780(void)
{
    if (g_campaign_ended != 0u || g_flight_frozen != 0u ||
        g_flight_input_blocked != 0u || g_player_lost != 0u)
        return;

    tick_input_repeat_actions(g_simulation_tick_step);
    update_analog_flight_input();
    update_joystick_hat();
}

/* 0x1c3d0, 361 bytes. Latch the raw input state, clearing it when a menu or pause is active. */
void latch_input_state_1c3d0(void)
{
    uint16_t pending;

    if (g_campaign_ended != 0 || g_flight_frozen != 0 || g_flight_input_blocked != 0
        || g_player_lost != 0)
        return;
    EF_U16(0x00198434u) = g_keyboard_held_keys[24];
    pending = g_control_held;
    if (pending != 0 || g_alt_held != 0 || g_shift_held != 0) {
        uint16_t latched = g_shift_held;

        g_key_pitch_up = 0;
        g_key_pitch_down = 0;
        g_key_roll_left = 0;
        g_key_roll_right = 0;
        g_key_throttle_increase = 0;
        g_key_throttle_decrease = 0;
        g_key_afterburner_increase = 0;
        g_key_afterburner_decrease = 0;
        g_key_rudder_right = 0;
        g_key_rudder_left = 0;
        if (latched != 0) {
            g_key_left_brake = g_keyboard_held_keys[51];
            g_key_right_brake = g_keyboard_held_keys[52];
        }
        return;
    }
    g_key_pitch_up = g_keyboard_held_keys[113];
    g_key_pitch_down = g_keyboard_held_keys[121];
    g_key_roll_left = g_keyboard_held_keys[117];
    g_key_roll_right = g_keyboard_held_keys[120];
    g_key_throttle_increase = (uint16_t)(g_keyboard_held_keys[78] | g_keyboard_held_keys[13]);
    g_key_afterburner_increase = pending;
    g_key_throttle_decrease = (uint16_t)(g_keyboard_held_keys[74] | g_keyboard_held_keys[12]);
    g_key_afterburner_decrease = 0;
    g_key_rudder_right = g_keyboard_held_keys[51];
    g_key_rudder_left = g_keyboard_held_keys[52];
    g_key_left_brake = pending;
    g_key_right_brake = pending;
}

/* 0x1cd90, 85 bytes. Adjust word 0x12b366 by the key flags and clamp it to 0x5a..0x7f. */
void adjust_level_1cd90(void)
{
    int16_t value = (int16_t)EF_U16(0x0012b366u);
    if (g_keyboard_held_keys[21] != 0) {
        ++value;
        g_vision_tint_changed = 1;
    }
    if (g_keyboard_held_keys[22] != 0) {
        --value;
        g_vision_tint_changed = 1;
    }
    if (value > 0x7f)
        value = 0x7f;
    if (value < 0x5a)
        value = 0x5a;
    EF_U16(0x0012b366u) = (uint16_t)value;
}
