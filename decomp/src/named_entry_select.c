/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0xacac0, 166 bytes. EAX name; other registers preserved, plain RET.
 * Retain the existing symbol name; this selects a named table entry. */
void select_video_mode_acac0(ef_addr32 name)
{
    ef_addr32 entry;

    if (ascii_stricmp_9d524(name, 0x0018dc7cu) == 0) {
        g_named_entry_enabled = 0u;
        g_default_entry_override = 1u;
        g_selected_named_entry = (uint16_t)find_name_index_ca780(name);
    } else if (ascii_stricmp_9d524(name, 0x0018dc84u) == 0) {
        g_named_entry_enabled = 1u;
        g_default_entry_override = 0u;
        select_default_video_aca14();
    } else {
        g_named_entry_enabled = 1u;
        g_default_entry_override = 1u;
        g_selected_named_entry = (uint16_t)find_name_index_ca780(name);
    }
    entry = (uint32_t)g_selected_named_entry * 25u;
    /* Unlike aca14, this stores the first word before reading the second. */
    g_selected_entry_field21 = EF_U16(0x00137293u + entry);
    g_selected_entry_field23 = EF_U16(0x00137295u + entry);
}
