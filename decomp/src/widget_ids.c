/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The order of the open windows. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xa4640, 53 bytes. Find a word in the 0x41eda8 id table; returns its index, or a cleared low byte. */
uint32_t find_window_order_index(uint16_t id)
{
    uint16_t count = g_gui_windows_counted;
    uint16_t i = 0;

    while (i < count) {
        if (id == g_gui_window_order[i])
            return i;
        i++;
    }
    return (uint32_t)i & 0xff00u;
}

/* 0xa4718, 129 bytes. Take the window ID out of the order; it is no longer
 * open. */
void hide_gui_window(uint16_t id)
{
    uint16_t count = g_gui_windows_counted;
    uint16_t i;

    if (id == 0 || id > count)
        return;
    {
        ef_addr32 window = g_gui_windows[id];

        EF_WINDOW(window)->state = (uint8_t)(EF_WINDOW(window)->state & ~EF_WINDOW_OPEN);
    }
    for (i = 0; i < count; i++) {
        if (id != g_gui_window_order[i])
            continue;
        while ((int32_t)i < (int32_t)count - 1) {
            g_gui_window_order[i] = g_gui_window_order[i + 1];
            i++;
        }
        g_gui_window_order[count - 1] = 0;
        break;
    }
}

/* 0xa479c, 131 bytes. Put the window ID in front of all others. */
void show_gui_window_in_front(uint16_t id)
{
    uint16_t count = g_gui_windows_counted;
    ef_addr32 window;
    uint16_t i;

    if (id == 0 || id > count)
        return;
    window = g_gui_windows[id];
    if ((EF_WINDOW(window)->state & EF_WINDOW_DEFINED) == 0)
        return;
    EF_WINDOW(window)->state = (uint8_t)(EF_WINDOW(window)->state | 4u);
    for (i = 0; i < count; i++) {
        if (id == g_gui_window_order[i])
            return;
    }
    for (i = 0; i < count; i++) {
        if (g_gui_window_order[i] == 0) {
            g_gui_window_order[i] = id;
            return;
        }
    }
}

/* 0xa4820, 137 bytes. Put the window ID behind all others. */
void show_gui_window_at_back(uint16_t id)
{
    uint16_t count = g_gui_windows_counted;
    ef_addr32 window;
    uint16_t i;

    if (id == 0 || id > count)
        return;
    window = g_gui_windows[id];
    if ((EF_WINDOW(window)->state & EF_WINDOW_DEFINED) == 0)
        return;
    EF_WINDOW(window)->state = (uint8_t)(EF_WINDOW(window)->state | 4u);
    for (i = 0; i < count; i++) {
        if (id == g_gui_window_order[i])
            return;
    }
    for (i = (uint16_t)(count - 1u); i > 0; i--)
        g_gui_window_order[i] = g_gui_window_order[i - 1];
    g_gui_window_order[0] = id;
}

/* 0xa4b08, 66 bytes. Put a window that does not move with another in front of
 * all others. */
void bring_gui_window_to_front(ef_addr32 window)
{
    if (window == 0)
        return;
    if (g_gui_window_order[0] == 0 || g_gui_window_order[1] == 0)
        return;
    if (EF_WINDOW(window)->parent != 0)
        return;
    if ((EF_WINDOW(window)->state & EF_WINDOW_OPEN) == 0)
        return;
    hide_window_family(EF_WINDOW(window)->number);
    show_window_family_in_front(EF_WINDOW(window)->number);
    draw_all_gui_windows();
}

/* 0xa4cb4, 217 bytes. Run the "OnOpen" routine of a window, put it in front
 * and draw it. */
void open_gui_window(uint16_t index)
{
    ef_addr32 window, on_open;

    if (index == 0 || index > g_gui_windows_counted)
        return;
    if ((EF_WINDOW(g_gui_windows[index])->state & EF_WINDOW_OPEN) != 0)
        return;
    hide_window_family(index);
    window = g_gui_windows[index];
    on_open = EF_WINDOW(window)->open_routine;
    if (on_open != 0)
        guest_callptr_eax_x(on_open, window);
    show_window_family_in_front(index);
    if (EF_WINDOW(g_gui_windows[index])->is_menu == 1) {
        uint16_t count;

        g_gui_menu_open = 1;
        count = g_open_menu_count;
        g_open_menu_count = (uint16_t)(count + 1u);
        g_open_menus[count] = index;
        if (g_open_menu_count > 0x10)
            guest_fatal_arg(0x0018cfc8u, 0x10);
    }
    g_gui_direct_draw = 1;
    draw_gui_window(index);
    g_ui_state_byte_13725d = 0;
    g_gui_direct_draw = 0;
}

/* 0xa4e14, 86 bytes. Fill the order with the windows that are open, except
 * the menus. */
void rebuild_gui_window_order(void)
{
    uint16_t count = g_gui_windows_counted;
    uint16_t id;
    uint32_t out = 0;

    for (id = 1; id <= count; id++) {
        ef_addr32 window = g_gui_windows[id];

        if (EF_WINDOW(window)->is_menu != 1 && (EF_WINDOW(window)->state & EF_WINDOW_OPEN) != 0) {
            g_gui_window_order[(uint16_t)out] = id;
            out++;
        }
    }
    g_gui_windows_counted = count;
}

/* 0xa4e6c, 41 bytes. No window is open. */
void clear_gui_window_order(void)
{
    uint16_t i;

    for (i = 0; i < 0x2a; i++)
        g_gui_window_order[i] = 0;
}

/* 0xa61b0, 58 bytes. Run the "Update" routines of the open windows. */
void update_all_gui_windows(void)
{
    uint32_t i;

    for (i = 0;; i++) {
        uint16_t id = g_gui_window_order[i];
        ef_addr32 window;

        if (id == 0)
            return;
        window = g_gui_windows[id];
        if (EF_WINDOW(window)->update_routine != 0)
            guest_fn_a60a8_x(window);
    }
}

/* 0xf1d54, 60 bytes. A click outside of all windows and icons closes the
 * first open menu. */
void close_menu_on_outside_click(void)
{
    if (g_gui_pointer.window_number != 0)
        return;
    if (g_gui_pointer.icon_number != 0)
        return;
    if (g_open_menu_count == 0)
        return;
    if ((g_gui_pointer.button_events & EF_GUI_CLICK) == 0)
        return;
    close_gui_window(g_open_menus[0]);
}
