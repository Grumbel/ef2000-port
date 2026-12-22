/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0xac16c, 211 bytes. No inputs; EAX scratch, other registers preserved.
 * Call sites ac158/ac791. The two device-flag reads straddle motion polling. */
void clear_ui_state_ac16c(void)
{
    uint8_t device;

    clear_pool_ab8c4();
    clear_record_flags_ca5e4();
    g_ui_state_word_41eeb6 = 0u;
    g_ui_state_word_41eed8 = 0u;
    g_ui_state_word_41eed0 = 0u;
    g_ui_state_word_41eece = 0u;
    g_ui_state_dword_41ecd0 = 0u;
    clear_widget_table_a4e98();
    fill_bytes_b3fb0(0x0041e960u, 0u, 0x150u);
    device = g_ui_pointer_device_enabled;
    g_registered_callback_count = 0u;
    if (device != 0u)
        mouse_read_motion_ce02c(0x0041eeb0u, 0x0041eeb0u);
    device = g_ui_pointer_device_enabled;
    g_ui_state_byte_13725d = 0u;
    g_ui_state_byte_13725c = 0u;
    g_ui_state_byte_41f2e5 = 0u;
    select_video_mode_acac0(device != 0u ? 0x0018db9cu : 0x0018dba4u);
    g_ui_state_byte_41f2e4 = 1u;
    EF_U32(0x0041ec18u) = 0u;
    g_ui_state_byte_41f2de = 0u;
    g_key_scancode = 0u;
    g_ui_state_flag_41f2e6 = 0u;
    fill_bytes_b3fb0(0x0041f284u, 0u, 0x59u);
}
