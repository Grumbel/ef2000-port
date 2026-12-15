/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"

#ifdef __WATCOMC__
static int32_t truncate_view_position(double value);
#pragma aux truncate_view_position = \
    "call truncate_9d72c" "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [eax] modify exact [eax]
#else
/* fistp of the value truncated by 0x9d72c. */
static int32_t truncate_view_position(double value)
{
    return (int32_t)(int32_t)truncate_9d72c(value);
}
#endif

static int32_t position_difference(int32_t first, int32_t second)
{
    return (int32_t)((uint32_t)first - (uint32_t)second);
}

/* 0x31e2c, 570 bytes. Follow target displacement and blend the eye toward it. */
void smooth_camera_view_position_31e2c(void)
{
    ef_camera_view_smoothing *state = &g_camera_view_smoothing;
    unsigned axis;

    if (g_camera_view_keep_target_yaw == 1) {
        double tick_response = (double)g_simulation_tick_step * g_camera_view_tick_weight;
        double previous_response = (double)state->response * g_camera_view_response_weight;
        state->response = (float)((tick_response + previous_response) *
                                  g_camera_view_response_scale);
    } else {
        for (axis = 0; axis < 3; ++axis)
            state->target_displacement[axis] = 0;
        state->response = 1.0f;
    }

    if (g_camera_view_position_percent == 100) {
        for (axis = 0; axis < 3; ++axis)
            g_key_view_eye[axis] = g_camera_view_target[axis];
    } else {
        if (state->previous_track == g_key_view_track_cursor &&
            g_camera_view_previous_subject == g_camera_view_subject) {
            for (axis = 0; axis < 3; ++axis)
                state->target_displacement[axis] =
                    position_difference(state->previous_target[axis],
                                        g_camera_view_target[axis]);
        }
        if (g_camera_view_position_percent != 0) {
            for (axis = 0; axis < 3; ++axis) {
                int32_t eye = position_difference(g_key_view_eye[axis],
                                                  state->target_displacement[axis]);
                int32_t distance = position_difference(eye, g_camera_view_target[axis]);
                double correction = (double)distance * state->response;
                correction *= g_camera_view_position_percent;
                correction *= g_camera_view_position_scale;
                g_key_view_eye[axis] = truncate_view_position((double)eye - correction);
            }
        }
        state->previous_track = g_camera_view_keep_target_yaw ? g_key_view_track_cursor : 0;
        g_camera_view_previous_subject = g_camera_view_subject;
        for (axis = 0; axis < 3; ++axis)
            state->previous_target[axis] = g_camera_view_target[axis];
    }
    if (g_camera_view_keep_target_yaw == 1)
        update_distance_minima_3237c();
}
