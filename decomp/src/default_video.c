/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0xaca14, 115 bytes. No inputs, EAX scratch, other registers preserved.
 * Keep the existing symbol name; selected entries are named Plane1..3. */
void select_default_video_aca14(void)
{
    uint32_t kind;
    ef_addr32 name;
    ef_addr32 entry;
    uint16_t first;
    uint16_t second;

    if (g_default_entry_override != 0u)
        return;
    kind = g_pointer_motion_level >> 8;
    if (kind == 1u)
        name = 0x0018dc64u;
    else if (kind == 2u)
        name = 0x0018dc6cu;
    else
        name = 0x0018dc74u;
    g_cursor_index = (uint16_t)find_name_index_ca780(name);
    entry = (uint32_t)g_cursor_index * 25u;
    first = EF_U16(0x00137293u + entry);
    second = EF_U16(0x00137295u + entry);
    g_cursor_width = first;
    g_cursor_height = second;
}

/* 0xac980, 32 bytes. Store the view rectangle words 0x137950..0x137956 (EAX, EDX, EBX, ECX) and tail-call the cursor clamp 0xac7f0. */
void set_view_words_and_update(uint16_t a, uint16_t b, uint16_t c, uint16_t d)
{
    EF_U16(0x00137950u) = a;
    EF_U16(0x00137952u) = b;
    EF_U16(0x00137954u) = c;
    EF_U16(0x00137956u) = d;
    clamp_cursor_ac7f0();
}

/* 0xac9e8, 42 bytes. Set the view rectangle to the whole screen (low words of the screen width 0x15b744 and height 0x15b748) and clear the view record 0x41ec18. */
void reset_view_ac9e8(void)
{
    set_view_words_and_update(0u, 0u, EF_U16(0x0015b744u), EF_U16(0x0015b748u));
    EF_U32(0x0041ec18u) = 0u;
}
