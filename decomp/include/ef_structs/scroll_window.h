/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_SCROLL_WINDOW_H
#define EF_STRUCTS_SCROLL_WINDOW_H

#include <stddef.h>

#include "ef_types.h"

/* GUI window with scroll bars (0xa5764 and the scroll icon routines). */
typedef struct EF_PACKED scroll_window {
    uint8_t reserved[0x3a];
    uint8_t flags_low;
    uint8_t flags_high;
    uint8_t reserved1[9];
    uint16_t height;
    uint16_t width;
    uint8_t reserved2[4];
    double y_scale;
    double x_scale;
    uint16_t left_margin;
    uint16_t right_margin;
    uint16_t top_margin;
    uint16_t bottom_margin;
    uint16_t vertical_extent;
    uint16_t horizontal_extent;
    int16_t vertical_position;
    int16_t horizontal_position;
    int16_t vertical_line_step;
    int16_t horizontal_line_step;
    uint16_t content_top;
    uint16_t content_left;
    int16_t content_height;
    int16_t content_width;
    uint16_t vertical_start;
    uint16_t vertical_thumb_start;
    uint16_t vertical_thumb_end;
    uint16_t horizontal_start;
    uint16_t horizontal_thumb_start;
    uint16_t horizontal_thumb_end;
    uint16_t vertical_thumb_offset;
    uint16_t vertical_thumb_size;
    uint16_t vertical_remaining;
    uint16_t horizontal_thumb_offset;
    uint16_t horizontal_thumb_size;
    uint16_t horizontal_remaining;
    uint8_t reserved4[0xe];
    double view_scale;
} scroll_window;

EF_STATIC_ASSERT(scroll_height_offset, offsetof(scroll_window, height) == 0x45);
EF_STATIC_ASSERT(scroll_y_scale_offset, offsetof(scroll_window, y_scale) == 0x4d);
EF_STATIC_ASSERT(scroll_x_scale_offset, offsetof(scroll_window, x_scale) == 0x55);
EF_STATIC_ASSERT(scroll_y_margin_offset, offsetof(scroll_window, top_margin) == 0x61);
EF_STATIC_ASSERT(scroll_extent_offset, offsetof(scroll_window, vertical_extent) == 0x65);
EF_STATIC_ASSERT(scroll_position_offset, offsetof(scroll_window, vertical_position) == 0x69);
EF_STATIC_ASSERT(scroll_line_step_offset, offsetof(scroll_window, vertical_line_step) == 0x6d);
EF_STATIC_ASSERT(scroll_content_top_offset, offsetof(scroll_window, content_top) == 0x71);
EF_STATIC_ASSERT(scroll_content_height_offset, offsetof(scroll_window, content_height) == 0x75);
EF_STATIC_ASSERT(scroll_vertical_start_offset, offsetof(scroll_window, vertical_start) == 0x79);
EF_STATIC_ASSERT(scroll_horizontal_start_offset, offsetof(scroll_window, horizontal_start) == 0x7f);
EF_STATIC_ASSERT(scroll_thumb_offset, offsetof(scroll_window, vertical_thumb_offset) == 0x85);
EF_STATIC_ASSERT(scroll_remaining_offset, offsetof(scroll_window, horizontal_remaining) == 0x8f);
EF_STATIC_ASSERT(scroll_scale_offset, offsetof(scroll_window, view_scale) == 0x9f);

#endif
