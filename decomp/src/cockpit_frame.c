/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define DOUBLE_AT(address) (*(double *)ef_guest_memory_ptr(address))

extern int16_t g_cockpit_tracked_unit;
extern uint8_t g_cockpit_view_target_mode;
extern double g_cockpit_view_scale;
extern uint8_t g_watched_unit_matches_grid;
extern uint8_t g_cockpit_mode_initialized;
extern uint8_t g_cockpit_tracking_active;
extern uint8_t g_cockpit_update_view_target;
extern double g_cockpit_view_target_x;
extern double g_cockpit_view_target_y;
extern double g_cockpit_view_target_z;
extern double g_cockpit_tracking_range;
extern double g_cockpit_track_delta_x;
extern double g_cockpit_track_delta_z;

extern void guest_fn_5fefc(void);
extern void guest_fn_5cbc8(void);
extern void guest_fn_589c0(void);

/* Horizontal separation in cockpit mode 6, with the two type offsets. */
static void update_tracking_range(ef_addr32 watched, ef_addr32 tracked)
{
    volatile double range;
    uint32_t type, variant;
    int16_t scale_index = EF_S16(0x00126304u);

    g_cockpit_track_delta_x = (int32_t)(EF_U32(tracked) - EF_U32(watched));
    g_cockpit_track_delta_z = (int32_t)(EF_U32(tracked + 8u) - EF_U32(watched + 8u));
    range = guest_fn_a4470(g_cockpit_track_delta_x * g_cockpit_track_delta_x +
                           g_cockpit_track_delta_z * g_cockpit_track_delta_z) *
        g_cockpit_view_scale * DOUBLE_AT(0x001802e0u);
    g_cockpit_tracking_range = range;
    type = EF_U8(g_object_link_record_base + EF_U8(tracked + 0x187u) * 25u);
    variant = EF_U8(tracked + 0x18bu);
    g_cockpit_tracking_range =
        range - (DOUBLE_AT(0x0012a6cdu + type * 73u + variant * 24u) -
                 DOUBLE_AT(0x001285f5u + (uint32_t)(scale_index * 229)));
}

static void update_view_target(ef_addr32 watched)
{
    if (g_cockpit_view_target_mode == 0u) {
        int32_t position[2];
        uint32_t sub = EF_U8(g_world_grid_base +
                            (uint32_t)(EF_S16(watched + 0x28u) * 202) + 0x8eu);
        fetch_entry_pair_84e3c((ef_addr32)(uintptr_t)position,
                              (uint32_t)(int32_t)g_watched_unit, sub);
        g_cockpit_view_target_x = position[1] * g_cockpit_view_scale;
        g_cockpit_view_target_y = position[0] * g_cockpit_view_scale;
        EF_U32(0x001a30f0u) = EF_U32(0x0012379cu);
        EF_U32(0x001a30f4u) = EF_U32(0x001237a0u);
    }

    if (g_cockpit_view_target_mode == 2u) {
        ef_addr32 target = lookup_filtered_indexed_object(EF_S16(watched + 0x146u));

        if (target != 0u) {
            /* The first multiplication is rounded to double before scaling. */
            volatile double x = DOUBLE_AT(target + 0xa1u) * DOUBLE_AT(target + 0x91u);
            volatile double y = DOUBLE_AT(target + 0xb9u) * DOUBLE_AT(target + 0x91u);
            volatile double z = DOUBLE_AT(target + 0xd1u) * DOUBLE_AT(target + 0x91u);
            double scale = DOUBLE_AT(0x001802e8u);
            g_cockpit_view_target_x = x * scale + DOUBLE_AT(target + 0x49u);
            g_cockpit_view_target_y = y * scale + DOUBLE_AT(target + 0x51u);
            g_cockpit_view_target_z = z * scale + DOUBLE_AT(target + 0x59u);
        }
    }
}

/* 0x601c, 786 bytes. Refresh the watched unit's cockpit and view state. */
void update_cockpit_frame(void)
{
    ef_addr32 watched;
    int16_t active_grid;

    g_watched_unit_matches_grid = 0;
    if (g_world_grid_mode != 0u)
        send_chat_line_56ccc();
    watched = lookup_filtered_indexed_object(g_watched_unit);
    if (watched == 0u) {
        EF_U8(0x001a3649u) = 0;
        return;
    }

    get_standard_info_6460();
    guest_fn_5fefc();
    if (EF_U8(0x00122886u) != 0u) {
        if (EF_U8(0x001a81e2u) == 0u)
            update_flight_62454();
        else
            refresh_all_624f4();
    }
    update_notice_list_654b8();
    rank_air_contacts_633ac();
    if (EF_U8(0x0012b4c4u) != 0u)
        refresh_view_cursor_848e0(0x002117b0u, EF_U32(0x000831a0u));
    select_panel_target_66548();
    step_letter_table_11d44();
    adjust_level_5c07c();
    guest_fn_5cbc8();
    refresh_weapon_readout_597d8();
    set_indicator_5f8d4(EF_U8(0x00197256u));
    if (g_cockpit_mode_initialized == 0u) {
        switch_player_mode_17f10();
        g_cockpit_mode_initialized = 1;
    }

    if (g_cockpit_mode == 6u) {
        ef_addr32 tracked;
        g_cockpit_tracking_active = 1;
        tracked = lookup_filtered_indexed_object(g_cockpit_tracked_unit);
        if (tracked != 0u)
            update_tracking_range(watched, tracked);
    }
    if (g_cockpit_mode == 2u)
        EF_U8(0x001a3642u) = 1;
    if (g_cockpit_update_view_target != 0u)
        update_view_target(watched);

    guest_fn_589c0();
    update_damage_flags_6c1c();
    scan_nearest_record_5eaa4();
    tick_object_timer_6330(watched);

    active_grid = g_active_grid_index;
    if (active_grid != 0xff && g_watched_unit != 0xff &&
        EF_U16(g_world_grid_base + (uint32_t)(active_grid * 202) + 0x50u) ==
            (int32_t)g_watched_unit)
        g_watched_unit_matches_grid = 1;
}
