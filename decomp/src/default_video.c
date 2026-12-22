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
    kind = g_default_entry_kind_state >> 24;
    if (kind == 1u)
        name = 0x0018dc64u;
    else if (kind == 2u)
        name = 0x0018dc6cu;
    else
        name = 0x0018dc74u;
    g_selected_named_entry = (uint16_t)find_name_index_ca780(name);
    entry = (uint32_t)g_selected_named_entry * 25u;
    first = EF_U16(0x00137293u + entry);
    second = EF_U16(0x00137295u + entry);
    g_selected_entry_field21 = first;
    g_selected_entry_field23 = second;
}
