/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/view_entry_transition.h"
#include "ef_structs/widget_links.h"

#ifdef __WATCOMC__
typedef void (*view_entry_callback)(ef_addr32);
#define call_view_entry_callback(fn, address) ((view_entry_callback)(fn))(address)
#else
#define call_view_entry_callback(fn, address) guest_callptr_eax_x((fn), (address))
#endif

static const ef_view_entry *view_entry_at(ef_addr32 address)
{
    return ef_guest_memory_ptr(address);
}

static void notify_view_entry(ef_addr32 address)
{
    const ef_view_entry *entry = view_entry_at(address);

    if (entry->kind & 0x0f) {
        select_entry_kind_f1850(address);
        entry = view_entry_at(address);
    }
    if (entry->result_destination != 0)
        EF_U32(entry->result_destination) = entry->result_value;

    if (entry->flags & 0x10)
        dispatch_extended_view_entry_e1958(address);
    else if (entry->callback != 0)
        call_view_entry_callback(entry->callback, address);
}

static ef_addr32 view_entry_result(ef_addr32 address, ef_addr32 fallback)
{
    if (address != 0) {
        ef_addr32 result = view_entry_at(address)->result;
        if (result != 0)
            return result;
    }
    return fallback;
}

/* 0xf18a4, 457 bytes. Dispatch the previous and current view entries. */
ef_addr32 dispatch_view_entry_transition_f18a4(ef_addr32 address)
{
    const ef_view_entry_transition *transition = ef_guest_memory_ptr(address);
    ef_addr32 result = 0;
    ef_addr32 previous = transition->previous;
    const ef_view_entry *entry;
    int processed_words = 0;

    if (previous != 0 && previous != transition->current) {
        compute_view_window_abb00(transition->previous_window);
        entry = view_entry_at(transition->previous);
        if (entry->selection & entry->second_word_mask)
            process_words_f180c(transition->previous);
        entry = view_entry_at(transition->previous);
        if (entry->selection & entry->first_word_mask)
            process_words_f17d8(transition->previous);
        if (view_entry_at(transition->previous)->event_flags != 0) {
            notify_view_entry(transition->previous);
            result = view_entry_result(transition->previous, result);
        }
    }

    if (transition->current == 0)
        return result;

    entry = view_entry_at(transition->current);
    if (entry->selection & entry->second_word_mask) {
        compute_view_window_abb00(transition->current_window);
        process_words_f180c(transition->current);
        processed_words = 1;
    }
    entry = view_entry_at(transition->current);
    if (entry->selection & entry->first_word_mask) {
        compute_view_window_abb00(transition->current_window);
        process_words_f17d8(transition->current);
        processed_words = 1;
    }

    if (view_entry_at(transition->current)->event_flags != 0) {
        compute_view_window_abb00(transition->current_window);
        entry = view_entry_at(transition->current);
        if (!(entry->mode & 0x1f) && !(entry->event_flags & 0x4400))
            run_word_callback_ab820(5);
        notify_view_entry(transition->current);
        result = view_entry_result(transition->current, result);
    } else if (processed_words) {
        run_word_callback_ab820(5);
    }
    return result;
}

static ef_addr32 find_view_shortcut(uint16_t count, ef_addr32 active_widget,
                                    uint8_t shortcut)
{
    while (count != 0) {
        uint16_t id = g_widget_display_order[--count];
        ef_addr32 widget_address;
        const ef_widget_link *widget;
        ef_addr32 entry_address;

        if (id == 0)
            continue;
        widget_address = g_widget_pointer_table[id];
        if (widget_address == 0)
            continue;
        widget = ef_guest_memory_ptr(widget_address);
        if (!(widget->flags & 4))
            continue;

        entry_address = widget->first_entry;
        while (entry_address != 0) {
            const ef_view_entry *entry = view_entry_at(entry_address);
            if (entry->shortcut == shortcut && !(entry->flags & 0x40) &&
                (active_widget == 0 || widget_address == active_widget))
                return entry_address;
            entry_address = entry->next;
        }
    }
    return 0;
}

