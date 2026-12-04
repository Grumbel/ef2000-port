/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_CAMERA_VIEW_ANGLES_H
#define EF_STRUCTS_CAMERA_VIEW_ANGLES_H

#include "ef_types.h"

typedef struct EF_PACKED ef_camera_view_angles {
    uint16_t pitch;
    uint16_t roll;
    uint16_t yaw;
    uint16_t target_pitch;
    uint16_t target_roll;
    uint16_t target_yaw;
} ef_camera_view_angles;

EF_STATIC_ASSERT(camera_view_pitch_off, offsetof(ef_camera_view_angles, pitch) == 0);
EF_STATIC_ASSERT(camera_view_roll_off, offsetof(ef_camera_view_angles, roll) == 2);
EF_STATIC_ASSERT(camera_view_yaw_off, offsetof(ef_camera_view_angles, yaw) == 4);
EF_STATIC_ASSERT(camera_view_target_pitch_off, offsetof(ef_camera_view_angles, target_pitch) == 6);
EF_STATIC_ASSERT(camera_view_target_roll_off, offsetof(ef_camera_view_angles, target_roll) == 8);
EF_STATIC_ASSERT(camera_view_target_yaw_off, offsetof(ef_camera_view_angles, target_yaw) == 10);
EF_STATIC_ASSERT(camera_view_angles_size, sizeof(ef_camera_view_angles) == 12);

#endif
