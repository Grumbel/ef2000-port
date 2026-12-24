/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#ifdef __WATCOMC__
typedef void (*icon_routine)(ef_addr32);
#define call_icon_routine(fn, address) ((icon_routine)(fn))(address)
#else
#define call_icon_routine(fn, address) guest_callptr_eax_x((fn), (address))
#endif

static const ef_gui_icon *icon_at(ef_addr32 address)
{
    return ef_guest_memory_ptr(address);
}

static void run_icon_routine(ef_addr32 address)
{
    const ef_gui_icon *icon = icon_at(address);

    if (icon->task_font & 0x0f) {
        request_icon_task(address);
        icon = icon_at(address);
    }
    if (icon->set_address != 0)
        EF_U32(icon->set_address) = icon->set_value;

    if (icon->flags & EF_ICON_EDITABLE)
        edit_icon_text(address);
    else if (icon->routine != 0)
        call_icon_routine(icon->routine, address);
}

static ef_addr32 icon_return_value(ef_addr32 address, ef_addr32 fallback)
{
    if (address != 0) {
        ef_addr32 result = icon_at(address)->return_value;
        if (result != 0)
            return result;
    }
    return fallback;
}

/* 0xf18a4, 457 bytes. What the events of the icon that
 * the pointer left and of the one under it do. Returns the "Return" value of
 * an icon, or 0. */
ef_addr32 dispatch_icon_events(ef_addr32 address)
{
    const ef_gui_pointer *pointer = ef_guest_memory_ptr(address);
    ef_addr32 result = 0;
    ef_addr32 previous = pointer->last_icon;
    const ef_gui_icon *icon;
    int processed_words = 0;

    if (previous != 0 && previous != pointer->icon) {
        set_active_window_area(pointer->last_window);
        icon = icon_at(pointer->last_icon);
        if (icon->events & icon->close_mask)
            close_icon_windows(pointer->last_icon);
        icon = icon_at(pointer->last_icon);
        if (icon->events & icon->open_mask)
            open_icon_windows(pointer->last_icon);
        if (icon_at(pointer->last_icon)->call_events != 0) {
            run_icon_routine(pointer->last_icon);
            result = icon_return_value(pointer->last_icon, result);
        }
    }

    if (pointer->icon == 0)
        return result;

    icon = icon_at(pointer->icon);
    if (icon->events & icon->close_mask) {
        set_active_window_area(pointer->window);
        close_icon_windows(pointer->icon);
        processed_words = 1;
    }
    icon = icon_at(pointer->icon);
    if (icon->events & icon->open_mask) {
        set_active_window_area(pointer->window);
        open_icon_windows(pointer->icon);
        processed_words = 1;
    }

    if (icon_at(pointer->icon)->call_events != 0) {
        set_active_window_area(pointer->window);
        icon = icon_at(pointer->icon);
        if (!(icon->kind & EF_ICON_KIND_MASK) && !(icon->call_events & (EF_GUI_REPEAT | EF_GUI_RIGHT_REPEAT)))
            run_word_callback_ab820(5);
        run_icon_routine(pointer->icon);
        result = icon_return_value(pointer->icon, result);
    } else if (processed_words) {
        run_word_callback_ab820(5);
    }
    return result;
}

static ef_addr32 find_key_icon(uint16_t count, ef_addr32 modal_window,
                                    uint8_t key)
{
    while (count != 0) {
        uint16_t id = g_gui_window_order[--count];
        ef_addr32 window_address;
        const ef_gui_window *window;
        ef_addr32 icon_address;

        if (id == 0)
            continue;
        window_address = g_gui_windows[id];
        if (window_address == 0)
            continue;
        window = ef_guest_memory_ptr(window_address);
        if (!(window->state & EF_WINDOW_OPEN))
            continue;

        icon_address = window->icons;
        while (icon_address != 0) {
            const ef_gui_icon *icon = icon_at(icon_address);
            if (icon->key == key && !(icon->flags & EF_ICON_DISABLED) &&
                (modal_window == 0 || window_address == modal_window))
                return icon_address;
            icon_address = icon->next;
        }
    }
    return 0;
}

