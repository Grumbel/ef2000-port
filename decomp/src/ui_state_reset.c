/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0xac0e0, 139 bytes. No inputs, EAX scratch, six other registers
 * preserved, plain RET. Caller sites 84c96 and 84cac. */
void reset_ui_state_ac0e0(void)
{
    if (flag_is_one_15f930() != 0u)
        reset_engine_e4264();
    init_pattern_display_e4188();
    init_pool_ab8e0(100000u);
    latch_c382c();
    load_record_file_ca200(0x0018db90u);
    g_text_style_bitmap = g_ui_style_bitmap_source;
    build_glyph_runs_e17f8();
    g_ui_reset_state = 0u;
    /* Original signed halves truncate toward zero before subtracting one. */
    g_ui_cursor_x = (uint16_t)((int32_t)g_video_width / 2 - 1);
    g_ui_cursor_y = (uint16_t)((int32_t)g_video_height / 2 - 1);
    g_ui_reset_flag = 1u;
    clear_ui_state_ac16c();
    g_key_scancode = 0u;
    g_ui_state_flag_41f2e6 = 0u;
}
