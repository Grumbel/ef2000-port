/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/view_entry_transition.h"

#ifdef __WATCOMC__
typedef void (*view_edit_callback)(ef_addr32);

static void position_edit_caret(ef_view_entry *entry, int16_t origin, int16_t left,
                                int16_t right, uint8_t font, int16_t length,
                                int clamp_left)
{
    int32_t x = origin + entry->edit_x + text_width_e1df0(entry->edit_text, length, font);
    int32_t end;

    g_pointer_x = (int16_t)x;
    end = g_pointer_x + g_selected_entry_field21;
    if (end >= right) {
        entry->edit_x = (uint16_t)(entry->edit_x - (end - right));
        g_pointer_x = (int16_t)(right - g_selected_entry_field21);
    } else if (clamp_left && g_pointer_x < left) {
        entry->edit_x = (uint16_t)(entry->edit_x + (left - g_pointer_x));
        g_pointer_x = left;
    }
}

static void wait_for_edit_key(void)
{
    const volatile uint8_t *scancode = &g_key_scancode;

    g_key_scancode = 0;
    while (*scancode == 0) {
        run_entry_callbacks_abde4();
        present_frame_c9fc4();
    }
}

/* 0xe1958, 956 bytes. Edit the text in a view entry and restore the UI state. */
void dispatch_extended_view_entry_e1958(ef_addr32 address)
{
    ef_view_entry *entry = ef_guest_memory_ptr(address);
    char original_text[132];
    uint32_t insert_mode = 0;
    uint32_t caret_index;
    uint32_t previous_insert_mode = 0;
    uint8_t status;
    uint8_t font = entry->kind >> 4;
    int16_t previous_ui_x;
    int16_t previous_ui_y;
    uint8_t previous_named_entry;
    uint8_t previous_override;
    uint16_t previous_edit_x;
    int16_t origin;
    int16_t left;
    int16_t right;

    if (!entry->edit_text)
        return;

    copy_string_9d749((ef_addr32)(uintptr_t)original_text, entry->edit_text);
    caret_index = strlen_ds(entry->edit_text);
    poll_pointer_device_ac854();
    previous_ui_x = g_ui_cursor_x;
    previous_ui_y = g_ui_cursor_y;
    previous_named_entry = (uint8_t)g_named_entry_enabled;
    previous_override = (uint8_t)g_default_entry_override;
    previous_edit_x = entry->edit_x;
    select_video_mode_acac0((ef_addr32)(uintptr_t)g_view_edit_overwrite_mode);
    place_window_element_e59cc(g_widget_pointer_table[entry->owner_id], address);

    g_pointer_y = (int16_t)(g_element_clip_y + entry->edit_y + read_table_e192c(font) - 3);
    origin = g_element_rect_x;
    left = g_element_clip_x;
    right = (int16_t)(left + g_element_clip_w);
    position_edit_caret(entry, origin, left, right, font, (int16_t)caret_index, 0);
    draw_widget_a6d00(address);

    do {
        wait_for_edit_key();
        status = (uint8_t)reset_with_saved_byte_109070(entry->edit_text,
                                                      (ef_addr32)(uintptr_t)&caret_index,
                                                      (ef_addr32)(uintptr_t)&insert_mode,
                                                      entry->edit_limit);
        if (insert_mode != previous_insert_mode) {
            previous_insert_mode = insert_mode;
            select_video_mode_acac0((ef_addr32)(uintptr_t)(insert_mode != 0 ?
                                    g_view_edit_insert_mode : g_view_edit_overwrite_mode));
        }
        update_widget_metrics_a63c0(address);
        if (entry->edit_inner_width < (int32_t)entry->width - 2) {
            compute_box_padding_a66cc(address, 0);
            draw_widget_a6d00(address);
            g_pointer_x = (int16_t)(origin + entry->edit_x +
                text_width_e1df0(entry->edit_text, (int16_t)caret_index, font));
        } else {
            position_edit_caret(entry, origin, left, right, font, (int16_t)caret_index, 1);
            draw_widget_a6d00(address);
        }
    } while (status == 0);

    if (status == 2) {
        copy_string_9d749(entry->edit_text, (ef_addr32)(uintptr_t)original_text);
        entry->edit_x = previous_edit_x;
    }
    clear_widget_dirty(address);
    poll_pointer_device_ac854();
    g_ui_cursor_x = previous_ui_x;
    g_ui_cursor_y = previous_ui_y;
    g_named_entry_enabled = previous_named_entry;
    g_default_entry_override = previous_override;
    select_default_video_aca14();
    if (status != 2 && entry->callback != 0)
        ((view_edit_callback)entry->callback)(address);
    g_key_scancode = 0;
}
#endif
