/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_guest_memory.h"
#include "ef_globals.h"
#include "ef_structs/save_slot.h"
#include "ef_mem.h"

#define SCREEN_BACKGROUND   0x0018225cu
#define TITLE_LOAD          0x0018226cu
#define TITLE_SAVE          0x00182288u
#define BLANK_SECOND_NAME   0x001822a0u
#define BLANK_FIRST_NAME    0x001822a8u
#define BLANK_SUMMARY       0x001822b0u
#define SUMMARY_FORMAT      0x001822b8u
#define RETURNING_TO_DOS    0x001822c4u
#define ACTIVE_SLOT_NAME    0x001820c0u

#define KEY_QUIT            0x10u
#define KEY_ENTER           0x1cu
#define KEY_CONFIRM_DIALOG  0x2du
#define KEY_DOWN            0x71u
#define KEY_UP              0x79u

#define FIRST_ROW_Y         45
#define ROW_STEP            8
#define ROW_LAST_HIT_OFFSET 5
#define LEFT_HIT_EDGE       25
#define RIGHT_HIT_EDGE      315
#define PRIMARY_BUTTON      1u

static void draw_save_slots(uint16_t selected)
{
    char summary[200];
    ef_addr32 summary_text = ef_guest_address(summary);
    int16_t row, y;

    for (row = 0, y = FIRST_ROW_Y; row < EF_SAVE_SLOT_COUNT; ++row, y += ROW_STEP) {
        const ef_save_slot *slot = &g_save_slots[row];
        ef_addr32 second_name = BLANK_SECOND_NAME;
        ef_addr32 first_name = BLANK_FIRST_NAME;
        ef_addr32 detail = BLANK_SUMMARY;
        int16_t name_x;

        if (slot->empty == 0) {
            guest_sprintf_a4342(summary_text, SUMMARY_FORMAT,
                ef_guest_address(slot->text_01),
                ef_guest_address(slot->text_2b),
                ef_guest_address(slot->text_16));
            second_name = ef_guest_address(slot->second_name);
            first_name = ef_guest_address(slot->first_name);
            detail = summary_text;
        }
        name_x = (int16_t)(55u - text_width_dd2f4(second_name));
        draw_stat_row_275e0(name_x, y, second_name, row, selected);
        draw_stat_row_275e0(71, y, first_name, row, selected);
        draw_stat_row_275e0(106, y, detail, row, selected);
    }
}

/* 0x278c0, 1112 bytes. Draw the save/load list and handle keyboard and
 * mouse selection. A second click on the same row confirms after a redraw.
 * Active slots are protected when saving and required when loading. */
uint16_t choose_save_slot_278c0(uint8_t load)
{
    uint16_t selected = 0;
    int running = 1;
    int click_confirm = 0;
    int confirm_blank = 0;
    int confirm_active = 0;

    select_buffer_146e40();
    start_driver_c34cc(SCREEN_BACKGROUND);
    leave_scroll_mode_c39ac();
    set_param_block_dd9e4(ef_guest_address(g_save_menu_cursor_sprite),
                         ef_guest_address(g_save_menu_cursor_background),
                         4, 4, 12, 9, 0, 0);

    while (running) {
        uint32_t buttons;
        const ef_save_slot *slot;

        call_e9a24_c386c();
        draw_text_font6_dd370(0xdf, 106, 14, load ? TITLE_LOAD : TITLE_SAVE);
        draw_save_slots(selected);
        if (confirm_blank) {
            confirm_blank = 0;
            confirm_dialog_277d8((int16_t)selected);
        } else if (confirm_active) {
            confirm_active = 0;
            if (confirm_dialog_27858())
                running = 0;
            g_key_scancode = KEY_CONFIRM_DIALOG;
        } else {
            toggle_page_dc250();
            g_key_scancode = 0;
        }

        if (click_confirm)
            g_key_scancode = KEY_ENTER;
        select_buffer_15b758();
        save_and_draw_block_dd8dc();
        do {
            run_shutdown_pair_dd8d0();
            buttons = mouse_read_buttons_ce064() & PRIMARY_BUTTON;
            wait_vsync_dc2e0();
        } while (g_key_scancode == 0 && buttons == 0);
        leave_scroll_mode_c39ac();

        if (buttons != 0 && !click_confirm) {
            int16_t row, y;

            for (row = 0, y = FIRST_ROW_Y; row < EF_SAVE_SLOT_COUNT; ++row, y += ROW_STEP) {
                if (g_menu_cursor_x < LEFT_HIT_EDGE || g_menu_cursor_x > RIGHT_HIT_EDGE
                    || g_menu_cursor_y < y || g_menu_cursor_y > y + ROW_LAST_HIT_OFFSET)
                    continue;
                if (selected == (uint16_t)row)
                    click_confirm = 1;
                else
                    selected = (uint16_t)row;
                while (mouse_read_buttons_ce064() & PRIMARY_BUTTON) {
                }
                break;
            }
        }
        slot = &g_save_slots[selected];
        switch (g_key_scancode) {
        case KEY_UP:
            if (selected != 0)
                --selected;
            break;
        case KEY_DOWN:
            if (selected < EF_SAVE_SLOT_COUNT - 1)
                ++selected;
            break;
        case KEY_ENTER:
            if (slot->empty == 0) {
                int is_active = guest_strcmp(ef_guest_address(slot->second_name),
                                             ACTIVE_SLOT_NAME) == 0;
                if (load && !is_active) {
                    confirm_blank = 1;
                    break;
                }
                if (!load && is_active) {
                    confirm_active = 1;
                    break;
                }
            }
            running = 0;
            break;
        case KEY_QUIT:
            if (g_keyboard_held_keys[42])
                guest_callptr1_x(g_gui_error_hook, RETURNING_TO_DOS);
            break;
        }
        g_key_scancode = 0;
    }
    return selected;
}

/* 0xac57c, 123 bytes. Probe save files numbered from the counter at 0x13794e (name format 0x18dc48): close each one that exists and advance the counter, then hand the first free name to 0xd1c54. */
void find_free_save_slot_ac57c(void)
{
    uint8_t name[0x20];
    ef_addr32 buf = (uint32_t)(uintptr_t)name;
    int32_t h;
    guest_sprintf_a4342(buf, 0x0018dc48u, (uint32_t)EF_S16(0x0013794eu));
    h = open_slot_a7900(buf);
    while (h != -1) {
        close_handle_a7990((uint32_t)h);
        EF_U16(0x0013794eu) = (uint16_t)(EF_U16(0x0013794eu) + 1u);
        guest_sprintf_a4342(buf, 0x0018dc48u, (uint32_t)EF_S16(0x0013794eu));
        h = open_slot_a7900(buf);
    }
    guest_fn_d1c54_x(buf, 0x004195d0u, 1u);
}
