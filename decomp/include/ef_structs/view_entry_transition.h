/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_VIEW_ENTRY_TRANSITION_H
#define EF_STRUCTS_VIEW_ENTRY_TRANSITION_H

#include "ef_types.h"

typedef struct EF_PACKED ef_view_entry {
    uint8_t reserved_00[4];
    uint16_t width;
    uint8_t reserved_06[4];
    uint16_t selection;
    uint16_t event_flags;
    uint8_t reserved_0e[6];
    uint16_t first_word_mask;
    uint16_t second_word_mask;
    uint8_t reserved_18[5];
    uint8_t flags;
    uint8_t reserved_1e[3];
    ef_addr32 next;
    uint8_t reserved_25[2];
    ef_addr32 edit_text;
    uint16_t edit_x;
    int16_t edit_y;
    uint16_t edit_inner_width;
    uint8_t reserved_31[12];
    uint16_t edit_limit;
    uint8_t reserved_3f[0x11];
    uint8_t owner_id;
    uint8_t reserved_51[0x1c];
    ef_addr32 result;
    ef_addr32 callback;
    ef_addr32 result_destination;
    uint32_t result_value;
    uint8_t reserved_7d[0x0e];
    uint8_t kind;
    uint8_t mode;
    uint8_t reserved_8d[0x0c];
    uint8_t shortcut;
} ef_view_entry;

EF_STATIC_ASSERT(view_entry_width_off, offsetof(ef_view_entry, width) == 4);
EF_STATIC_ASSERT(view_entry_edit_text_off, offsetof(ef_view_entry, edit_text) == 0x27);
EF_STATIC_ASSERT(view_entry_edit_x_off, offsetof(ef_view_entry, edit_x) == 0x2b);
EF_STATIC_ASSERT(view_entry_edit_y_off, offsetof(ef_view_entry, edit_y) == 0x2d);
EF_STATIC_ASSERT(view_entry_edit_inner_width_off, offsetof(ef_view_entry, edit_inner_width) == 0x2f);
EF_STATIC_ASSERT(view_entry_edit_limit_off, offsetof(ef_view_entry, edit_limit) == 0x3d);
EF_STATIC_ASSERT(view_entry_owner_off, offsetof(ef_view_entry, owner_id) == 0x50);
EF_STATIC_ASSERT(view_entry_selection_off, offsetof(ef_view_entry, selection) == 0x0a);
EF_STATIC_ASSERT(view_entry_event_flags_off, offsetof(ef_view_entry, event_flags) == 0x0c);
EF_STATIC_ASSERT(view_entry_first_mask_off, offsetof(ef_view_entry, first_word_mask) == 0x14);
EF_STATIC_ASSERT(view_entry_second_mask_off, offsetof(ef_view_entry, second_word_mask) == 0x16);
EF_STATIC_ASSERT(view_entry_flags_off, offsetof(ef_view_entry, flags) == 0x1d);
EF_STATIC_ASSERT(view_entry_next_off, offsetof(ef_view_entry, next) == 0x21);
EF_STATIC_ASSERT(view_entry_shortcut_off, offsetof(ef_view_entry, shortcut) == 0x99);
EF_STATIC_ASSERT(view_entry_result_off, offsetof(ef_view_entry, result) == 0x6d);
EF_STATIC_ASSERT(view_entry_callback_off, offsetof(ef_view_entry, callback) == 0x71);
EF_STATIC_ASSERT(view_entry_destination_off, offsetof(ef_view_entry, result_destination) == 0x75);
EF_STATIC_ASSERT(view_entry_value_off, offsetof(ef_view_entry, result_value) == 0x79);
EF_STATIC_ASSERT(view_entry_kind_off, offsetof(ef_view_entry, kind) == 0x8b);
EF_STATIC_ASSERT(view_entry_mode_off, offsetof(ef_view_entry, mode) == 0x8c);

typedef struct ef_view_entry_transition {
    uint32_t reserved_00;
    ef_addr32 current_window;
    ef_addr32 previous_window;
    uint32_t reserved_0c;
    ef_addr32 current;
    ef_addr32 previous;
} ef_view_entry_transition;

EF_STATIC_ASSERT(view_transition_current_window_off, offsetof(ef_view_entry_transition, current_window) == 4);
EF_STATIC_ASSERT(view_transition_previous_window_off, offsetof(ef_view_entry_transition, previous_window) == 8);
EF_STATIC_ASSERT(view_transition_current_off, offsetof(ef_view_entry_transition, current) == 0x10);
EF_STATIC_ASSERT(view_transition_previous_off, offsetof(ef_view_entry_transition, previous) == 0x14);

#endif
