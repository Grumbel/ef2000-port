/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Scene angle setup, volume bounds test and page switching (230..260 bytes). */

/* 0x42e8c, 238 bytes. Switch the panel pages or finish the pending camera move. */
void update_panel_pages_42e8c(void)
{
    if (g_campaign_goal_one != 0) {
        guest_fn_a4c84_w();
        guest_fn_cbc9b_w(0x00184534u);
        guest_fn_ac7a8_w(0x00184540u);
        return;
    }
    if (g_campaign_goal_two != 0) {
        guest_fn_a4c84_w();
        guest_fn_cbc9b_w(0x00184534u);
        guest_fn_ac7a8_w(0x00184548u);
        return;
    }
    if (g_campaign_step_state == 0)
        return;
    if (g_flightinfo_toggle == 0) {
        guest_callptr0_x(EF_U32(0x00126620u + (uint32_t)g_campaign_step_state * 4u));
        if ((EF_S32(0x00126572u) >> 16) != -1)
            show_flight_info_421c0();
    }
    if ((uint16_t)g_campaign_hour == (uint16_t)g_flight_window_x && (uint16_t)g_campaign_minute == (uint16_t)g_flight_window_y) {
        g_adjacency_selected_value = 0xffff;
        guest_fn_aca88_w();
        apply_a4b80_a4db0(0x00184550u);
        apply_a4b80_a4db0(0x001844a4u);
        g_campaign_step_state = 0;
        guest_fn_d290_w();
        return_to_campaign_ba5c();
        guest_fn_a6018_w(0x001843f0u);
        guest_fn_aca94_w();
        guest_fn_a4d90_w(0x00184558u);
    }
}

/* 0x832b8, 232 bytes. Latch the scaled box corner and test it against the current volume bounds. */
uint8_t box_outside_bounds_832b8(int32_t a, int32_t b, int32_t c)
{
    int32_t x = a >> 8;
    int32_t y = b >> 8;
    int32_t z = c >> 8;
    int32_t limit;

    g_projectile_new_x = (int32_t)g_cursor_ray_from_x >> 8;
    g_projectile_old_x = x;
    g_projectile_new_y = (int32_t)g_cursor_ray_from_y >> 8;
    g_projectile_old_y = y;
    g_projectile_old_z = z;
    g_projectile_new_z = (int32_t)g_cursor_ray_from_z >> 8;
    g_projectile_segment[3] = (uint16_t)x;
    g_projectile_segment[0] = EF_U16(0x00420910u);
    g_projectile_segment[4] = (uint16_t)y;
    g_projectile_segment[1] = EF_U16(0x00420904u);
    g_projectile_segment[5] = (uint16_t)z;
    g_projectile_segment[2] = EF_U16(0x00420918u);
    if (guest_fn_7b7d8_w() == 0)
        return 0;
    if (g_cursor_target_y == 0)
        return 0;
    limit = g_cursor_target_x;
    if (!(x - 3 > limit) && !(x + 3 < limit))
        return 0;
    limit = g_cursor_target_y;
    if (!(y - 3 > limit) && !(y + 3 < limit))
        return 0;
    limit = g_cursor_target_z;
    if (!(z - 3 > limit) && !(z + 3 < limit))
        return 0;
    return 1;
}

/* 0x919d4, 245 bytes. Reset the scene angle state and install the default handlers. */
void reset_scene_angle_state_919d4(void)
{
    uint64_t pair;

    g_view_shake_ticks = 0;
    EF_U32(0x002143e8u) = 0;
    EF_U16(0x00214488u) = (uint16_t)guest_fn_9ddfc_n(0x0018ab3cu);
    EF_U16(0x002144a2u) = 0;
    g_scene_change_pending = 0;
    EF_U16(0x0021449eu) = 0;
    g_scene_update_latch = 0x14;
    EF_U16(0x0012db96u) = 0;
    EF_U16(0x0012db98u) = 0;
    EF_U16(0x0012db9au) = 0;
    g_view_offset[0] = 0;
    g_view_offset[1] = 0;
    g_view_offset[2] = 0;
    g_scene_event_counters.secondary = 0;
    g_scene_event_counters.count = 0;
    g_scene_control_code = 0x12;
    g_scene_refresh_pending = 0x12;
    init_bounds_d0b68(0x0012dbecu);
    EF_U16(0x00214490u) = 0xffff;
    g_scene_event_armed = 0;
    pair = guest_fn_d9b30_w();
    EF_U32(0x00214358u) = (uint32_t)pair;
    EF_U32(0x00214360u) = (uint32_t)(pair >> 32);
    EF_U32(0x00214364u) = (uint32_t)(pair >> 32);
    EF_U32(0x00214368u) = (uint32_t)(pair >> 32);
    g_renderer_object_handlers[10] = 0x0009199cu;
    EF_U32(0x0021435cu) = 0;
    EF_U8(0x00214548u) = 0;
    g_renderer_object_handlers[11] = 0x000919b8u;
}

