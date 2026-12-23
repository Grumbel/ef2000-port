/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The files of a page and their callbacks. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xabde4, 61 bytes. Run the callback of every registered 21-byte entry. */
void run_entry_callbacks_abde4(void)
{
    uint16_t i;

    for (i = 0; i < g_registered_callback_count; i++) {
        uint32_t offset = (uint32_t)i * 0x15u;

        if (EF_U32(offset + 0x0041e96du) != 0)
            guest_callptr_eax_x(EF_U32(offset + 0x0041e96du), 0);
    }
}

/* 0xac240, 162 bytes. Load a page: clear the 16 nine-byte name entries at 0x41e8d0, add NAME (with FLAG), then every name the page queued
 * (the count 0x41eec4 grows while loading); call the load hook (+9, EAX = 0, EDX = record offset) of each 21-byte callback record
 * registered since entry, run the pending callbacks and wait until no mouse button is held. */
void run_page_callbacks_ac240(ef_addr32 name, uint8_t flag)
{
    uint16_t record = g_registered_callback_count;
    uint16_t i = 0u;

    fill_bytes_b3fb0(0x0041e8d0u, 0u, 0x90u);
    g_gui_include_count = 0u;
    add_recent_file_ac2e4(name, flag);
    while (i < g_gui_include_count) {
        ef_addr32 entry = 0x0041e8d0u + (uint32_t)i * 9u;

        ++i;
        add_recent_file_ac2e4(entry, 0u);
    }
    for (; record < g_registered_callback_count; ++record) {
        uint32_t offset = (uint32_t)record * 0x15u;

        if (EF_U32(0x0041e969u + offset) != 0u)
            guest_callptr2r_x(EF_U32(0x0041e969u + offset), 0, (int32_t)offset);
    }
    run_pending_callbacks_a5abc();
    while ((uint16_t)mouse_read_buttons_ce064() != 0u) {
    }
}
