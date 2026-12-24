/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Debug counters drawn as rows of text. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x404bc, 358 bytes. Draw seven debug counters, one per text row. */
void draw_debug_counters_404bc(void)
{
    uint8_t text[0x18];
    ef_addr32 buf = ef_guest_address(text);

    latch_values_ce328(0, g_video_width - 1u, 0, g_video_height - 1u);
    store_four_dwords_17cf9c(0, g_video_width - 1u, 0, g_video_height - 1u);
    sprintf_value(buf, 0x00184270u, g_packets_sent);
    draw_shadowed_text_48c90(0x0cu, 0x0au, 0x10u, buf);
    sprintf_value(buf, 0x00184278u, g_bytes_received);
    draw_shadowed_text_48c90(0x0du, 0x0au, 0x20u, buf);
    sprintf_value(buf, 0x00184280u, g_packets_failed);
    draw_shadowed_text_48c90(0x0eu, 0x0au, 0x30u, buf);
    sprintf_value(buf, 0x0018428cu, EF_U32(0x0013582cu));
    draw_shadowed_text_48c90(0x0fu, 0x0au, 0x40u, buf);
    sprintf_value(buf, 0x001842a0u, g_packets_sent_this_cycle);
    draw_shadowed_text_48c90(0x10u, 0x0au, 0x50u, buf);
    sprintf_value(buf, 0x001842b4u, g_cycle_send_size);
    draw_shadowed_text_48c90(0x11u, 0x0au, 0x60u, buf);
    sprintf_value(buf, 0x001842c4u, g_cycle_receive_size);
    draw_shadowed_text_48c90(0x12u, 0x0au, 0x70u, buf);
}
