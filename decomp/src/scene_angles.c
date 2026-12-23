/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Angles and position of the scene camera. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x919d4, 245 bytes. Reset the scene angle state and install the default handlers. */
void reset_scene_angle_state_919d4(void)
{
    uint64_t pair;

    g_view_shake_ticks = 0;
    g_mission_end_timer = 0;
    EF_U16(0x00214488u) = (uint16_t)guest_fn_9ddfc_n(0x0018ab3cu);
    g_scene_camera_pending = 0;
    g_scene_change_pending = 0;
    EF_U16(0x0021449eu) = 0;
    g_view_distance = 0x14;
    EF_U16(0x0012db96u) = 0;
    EF_U16(0x0012db98u) = 0;
    EF_U16(0x0012db9au) = 0;
    g_view_offset[0] = 0;
    g_view_offset[1] = 0;
    g_view_offset[2] = 0;
    g_scene_event_counters.secondary = 0;
    g_scene_event_counters.count = 0;
    g_view_mode = 0x12;
    g_scene_refresh_pending = 0x12;
    init_bounds_d0b68(0x0012dbecu);
    EF_U16(0x00214490u) = 0xffff;
    g_view_snap_frames = 0;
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

/* 0x92070, 169 bytes. Classify the signed angle word into a -2..1 step (kept when out of range). */
void classify_angle_92070(void)
{
    int16_t step = (int16_t)(uint16_t)g_view_offset[2];
    int32_t value = (int16_t)EF_U16(0x0012db9au);

    if (value >= 0) {
        if (value < 0x2000)
            step = -2;
        else if (value < 0x3000)
            step = -1;
        else if (value < 0x4000)
            step = 0;
        else if (value < 0x5000)
            step = 1;
    } else {
        if (value > -0x2000)
            step = -2;
        else if (value > -0x3000)
            step = -1;
        else if (value > -0x4000)
            step = 0;
        else if (value > -0x5000)
            step = 1;
    }
    g_view_offset[2] = (uint16_t)step;
}

/* 0x93060, 269 bytes. Point the scene camera at the current weapon station's object. */
void aim_scene_at_station_93060(void)
{
    int32_t idx;
    ef_flight_group *rec;
    ef_addr32 obj;

    initialize_scene_angle_record(0x00214404u);
    idx = g_active_group;
    if (idx == 0xff)
        return;
    rec = EF_FLIGHT_GROUP(idx);
    if (g_view_member_index >= rec->count)
        guest_fn_92ffc_w();
    rec = EF_FLIGHT_GROUP(g_active_group);
    obj = lookup_filtered_indexed_object(rec->units[g_view_member_index]);
    if (obj == 0) {
        g_scene_change_pending = 1;
        g_view_mode = g_previous_view_mode;
        return;
    }
    g_scene_camera_position[0] = EF_U32(obj);
    g_scene_camera_position[1] = EF_U32(obj + 4u);
    g_scene_camera_position[2] = EF_U32(obj + 8u);
    initialize_scene_angle_record(0x00214378u);
    update_scene_angle_first(0x00214378u, EF_U16(obj + 0xeu));
    if (EF_U8(0x0021454bu) != 0) {
        update_scene_angle_second(0x00214378u, EF_U16(obj + 0xcu));
        update_scene_angle_third(0x00214378u, EF_U16(obj + 0x10u));
    }
    if (scene_lookup_named_word(EF_S32(obj + 0x1eu) >> 16) != 0)
        g_view_data_word = (uint16_t)scene_lookup_named_word(EF_S32(obj + 0x1eu) >> 16);
    update_chase_camera_9357c();
}

/* 0x93e58, 234 bytes. Compute the scene angles from the stored vector (variant with heading latch). */
void init_scene_angles_93e58(void)
{
    int32_t x;
    int32_t y;

    g_view_distance = 0;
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

/* 0x93f44, 185 bytes. Reset the angle record from the current limits and flag out-of-range limits. */
void reset_angle_limits_93f44(void)
{
    uint32_t limits[3];
    uint8_t flag;

    g_view_distance = 0;
    g_view_offset[2] = 0;
    guest_fn_d9cb4(ef_guest_address(&limits[2]), ef_guest_address(&limits[1]), ef_guest_address(&limits[0]));
    initialize_scene_angle_record(0x0012dbecu);
    update_scene_angle_first(0x0012dbecu, (uint16_t)limits[2]);
    update_scene_angle_second(0x0012dbecu, (uint16_t)limits[1]);
    update_scene_angle_third(0x0012dbecu, (uint16_t)limits[0]);
    if (((int32_t)limits[2] >= 0x258 && (int32_t)limits[2] <= 0xfde8)
        || ((int32_t)limits[1] >= 0x258 && (int32_t)limits[1] <= 0xfde8))
        flag = 1;
    else
        flag = 0;
    g_scene_direction_changed = flag;
    EF_U16(0x0012dc80u) = 0x46;
    update_offset_camera_93a8c();
    request_scene_refresh();
}

/* 0x94000, 222 bytes. Compute the scene angles from the stored vector and flag out-of-range input. */
void init_scene_angles_94000(void)
{
    uint32_t a;
    uint32_t b;
    int32_t x;
    int32_t y;

    g_view_distance = 0;
    g_view_offset[2] = 0;
    guest_fn_d9ba0_w(EF_U32(0x00214358u), 3, 0x00214360u, 0x0021435cu, 0x00214364u, 0x00214368u);
    init_bounds_d0b68(0x0012dbecu);
    a = (uint16_t)(-(int32_t)EF_U16(0x00214360u));
    update_scene_angle_first(0x0012dbecu, a);
    b = (uint16_t)(-(int32_t)EF_U16(0x0021435cu));
    update_scene_angle_second(0x0012dbecu, b);
    update_scene_angle_third(0x0012dbecu, (uint16_t)(-(int32_t)EF_U16(0x00214364u)));
    x = (int32_t)EF_U32(0x0021435cu);
    y = (int32_t)EF_U32(0x00214360u);
    g_scene_direction_changed = ((x >= 0x258 && x <= 0xfde8) || (y >= 0x258 && y <= 0xfde8)) ? 1 : 0;
    EF_U16(0x0012dc80u) = 0x47;
    update_offset_camera_93a8c();
    request_scene_refresh();
}

/* 0x941e4, 229 bytes. Fold the view roll into the scene angles and request a refresh at the limits. */
void update_scene_roll_941e4(void)
{
    uint16_t old_roll;
    int32_t roll;
    uint16_t neg;

    transpose_matrix3_d099c(0x0021439cu, 0x0012dbecu);
    EF_U16(0x0012db98u) = (uint16_t)angle_d13ac(0x0021439cu);
    old_roll = EF_U16(0x0012db9au);
    roll = (int32_t)forward_pair_d13dc(0x0021439cu);
    EF_U16(0x0012db9au) = (uint16_t)roll;
    neg = (uint16_t)(-roll);
    g_view_offset[2] = 0xfffeu;
    EF_U16(0x0012db9au) = neg;
    if (old_roll == neg) {
        update_scene_angle_first(0x0021439cu, neg);
        EF_U16(0x0012db9au) = 0;
    } else if (neg != 0) {
        update_scene_angle_first(0x0021439cu, (uint16_t)(EF_S32(0x0012db98u) >> 18));
    }
    transpose_matrix3_d099c(0x0012dbecu, 0x0021439cu);
    if ((int16_t)EF_U16(0x0012db9au) >= 0 && EF_S16(0x0012db9au) < 0xa0)
        request_scene_refresh();
    if ((int16_t)EF_U16(0x0012db9au) <= 0 && EF_S16(0x0012db9au) > -0xa0)
        request_scene_refresh();
    update_offset_camera_93a8c();
}

/* 0x944f4, 135 bytes. Latch the camera position and place the scene with the negated view angles. */
void latch_scene_camera_944f4(void)
{
    g_camera_ground_position[0] = (uint32_t)g_player_x;
    g_camera_height = (uint32_t)g_player_height;
    g_camera_ground_position[1] = (uint32_t)g_player_y;
    request_scene_pair((int16_t)(-(int32_t)(uint16_t)g_view_pitch), 0);
    rotate_offset_c8d30((uint32_t)g_tactical_view_origin[0] << 8, (uint32_t)g_tactical_view_origin[1] << 8, (uint32_t)g_tactical_view_origin[2] << 8,
                     (uint32_t)(-g_view_pitch),
                        (uint32_t)(-g_view_heading), 0x3c);
    set_scene_angles((int16_t)(-(int32_t)(uint16_t)g_view_pitch), (int16_t)(-(int32_t)(uint16_t)g_view_heading), 0);
}

/* 0x95ae0, 276 bytes. Set up the scene camera from the pending target record, or a default view. */
void setup_scene_camera_95ae0(void)
{
    ef_addr32 p;

    g_view_distance = 7;
    p = g_follow_target;
    if (p == 0) {
        g_view_distance = 0x14;
        initialize_scene_angle_record(0x0012dbecu);
        g_scene_change_pending = 1;
        g_view_mode = 0x3d;
        return;
    }
    g_scene_follow_angles[0] = 0x2000;
    g_scene_follow_angles[1] = 0;
    g_scene_follow_object = EF_U32(p + 0x30u);
    g_follow_camera_roll = 0;
    g_scene_start_position[0] = EF_U32(p);
    g_scene_intro_timer = 0xc8;
    g_scene_start_position[2] = EF_U32(p + 8u);
    g_scene_start_position[1] = EF_U32(p + 4u);
    g_follow_camera_distance = 0xa00u;
    g_view_snap_frames = 1;
    initialize_scene_angle_record(0x00214378u);
    update_scene_angle_first(0x00214378u, EF_U16(g_follow_target + 0xeu));
    update_scene_angle_second(0x00214378u, EF_U16(g_follow_target + 0xcu));
    update_scene_angle_third(0x00214378u, EF_U16(g_follow_target + 0x10u));
    guest_fn_957c8_w(0x0018abdcu);
    request_scene_refresh();
}

/* 0x9199c, 25 bytes. Object handler installed at 0x158f74: shift the
 * view back by one step in scene 0x36. */
void shift_view_back_9199c(void)
{
    if (g_view_mode == 0x36)
        set_view_shift_dc334(0xffffffffu, 0xffffffffu);
}

/* 0x919b8, 25 bytes. Object handler installed at 0x158f78: shift the
 * view forward by one step in scene 0x36. */
void shift_view_forward_919b8(void)
{
    if (g_view_mode == 0x36)
        set_view_shift_dc334(1, 1);
}

/* 0x9202c, 65 bytes. Recompute the two scene extents. */
void recompute_scene_extents_9202c(void)
{
    transpose_matrix3_d099c(0x0021439cu, 0x0012dbecu);
    EF_U16(0x0012db98u) = (uint16_t)guest_fn_d13ac_w(0x0021439cu);
    EF_U16(0x0012db9au) = (uint16_t)forward_pair_d13dc(0x0021439cu);
    transpose_matrix3_d099c(0x0012dbecu, 0x0021439cu);
}

/* 0x92ffc, 99 bytes. Step byte 0x12dc34 through the list of words at +0x50 of the current record, skipping the player. */
void step_list_92ffc(void)
{
    uint8_t index = g_view_member_index;
    ef_flight_group *record = EF_FLIGHT_GROUP(g_active_group);
    ++index;
    if (index >= record->count)
        index = 0;
    record = EF_FLIGHT_GROUP(g_active_group);
    if (EF_FLIGHT_MEMBER_IS(record, index, g_watched_unit))
        ++index;
    g_view_member_index = index;
}
