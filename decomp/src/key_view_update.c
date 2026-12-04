/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

static void update_key_view_position(void)
{
    if (g_key_view_position_mode == 5) {
        place_midpoint_camera_31818();
        smooth_camera_view_position_31e2c();
        smooth_camera_view_angles_32068();
        update_angles_31d10();
        return;
    }

    /* Each stage reads the current mode after the preceding helper returns. */
    if (g_key_view_position_mode == 0)
        advance_position_316b8();
    if (g_key_view_position_mode == 1)
        place_rotated_vector_3170c();
    if (g_key_view_position_mode == 4) {
        apply_camera_keys_3287c();
        reposition_camera_31774();
    }
    if (g_key_view_position_mode == 2 || g_key_view_position_mode == 3) {
        apply_camera_keys_3287c();
        if (g_key_view_orbit_mode == 0)
            advance_position_31aec();
        else
            update_camera_position_319ac();
    }
    smooth_camera_view_position_31e2c();
    update_view_angles_31b40();
    update_angles_31d10();
    recompute_bounds_31d7c();
    smooth_camera_view_angles_32068();
    jitter_offset_322ac();
}

static void publish_key_view(void)
{
    int16_t pitch = (int16_t)-g_camera_view_angles.pitch;
    int16_t roll = (int16_t)-g_camera_view_angles.roll;
    int16_t yaw = (int16_t)-g_camera_view_angles.yaw;

    g_scene_query_pair[0] = (uint32_t)(g_key_view_eye[0] >> 8);
    g_scene_gate_limit = g_key_view_eye[1] >> 8;
    g_scene_query_pair[1] = (uint32_t)(g_key_view_eye[2] >> 8);
    g_scene_runtime_triplet[2] = g_key_view_eye[0];
    g_scene_runtime_triplet[1] = g_key_view_eye[1];
    g_scene_runtime_triplet[0] = g_key_view_eye[2];
    g_scene_last_angles[0] = pitch;
    g_scene_last_angles[1] = roll;
    g_scene_last_angles[2] = yaw;
    g_scene_angle_saved_first = (uint16_t)pitch;
    g_scene_angle_saved_second = (uint16_t)roll;
    g_scene_angle_saved_third = (uint16_t)yaw;
    if (g_camera_view_keep_target_yaw == 1)
        request_scene_pair(pitch, yaw);

    set_scene_angles((int16_t)-g_camera_view_angles.pitch,
                     (int16_t)-g_camera_view_angles.roll,
                     (int16_t)-g_camera_view_angles.yaw);
    set_scene_input_triplet((int32_t)((uint32_t)g_key_view_eye[0] << 8),
                            (int32_t)((uint32_t)g_key_view_eye[1] << 8),
                            (int32_t)((uint32_t)g_key_view_eye[2] << 8));
}

static void finish_key_view_step(void)
{
    int32_t eye[3];
    int32_t focus[3];
    int16_t direction[2];
    int16_t deviation;
    unsigned axis;

    for (axis = 0; axis < 3; ++axis) {
        eye[axis] = g_key_view_eye[axis];
        focus[axis] = g_key_view_focus[axis];
    }
    direction_angles_dc91c((ef_addr32)(uintptr_t)direction,
                           (ef_addr32)(uintptr_t)focus,
                           (ef_addr32)(uintptr_t)eye);
    deviation = (int16_t)(direction[1] - g_key_view_focus_angles[1]);
    if (deviation != 0 && deviation > -0x4000 && deviation < 0x4000 &&
        g_key_view_stepped_in_scene_8 != 0) {
        show_menu_value_8018c(0x35, 0);
        g_key_view_stepped_in_scene_8 = 0;
    }
}

/* 0x3122c, 742 bytes. Advance the camera and publish the scene view. */
void update_key_view_3122c(void)
{
    ef_key_view_track *track;

    g_scene_direction_changed = 0;
    latch_vectors_327e0();
    g_key_view_elapsed += g_simulation_tick_step;
    if (g_key_view_preset_cursor != -1)
        advance_key_view_31514();

    update_key_view_position();
    if (g_key_view_save_requested == 1)
        save_position_32260();

    track = ef_guest_memory_ptr((ef_addr32)(uintptr_t)g_key_view_tracks +
        (uint32_t)((int32_t)g_key_view_track_cursor * (int32_t)sizeof(*track)));
    track->coverage_width = g_sam_coverage_width;
    track->coverage_offset = g_key_view_coverage_offset;
    track->camera_range = (uint16_t)g_sam_coverage_range;
    build_mode_label_326d8();
    publish_key_view();

    if (g_scene_control_code == 8)
        finish_key_view_step();
}
