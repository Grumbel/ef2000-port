/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The player's trigger, weapon selection and cursor mode. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

static int player_blocked_17754(void)
{
    return g_campaign_ended != 0 || g_flight_frozen != 0 || g_flight_input_blocked != 0 || g_player_lost != 0;
}

/* 0x17754, 517 bytes. Track the trigger hold time for the selected station, firing the release notifications. */
void update_trigger_hold(void)
{
    ef_addr32 obj;
    ef_addr32 slot;
    ef_addr32 player;
    int32_t kind;

    if (player_blocked_17754())
        return;
    obj = lookup_filtered_indexed_object(g_watched_unit);
    if (obj == 0)
        return;
    if ((EF_UNIT(obj)->flags & EF_UNIT_DYING) != 0 || (EF_UNIT(obj)->flags & EF_UNIT_FREE) != 0)
        return;
    if (player_blocked_17754() || g_player_on_ground != 0 || g_cockpit_mode == 6)
        return;
    slot = obj + (uint32_t)EF_UNIT(obj)->selected_store * 3u;
    if (EF_U16(slot + 0x19cu) == 0)
        return;
    if ((EF_S32(slot + 0x198u) >> 24) == 1 && g_gun_burst_ticks <= 0xaa && g_gun_trigger_frames != 0) {
        g_gun_burst_ticks = (int16_t)((uint16_t)g_gun_burst_ticks + g_simulation_tick_step);
        return;
    }
    g_gun_burst_ticks = 0;
    if ((EF_S32(slot + 0x198u) >> 24) == 1 && EF_UNIT(obj)->aircraft == 0) {
        if (g_gun_trigger_frames == 0)
            notify_tactical_action(EF_UNIT(obj)->page, 0xf);
        g_gun_trigger_frames = 2;
    }
    player = g_player_object;
    kind = EF_S32(player + (uint32_t)(EF_S32(player + 0x1d4u) >> 24) * 3u + 0x198u) >> 24;
    if (EF_U8((uint32_t)kind * 0x91u + 0x0012bcacu) == 1)
        g_input_button_was_held = 0;
    if (g_input_button_was_held != 0)
        return;
    player = g_player_object;
    kind = EF_S32(player + (uint32_t)(EF_S32(player + 0x1d4u) >> 24) * 3u + 0x198u) >> 24;
    if (EF_U8((uint32_t)kind * 0x91u + 0x0012bc94u) == 1)
        EF_U8(0x00128159u) = 5;
    guest_fn_86110_x();
}

/* 0x17f10, 289 bytes. Switch the player unit's mode when no blocking state is active. */
void switch_player_mode_17f10(void)
{
    int32_t kind;

    if (g_campaign_ended != 0 || g_flight_frozen != 0 || g_flight_input_blocked != 0 || g_player_lost != 0)
        return;
    if (lookup_filtered_indexed_object(g_watched_unit) == 0)
        return;
    if (g_campaign_ended != 0 || g_flight_frozen != 0 || g_flight_input_blocked != 0 || g_player_lost != 0)
        return;
    guest_fn_7eec4_w();
    if ((EF_S32(g_player_object + 0x1d4u) >> 24) == 0x14)
        EF_U8(g_player_object + 0x1d7u) = 0;
    set_secondary_object_byte((uint8_t)guest_fn_85d00_w(1));
    EF_U8(0x00128168u) = 0;
    if (g_player_plane_index == 1 && (EF_S32(g_player_object + 0x1d4u) >> 24) == 0x13)
        set_secondary_object_byte((uint8_t)guest_fn_85d00_w(1));
    kind = EF_S32(g_player_object + 0x1d4u) >> 24;
    if (kind == 0x14) {
        g_key_bindings_ready = 0;
        return;
    }
    if (kind == 0x13)
        reset_ui_panel_selection();
    g_key_bindings_ready = 1;
    g_cockpit_mode = 3;
    EF_U8(0x00128168u) = 0;
}

