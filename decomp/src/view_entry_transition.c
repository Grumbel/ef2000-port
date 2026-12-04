/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_structs/view_entry_transition.h"

#ifdef __WATCOMC__
typedef void (*view_entry_callback)(ef_addr32);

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
        ((view_entry_callback)entry->callback)(address);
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
#endif
