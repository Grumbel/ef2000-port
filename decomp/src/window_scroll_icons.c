/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Routines of the window scroll icons that 0xf6e34 and 0xf70a4 define:
 * arrows scroll by a line, the bar by a page, the sliders follow the
 * pointer.  Each receives the icon in EAX; the icon's +0x51 is its window. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/scroll_window.h"

#define ICON_EVENT_FLAGS(icon) EF_U16((icon) + 0x0cu)
#define ICON_WINDOW(icon) EF_U32((icon) + 0x51u)
#define ICON_PRESSED 0x80u
#define ICON_DRAGGED 0x40u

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

static scroll_window *icon_window(ef_addr32 icon)
{
    return ef_guest_memory_ptr(ICON_WINDOW(icon));
}

/* Move back by STEP, stopping at the start. */
static int16_t scroll_back(int16_t position, int16_t step)
{
    int16_t moved = (int16_t)(position - step);
    return moved < 0 ? 0 : moved;
}

/* Move forward by STEP, stopping where the view shows the end of the
 * EXTENT, scaled by the window's view scale. */
static int16_t scroll_forward(const scroll_window *window, int16_t position, int16_t step,
                              uint16_t extent, int16_t visible)
{
    int16_t moved = (int16_t)(position + step);
    double scaled = (double)(int32_t)extent * window->view_scale;
    double visible_value = (double)visible;
    double limit = scaled - visible_value;

    if (!((double)moved < limit))
        moved = (int16_t)truncate_scroll_value(limit);
    return moved;
}

/* 0xf13c8, 40 bytes. Left arrow: scroll back one step. */
void scroll_line_left(ef_addr32 icon)
{
    scroll_window *window = icon_window(icon);
    window->vertical_position = scroll_back(window->vertical_position, window->vertical_line_step);
    redraw_scrolled_window(ICON_WINDOW(icon));
}

/* 0xf13f0, 40 bytes. Bar left of the slider: scroll back one page. */
void scroll_page_left(ef_addr32 icon)
{
    scroll_window *window = icon_window(icon);
    window->vertical_position = scroll_back(window->vertical_position, window->content_height);
    redraw_scrolled_window(ICON_WINDOW(icon));
}

/* 0xf1418, 131 bytes. Right arrow: scroll forward one step. */
void scroll_line_right(ef_addr32 icon)
{
    scroll_window *window = icon_window(icon);
    window->vertical_position = scroll_forward(window, window->vertical_position,
        window->vertical_line_step, window->vertical_extent, window->content_height);
    redraw_scrolled_window(ICON_WINDOW(icon));
}

/* 0xf149c, 131 bytes. Bar right of the slider: scroll forward one page. */
void scroll_page_right(ef_addr32 icon)
{
    scroll_window *window = icon_window(icon);
    window->vertical_position = scroll_forward(window, window->vertical_position,
        window->content_height, window->vertical_extent, window->content_height);
    redraw_scrolled_window(ICON_WINDOW(icon));
}

/* 0xf1520, 40 bytes. Up arrow: scroll back one line. */
void scroll_line_up(ef_addr32 icon)
{
    scroll_window *window = icon_window(icon);
    window->horizontal_position = scroll_back(window->horizontal_position,
        window->horizontal_line_step);
    redraw_scrolled_window(ICON_WINDOW(icon));
}

/* 0xf1548, 40 bytes. Bar above the slider: scroll back one page. */
void scroll_page_up(ef_addr32 icon)
{
    scroll_window *window = icon_window(icon);
    window->horizontal_position = scroll_back(window->horizontal_position, window->content_width);
    redraw_scrolled_window(ICON_WINDOW(icon));
}

/* 0xf1570, 131 bytes. Down arrow: scroll forward one line. */
void scroll_line_down(ef_addr32 icon)
{
    scroll_window *window = icon_window(icon);
    window->horizontal_position = scroll_forward(window, window->horizontal_position,
        window->horizontal_line_step, window->horizontal_extent, window->content_width);
    redraw_scrolled_window(ICON_WINDOW(icon));
}

/* 0xf15f4, 131 bytes. Bar below the slider: scroll forward one page. */
void scroll_page_down(ef_addr32 icon)
{
    scroll_window *window = icon_window(icon);
    window->horizontal_position = scroll_forward(window, window->horizontal_position,
        window->content_width, window->horizontal_extent, window->content_width);
    redraw_scrolled_window(ICON_WINDOW(icon));
}

/* 0xf1678, 173 bytes. Horizontal slider: a press records where the pointer
 * grabbed the thumb, a drag moves the view so the thumb follows it. */
void drag_xscroll_slider(ef_addr32 icon)
{
    scroll_window *window;

    if (ICON_EVENT_FLAGS(icon) & ICON_PRESSED) {
        lay_out_window_components(ICON_WINDOW(icon));
        place_system_icons(ICON_WINDOW(icon));
        window = icon_window(icon);
        g_xscroll_slider_grab = (int16_t)(g_pointer_x - window->vertical_thumb_start);
    }
    if (ICON_EVENT_FLAGS(icon) & ICON_DRAGGED) {
        window = icon_window(icon);
        if (window->y_scale != 0.0) {
            int32_t offset = (int32_t)g_pointer_x - g_xscroll_slider_grab -
                (int32_t)window->vertical_start;
            window->vertical_position =
                (int16_t)truncate_scroll_value((double)offset / window->y_scale);
        }
        limit_window_scroll(ICON_WINDOW(icon));
        redraw_scrolled_window(ICON_WINDOW(icon));
    }
}

/* 0xf1728, 176 bytes. Vertical slider, as 0xf1678. */
void drag_yscroll_slider(ef_addr32 icon)
{
    scroll_window *window;

    if (ICON_EVENT_FLAGS(icon) & ICON_PRESSED) {
        lay_out_window_components(ICON_WINDOW(icon));
        place_system_icons(ICON_WINDOW(icon));
        window = icon_window(icon);
        g_yscroll_slider_grab = (int16_t)(g_pointer_y - window->horizontal_thumb_start);
    }
    if (ICON_EVENT_FLAGS(icon) & ICON_DRAGGED) {
        window = icon_window(icon);
        if (window->x_scale != 0.0) {
            int32_t offset = (int32_t)g_pointer_y - g_yscroll_slider_grab -
                (int32_t)window->horizontal_start;
            window->horizontal_position =
                (int16_t)truncate_scroll_value((double)offset / window->x_scale);
        }
        limit_window_scroll(ICON_WINDOW(icon));
        redraw_scrolled_window(ICON_WINDOW(icon));
    }
}

/* 0xf17d8, 51 bytes. Call 0xa4cb4 on up to five words starting at +0x59. */
void open_icon_windows(ef_addr32 record)
{
    int32_t i = 0;
    while (EF_U16(record + 0x59u) != 0 && i < 5) {
        open_gui_window(EF_U16(record + 0x59u));
        record += 2u;
        ++i;
    }
}

/* 0xf180c, 51 bytes. As 0xf17d8 with words at +0x63 and 0xa4b80. */
void close_icon_windows(ef_addr32 record)
{
    int32_t i = 0;
    while (EF_U16(record + 0x63u) != 0 && i < 5) {
        close_gui_window(EF_U16(record + 0x63u));
        record += 2u;
        ++i;
    }
}
