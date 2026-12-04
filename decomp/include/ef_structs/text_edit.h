/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_TEXT_EDIT_H
#define EF_STRUCTS_TEXT_EDIT_H

#include "ef_types.h"

typedef struct ef_text_edit_state {
    uint32_t options;
    ef_addr32 text;
    ef_addr32 caret;
    uint32_t limit;
    ef_addr32 insert_mode;
} ef_text_edit_state;

EF_STATIC_ASSERT(text_edit_options_off, offsetof(ef_text_edit_state, options) == 0);
EF_STATIC_ASSERT(text_edit_text_off, offsetof(ef_text_edit_state, text) == 4);
EF_STATIC_ASSERT(text_edit_caret_off, offsetof(ef_text_edit_state, caret) == 8);
EF_STATIC_ASSERT(text_edit_limit_off, offsetof(ef_text_edit_state, limit) == 12);
EF_STATIC_ASSERT(text_edit_insert_mode_off, offsetof(ef_text_edit_state, insert_mode) == 16);
EF_STATIC_ASSERT(text_edit_size, sizeof(ef_text_edit_state) == 20);

#endif
