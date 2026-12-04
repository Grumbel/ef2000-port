/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_GAMEPORT_H
#define EF_STRUCTS_GAMEPORT_H

#include "ef_types.h"

typedef struct ef_gameport_axis {
    uint32_t average;
    uint32_t samples[4];
    uint32_t reserved;
} ef_gameport_axis;

EF_STATIC_ASSERT(gameport_axis_average_off, offsetof(ef_gameport_axis, average) == 0);
EF_STATIC_ASSERT(gameport_axis_samples_off, offsetof(ef_gameport_axis, samples) == 4);
EF_STATIC_ASSERT(gameport_axis_size, sizeof(ef_gameport_axis) == 0x18);

/* The Y calibration words precede the corresponding X words. */
typedef struct ef_gameport_cursor_calibration {
    int16_t y_span;
    uint16_t reserved;
    int16_t y_center;
    int16_t x_center;
    int16_t x_span;
} ef_gameport_cursor_calibration;

EF_STATIC_ASSERT(gameport_cursor_y_span_off, offsetof(ef_gameport_cursor_calibration, y_span) == 0);
EF_STATIC_ASSERT(gameport_cursor_y_center_off, offsetof(ef_gameport_cursor_calibration, y_center) == 4);
EF_STATIC_ASSERT(gameport_cursor_x_center_off, offsetof(ef_gameport_cursor_calibration, x_center) == 6);
EF_STATIC_ASSERT(gameport_cursor_x_span_off, offsetof(ef_gameport_cursor_calibration, x_span) == 8);

#endif
