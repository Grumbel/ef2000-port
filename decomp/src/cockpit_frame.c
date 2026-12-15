/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define DOUBLE_AT(address) (*(double *)ef_guest_memory_ptr(address))

#ifndef EF_DECOMP_NATIVE
extern int16_t g_cockpit_tracked_unit;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_cockpit_view_target_mode;
#endif
#ifndef EF_DECOMP_NATIVE
extern double g_cockpit_view_scale;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_watched_unit_matches_grid;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_cockpit_mode_initialized;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_cockpit_tracking_active;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_cockpit_update_view_target;
#endif
#ifndef EF_DECOMP_NATIVE
extern double g_cockpit_view_target_x;
#endif
#ifndef EF_DECOMP_NATIVE
extern double g_cockpit_view_target_y;
#endif
#ifndef EF_DECOMP_NATIVE
extern double g_cockpit_view_target_z;
#endif
#ifndef EF_DECOMP_NATIVE
extern double g_cockpit_tracking_range;
#endif
#ifndef EF_DECOMP_NATIVE
extern double g_cockpit_track_delta_x;
#endif
#ifndef EF_DECOMP_NATIVE
extern double g_cockpit_track_delta_z;
#endif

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
        fetch_entry_pair_84e3c(ef_guest_address(position),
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
    prepare_cockpit_geometry();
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
    update_tactical_cursor_5cbc8();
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

    update_warning_lamps(watched);
    update_damage_flags_6c1c();
    scan_nearest_record_5eaa4();
    tick_object_timer_6330(watched);

    active_grid = g_active_grid_index;
    if (active_grid != 0xff && g_watched_unit != 0xff &&
        EF_U16(g_world_grid_base + (uint32_t)(active_grid * 202) + 0x50u) ==
            (int32_t)g_watched_unit)
        g_watched_unit_matches_grid = 1;
}

static void configure_tactical_cursor_view(void)
{
    if (g_scene_transition_flags != 0)
        g_tactical_angles_locked = 0;

    if (g_tactical_angles_locked == 1) {
        guest_fn_c4654(g_scene_last_angles[2], g_scene_last_angles[1], g_scene_last_angles[0]);
        g_scene_input_triplet.x = g_scene_runtime_triplet[2];
        g_scene_input_triplet.y = g_scene_runtime_triplet[1];
        g_scene_input_triplet.z = g_scene_runtime_triplet[0];
    } else {
        guest_fn_c4654(-(int32_t)g_palette_index_y, -(int32_t)g_tactical_view_yaw,
                        -(int32_t)g_palette_index_x);
        g_scene_input_triplet.x = (uint32_t)g_tactical_view_origin[0] << 8;
        g_scene_input_triplet.y = (uint32_t)g_tactical_view_origin[1] << 8;
        g_scene_input_triplet.z = (uint32_t)g_tactical_view_origin[2] << 8;
    }

    g_scene_input_high.x = (int16_t)(g_scene_input_triplet.x >> 16);
    g_scene_input_high.y = (int16_t)(g_scene_input_triplet.y >> 16);
    g_scene_input_high.z = (int16_t)(g_scene_input_triplet.z >> 16);
}

static int8_t tactical_cursor_station_code(ef_addr32 watched)
{
    const ef_activity_object *object = ef_guest_memory_ptr(watched);
    return (int8_t)object->slots[object->selected_category].code;
}

static uint8_t project_tactical_cursor(void)
{
    g_tactical_cursor_visible = guest_fn_5ca88_ret_x(g_tactical_selected_object,
        ef_guest_address(g_tactical_projected_cursor));
    if (g_tactical_cursor_visible != 0 &&
        !position_within_tactical_bounds(g_tactical_projected_cursor[0],
                                         g_tactical_projected_cursor[1])) {
        g_tactical_cursor_visible = 0;
        g_tactical_cursor_offscreen = 1;
    }
    return g_tactical_cursor_visible;
}

static int16_t move_tactical_cursor_axis(int16_t at, int16_t target, int16_t delta, int16_t step)
{
    if (abs_a28f2(step) > abs_a28f2(delta))
        return target;
    return (int16_t)(at + step);
}

