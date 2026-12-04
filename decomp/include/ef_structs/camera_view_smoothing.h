/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_CAMERA_VIEW_SMOOTHING_H
#define EF_STRUCTS_CAMERA_VIEW_SMOOTHING_H

#include "ef_types.h"

typedef struct EF_PACKED ef_camera_view_smoothing {
    int32_t previous_target[3];
    int32_t target_displacement[3];
    int16_t previous_track;
    uint16_t reserved;
    float response;
} ef_camera_view_smoothing;

EF_STATIC_ASSERT(camera_view_previous_target_off, offsetof(ef_camera_view_smoothing, previous_target) == 0x00);
EF_STATIC_ASSERT(camera_view_displacement_off, offsetof(ef_camera_view_smoothing, target_displacement) == 0x0c);
EF_STATIC_ASSERT(camera_view_previous_track_off, offsetof(ef_camera_view_smoothing, previous_track) == 0x18);
EF_STATIC_ASSERT(camera_view_response_off, offsetof(ef_camera_view_smoothing, response) == 0x1c);

#endif
