/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_OPTIONS_PAGE_H
#define EF_STRUCTS_OPTIONS_PAGE_H

#include <stddef.h>

#include "ef_types.h"

/* Widget count value that marks a slider instead of a button group. */
#define EF_OPTIONS_SLIDER 0xff

/* One widget of the in-flight options page (table at 0x1a8250, 16 entries).
 * A button group has COUNT buttons at (x[i], y[i]) with a state each
 * (0 off, 1 selected, 2 unavailable, 3 pressed once); a slider keeps its
 * left end in x[0], its baseline in y[0] and the knob offset in state[0]. */
typedef struct EF_PACKED ef_options_widget {
    int16_t count;
    int16_t x[3];
    int16_t y[3];
    int16_t state[3];
    char name[25];
} ef_options_widget;

EF_STATIC_ASSERT(options_widget_y_offset, offsetof(ef_options_widget, y) == 0x08);
EF_STATIC_ASSERT(options_widget_state_offset, offsetof(ef_options_widget, state) == 0x0e);
EF_STATIC_ASSERT(options_widget_name_offset, offsetof(ef_options_widget, name) == 0x14);
EF_STATIC_ASSERT(options_widget_size, sizeof(ef_options_widget) == 0x2d);

#endif