static void play_key_sound(int *played)
{
    if (!*played) {
        run_word_callback_ab820(5);
        *played = 1;
    }
}

/* 0xf1a70, 488 bytes. Do what a click does to the icon of the
 * pressed key ("Key"), in the frontmost window that has one. */
ef_addr32 dispatch_icon_key(void)
{
    uint16_t count = g_gui_windows_counted;
    ef_addr32 address;
    const ef_gui_icon *icon;
    int played = 0;
    ef_addr32 result = 0;

    if (count == 0)
        return 0;
    address = find_key_icon(count, g_gui_modal_window,
                                 g_gui_key);
    if (address == 0)
        return 0;
    icon = icon_at(address);

    select_gui_icon(address);
    while (g_keyboard_held_keys[g_gui_key] != 0)
        present_frame_c9fc4();
    g_gui_key = 0;
    g_key_scancode = 0;

    if (icon->close_mask != 0) {
        play_key_sound(&played);
        close_icon_windows(address);
    }
    if (icon->open_mask != 0) {
        play_key_sound(&played);
        open_icon_windows(address);
    }
    if (icon->task_font & 0x0f) {
        play_key_sound(&played);
        request_icon_task(address);
    }
    if (icon->set_address != 0) {
        play_key_sound(&played);
        EF_U32(icon->set_address) = icon->set_value;
    }
    if (icon->flags & EF_ICON_EDITABLE) {
        play_key_sound(&played);
        edit_icon_text(address);
    } else if (icon->routine != 0) {
        play_key_sound(&played);
        call_icon_routine(icon->routine, address);
    }

    if (g_ui_state_byte_41f2e4 == 0 && icon->return_value != 0) {
        play_key_sound(&played);
        result = icon->return_value;
    }
    if (!(icon->kind & EF_ICON_KEEP_SELECTED))
        unselect_gui_icon(address);
    return result;
}

static void run_exit_callback_f1c58(ef_addr32 obj)
{
    if (EF_WINDOW(obj)->call_events != 0 && EF_WINDOW(obj)->routine != 0) {
        guest_fn_abb00_x(obj);
        guest_callptr_eax_x(EF_WINDOW(obj)->routine, (uint32_t)obj);
    }
}

/* 0xf1c58, 249 bytes. Run the routine of the window that the
 * pointer left and of the one under it, which a click brings to the front and
 * a right click sends to the back. */
uint32_t dispatch_window_events(ef_addr32 state)
{
    ef_addr32 old_obj = EF_POINTER(state)->last_window;
    ef_addr32 obj = EF_POINTER(state)->window;
    ef_addr32 icon;
    uint8_t proceed;

    if (old_obj != 0 && obj != old_obj)
        run_exit_callback_f1c58(old_obj);
    obj = EF_POINTER(state)->window;
    if (obj == 0)
        return 0;
    icon = EF_POINTER(state)->icon;
    if (icon != 0) {
        proceed = (EF_ICON(icon)->open_mask == 0 && EF_ICON(icon)->close_mask == 0 && EF_ICON(icon)->call_mask == 0);
        if (!proceed)
            return 0;
    }
    obj = EF_POINTER(state)->window;
    if ((EF_WINDOW(obj)->events & EF_GUI_CLICK) != 0 && (EF_WINDOW(obj)->fill & EF_WINDOW_STACKING) == EF_WINDOW_JUMPS)
        bring_gui_window_to_front(obj);
    obj = EF_POINTER(state)->window;
    if ((EF_WINDOW(obj)->events & EF_GUI_RIGHT_CLICK) != 0 && (EF_WINDOW(obj)->fill & EF_WINDOW_STACKING) == EF_WINDOW_JUMPS)
        send_gui_window_to_back(obj);
    run_exit_callback_f1c58(EF_POINTER(state)->window);
    return 0;
}
