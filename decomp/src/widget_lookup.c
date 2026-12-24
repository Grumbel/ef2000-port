/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Finding widgets by name. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xa4678, 82 bytes. Find the registered entry whose name equals key, or 0. */
ef_addr32 lookup_gui_window(ef_addr32 key)
{
    uint16_t i;

    for (i = 1; i <= g_gui_windows_counted; i++) {
        ef_addr32 entry = EF_U32(0x0041edfcu + (uint32_t)i * 4u);

        if (entry != 0 && (uint32_t)ascii_stricmp_9d524(entry, key) == 0)
            return entry;
    }
    return 0;
}

/* 0xa46cc, 35 bytes. Look up a named object or abort. */
ef_addr32 find_gui_window(ef_addr32 name)
{
    ef_addr32 object = lookup_gui_window(name);

    if (object == 0)
        guest_fatal_arg(0x0018cf9cu, name);
    return object;
}

/* 0xa788c, 45 bytes. Find the child control of a widget whose name equals key. */
ef_addr32 lookup_gui_icon(ef_addr32 widget, ef_addr32 key)
{
    ef_addr32 child = EF_U32(widget + 0x91u);

    while (child != 0) {
        if ((uint32_t)ascii_stricmp_9d524(child + 0x3fu, key) == 0)
            return child;
        child = EF_U32(child + 0x21u);
    }
    return 0;
}

/* 0xa78bc, 61 bytes. Find a widget by name in a root or abort. */
ef_addr32 find_gui_icon(ef_addr32 root, ef_addr32 name)
{
    ef_addr32 widget;

    if (root == 0)
        guest_fatal_arg(0x0018d4c0u, name);
    widget = lookup_gui_icon(root, name);
    if (widget == 0)
        guest_report_parser_enum_error(0x0018d4f8u, name, root);
    return widget;
}

/* 0xa75fc, 8 bytes. */
uint32_t get_icon_text(ef_addr32 object)
{
    if (object == 0)
        return object;
    return EF_U32(object + 0x27u);
}
