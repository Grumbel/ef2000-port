/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0xa7510, 119 bytes. Copy a text into the buffer of an icon; one that has none yet gets
 * a new one of the size of the text. A longer text is an error. */
void store_icon_text(ef_addr32 icon, ef_addr32 name)
{
    uint32_t length, capacity;
    ef_addr32 buffer;

    if (name == 0u)
        name = 0x0018d1f4u;
    if (EF_ICON(icon)->text == 0u) {
        length = strlen_ds(name);
        EF_ICON(icon)->text_length = (uint16_t)length;
        /* Allocation uses the stored low word, not the full length. */
        capacity = EF_ICON(icon)->text_length;
        buffer = alloc_zeroed_ab840(capacity + 1u);
        EF_ICON(icon)->text = buffer;
        if (buffer == 0u)
            guest_callptr2_x(g_gui_error_hook, 0x0018d1f8u, name);
    } else {
        capacity = EF_ICON(icon)->text_length;
        length = strlen_ds(name);
        if (length > capacity) {
            buffer = EF_ICON(icon)->text;
            guest_callptr4c_x(g_gui_error_hook, 0x0018d234u,
                             EF_ICON_NAME(icon), name, buffer);
        }
    }
    /* ORIGINAL BUG: an error callback that returns still permits the
     * unchecked copy, including after failed allocation or overflow. */
    copy_string_9d749(EF_ICON(icon)->text, name);
}
