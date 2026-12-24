/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Moving, opening and drawing windows, and the texts of icons. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xa4dd0, 65 bytes. Open a window and run the menus until it is closed. */
ef_addr32 run_modal_gui_window(ef_addr32 window)
{
    g_gui_modal = 1;
    open_gui_window(EF_WINDOW(window)->number);
    guest_fn_ac9a0(window);
    if (EF_WINDOW(window)->state & EF_WINDOW_OPEN) {
        do {
            guest_fn_ac5f8(0);
        } while (EF_WINDOW(window)->state & EF_WINDOW_OPEN);
    }
    guest_fn_ac9e8();
    g_gui_modal = 0;
    return window;
}

/* 0xa5484, 106 bytes. Move a window; most stay on the screen. */
void move_gui_window(ef_addr32 window, int16_t x, int16_t y)
{
    if ((EF_WINDOW(window)->parts & EF_WINDOW_OFFSCREEN) == 0) {
        int32_t limit;

        if (x < 0)
            x = 0;
        if (y < 0)
            y = 0;
        limit = (int32_t)g_video_width - (int32_t)EF_WINDOW(window)->width;
        if ((int32_t)x >= limit)
            x = (int16_t)(EF_U16(0x0015b744u) - (uint16_t)EF_WINDOW(window)->width);
        limit = (int32_t)g_video_height - (int32_t)EF_WINDOW(window)->height;
        if ((int32_t)y >= limit)
            y = (int16_t)(EF_U16(0x0015b748u) - (uint16_t)EF_WINDOW(window)->height);
    }
    EF_WINDOW(window)->x = (uint16_t)x;
    EF_WINDOW(window)->y = (uint16_t)y;
    fit_window_title(window);
}

/* 0xa570c, 87 bytes. Toggle the child controls of kinds 5, 6, 0xd, 0xe and 0xf. */
void enable_window_yscroll(ef_addr32 window, uint8_t state)
{
    ef_addr32 icon = EF_WINDOW(window)->icons;

    while (icon != 0) {
        uint8_t kind = EF_ICON(icon)->kind & 0x1fu;

        if (kind == 5 || kind == 6 || kind == 0xd || kind == 0xe || kind == 0xf)
            guest_fn_a739c(icon, (uint8_t)(state ^ 1u));
        icon = EF_ICON(icon)->next;
    }
    guest_fn_a56f8(window);
}

/* 0xa5b1c, 60 bytes. Set the background bitmap of a window: pixels, width,
 * height and stride. */
void set_window_background_bitmap(ef_addr32 window, uint32_t a, uint16_t b, uint16_t c, uint16_t stack_d)
{
    if (window == 0)
        return;
    EF_WINDOW(window)->background_bitmap = a;
    EF_WINDOW(window)->background_width = b;
    EF_WINDOW(window)->background_stride = stack_d;
    EF_WINDOW(window)->background_height = c;
    if ((EF_WINDOW(window)->state & EF_WINDOW_OPEN) && g_title_redraw_pending != 0)
        draw_all_gui_windows();
}

/* 0xa73cc, 57 bytes. Disable or enable the icon NAME. */
ef_addr32 disable_named_gui_icon(ef_addr32 root, ef_addr32 name, uint8_t flag)
{
    ef_addr32 icon = guest_fn_a78bc_x(root, name);

    if (icon != 0) {
        uint8_t bit = flag & 1u;

        EF_ICON(icon)->flags = (uint8_t)((EF_ICON(icon)->flags & 0xbfu) | (bit << 6));
        if (g_gui_in_window_routine == 0)
            draw_gui_window(EF_ICON(icon)->window_number);
    }
    return icon;
}

/* 0xa74bc, 83 bytes. Set the size of an icon. */
void resize_gui_icon(ef_addr32 icon, int16_t x, int16_t y)
{
    if (icon == 0)
        return;
    EF_ICON(icon)->width = (uint16_t)(x >= 0 ? (int32_t)x : 0);
    EF_ICON(icon)->height = (uint16_t)(y >= 0 ? (int32_t)y : 0);
    clamp_icon_to_window(EF_ICON(icon)->window, icon);
    align_icon_text(icon, 0);
    align_icon_sprites(icon);
    if (g_gui_in_window_routine == 0)
        draw_gui_icon(icon);
}

/* 0xa7588, 42 bytes. Set the text of an icon and draw it. */
void set_icon_text(ef_addr32 icon, ef_addr32 text)
{
    if (icon == 0)
        return;
    store_icon_text(icon, text);
    align_icon_text(icon, 1);
    if (g_gui_in_window_routine == 0)
        draw_gui_icon(icon);
}

