/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0xdbdd0, 88 bytes. Advance the parser cursor past spaces and report
 * nonempty, non-comment lines through the original cdecl error callback. */
void env_blank_line_dbdd0(void)
{
    ef_addr32 cursor = g_level_text_line_start;
    uint8_t first;
    char message[100];

    while ((first = EF_U8(cursor)) == ' ')
        ++cursor;
    g_level_text_line_start = cursor;
    if (first != ';' && first != '\n' && first != 0u) {
        ef_addr32 buffer = ef_guest_address(message);
        guest_sprintf_a4342(buffer, 0x190448u, cursor);
        guest_callptr1_x(g_gui_error_hook, buffer);
    }
}