/* 0x93e58, 234 bytes. Compute the scene angles from the stored vector (variant with heading latch). */
void init_scene_angles_93e58(void)
{
    int32_t x;
    int32_t y;

    g_scene_update_latch = 0;
    g_view_offset[2] = 0;
    guest_fn_d9ba0_w(EF_U32(0x00214358u), 3, 0x00214360u, 0x0021435cu, 0x00214364u, 0x00214368u);
    init_bounds_d0b68(0x0012dbecu);
    update_scene_angle_first(0x0012dbecu, (uint16_t)(-(int32_t)EF_U16(0x00214360u)));
    update_scene_angle_second(0x0012dbecu, (uint16_t)(-(int32_t)EF_U16(0x0021435cu)));
    update_scene_angle_third(0x0012dbecu, (uint16_t)(-(int32_t)EF_U16(0x00214364u)));
    x = (int32_t)EF_U32(0x0021435cu);
    y = (int32_t)EF_U32(0x00214360u);
    g_scene_direction_changed = ((x >= 0x258 && x <= 0xfde8) || (y >= 0x258 && y <= 0xfde8)) ? 1 : 0;
    EF_U16(0x0012dc80u) = 0x30;
    EF_U16(0x0012db9au) = EF_U16(0x00214360u);
    update_offset_camera_93a8c();
    request_scene_refresh();
}

/* 0x91f30, 249 bytes. Apply the pending yaw and roll input to the scene orientation. */
void apply_orientation_input_91f30(void)
{
    uint8_t flags;

    transpose_matrix3_d099c(0x0021439cu, 0x0012dbecu);
    flags = EF_U8(0x002144aau);
    if (flags & 1)
        update_scene_angle_first(0x0021439cu, EF_U16(0x0012dc7cu));
    if (flags & 2)
        update_scene_angle_first(0x0021439cu, (uint16_t)(-(int32_t)EF_U16(0x0012dc7cu)));
    transpose_matrix3_d099c(0x0012dbecu, 0x0021439cu);
    if (flags & 4)
        update_scene_angle_second(0x0012dbecu, EF_U16(0x0012dc7cu));
    if (flags & 8)
        update_scene_angle_second(0x0012dbecu, (uint16_t)(-(int32_t)EF_U16(0x0012dc7cu)));
    if ((int16_t)guest_fn_d13ac_w(0x0012dbecu) < 0 && EF_U16(0x0012db94u) != 0) {
        if (flags & 4)
            update_scene_angle_second(0x0012dbecu, (uint16_t)(-(int32_t)EF_U16(0x0012dc7cu)));
        if (flags & 8)
            update_scene_angle_second(0x0012dbecu, EF_U16(0x0012dc7cu));
        EF_U16(0x0012db94u) = 0;
    }
}

/* 0x9199c, 25 bytes. Object handler installed at 0x158f74: shift the
 * view back by one step in scene 0x36. */
void shift_view_back_9199c(void)
{
    if (g_scene_control_code == 0x36)
        set_view_shift_dc334(0xffffffffu, 0xffffffffu);
}

/* 0x919b8, 25 bytes. Object handler installed at 0x158f78: shift the
 * view forward by one step in scene 0x36. */
void shift_view_forward_919b8(void)
{
    if (g_scene_control_code == 0x36)
        set_view_shift_dc334(1, 1);
}