static void announce_view_shortcut(int *announced)
{
    if (!*announced) {
        run_word_callback_ab820(5);
        *announced = 1;
    }
}

/* 0xf1a70, 488 bytes. Dispatch the first eligible entry for the pending key. */
ef_addr32 dispatch_view_shortcut_f1a70(void)
{
    uint16_t count = g_gui_windows_counted;
    ef_addr32 address;
    const ef_view_entry *entry;
    int announced = 0;
    ef_addr32 result = 0;

    if (count == 0)
        return 0;
    address = find_view_shortcut(count, g_ui_state_dword_41ec18,
                                 g_ui_state_flag_41f2e6);
    if (address == 0)
        return 0;
    entry = view_entry_at(address);

    enable_widget_a72d8(address);
    while (g_keyboard_held_keys[g_ui_state_flag_41f2e6] != 0)
        present_frame_c9fc4();
    g_ui_state_flag_41f2e6 = 0;
    g_key_scancode = 0;

    if (entry->second_word_mask != 0) {
        announce_view_shortcut(&announced);
        process_words_f180c(address);
    }
    if (entry->first_word_mask != 0) {
        announce_view_shortcut(&announced);
        process_words_f17d8(address);
    }
    if (entry->kind & 0x0f) {
        announce_view_shortcut(&announced);
        select_entry_kind_f1850(address);
    }
    if (entry->result_destination != 0) {
        announce_view_shortcut(&announced);
        EF_U32(entry->result_destination) = entry->result_value;
    }
    if (entry->flags & 0x10) {
        announce_view_shortcut(&announced);
        dispatch_extended_view_entry_e1958(address);
    } else if (entry->callback != 0) {
        announce_view_shortcut(&announced);
        call_view_entry_callback(entry->callback, address);
    }

    if (g_ui_state_byte_41f2e4 == 0 && entry->result != 0) {
        announce_view_shortcut(&announced);
        result = entry->result;
    }
    if (!(entry->mode & 0x20))
        clear_widget_dirty(address);
    return result;
}

static void run_exit_callback_f1c58(ef_addr32 obj)
{
    if (EF_U16(obj + 0xabu) != 0 && EF_U32(obj + 0xadu) != 0) {
        guest_fn_abb00_x(obj);
        guest_callptr_eax_x(EF_U32(obj + 0xadu), (uint32_t)obj);
    }
}

/* 0xf1c58, 249 bytes. Run the leave callback of the old object and the refresh steps of the new one. */
uint32_t switch_active_object_f1c58(ef_addr32 state)
{
    ef_addr32 old_obj = EF_U32(state + 8u);
    ef_addr32 obj = EF_U32(state + 4u);
    ef_addr32 extra;
    uint8_t proceed;

    if (old_obj != 0 && obj != old_obj)
        run_exit_callback_f1c58(old_obj);
    obj = EF_U32(state + 4u);
    if (obj == 0)
        return 0;
    extra = EF_U32(state + 0x10u);
    if (extra != 0) {
        proceed = (EF_U16(extra + 0x14u) == 0 && EF_U16(extra + 0x16u) == 0 && EF_U16(extra + 8u) == 0);
        if (!proceed)
            return 0;
    }
    obj = EF_U32(state + 4u);
    if ((EF_U8(obj + 0xa7u) & 0x10u) != 0 && (EF_U8(obj + 0xc4u) & 6u) == 2)
        refresh_flagged_object_a4b08(obj);
    obj = EF_U32(state + 4u);
    if ((EF_U8(obj + 0xa8u) & 0x10u) != 0 && (EF_U8(obj + 0xc4u) & 6u) == 2)
        refresh_widget_a4b5c(obj);
    run_exit_callback_f1c58(EF_U32(state + 4u));
    return 0;
}
