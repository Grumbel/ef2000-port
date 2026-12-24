/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xa5400, 129 bytes. Move WINDOW (EAX; nothing when 0) to (X, Y) (DX, BX),
 * and with it the windows it is the parent of, which keep their offsets.
 * Those that can be moved themselves stay where they are. */
void move_window_family(ef_addr32 window, int16_t x, int16_t y)
{
    uint16_t index;

    if (window == 0u)
        return;
    move_gui_window(window, x, y);
    for (index = 1u; (EF_WINDOW(window)->state & EF_WINDOW_HAS_CHILDREN) != 0u &&
                     index <= g_gui_windows_counted; ++index) {
        ef_addr32 linked = g_gui_windows[index];

        if (linked == 0u || EF_WINDOW(linked)->parent != EF_WINDOW(window)->number ||
            (EF_WINDOW(linked)->parts & EF_WINDOW_MOVEABLE) != 0u)
            continue;
        move_gui_window(linked,
                          (int16_t)((uint16_t)EF_WINDOW(window)->x + EF_WINDOW(linked)->parent_dx),
                          (int16_t)((uint16_t)EF_WINDOW(window)->y + EF_WINDOW(linked)->parent_dy));
    }
    draw_all_gui_windows();
}

static int window_may_jump(ef_addr32 window)
{
    uint8_t mode = EF_WINDOW(window)->fill & EF_WINDOW_STACKING;

    return mode == 0u || mode == EF_WINDOW_JUMPS;
}

/* 0xe1d14, 213 bytes. Routine of the title bars. A click brings the window to
 * the front, a right click sends it to the back, and a drag moves it. */
void handle_title_icon(ef_addr32 icon)
{
    uint16_t events = EF_ICON(icon)->call_events;
    ef_addr32 window = g_gui_windows[EF_ICON(icon)->window_number];

    if ((events & EF_GUI_CLICK) != 0u && window_may_jump(window)) {
        bring_gui_window_to_front(window);
        restack_no_overlap_windows();
    } else if ((events & EF_GUI_RIGHT_CLICK) != 0u && window_may_jump(window)) {
        send_gui_window_to_back(window);
        restack_no_overlap_windows();
    }
    if ((events & EF_GUI_DRAG) != 0u && (EF_WINDOW(window)->parts & EF_WINDOW_MOVEABLE) != 0u)
        move_window_family(window, (int16_t)(g_pointer_x + g_gui_pointer.drag_window_dx),
                           (int16_t)(g_pointer_y + g_gui_pointer.drag_window_dy));
}
