/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Button-chord mode, countdown slots and input latch helpers, 0x5488..0x1c3d0. */

/* 0x5488, 389 bytes. Pick the mode value from which row/column button pair is pressed. */
void select_chord_mode_5488(void)
{
    ef_addr32 root = find_named_or_abort_a46cc(0x0017f7f8u);
    int16_t a = (EF_U8(guest_select_dialog_widget(root, 0x0017f860u) + 0x1du) & 1u) != 0;
    int16_t b = (EF_U8(guest_select_dialog_widget(root, 0x0017f80cu) + 0x1du) & 1u) != 0;
    int16_t c = (EF_U8(guest_select_dialog_widget(root, 0x0017f86cu) + 0x1du) & 1u) != 0;
    int16_t d = (EF_U8(guest_select_dialog_widget(root, 0x0017f874u) + 0x1du) & 1u) != 0;
    int16_t e = (EF_U8(guest_select_dialog_widget(root, 0x0017f87cu) + 0x1du) & 1u) != 0;
    int16_t f = (EF_U8(guest_select_dialog_widget(root, 0x0017f810u) + 0x1du) & 1u) != 0;

    if (a && d) g_marker_selection_value = 9;
    if (a && e) g_marker_selection_value = 7;
    if (a && f) g_marker_selection_value = 8;
    if (b && d) g_marker_selection_value = 3;
    if (b && e) g_marker_selection_value = 1;
    if (b && f) g_marker_selection_value = 2;
    if (c && d) g_marker_selection_value = 6;
    if (c && e) g_marker_selection_value = 4;
    if (c && f) g_marker_selection_value = 5;
    EF_U32(lookup_key_a7ec4(0x0017f6ccu)) = g_marker_selection_value;
}

/* 0x16d60, 255 bytes. Count down the 20 three-byte slots of the given kind by the given amount. */
void count_down_slots_16d60(ef_addr32 base, uint8_t kind, int16_t amount)
{
    int16_t i;

    for (i = 0; i < 0x14; i++) {
        ef_addr32 slot = base + (uint32_t)((int32_t)i * 3);

        if (EF_U8(slot + 0x19bu) != kind)
            continue;
        if (amount >= (int16_t)EF_U16(slot + 0x19cu)) {
            int32_t type;

            amount = (int16_t)(amount - (int16_t)EF_U16(slot + 0x19cu));
            if (g_tactical_action_enabled != 0) {
                type = (int32_t)EF_U32(slot + 0x198u) >> 24;
                if (type != 9 && type != 0x14) {
                    update_station_part_8f22c((int16_t)((int32_t)EF_U32(base + 0x14u) >> 16), (uint8_t)i);
                    if (g_world_grid_mode != 0)
                        send_object_state_packet((int16_t)((int32_t)EF_U32(base + 0x14u) >> 16), (uint8_t)i);
                }
            }
            EF_U16(base + (uint32_t)((int32_t)i * 3) + 0x19cu) = 0;
        } else {
            int16_t left = (int16_t)(EF_U16(slot + 0x19cu) - amount);

            EF_U16(slot + 0x19cu) = (uint16_t)left;
            if (g_tactical_action_enabled != 0 && left == 0) {
                int32_t type = (int32_t)EF_U32(slot + 0x198u) >> 24;

                if (type != 9 && type != 0x14) {
                    update_station_part_8f22c((int16_t)((int32_t)EF_U32(base + 0x14u) >> 16), (uint8_t)i);
                    if (g_world_grid_mode != 0)
                        send_object_state_packet((int16_t)((int32_t)EF_U32(base + 0x14u) >> 16), (uint8_t)i);
                }
            }
        }
    }
}

/* 0x1c3d0, 361 bytes. Latch the raw input state, clearing it when a menu or pause is active. */
void latch_input_state_1c3d0(void)
{
    uint16_t pending;

    if (g_campaign_ended != 0 || EF_U8(0x001a363au) != 0 || EF_U8(0x00127d42u) != 0
        || g_aid_reference_override != 0)
        return;
    EF_U16(0x00198434u) = g_keyboard_held_keys[24];
    pending = EF_U16(0x00198422u);
    if (pending != 0 || EF_U16(0x00198420u) != 0 || EF_U16(0x0019843cu) != 0) {
        uint16_t latched = EF_U16(0x0019843cu);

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
