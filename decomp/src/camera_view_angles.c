/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"

#ifdef __WATCOMC__
static uint16_t truncate_view_angle(double value);
#pragma aux truncate_view_angle = \
    "call truncate_9d72c" "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [ax] modify exact [eax]
#else
/* fistp of the value truncated by 0x9d72c. */
static uint16_t truncate_view_angle(double value)
{
    return (uint16_t)(int32_t)truncate_9d72c(value);
}
#endif

static int32_t view_angle_delta(uint16_t target, uint16_t current)
{
    int32_t delta = (int32_t)target - current;

    if (delta > 32768)
        delta -= 65536;
    if (delta < -32768)
        delta += 65536;
    return delta;
}

/* 0x32068, 502 bytes. Advance the displayed view toward the target angles. */
void smooth_camera_view_angles_32068(void)
{
    ef_camera_view_angles *view = &g_camera_view_angles;
    int32_t pitch_delta;
    int32_t roll_delta;
    int32_t yaw_delta;
    double blend;

    if (g_camera_view_blend_percent == 100) {
        view->pitch = view->target_pitch;
        view->roll = view->target_roll;
        view->yaw = view->target_yaw;
        return;
    }

    pitch_delta = view_angle_delta(view->target_pitch, view->pitch);
    roll_delta = view_angle_delta(view->target_roll, view->roll);
    if (!g_camera_view_keep_target_yaw) {
        uint16_t correction = (uint16_t)(-roll_delta / 4);
        view->target_yaw = correction > 0xfd50u ? 0 : correction;
    }
    if (g_camera_view_mode == 2) {
        int32_t correction = -4 * roll_delta;
        if (correction > 0x3500)
            correction = 0x3500;
        if (correction < -0x3500)
            correction = -0x3500;
        view->target_yaw = (uint16_t)correction;
    }
    yaw_delta = view_angle_delta(view->target_yaw, view->yaw);

    blend = (double)g_camera_view_blend_percent * g_camera_view_percent_scale;
    view->pitch = truncate_view_angle(view->pitch + pitch_delta * blend);
    view->roll = truncate_view_angle(view->roll + roll_delta * blend);
    view->yaw = truncate_view_angle(view->yaw + yaw_delta * blend);
}
