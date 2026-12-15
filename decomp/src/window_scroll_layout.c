/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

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
    uint8_t reserved3[4];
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
EF_STATIC_ASSERT(scroll_y_margin_offset, offsetof(scroll_window, top_margin) == 0x61);
EF_STATIC_ASSERT(scroll_content_top_offset, offsetof(scroll_window, content_top) == 0x71);
EF_STATIC_ASSERT(scroll_vertical_start_offset, offsetof(scroll_window, vertical_start) == 0x79);
EF_STATIC_ASSERT(scroll_thumb_offset, offsetof(scroll_window, vertical_thumb_offset) == 0x85);
EF_STATIC_ASSERT(scroll_remaining_offset, offsetof(scroll_window, horizontal_remaining) == 0x8f);
EF_STATIC_ASSERT(scroll_scale_offset, offsetof(scroll_window, view_scale) == 0x9f);

#ifdef __WATCOMC__
extern const char g_window_layout_type_error[];

/* A returning error hook supplies the window in EDX. */
static scroll_window *report_window_layout_error(const char *message, scroll_window *window);
#pragma aux report_window_layout_error = \
    "push eax" "call dword ptr g_gui_error_hook" "add esp,4" \
    parm [eax] [edx] value [edx] modify exact [eax ecx edx]

static uint16_t truncate_scroll_word(double value);
#pragma aux truncate_scroll_word = \
    "call truncate_9d72c" "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [ax] modify exact [eax]

#else
/* The diagnostic at 0x18d008; a returning hook leaves the window in EDX. */
#define g_window_layout_type_error 0x0018d008u
static scroll_window *report_window_layout_error(ef_addr32 message, scroll_window *window)
{
    guest_callptr1_x(EF_U32(0x00132a74u), message);
    return window;
}

/* 0x9d72c selects truncation before the fistp. */
static uint16_t truncate_scroll_word(double value)
{
    return (uint16_t)(int32_t)value;
}
#endif

static double scrollbar_scale(uint16_t range, uint16_t extent, const double *view_scale)
{
    if (extent == 0)
        return 0.0;
    return (double)(int32_t)range / ((double)(int32_t)extent * *view_scale);
}

/* 0xa5764. Lay out the content rectangle and the two scrollbar thumbs. */
void layout_window_scrollbars_a5764(ef_addr32 address)
{
    scroll_window *window = ef_guest_memory_ptr(address);
    uint16_t range;
    volatile double scale;

    if ((window->flags_high & 8u) == 0)
        window = report_window_layout_error(g_window_layout_type_error, window);

    window->content_top = window->top_margin;
    window->content_left = window->left_margin;
    window->content_height = (int16_t)(window->height - window->top_margin - window->bottom_margin);
    window->content_width = (int16_t)(window->width - window->left_margin - window->right_margin);

    range = (uint16_t)(window->content_height - 30 - ((window->flags_high & 1u) ? 14 : 0));
    scale = scrollbar_scale(range, window->vertical_extent, &window->view_scale);
    window->y_scale = scale;
    window->vertical_start = (uint16_t)(window->content_top + 15);
    window->vertical_thumb_offset = truncate_scroll_word(window->vertical_position * scale);
    window->vertical_thumb_start = (uint16_t)(window->vertical_start + window->vertical_thumb_offset);
    window->vertical_thumb_size = truncate_scroll_word(window->content_height * scale);
    window->vertical_thumb_end = (uint16_t)(window->vertical_thumb_start + window->vertical_thumb_size);
    window->vertical_remaining = (uint16_t)(range + window->vertical_start - window->vertical_thumb_end);

    range = (uint16_t)(window->content_width - 30 -
        (((window->flags_high & 1u) || (window->flags_low & 8u)) ? 15 : 0));
    scale = scrollbar_scale(range, window->horizontal_extent, &window->view_scale);
    window->x_scale = scale;
    window->horizontal_start = (uint16_t)(window->content_left + 15);
    window->horizontal_thumb_offset = truncate_scroll_word(window->horizontal_position * scale);
    window->horizontal_thumb_start = (uint16_t)(window->horizontal_start + window->horizontal_thumb_offset);
    window->horizontal_thumb_size = truncate_scroll_word(window->content_width * scale);
    window->horizontal_thumb_end = (uint16_t)(window->horizontal_thumb_start + window->horizontal_thumb_size);
    window->horizontal_remaining = (uint16_t)(range + window->horizontal_start - window->horizontal_thumb_end);
}
