/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Moving and saving the position of the view. */

#include "ef_abi.h"
#include "ef_globals.h"

/* 0x316b8, 84 bytes. Run 0x32414 and add the three deltas at 0x19e560 to the position at 0x19e5c1. */
void advance_position_316b8(void)
{
    rotate_vector_by_angles_32414(0x0019e56cu, 0x0019e57eu, 0x0019e5c1u);
    g_camera_view_target[0] = (uint32_t)g_camera_view_target[0] + (uint32_t)g_key_view_focus[0];
    g_camera_view_target[1] = (uint32_t)g_camera_view_target[1] + (uint32_t)g_key_view_focus[1];
    g_camera_view_target[2] = (uint32_t)g_camera_view_target[2] + (uint32_t)g_key_view_focus[2];
}

/* 0x3170c, 103 bytes. Rotate the vector at 0x19e57e by zero angles into 0x19e5c1 and add the offset triple at 0x19e560. */
void place_rotated_vector_3170c(void)
{
    int16_t angles[3] = { 0, 0, 0 };
    rotate_vector_by_angles_32414((uint32_t)(uintptr_t)angles, 0x0019e57eu, 0x0019e5c1u);
    g_camera_view_target[0] = (uint32_t)g_camera_view_target[0] + (uint32_t)g_key_view_focus[0];
    g_camera_view_target[1] = (uint32_t)g_camera_view_target[1] + (uint32_t)g_key_view_focus[1];
    g_camera_view_target[2] = (uint32_t)g_camera_view_target[2] + (uint32_t)g_key_view_focus[2];
}

/* 0x31aec, 84 bytes. Identical to 0x316b8. */
void advance_position_31aec(void)
{
    rotate_vector_by_angles_32414(0x0019e56cu, 0x0019e57eu, 0x0019e5c1u);
    g_camera_view_target[0] = (uint32_t)g_camera_view_target[0] + (uint32_t)g_key_view_focus[0];
    g_camera_view_target[1] = (uint32_t)g_camera_view_target[1] + (uint32_t)g_key_view_focus[1];
    g_camera_view_target[2] = (uint32_t)g_camera_view_target[2] + (uint32_t)g_key_view_focus[2];
}

/* 0x31d10, 108 bytes. Set the yaw of the key view by its mode: modes 4 and 5
 * aim at the angle of the focus (5 at once), mode 3 straight ahead, and mode
 * 0 outside the orbit takes the target yaw at once. */
void update_key_view_yaw(void)
{
    uint8_t mode = g_camera_view_mode;
    if (mode == 5) {
        g_camera_view_angles.target_yaw = (uint16_t)g_key_view_focus_angles[2];
        g_camera_view_angles.yaw = (uint16_t)g_key_view_focus_angles[2];
    }
    if (g_camera_view_mode == 4)
        g_camera_view_angles.target_yaw = (uint16_t)g_key_view_focus_angles[2];
    if (g_camera_view_mode == 3)
        g_camera_view_angles.target_yaw = 0;
    if (g_camera_view_mode == 0 && g_key_view_orbit_mode == 0)
        g_camera_view_angles.yaw = g_camera_view_angles.target_yaw;
}

/* 0x32260, 75 bytes. Save the current position and angles. */
void save_position_32260(void)
{
    g_key_view_eye[0] = (uint32_t)g_camera_view_target[0];
    g_key_view_eye[1] = (uint32_t)g_camera_view_target[1];
    g_key_view_eye[2] = (uint32_t)g_camera_view_target[2];
    g_camera_view_angles.pitch = g_camera_view_angles.target_pitch;
    g_camera_view_angles.roll = g_camera_view_angles.target_roll;
    g_camera_view_angles.yaw = g_camera_view_angles.target_yaw;
    g_key_view_save_requested = 0;
}
