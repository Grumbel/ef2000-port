/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0xa6438, 616 bytes. EAX parent, EDX child; all non-EAX GPRs
 * preserved, plain RET. Sole caller a66bc retains ECX parent/EBX child.
 * The CS override only selects a constant jump table in the original. */
void place_system_icon(ef_addr32 parent, ef_addr32 icon)
{
    uint32_t kind = EF_ICON(icon)->kind & 31u;
    uint32_t value, inset, offset;
    ef_addr32 owner;

    switch (kind) {
    case 1:
        EF_ICON(icon)->width = 14;
        EF_ICON(icon)->height = 14;
        /* Fall through: retain the loads before writing icon Y. */
    case 2:
    case 3:
        value = (uint16_t)EF_WINDOW(parent)->width;
        value -= EF_ICON(icon)->width;
        EF_ICON(icon)->y = 3;
        EF_ICON(icon)->x = (uint16_t)(value - (kind == 1u ? 3u : kind == 2u ? 17u : 32u));
        break;
    case 4:
    case 5:
    case 6:
    case 13:
    case 14:
    case 15:
        value = (uint16_t)EF_WINDOW(parent)->view_x + (uint16_t)EF_WINDOW(parent)->view_width - 15u;
        EF_ICON(icon)->x = (uint16_t)value;
        if (kind == 4u) {
            value = (uint16_t)EF_WINDOW(parent)->view_y + (uint16_t)EF_WINDOW(parent)->view_height - 15u;
            EF_ICON(icon)->y = (uint16_t)value;
        } else if (kind == 5u) {
            value = (uint16_t)EF_WINDOW(parent)->view_y;
            EF_ICON(icon)->y = (uint16_t)value;
        } else if (kind == 6u) {
            inset = 0;
            if ((EF_WINDOW(parent)->state & EF_WINDOW_RESIZE) != 0u ||
                (EF_WINDOW(parent)->parts & EF_WINDOW_XSCROLL) != 0u)
                inset = 15;
            /* Original dword reads include both coordinates. */
            value = (uint16_t)EF_WINDOW(parent)->view_y;
            value += (uint16_t)EF_WINDOW(parent)->view_height;
            EF_ICON(icon)->y = (uint16_t)(value - 15u - inset);
        } else {
            offset = (kind - 13u) * 2u;
            value = EF_U16(parent + offsetof(ef_gui_window, yscroll_ends) + offset);
            EF_ICON(icon)->width = 15;
            EF_ICON(icon)->y = (uint16_t)value;
            value = EF_U16(parent + offsetof(ef_gui_window, yscroll_sizes) + offset);
            EF_ICON(icon)->height = (uint16_t)value;
        }
        break;
    case 7:
        value = (uint16_t)EF_WINDOW(parent)->view_x;
        EF_ICON(icon)->x = (uint16_t)value;
        value = (uint16_t)EF_WINDOW(parent)->view_y + (uint16_t)EF_WINDOW(parent)->view_height - 15u;
        EF_ICON(icon)->y = (uint16_t)value;
        break;
    case 8:
        value = (uint16_t)EF_WINDOW(parent)->view_x;
        value += (uint16_t)EF_WINDOW(parent)->view_width;
        inset = (EF_WINDOW(parent)->state & EF_WINDOW_RESIZE) != 0u ? 15u : 0u;
        EF_ICON(icon)->x = (uint16_t)(value - 15u - inset);
        value = (uint16_t)EF_WINDOW(parent)->view_y + (uint16_t)EF_WINDOW(parent)->view_height - 15u;
        EF_ICON(icon)->y = (uint16_t)value;
        break;
    case 9:
        owner = g_gui_windows[EF_ICON(icon)->window_number];
        value = (uint16_t)EF_WINDOW(owner)->width;
        EF_WINDOW(owner)->title_width = (uint16_t)value;
        EF_ICON(icon)->x = 3;
        EF_ICON(icon)->y = 1;
        EF_ICON(icon)->height = 18;
        break;
    case 10:
    case 11:
    case 12:
        offset = (kind - 10u) * 2u;
        value = EF_U16(parent + offsetof(ef_gui_window, xscroll_ends) + offset);
        EF_ICON(icon)->x = (uint16_t)value;
        value = (uint16_t)EF_WINDOW(parent)->view_y + (uint16_t)EF_WINDOW(parent)->view_height - 15u;
        EF_ICON(icon)->y = (uint16_t)value;
        value = EF_U16(parent + offsetof(ef_gui_window, xscroll_sizes) + offset);
        EF_ICON(icon)->height = 15;
        EF_ICON(icon)->width = (uint16_t)value;
        break;
    }
}

