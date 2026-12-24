/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Selecting and disabling icons, and laying out windows. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xa4b5c, 36 bytes. Put a window that does not move with another behind all
 * others. */
void send_gui_window_to_back(ef_addr32 window)
{
    if (EF_WINDOW(window)->parent == 0) {
        hide_window_family(EF_WINDOW(window)->number);
        show_window_family_at_back(EF_WINDOW(window)->number);
        draw_all_gui_windows();
    }
}

/* 0xa4c84, 45 bytes. Close all windows. */
void close_all_gui_windows(void)
{
    uint32_t i = 1;
    while (i <= g_gui_windows_counted) {
        close_gui_window(i);
        ++i;
    }
}

/* 0xa4e98, 40 bytes. Forget all windows. */
void clear_gui_window_table(void)
{
    uint32_t i;
    for (i = 0; i <= 0x28; ++i)
        g_gui_windows[i] = 0;
}

/* 0xa4ec0, 43 bytes. Set the margins around the contents; a title bar takes
 * 18 lines. */
void init_window_margins(ef_addr32 window)
{
    uint32_t base = (EF_WINDOW(window)->parts & EF_WINDOW_TITLE) ? 0x12u : 0u;
    EF_WINDOW(window)->margin_bottom = 4;
    EF_WINDOW(window)->margin_right = 2;
    EF_WINDOW(window)->margin_left = 4;
    EF_WINDOW(window)->margin_top = (uint16_t)(base + 2u);
}

/* 0xa5980, 44 bytes. Lay out the scroll bars of every window. */
void lay_out_all_window_components(void)
{
    uint16_t i = 1;
    while (i <= g_gui_windows_counted) {
        lay_out_window_components(g_gui_windows[i]);
        ++i;
    }
}

/* 0xa59d8, 144 bytes. Work out margins, size, position, scroll bars and
 * children of every window not yet laid out. */
void lay_out_gui_windows(void)
{
    uint32_t i;
    for (i = 1; (uint16_t)i <= g_gui_windows_counted; ++i) {
        ef_addr32 window = g_gui_windows[i];
        if (EF_WINDOW(window)->state & EF_WINDOW_LAID_OUT)
            continue;
        init_window_margins(window);
        update_window_minimum_size(window);
        grow_window_work_area(window);
        limit_window_size(window);
        clamp_window_position(window);
        lay_out_window_components(window);
        place_system_icons(window);
        align_window_icons(window);
        clamp_window_icons(window);
        default_icon_window_masks(window);
        disable_fixed_window_title(window);
        fit_window_title(window);
        EF_WINDOW(window)->state |= EF_WINDOW_LAID_OUT;
    }
}

/* 0xa5a68, 84 bytes. Take every window with both flags 2 and 4 out of the
 * window order and put it in again. */
void restack_no_overlap_windows(void)
{
    uint32_t i;
    for (i = 1; (uint16_t)i <= g_gui_windows_counted; ++i) {
        ef_addr32 window = g_gui_windows[i];
        if (window != 0 && (EF_WINDOW(window)->state & EF_WINDOW_NO_OVERLAP) && (EF_WINDOW(window)->state & EF_WINDOW_OPEN)) {
            hide_window_family(i);
            show_window_family_in_front(i);
        }
    }
}

/* 0xa729c, 60 bytes. Call a7380 on enabled siblings of the same group as other. */
void unselect_other_icons(ef_addr32 window, ef_addr32 other)
{
    ef_addr32 child;

    for (child = EF_WINDOW(window)->icons; child != 0; child = EF_ICON(child)->next) {
        if ((EF_ICON(child)->box & EF_ICON_GROUP_MASK) == (EF_ICON(other)->box & EF_ICON_GROUP_MASK) &&
            child != other && (EF_ICON(child)->flags & EF_ICON_SELECTED) != 0)
            unselect_gui_icon(child);
    }
}

/* 0xa72d8, 61 bytes. Select an icon, which unselects the others of its group.
 * */
void select_gui_icon(ef_addr32 icon)
{
    if (icon == 0 || (EF_ICON(icon)->flags & EF_ICON_SELECTED) != 0)
        return;
    if ((EF_ICON(icon)->box & EF_ICON_GROUP_MASK) != 0)
        unselect_other_icons(g_gui_windows[EF_ICON(icon)->window_number], icon);
    EF_ICON(icon)->flags |= EF_ICON_SELECTED;
    draw_gui_icon(icon);
}

/* 0xa7328, 76 bytes. Toggle the selection of an icon. */
void toggle_gui_icon(ef_addr32 icon)
{
    EF_ICON(icon)->flags = (uint8_t)((EF_ICON(icon)->flags & 0xfeu) | ((EF_ICON(icon)->flags & EF_ICON_SELECTED) == 0));
    if ((EF_ICON(icon)->flags & EF_ICON_SELECTED) && (EF_ICON(icon)->box & EF_ICON_GROUP_MASK))
        unselect_other_icons(g_gui_windows[EF_ICON(icon)->window_number], icon);
    draw_gui_icon(icon);
}

/* 0xa7380, 28 bytes. Unselect an icon. */
void unselect_gui_icon(ef_addr32 icon)
{
    if (icon != 0 && (EF_ICON(icon)->flags & EF_ICON_SELECTED)) {
        EF_ICON(icon)->flags = (uint8_t)(EF_ICON(icon)->flags & 0xfeu);
        draw_gui_icon(icon);
    }
}

/* 0xa739c, 48 bytes. Disable (VALUE 1) or enable an icon and draw its window.
 * */
void disable_gui_icon(ef_addr32 icon, uint8_t value)
{
    if (icon != 0) {
        uint8_t flags = (uint8_t)((EF_ICON(icon)->flags & 0xbfu) | ((value & 1u) << 6));
        EF_ICON(icon)->flags = flags;
        if (g_gui_in_window_routine == 0)
            draw_gui_window(EF_ICON(icon)->window_number);
    }
}

/* 0xa7408, 44 bytes. Disable or enable all icons that do not belong to the
 * frame. */
void disable_window_icons(ef_addr32 window, uint8_t value)
{
    ef_addr32 icon = EF_WINDOW(window)->icons;
    while (icon != 0) {
        if (EF_ICON_KIND(icon) == 0)
            disable_gui_icon(icon, value);
        icon = EF_ICON(icon)->next;
    }
}

/* 0xa7434, 37 bytes. Unselect all icons of a window. */
void unselect_window_icons(ef_addr32 window)
{
    if (window != 0) {
        ef_addr32 icon = EF_WINDOW(window)->icons;
        while (icon != 0) {
            if (EF_ICON(icon)->flags & EF_ICON_SELECTED)
                unselect_gui_icon(icon);
            icon = EF_ICON(icon)->next;
        }
    }
}
