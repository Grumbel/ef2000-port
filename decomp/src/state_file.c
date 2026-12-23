/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The state file and its header. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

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

/* 0xa1afc, 41 bytes. Read from the stream and abort if the count is short. */
void read_checked_a1afc(uint32_t buffer, uint32_t count)
{
    if (guest_fn_a79d4_ret(g_state_file_handle, count, buffer) != count)
        ui_report_missing_record(0x0018b348u);
}

/* 0xa1b28, 41 bytes. Write to the stream and abort if the count is short. */
void write_checked_a1b28(uint32_t buffer, uint32_t count)
{
    if (guest_fn_a7a1c_ret(g_state_file_handle, count, buffer) != count)
        ui_report_missing_record(0x0018b35cu);
}

/* 0xa1cb4, 76 bytes. Close the log handle at 0x132b18 (writing a -1 marker first when 0x132b1c is 1) and mark it closed. */
void close_log_handle_a1cb4(void)
{
    if (g_state_file_handle == 0xffffffffu)
        return;
    if (g_state_file_mode == 1u) {
        g_page_load_remaining = 0xffffffffu;
        write_checked_a1b28(0x00417160u, 4u);
    }
    close_handle_a7990(g_state_file_handle);
    g_state_file_handle = 0xffffffffu;
}