/* 0xa66cc, 316 bytes. Recompute the left/right and top/bottom padding of a layout box. */
void align_icon_text(ef_addr32 icon, uint8_t grow)
{
    uint16_t x;
    uint16_t y;
    uint16_t maxx;
    uint16_t maxy;
    uint8_t mode;

    if (icon == 0 || EF_ICON(icon)->text == 0)
        return;
    guest_fn_a63c0_x(icon);
    if ((EF_ICON(icon)->flags & 4u) != 0 && (EF_ICON(icon)->flags & 8u) == 0)
        EF_ICON(icon)->text_width = (uint16_t)(EF_ICON(icon)->text_width + 0x10);
    if (grow != 0 && EF_ICON_KIND(icon) == 0) {
        if (EF_ICON(icon)->text_width > EF_ICON(icon)->width)
            EF_ICON(icon)->width = EF_ICON(icon)->text_width;
        if (EF_ICON(icon)->text_height > EF_ICON(icon)->height)
            EF_ICON(icon)->height = EF_ICON(icon)->text_height;
    }
    x = EF_ICON(icon)->text_width;
    maxx = EF_ICON(icon)->width;
    if (x > maxx) {
        if ((int32_t)x - 8 < (int32_t)maxx)
            EF_ICON(icon)->text_x = (uint16_t)(maxx - x + 8);
        else
            EF_ICON(icon)->text_x = 0;
    } else {
        mode = (uint8_t)(EF_ICON(icon)->align & 3u);
        if (mode == 0)
            EF_ICON(icon)->text_x = (uint16_t)((int32_t)(maxx - x) >> 1);
        else if (mode == 1)
            EF_ICON(icon)->text_x = 0;
        else if (mode == 2)
            EF_ICON(icon)->text_x = (uint16_t)(maxx - x);
    }
    y = EF_ICON(icon)->text_height;
    maxy = EF_ICON(icon)->height;
    if (y > maxy) {
        EF_ICON(icon)->text_y = 0;
        return;
    }
    mode = (uint8_t)((EF_ICON(icon)->align >> 2) & 3u);
    if (mode == 0)
        EF_ICON(icon)->text_y = (uint16_t)(((int32_t)(maxy - y) >> 1) + (EF_ICON_KIND(icon) == EF_ICON_TITLE ? 1 : 0) + 1);
    else if (mode == 1)
        EF_ICON(icon)->text_y = 0;
    else if (mode == 2)
        EF_ICON(icon)->text_y = (uint16_t)(maxy - y);
}

/* 0xa69d0, 145 bytes. Clamp a layout box's origin and size inside the limits of its container. */
void clamp_icon_to_window(ef_addr32 window, ef_addr32 icon)
{
    uint32_t limit_x;
    uint32_t limit_y;

    if (EF_ICON_KIND(icon) != 0)
        return;
    if (EF_ICON(icon)->x < 0)
        EF_ICON(icon)->x = 0;
    if (EF_ICON(icon)->y < 0)
        EF_ICON(icon)->y = 0;
    if (EF_ICON(icon)->width > EF_WINDOW(window)->work_width)
        EF_ICON(icon)->width = EF_WINDOW(window)->work_width;
    if (EF_ICON(icon)->height > EF_WINDOW(window)->work_height)
        EF_ICON(icon)->height = EF_WINDOW(window)->work_height;
    limit_x = EF_WINDOW(window)->work_width;
    if ((int32_t)EF_ICON(icon)->x + (int32_t)EF_ICON(icon)->width >= (int32_t)limit_x)
        EF_ICON(icon)->x = (uint16_t)(limit_x - EF_ICON(icon)->width);
    limit_y = EF_WINDOW(window)->work_height;
    if (EF_ICON(icon)->y + (int32_t)EF_ICON(icon)->height >= (int32_t)limit_y)
        EF_ICON(icon)->y = (uint16_t)(limit_y - EF_ICON(icon)->height);
}

