/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0xa9bfc, 209 bytes. No inputs or consumed output, six GPRs
 * preserved, plain RET. Sole caller aafb4 retains EDI and ECX.
 * Install the original ten 15-byte option buffers in their original order. */
void reset_parser_options(void)
{
    g_menu_picture_state = 0;
    g_parser_state_1371fb = 0;
    g_parser_state_419214 = 0;
    g_script_return_count = 0;
    g_parser_state_1371ed = 0;
    g_menu_picture_path_buffer = 0x0041952fu;
    g_menu_animation_interval_buffer = 0x00419502u;
    g_parser_option_buffers[3] = 0x00419511u;
    g_menu_animation_effect_buffer = 0x004194e4u;
    g_parser_variable_count = 0;
    g_menu_animation_option0 = 0x00419520u;
    g_parser_option_buffers[5] = 0x004194f3u;
    g_parser_option_buffers[8] = 0x0041953eu;
    g_parser_option_buffers[9] = 0x0041954du;
    g_parser_option_buffers[6] = 0x004194c6u;
    g_parser_option_buffers[7] = 0x004194d5u;
    latch_b3f48();
    g_script_condition_automatic = script_conditions_are_automatic();
    g_menu_presentation_disabled = 0;
    g_parser_state_1371ff = 0;
    g_parser_state_137200 = 0;
    g_parser_state_137201 = 0;
}

/* 0x9d938, 41 bytes. Free the table of quoted strings and restart the
 * resource slots. */
void reset_quoted_strings(void)
{
    EF_U8(0x00132b12u) = 0;
    g_quoted_string_table = 0;
    g_quoted_string_storage = 0;
    g_next_resource_slot = 1;
}

/* 0xa9bbc, 17 bytes. When byte 0x1371ff is zero clear byte 0x1371ee. */
void clear_latch_if_idle(void)
{
    if (g_parser_state_1371ff == 0)
        g_menu_presentation_disabled = 0;
}

/* 0xa9bd0, 25 bytes. Byte 0x137200 = 1 when 0x1371ff is set, else byte 0x1371f8 = 1. */
void request_by_state(void)
{
    if (g_parser_state_1371ff != 0)
        g_parser_state_137200 = 1;
    else
        EF_U8(0x001371f8u) = 1;
}

/* 0xa9bec, 16 bytes. Clear byte 0x1371ee, then show the splash picture
 * NAME (EAX passes through to 0xf41dc). */
void clear_latch_and_notify(ef_addr32 name)
{
    g_menu_presentation_disabled = 0;
    show_splash_picture_f41dc(name);
}