/* 0xa75cc, 46 bytes. Set the name of an icon, at most 16 characters. */
void set_icon_name(ef_addr32 icon, ef_addr32 name)
{
    if (icon != 0) {
        if (guest_string_length(name) > 0x10)
            guest_report_parser_enum_error(0x0018d290u, name, 0x10u);
        copy_string_9d749(EF_ICON_NAME(icon), name);
    }
}

/* 0xac9a0, 58 bytes. Keep the pointer in a window that everything else waits
 * for. */
void confine_pointer_to_window(ef_addr32 window)
{
    uint16_t left = (uint16_t)EF_WINDOW(window)->x;
    uint16_t top = (uint16_t)EF_WINDOW(window)->y;
    int16_t right = (int16_t)(left + (uint16_t)EF_WINDOW(window)->width);
    int16_t bottom = (int16_t)(top + (uint16_t)EF_WINDOW(window)->height);

    guest_fn_ac980((int16_t)left, (int16_t)top, right, bottom);
    EF_U32(0x0041ec18u) = window;
}

/* 0xca1c8, 53 bytes. Set the sprites of an icon, not selected and selected, and their
 * size. */
void set_record_links_ca1c8(ef_addr32 icon, uint32_t link, uint16_t word_a, uint16_t word_b,
                            uint32_t stack_word_c, uint8_t stack_set_first, uint8_t stack_set_second)
{
    if (icon == 0)
        return;
    if (stack_set_first != 0)
        EF_ICON(icon)->off_bitmap = link;
    if (stack_set_second != 0)
        EF_ICON(icon)->on_bitmap = link;
    EF_ICON(icon)->sprite_width = word_a;
    EF_ICON(icon)->sprite_height = word_b;
    EF_ICON(icon)->sprite_stride = (uint16_t)stack_word_c;
}

/* 0xf1850, 81 bytes. Request the task or the screen that an icon names. */
void request_icon_task(ef_addr32 icon)
{
    if ((EF_ICON(icon)->task_font & 0xfu) == 1) {
        if (guest_string_length(EF_ICON(icon)->data) > 0x20)
            ui_report_missing_record(0x00191888u);
        copy_string_9d749(0x0041f262u, EF_ICON(icon)->data);
    }
    g_status_text_pending = (uint16_t)(EF_ICON(icon)->task_font & 0xfu);
}

/* 0xa4d90, 29 bytes. */
ef_addr32 open_named_gui_window(ef_addr32 key)
{
    ef_addr32 window = find_gui_window(key);

    if (window != 0)
        open_gui_window(EF_WINDOW(window)->number);
    return window;
}

/* 0xa4db0, 29 bytes. */
ef_addr32 close_named_gui_window(ef_addr32 key)
{
    ef_addr32 window = find_gui_window(key);

    if (window != 0)
        close_gui_window(EF_WINDOW(window)->number);
    return window;
}

/* 0xa5abc, 95 bytes. Run the "OnOpen" routines of the windows that are open
 * from the start. */
void run_window_open_routines(void)
{
    uint32_t i;

    for (i = 1; i <= g_gui_windows_counted; i++) {
        ef_addr32 window = g_gui_windows[i];

        if (EF_WINDOW(window)->state & EF_WINDOW_LAID_OUT) {
            if ((EF_WINDOW(window)->state & EF_WINDOW_OPEN) && EF_WINDOW(window)->open_routine != 0)
                guest_callptr_eax_x(EF_WINDOW(window)->open_routine, window);
            window = g_gui_windows[i];
            EF_WINDOW(window)->state = (uint8_t)(EF_WINDOW(window)->state & ~EF_WINDOW_LAID_OUT);
        }
    }
}

/* 0xa6018, 29 bytes. */
ef_addr32 draw_named_gui_window(ef_addr32 key)
{
    ef_addr32 window = find_gui_window(key);

    if (window != 0)
        draw_gui_window(EF_WINDOW(window)->number);
    return window;
}

/* 0xa7318, 15 bytes. Select the icon NAME. */
ef_addr32 select_named_gui_icon(ef_addr32 root, ef_addr32 name)
{
    ef_addr32 icon = find_gui_icon(root, name);

    select_gui_icon(icon);
    return icon;
}

/* 0xa75b4, 23 bytes. Set the text of the icon NAME. */
ef_addr32 set_named_icon_text(ef_addr32 root, ef_addr32 name, uint32_t value)
{
    ef_addr32 icon = find_gui_icon(root, name);

    if (icon != 0)
        guest_fn_a7588_v(icon, value);
    return icon;
}

/* 0xf13ac, 27 bytes. */
void redraw_scrolled_window(ef_addr32 window)
{
    lay_out_window_components(window);
    place_system_icons(window);
    draw_gui_window(EF_WINDOW(window)->number);
}
