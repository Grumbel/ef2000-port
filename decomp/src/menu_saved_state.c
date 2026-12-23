/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Saving, restoring and handling the state of the menus. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xa7bd4, 19 bytes. Byte 0x1371fc = 1, byte 0x1371ee = 0. */
void set_latches_1371fc(void)
{
    EF_U8(0x001371fcu) = 1;
    g_menu_presentation_disabled = 0;
}

/* 0xa7be8, 237 bytes. Handle the current key code at 0x41f833; returns 1 if consumed. */
uint32_t handle_key_a7be8(uint8_t modifier)
{
    uint32_t key = g_key_scancode;
    ef_addr32 object = g_scrolling_text_record;
    uint32_t buttons;

    if (key == 0x39u && object != 0 && EF_U8(object + 0xfu) != 0 &&
        g_scrolling_text_visible_characters < (int16_t)g_scrolling_text_total_characters)
        return 0;
    if (g_keyboard_held_keys[56] != 0 && key == 0x1fu) {
        g_parser_state_1371fb = 1;
        return 1;
    }
    if (modifier == 0 && key == 0x39u) {
        g_key_scancode = modifier;
        return 1;
    }
    if (modifier == 0 && key == 1u) {
        g_menu_presentation_disabled = 1;
        return key;
    }
    if (key == 0x19u)
        EF_U8(0x001371fdu) = 1;
    if (modifier != 0)
        return 0;
    buttons = mouse_read_buttons_ce064();
    if ((buttons & 1u) != 0)
        return 1;
    if ((buttons & 2u) != 0) {
        g_menu_presentation_disabled = 1;
        return 1;
    }
    return 0;
}

/* 0xa7df4, 41 bytes. Copy 100 dwords from 0x418e38 to 0x418fc8. */
void save_table_418e38(void)
{
    int16_t i;
    for (i = 0; i < 100; ++i)
        EF_U32(0x00418fc8u + (uint32_t)i * 4u) = EF_U32(0x00418e38u + (uint32_t)i * 4u);
}

/* 0xa7e20, 41 bytes. Copy 100 dwords from 0x418fc8 back to 0x418e38. */
void restore_table_418e38(void)
{
    int16_t i;
    for (i = 0; i < 100; ++i)
        EF_U32(0x00418e38u + (uint32_t)i * 4u) = EF_U32(0x00418fc8u + (uint32_t)i * 4u);
}

/* 0xa7e4c, 60 bytes. Copy table 0x418708 to 0x418690 for unlocked entries. */
void save_table_a7e4c(void)
{
    int16_t count = g_parser_variable_count;
    int16_t i;

    for (i = 0; i < count; i++) {
        if (EF_U8(0x0041948eu + (uint32_t)(int32_t)i) == 0)
            EF_U32(0x00418690u + (uint32_t)(int32_t)i * 4u) =
                EF_U32(0x00418708u + (uint32_t)(int32_t)i * 4u);
    }
    g_parser_variable_count = (uint16_t)count;
}

/* 0xa7e88, 60 bytes. Copy table 0x418690 back to 0x418708 for unlocked entries. */
void restore_table_a7e88(void)
{
    int16_t count = g_parser_variable_count;
    int16_t i;

    for (i = 0; i < count; i++) {
        if (EF_U8(0x0041948eu + (uint32_t)(int32_t)i) == 0)
            EF_U32(0x00418708u + (uint32_t)(int32_t)i * 4u) =
                EF_U32(0x00418690u + (uint32_t)(int32_t)i * 4u);
    }
    g_parser_variable_count = (uint16_t)count;
}

/* 0xa98d0, 48 bytes. Latch several words and dwords after 0xa7bb0. */
void save_state_a98d0(void)
{
    latch_b3f50();
    EF_U16(0x004194beu) = g_parser_group_count;
    EF_U32(0x004191f4u) = g_parser_group_head;
    EF_U32(0x004191e0u) = g_current_menu_strip;
    EF_U32(0x004191e8u) = g_script_current_instruction;
}

/* 0xa9900, 43 bytes. Reverse of 0xa98d0 (without the 0xa7bb0 call). */
void restore_state_a9900(void)
{
    g_parser_group_count = EF_U16(0x004194beu);
    g_parser_group_head = EF_U32(0x004191f4u);
    g_current_menu_strip = EF_U32(0x004191e0u);
    g_script_current_instruction = EF_U32(0x004191e8u);
}

/* 0xa9990, 47 bytes. Load the live words from a second saved set, then
 * tail-call 0xb3f50. */
uint32_t restore_state_a9990(void)
{
    g_parser_group_count = EF_U16(0x004194bcu);
    g_parser_group_head = EF_U32(0x004191d8u);
    g_current_menu_strip = EF_U32(0x004191e4u);
    g_script_current_instruction = EF_U32(0x004191f0u);
    return get_global_b3f50();
}

/* 0xa9d48, 231 bytes. Toggle between the live view state and the saved copy at 0x4195b0.. */
void toggle_view_state_a9d48(void)
{
    if (g_parser_state_1371ff == 0) {
        EF_U32(0x004195bcu) = g_script_current_instruction;
        EF_U32(0x004195b8u) = g_current_menu_strip;
        EF_U16(0x004195b6u) = (uint16_t)g_script_return_count;
        g_script_current_instruction = EF_U32(g_script_current_instruction + 1u);
        EF_U8(0x004195b4u) = g_script_branch_countdown;
        g_parser_state_1371ff = 1;
        EF_U32(0x004195b0u) = g_script_branch_target;
        save_table_a7e4c();
        save_table_418e38();
        if (g_data_on_cd != 0)
            mouse_request_de4b0();
    } else {
        g_script_current_instruction = EF_U32(0x004195bcu);
        g_current_menu_strip = EF_U32(0x004195b8u);
        g_parser_state_1371ff = 0;
        g_script_return_count = EF_U16(0x004195b6u);
        g_script_branch_countdown = EF_U8(0x004195b4u);
        g_parser_state_137201 = 1;
        g_script_branch_target = EF_U32(0x004195b0u);
        restore_table_a7e88();
        restore_table_418e38();
        if (EF_U8(0x00137208u) != 0) {
            g_script_current_instruction = EF_U32(g_script_current_instruction + 1u);
            EF_U8(0x00137208u) = 0;
            apply_request_f41c4();
        }
    }
    g_parser_state_137200 = 0;
}