static void move_tactical_cursor(void)
{
    int16_t dx = (int16_t)(g_tactical_projected_cursor[0] - g_tactical_target_cursor_x);
    int16_t dy = (int16_t)(g_tactical_projected_cursor[1] - g_tactical_target_cursor_y);
    uint16_t angle = (uint16_t)angle_of_b3b1c(dx, dy) >> 3;
    uint32_t step = (2u * g_simulation_tick_step) << (g_tactical_display_mode & 31u);
    int16_t step_x = (int16_t)((int32_t)(step * g_sine_table[angle]) >> 15);
    int16_t step_y = (int16_t)((int32_t)(step * g_tactical_cosine_table[angle]) >> 15);

    g_tactical_target_cursor_x = move_tactical_cursor_axis(g_tactical_target_cursor_x,
        g_tactical_projected_cursor[0], dx, step_x);
    g_tactical_target_cursor_y = move_tactical_cursor_axis(g_tactical_target_cursor_y,
        g_tactical_projected_cursor[1], dy, step_y);

    if (g_tactical_target_cursor_x == g_tactical_projected_cursor[0] &&
        g_tactical_target_cursor_y == g_tactical_projected_cursor[1]) {
        g_tactical_cursor_lock = g_tactical_selected_object;
        g_tactical_cursor_lock_timer = 10;
    }
}

static void update_tactical_cursor_angle(void)
{
    const int32_t *position = ef_guest_memory_ptr(g_tactical_selected_object);
    double point[3];

    point[0] = position[2] * g_tactical_position_scale * g_tactical_position_factor;
    point[1] = position[0] * g_tactical_position_scale * g_tactical_position_factor;
    point[2] = position[1] * g_tactical_position_scale * g_tactical_position_factor;
    update_indexed_projection_globals(g_watched_unit, ef_guest_address(point));
}

/* 0x5cbc8, 1062 bytes. Update the tactical projection and target cursor. */
void update_tactical_cursor_5cbc8(void)
{
    ef_addr32 watched = lookup_filtered_indexed_object(g_watched_unit);

    if (watched == 0)
        return;

    g_tactical_cursor_offscreen = 0;
    configure_tactical_cursor_view();
    if (g_tactical_selected_object == 0) {
        if (g_tactical_panel_mode != 5 || g_tactical_entry_retains_lock == 0)
            g_tactical_cursor_lock = 0;
        g_tactical_cursor_visible = 0;
        return;
    }

    if (g_tactical_panel_mode != 0) {
        if (tactical_cursor_station_code(watched) != 2 || g_scene_direction_changed == 0)
            project_tactical_cursor();
        g_tactical_cursor_visible = 0;
        return;
    }

    g_tactical_cursor_visible = guest_fn_5ca88_ret_x(g_tactical_selected_object,
        ef_guest_address(g_tactical_projected_cursor));
    if (g_tactical_cursor_visible != 0) {
        if (position_within_tactical_bounds(g_tactical_projected_cursor[0],
                                            g_tactical_projected_cursor[1])) {
            double limit;

            update_tactical_cursor_angle();
            limit = tactical_cursor_station_code(watched) == 2 ?
                g_tactical_target_alt_angle_limit : g_tactical_target_angle_limit;
            if (g_tactical_target_angle > limit) {
                g_tactical_cursor_visible = 0;
                g_tactical_cursor_lock = 0;
                return;
            }

            if (g_tactical_cursor_lock == g_tactical_selected_object) {
                g_tactical_target_cursor_x = g_tactical_projected_cursor[0];
                g_tactical_target_cursor_y = g_tactical_projected_cursor[1];
            } else {
                move_tactical_cursor();
            }
        } else {
            g_tactical_cursor_visible = 0;
            g_tactical_cursor_offscreen = 1;
        }
        if (!within_unit_radius_66b74(g_tactical_selected_object))
            g_tactical_cursor_visible = 0;
    }

    if (g_tactical_cursor_visible == 0) {
        g_tactical_cursor_lock = 0;
        g_tactical_target_cursor_x = g_tactical_coordinate_offset_x;
        g_tactical_cursor_lock_timer = 0;
        g_tactical_target_cursor_y = g_tactical_coordinate_offset_y;
    }
}
