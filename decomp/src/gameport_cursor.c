/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"

#ifdef __WATCOMC__
static int32_t truncate_cursor_motion(double value);
#pragma aux truncate_cursor_motion = \
    "call truncate_9d72c" "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [eax] modify exact [eax]
#else
static int32_t truncate_cursor_motion(double value)
{
    return (int32_t)truncate_9d72c(value);
}
#endif

static int32_t gameport_cursor_motion(uint32_t average, int16_t center, int16_t span)
{
    int32_t offset = (int32_t)(average - (uint32_t)(int32_t)center);
    /* The original stores the quotient as a single before shaping it. */
    volatile float rounded = (float)((double)offset / span);
    double position = rounded;
    double magnitude;

    if (position < -1.0)
        position = -1.0;
    if (position > 1.0)
        position = 1.0;
    magnitude = position < 0.0 ? -position : position;
    return truncate_cursor_motion(position * magnitude * g_ui_status_scalar);
}

static int32_t limit_cursor_motion(int32_t motion)
{
    if (motion < -512)
        return -512;
    if (motion > 512)
        return 512;
    return motion;
}

/* 0xd6960, 541 bytes. Translate calibrated gameport axes to GUI cursor motion. */
void poll_gameport_cursor_d6960(void)
{
    if (g_gameport_cursor_calibration.x_span == 0 ||
        g_gameport_cursor_calibration.y_span == 0)
        return;

    if ((uint16_t)poll_gameport_d66c2() != 0) {
        g_mouse_motion_x = gameport_cursor_motion(g_gameport_axes[0].average,
                                                  g_gameport_cursor_calibration.x_center,
                                                  g_gameport_cursor_calibration.x_span);
        g_mouse_motion_y = gameport_cursor_motion(g_gameport_axes[1].average,
                                                  g_gameport_cursor_calibration.y_center,
                                                  g_gameport_cursor_calibration.y_span);
    }
    g_mouse_motion_x = limit_cursor_motion(g_mouse_motion_x);
    g_mouse_motion_y = limit_cursor_motion(g_mouse_motion_y);
    g_gameport_cursor_primary_button = g_mouse_button_down;
    g_gameport_cursor_secondary_button = g_gameport_extra_buttons[0];
}