/* 0x1abbc, 195 bytes. Run the fire action when the selected weapon kind allows it. */
void try_fire_selected_weapon_1abbc(void)
{
    ef_addr32 unit = lookup_filtered_indexed_object(g_watched_unit);
    ef_addr32 player;
    int32_t slot;
    int32_t kindIndex;
    uint8_t kind;

    if (unit == 0 || (EF_UNIT(unit)->flags & EF_UNIT_DYING) || (EF_UNIT(unit)->flags & EF_UNIT_FREE) || g_campaign_ended != 0
        || g_flight_frozen != 0 || g_flight_input_blocked != 0 || g_player_lost != 0
        || g_frame_paused != 0)
        return;
    player = g_player_object;
    slot = EF_S32(player + 0x1d4u) >> 24;
    kindIndex = EF_S32(player + (uint32_t)(slot * 3) + 0x198u) >> 24;
    kind = EF_U8((uint32_t)(kindIndex * 145) + 0x0012bcacu);
    if (kind == 1 || (kind == 2 && (EF_U8(0x001a3646u) == 3 || EF_U8(0x001a3646u) == 4)))
        guest_fn_17754_w();
}

/* 0x6697c, 330 bytes. Pick the cursor mode from the player's selected station kind and the panel mode. */
void select_cursor_mode_6697c(void)
{
    ef_addr32 obj = lookup_filtered_indexed_object(g_watched_unit);
    int32_t slot;
    int16_t kind;

    g_seeker_tone_wanted = 0;
    if (obj == 0)
        return;
    slot = EF_UNIT(obj)->selected_store;
    g_radar_surface_mode = 0;
    kind = (int16_t)(int8_t)EF_U8(obj + (uint32_t)slot * 3u + 0x19bu);
    switch (g_cockpit_mode) {
    case 3:
        if (kind == 1) {
            g_tactical_panel_mode = 6;
        } else if (kind == 2) {
            if (g_tactical_cursor_lock == 0)
                g_seeker_tone_wanted = 1;
            else
                g_seeker_tone_wanted = 2;
            g_tactical_panel_mode = 0;
        } else if (kind == 4 || kind == 5) {
            g_tactical_panel_mode = 1;
        } else {
            g_tactical_panel_mode = 0;
        }
        return;
    case 4:
        if ((uint16_t)kind < 8) {
            if ((uint16_t)kind == 6)
                g_tactical_panel_mode = 7;
            else if ((uint16_t)kind < 6)
                g_tactical_panel_mode = ((uint16_t)kind == 1) ? 6 : 3;
            else
                g_tactical_panel_mode = 4;
        } else if ((uint16_t)kind == 8) {
            g_tactical_panel_mode = 2;
            g_radar_surface_mode = 1;
        } else if ((uint16_t)kind < 10) {
            g_tactical_panel_mode = 9;
        } else if ((uint16_t)kind == 0xa || (uint16_t)kind == 0xb || (uint16_t)kind == 0x1c) {
            g_tactical_panel_mode = 5;
        } else {
            g_tactical_panel_mode = 3;
        }
        return;
    case 6:
        g_tactical_panel_mode = 8;
        return;
    default:
        g_tactical_panel_mode = 10;
        return;
    }
}

/* 0x8cb60, 222 bytes. Refresh the player's weapon state and the activity display. */
void refresh_weapon_state_8cb60(void)
{
    ef_addr32 unit = lookup_filtered_indexed_object(g_watched_unit);
    int32_t slot;
    int32_t kindIndex;

    if (unit == 0)
        return;
    if (g_plane_window_redrawn != 0)
        guest_fn_8cae8_w(unit);
    else
        guest_fn_8ca24_w(unit, EF_UNIT(unit)->flight);
    if (g_linked_session != 0)
        g_plane_window_redrawn = 0;
    EF_UNIT(unit)->selected_store = first_nonignored_activity_slot(EF_UNIT(unit)->id);
    slot = EF_UNIT(unit)->selected_store;
    kindIndex = EF_S32(unit + (uint32_t)(slot * 3) + 0x198u) >> 24;
    g_cockpit_mode = (uint8_t)((EF_U8((uint32_t)(kindIndex * 145) + 0x0012bc94u) != 1) + 3);
    refuel_unit(EF_UNIT(unit)->id);
    g_fuel_remaining = *(double *)ef_guest_memory_ptr(unit + 0x177u);
    g_drag_chute_open = 0;
    g_drag_chute_released = 0;
    g_player_damage = 0.0;
    guest_fn_86720_w();
}
