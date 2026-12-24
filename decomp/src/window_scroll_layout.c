/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#ifdef __WATCOMC__
extern const char g_window_layout_type_error[];

/* A returning error hook supplies the window in EDX. */
static ef_gui_window *report_window_layout_error(const char *message, ef_gui_window *window);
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
static ef_gui_window *report_window_layout_error(ef_addr32 message, ef_gui_window *window)
{
    guest_callptr1_x(g_gui_error_hook, message);
    return window;
}

/* 0x9d72c selects truncation before the fistp. */
static uint16_t truncate_scroll_word(double value)
{
    return (uint16_t)(int32_t)value;
}
#endif

static double scrollbar_scale(uint16_t range, uint16_t extent, const double *scale)
{
    if (extent == 0)
        return 0.0;
    return (double)(int32_t)range / ((double)(int32_t)extent * *scale);
}

/* 0xa5764. Lay out the content rectangle and the sliders of the two scroll bars. */
void lay_out_window_components(ef_addr32 address)
{
    ef_gui_window *window = ef_guest_memory_ptr(address);
    uint16_t range;
    volatile double scale;

    if ((window->state & EF_WINDOW_DEFINED) == 0)
        window = report_window_layout_error(g_window_layout_type_error, window);

    window->view_x = window->margin_left;
    window->view_y = window->margin_top;
    window->view_width = (int16_t)(window->width - window->margin_left - window->margin_right);
    window->view_height = (int16_t)(window->height - window->margin_top - window->margin_bottom);

    range = (uint16_t)(window->view_width - 30 - ((window->state & EF_WINDOW_RESIZE) ? 14 : 0));
    scale = scrollbar_scale(range, window->work_width, &window->scale);
    window->xscroll_scale = scale;
    window->xscroll_ends.start = (uint16_t)(window->view_x + 15);
    window->xscroll_sizes.before = truncate_scroll_word(window->scroll_x * scale);
    window->xscroll_ends.slider_start = (uint16_t)(window->xscroll_ends.start + window->xscroll_sizes.before);
    window->xscroll_sizes.slider = truncate_scroll_word(window->view_width * scale);
    window->xscroll_ends.slider_end = (uint16_t)(window->xscroll_ends.slider_start + window->xscroll_sizes.slider);
    window->xscroll_sizes.after = (uint16_t)(range + window->xscroll_ends.start - window->xscroll_ends.slider_end);

    range = (uint16_t)(window->view_height - 30 -
        (((window->state & EF_WINDOW_RESIZE) || (window->parts & EF_WINDOW_XSCROLL)) ? 15 : 0));
    scale = scrollbar_scale(range, window->work_height, &window->scale);
    window->yscroll_scale = scale;
    window->yscroll_ends.start = (uint16_t)(window->view_y + 15);
    window->yscroll_sizes.before = truncate_scroll_word(window->scroll_y * scale);
    window->yscroll_ends.slider_start = (uint16_t)(window->yscroll_ends.start + window->yscroll_sizes.before);
    window->yscroll_sizes.slider = truncate_scroll_word(window->view_height * scale);
    window->yscroll_ends.slider_end = (uint16_t)(window->yscroll_ends.slider_start + window->yscroll_sizes.slider);
    window->yscroll_sizes.after = (uint16_t)(range + window->yscroll_ends.start - window->yscroll_ends.slider_end);
}
