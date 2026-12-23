/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The state file and its header. */

#include "ef_abi.h"
#include "ef_globals.h"

/* 0xa1b54, 157 bytes. Create the state file and write its 12-byte header. */
void create_state_file_a1b54(ef_addr32 name, uint16_t version)
{
    uint16_t header[6];

    if (g_state_file_handle != 0xffffffffu)
        ui_report_missing_record(0x0018b374u);
    g_state_file_handle = (uint32_t)open_slot_a7948(name);
    if (g_state_file_handle == 0xffffffffu)
        ui_report_missing_record(0x0018b388u);
    header[0] = 0xc;
    header[1] = 0xb;
    header[2] = 0x1d;
    header[3] = 0x2b;
    header[4] = 0xd;
    header[5] = version;
    write_checked_a1b28((uint32_t)(uintptr_t)header, 0xc);
    g_page_load_remaining = 1;
    g_state_file_mode = 1;
}

/* 0xa1bf4, 189 bytes. Open the state file and validate its 12-byte header. */
void open_state_file_a1bf4(ef_addr32 name, uint16_t version)
{
    uint16_t header[6];

    if (g_state_file_handle != 0xffffffffu)
        ui_report_missing_record(0x0018b374u);
    g_state_file_handle = (uint32_t)open_slot_a7900(name);
    if (g_state_file_handle == 0xffffffffu) {
        g_page_load_remaining = 0xffffffffu;
        return;
    }
    read_checked_a1afc((uint32_t)(uintptr_t)header, 0xc);
    if (header[0] != 0xc || header[1] != 0xb || header[2] != 0x1d || header[3] != 0x2b
        || header[4] != 0xd || header[5] != version) {
        close_log_handle_a1cb4();
        g_page_load_remaining = 0xffffffffu;
        return;
    }
    read_checked_a1afc(0x00417160u, 4);
    g_state_file_mode = 2;
}
