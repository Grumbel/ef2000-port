/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Routines of the window scroll icons that 0xf6e34 and 0xf70a4 define:
 * arrows scroll by a line, the bar by a page, the sliders follow the
 * pointer.  Each receives the icon in EAX; . */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"


#ifdef __WATCOMC__
/* 0x9d72c selects truncation for the fistp. */
static int32_t truncate_scroll_value(double value);
#pragma aux truncate_scroll_value = \
    "call truncate_9d72c" "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [eax] modify exact [eax]
#else
static int32_t truncate_scroll_value(double value)
{
    return (int32_t)value;
}
#endif

static ef_gui_window *icon_window(ef_addr32 icon)
{
    return ef_guest_memory_ptr(EF_ICON(icon)->window);
}

/* Move back by STEP, stopping at the start. */
static int16_t scroll_back(int16_t position, int16_t step)
{
    int16_t moved = (int16_t)(position - step);
    return moved < 0 ? 0 : moved;
}

/* Move forward by STEP, stopping where the view shows the end of the
 * EXTENT, scaled by the window's view scale. */
static int16_t scroll_forward(const ef_gui_window *window, int16_t position, int16_t step,
                              uint16_t extent, int16_t visible)
{
    int16_t moved = (int16_t)(position + step);
    double scaled = (double)(int32_t)extent * window->scale;
    double visible_value = (double)visible;
    double limit = scaled - visible_value;

    if (!((double)moved < limit))
        moved = (int16_t)truncate_scroll_value(limit);
    return moved;
}

/* 0xf13c8, 40 bytes. Left arrow: scroll back one step. */
void scroll_line_left(ef_addr32 icon)
{
    ef_gui_window *window = icon_window(icon);
    window->scroll_x = scroll_back(window->scroll_x, window->scroll_step_x);
    redraw_scrolled_window(EF_ICON(icon)->window);
}

/* 0xf13f0, 40 bytes. Bar left of the slider: scroll back one page. */
void scroll_page_left(ef_addr32 icon)
{
    ef_gui_window *window = icon_window(icon);
    window->scroll_x = scroll_back(window->scroll_x, window->view_width);
    redraw_scrolled_window(EF_ICON(icon)->window);
}

/* 0xf1418, 131 bytes. Right arrow: scroll forward one step. */
void scroll_line_right(ef_addr32 icon)
{
    ef_gui_window *window = icon_window(icon);
    window->scroll_x = scroll_forward(window, window->scroll_x,
        window->scroll_step_x, window->work_width, window->view_width);
    redraw_scrolled_window(EF_ICON(icon)->window);
}

/* 0xf149c, 131 bytes. Bar right of the slider: scroll forward one page. */
void scroll_page_right(ef_addr32 icon)
{
    ef_gui_window *window = icon_window(icon);
    window->scroll_x = scroll_forward(window, window->scroll_x,
        window->view_width, window->work_width, window->view_width);
    redraw_scrolled_window(EF_ICON(icon)->window);
}

/* 0xf1520, 40 bytes. Up arrow: scroll back one line. */
void scroll_line_up(ef_addr32 icon)
{
    ef_gui_window *window = icon_window(icon);
    window->scroll_y = scroll_back(window->scroll_y,
        window->scroll_step_y);
    redraw_scrolled_window(EF_ICON(icon)->window);
}

/* 0xf1548, 40 bytes. Bar above the slider: scroll back one page. */
void scroll_page_up(ef_addr32 icon)
{
    ef_gui_window *window = icon_window(icon);
    window->scroll_y = scroll_back(window->scroll_y, window->view_height);
    redraw_scrolled_window(EF_ICON(icon)->window);
}

/* 0xf1570, 131 bytes. Down arrow: scroll forward one line. */
void scroll_line_down(ef_addr32 icon)
{
    ef_gui_window *window = icon_window(icon);
    window->scroll_y = scroll_forward(window, window->scroll_y,
        window->scroll_step_y, window->work_height, window->view_height);
    redraw_scrolled_window(EF_ICON(icon)->window);
}

/* 0xf15f4, 131 bytes. Bar below the slider: scroll forward one page. */
void scroll_page_down(ef_addr32 icon)
{
    ef_gui_window *window = icon_window(icon);
    window->scroll_y = scroll_forward(window, window->scroll_y,
        window->view_height, window->work_height, window->view_height);
    redraw_scrolled_window(EF_ICON(icon)->window);
}

/* 0xf1678, 173 bytes. Horizontal slider: the start of a drag records where the pointer
 * grabbed the thumb, a drag moves the view so the thumb follows it. */
void drag_xscroll_slider(ef_addr32 icon)
{
    ef_gui_window *window;

    if (EF_ICON(icon)->call_events & EF_GUI_DRAG_ON) {
        lay_out_window_components(EF_ICON(icon)->window);
        place_system_icons(EF_ICON(icon)->window);
        window = icon_window(icon);
        g_xscroll_slider_grab = (int16_t)(g_pointer_x - window->xscroll_ends.slider_start);
    }
    if (EF_ICON(icon)->call_events & EF_GUI_DRAG) {
        window = icon_window(icon);
        if (window->xscroll_scale != 0.0) {
            int32_t offset = (int32_t)g_pointer_x - g_xscroll_slider_grab -
                (int32_t)window->xscroll_ends.start;
            window->scroll_x =
                (int16_t)truncate_scroll_value((double)offset / window->xscroll_scale);
        }
        limit_window_scroll(EF_ICON(icon)->window);
        redraw_scrolled_window(EF_ICON(icon)->window);
    }
}

/* 0xf1728, 176 bytes. Vertical slider, as 0xf1678. */
void drag_yscroll_slider(ef_addr32 icon)
{
    ef_gui_window *window;

    if (EF_ICON(icon)->call_events & EF_GUI_DRAG_ON) {
        lay_out_window_components(EF_ICON(icon)->window);
        place_system_icons(EF_ICON(icon)->window);
        window = icon_window(icon);
        g_yscroll_slider_grab = (int16_t)(g_pointer_y - window->yscroll_ends.slider_start);
    }
    if (EF_ICON(icon)->call_events & EF_GUI_DRAG) {
        window = icon_window(icon);
        if (window->yscroll_scale != 0.0) {
            int32_t offset = (int32_t)g_pointer_y - g_yscroll_slider_grab -
                (int32_t)window->yscroll_ends.start;
            window->scroll_y =
                (int16_t)truncate_scroll_value((double)offset / window->yscroll_scale);
        }
        limit_window_scroll(EF_ICON(icon)->window);
        redraw_scrolled_window(EF_ICON(icon)->window);
    }
}

/* 0xf17d8, 51 bytes. Open the windows that an icon names ("OpenWindow"). */
void open_icon_windows(ef_addr32 icon)
{
    int32_t i = 0;
    while (EF_ICON(icon)->open_windows[i] != 0 && i < 5) {
        open_gui_window(EF_ICON(icon)->open_windows[i]);
        ++i;
    }
}

/* 0xf180c, 51 bytes. Close the windows that an icon names ("CloseWindow"). */
void close_icon_windows(ef_addr32 icon)
{
    int32_t i = 0;
    while (EF_ICON(icon)->close_windows[i] != 0 && i < 5) {
        close_gui_window(EF_ICON(icon)->close_windows[i]);
        ++i;
    }
}
