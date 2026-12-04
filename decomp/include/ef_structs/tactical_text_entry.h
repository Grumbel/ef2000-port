/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_TACTICAL_TEXT_ENTRY_H
#define EF_STRUCTS_TACTICAL_TEXT_ENTRY_H

#include "ef_types.h"

typedef struct EF_PACKED ef_tactical_text_entry {
    ef_addr32 destination;
    ef_addr32 prompt_pointer;
    ef_addr32 submit_callback;
    uint8_t reserved_0c[4];
    char text[42];
    int16_t y;
    int16_t x;
    uint8_t active;
} ef_tactical_text_entry;

EF_STATIC_ASSERT(tactical_text_prompt_off, offsetof(ef_tactical_text_entry, prompt_pointer) == 4);
EF_STATIC_ASSERT(tactical_text_callback_off, offsetof(ef_tactical_text_entry, submit_callback) == 8);
EF_STATIC_ASSERT(tactical_text_buffer_off, offsetof(ef_tactical_text_entry, text) == 0x10);
EF_STATIC_ASSERT(tactical_text_y_off, offsetof(ef_tactical_text_entry, y) == 0x3a);
EF_STATIC_ASSERT(tactical_text_x_off, offsetof(ef_tactical_text_entry, x) == 0x3c);
EF_STATIC_ASSERT(tactical_text_active_off, offsetof(ef_tactical_text_entry, active) == 0x3e);

#endif