/* 0xa7204, 90 bytes. Walk a chain of children and tidy each one that is not a basic kind. */
void redraw_updated_window_icons(ef_addr32 object)
{
    ef_addr32 icon = EF_WINDOW(object)->icons;

    while (icon != 0) {
        uint8_t kind = (uint8_t)EF_ICON_KIND(icon);
        int skip = kind == 9 || kind == 1 || kind == 2 || kind == 3;

        if (!skip && (kind == 0x0b || kind == 0x0e) &&
            EF_U16(EF_ICON(icon)->window + 0xdau) == 0)
            skip = 1;
        if (!skip)
            draw_gui_icon(icon);
        if (EF_ICON(icon)->next == 0)
            EF_U16(EF_ICON(icon)->window + 0xdau) = 0;
        icon = EF_ICON(icon)->next;
    }
}

/* 0xa63c0, 60 bytes. Set the title's size: its text width plus 8, and the
 * height the font table gives for its font. */
void measure_icon_text(ef_addr32 icon)
{
    uint8_t nibble = (uint8_t)(EF_ICON(icon)->task_font >> 4);

    EF_ICON(icon)->text_width = (uint16_t)(text_width_e284c(EF_ICON(icon)->text, nibble) + 8u);
    EF_ICON(icon)->text_height = (uint16_t)read_table_e192c((uint8_t)(EF_ICON(icon)->task_font >> 4));
}

/* 0xa5508, 132 bytes. Scroll so that the point (A, B) of the contents is in
 * the middle. */
void centre_window_view(ef_addr32 window, int16_t a, int16_t b)
{
    int32_t half;
    double v;

    half = EF_WINDOW(window)->view_width / 2;
    v = (double)a * EF_WINDOW(window)->scale - (double)half;
    EF_WINDOW(window)->scroll_x = (uint16_t)(int32_t)v;
    half = EF_WINDOW(window)->view_height / 2;
    v = (double)b * EF_WINDOW(window)->scale - (double)half;
    EF_WINDOW(window)->scroll_y = (uint16_t)(int32_t)v;
    guest_fn_a558c(window);
    draw_gui_window(EF_WINDOW(window)->number);
}

/* 0xa56b0, 69 bytes. Set the zoom of the contents. */
void set_window_scale(ef_addr32 window, double scale)
{
    if (scale > 0.1) {
        EF_WINDOW(window)->scale = scale;
        guest_fn_a520c(window, EF_WINDOW(window)->width, EF_WINDOW(window)->height, 0);
    }
}

/* 0xa5000, 111 bytes. The contents are at least as large as the window shows.
 * */
void grow_window_work_area(ef_addr32 window)
{
    int32_t room = EF_WINDOW(window)->width - (int32_t)(EF_WINDOW(window)->margin_left + EF_WINDOW(window)->margin_right);
    if ((int32_t)EF_WINDOW(window)->work_width < room)
        EF_WINDOW(window)->work_width = (uint16_t)((uint16_t)EF_WINDOW(window)->width - (EF_WINDOW(window)->margin_left + EF_WINDOW(window)->margin_right));
    room = EF_WINDOW(window)->height - (int32_t)(EF_WINDOW(window)->margin_top + EF_WINDOW(window)->margin_bottom);
    if ((int32_t)EF_WINDOW(window)->work_height < room)
        EF_WINDOW(window)->work_height = (uint16_t)((uint16_t)EF_WINDOW(window)->height - (EF_WINDOW(window)->margin_top + EF_WINDOW(window)->margin_bottom));
}

/* 0xa54f0, 22 bytes. Move a window back onto the screen. */
void clamp_window_position(ef_addr32 window)
{
    move_gui_window(window, EF_WINDOW(window)->x, EF_WINDOW(window)->y);
}

/* 0xa56f8, 17 bytes. Scroll to the top left corner. */
void scroll_window_home(ef_addr32 window)
{
    EF_WINDOW(window)->scroll_x = 0;
    EF_WINDOW(window)->scroll_y = 0;
    guest_fn_f13ac(window);
}
