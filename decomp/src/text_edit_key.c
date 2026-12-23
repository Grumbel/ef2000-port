/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

enum {
    text_edit_uppercase = 1u,
    text_edit_explicit_shift = 2u,
    text_edit_shift_bit = 0x8000u
};

enum {
    edit_key_escape = 1,
    edit_key_backspace = 0x0e,
    edit_key_enter = 0x1c,
    edit_key_control = 0x1d,
    edit_key_left_shift = 0x2a,
    edit_key_right_shift = 0x36,
    edit_key_alt = 0x38,
    edit_key_delete = 0x70,
    edit_key_page_up = 0x71,
    edit_key_end = 0x72,
    edit_key_home = 0x73,
    edit_key_insert = 0x74,
    edit_key_left = 0x75,
    edit_key_down = 0x76,
    edit_key_up = 0x77,
    edit_key_right = 0x78,
    edit_key_page_down = 0x79
};

static void delete_editor_character(void)
{
    ef_addr32 position = g_text_edit_state.text + EF_U32(g_text_edit_state.caret);

    copy_string_9d749(position, position + 1u);
}

static void type_editor_character(uint8_t character)
{
    ef_addr32 position;
    uint32_t caret;

    if (strlen_ds(g_text_edit_state.text) >= g_text_edit_state.limit || character == 0)
        return;

    caret = EF_U32(g_text_edit_state.caret);
    position = g_text_edit_state.text + caret;
    if (EF_U32(g_text_edit_state.insert_mode) != 0)
        guest_memmove_109e6f(position + 1u, position, g_text_edit_state.limit - caret);
    else if (EF_U8(position) == 0)
        EF_U8(position + 1u) = 0;
    EF_U8(position) = character;
    if (strlen_ds(g_text_edit_state.text) > EF_U32(g_text_edit_state.caret))
        ++EF_U32(g_text_edit_state.caret);
}

/* 0xe6144, 700 bytes. Apply a scan code to the configured text buffer. */
uint32_t edit_buffer_key_e6144(uint32_t key)
{
    int shifted;
    uint8_t character;

    if (g_text_edit_state.options & text_edit_explicit_shift) {
        shifted = (key & text_edit_shift_bit) != 0;
        key &= ~text_edit_shift_bit;
    } else {
        shifted = g_keyboard_held_keys[edit_key_left_shift] ||
                  g_keyboard_held_keys[edit_key_right_shift];
    }

    switch (key) {
    case edit_key_escape:
        return 2;
    case edit_key_enter:
        return 1;
    case edit_key_backspace:
        if (EF_U32(g_text_edit_state.caret) != 0) {
            --EF_U32(g_text_edit_state.caret);
            delete_editor_character();
        }
        break;
    case edit_key_delete:
        delete_editor_character();
        break;
    case edit_key_left:
        if (EF_U32(g_text_edit_state.caret) != 0)
            --EF_U32(g_text_edit_state.caret);
        break;
    case edit_key_right:
        if (strlen_ds(g_text_edit_state.text) > EF_U32(g_text_edit_state.caret))
            ++EF_U32(g_text_edit_state.caret);
        break;
    case edit_key_home:
        EF_U32(g_text_edit_state.caret) = 0;
        break;
    case edit_key_end:
        EF_U32(g_text_edit_state.caret) = strlen_ds(g_text_edit_state.text);
        break;
    case edit_key_insert:
        EF_U8(g_text_edit_state.insert_mode) ^= 1u;
        break;
    case edit_key_control:
    case edit_key_left_shift:
    case edit_key_right_shift:
    case edit_key_alt:
    case edit_key_page_up:
    case edit_key_down:
    case edit_key_up:
    case edit_key_page_down:
        break;
    default:
        character = shifted ? g_shifted_scancode_ascii[g_key_scancode] :
                              g_scancode_ascii[g_key_scancode];
        if (g_text_edit_state.options & text_edit_uppercase)
            character = (uint8_t)to_upper_ascii(character);
        type_editor_character(character);
        break;
    }
    return 0;
}

/* 0xe6120, 35 bytes. Store five scalar settings. */
void set_settings_e6120(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t stack_e)
{
    g_text_edit_state.text = a;
    g_text_edit_state.caret = b;
    g_text_edit_state.insert_mode = c;
    g_text_edit_state.limit = d;
    g_text_edit_state.options = stack_e;
}
