/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0xa9bfc, 209 bytes. No inputs or consumed output, six GPRs
 * preserved, plain RET. Sole caller aafb4 retains EDI and ECX.
 * Install the original ten 15-byte option buffers in their original order. */
void reset_key_tables_a9bfc(void)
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
    g_script_condition_automatic = return_true_3ce2c();
    g_menu_presentation_disabled = 0;
    g_parser_state_1371ff = 0;
    g_parser_state_137200 = 0;
    g_parser_state_137201 = 0;
}
