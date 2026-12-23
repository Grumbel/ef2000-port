/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Files of a directory. */

#include "ef_abi.h"
#include "ef_globals.h"

/* 0x32de8, 120 bytes. List the files matching a path and mask into the 13-byte name table; returns the count. */
int32_t list_directory_names_32de8(ef_addr32 path, ef_addr32 mask)
{
    char buf[0x50];
    uint8_t dta[0x2c];
    ef_addr32 table = 0x0019e5f0u;
    int32_t count = 0;

    guest_string_copy((uint32_t)(uintptr_t)buf, path);
    guest_string_append((uint32_t)(uintptr_t)buf, mask);
    if (guest_fn_decde_x((uint32_t)(uintptr_t)buf, 0, (uint32_t)(uintptr_t)dta) == 0) {
        do {
            if (dta[0x1e] != 0x2e) {
                guest_string_copy(table, (uint32_t)(uintptr_t)&dta[0x1e]);
                count++;
                table += 13u;
            }
        } while (guest_fn_decfb_x((uint32_t)(uintptr_t)dta) == 0);
    }
    guest_fn_dedde_x(0x0019e5f0u, (uint32_t)count, 13, 0x00032de0u);
    return count;
}

/* 0x8b684, 89 bytes. Start (mode 1) or continue a directory scan; returns 1 when no more entries. */
uint8_t scan_directory_entry_8b684(int16_t mode, ef_addr32 name, ef_addr32 suffix, ef_addr32 buf)
{
    uint16_t r;

    if (mode == 1) {
        guest_string_copy(buf, name);
        guest_string_append(buf, suffix);
        r = (uint16_t)guest_fn_decde_x(buf, 0, 0x0020f434u);
    } else {
        r = (uint16_t)guest_fn_decfb_x(0x0020f434u);
    }
    if (r == 0) {
        guest_string_copy(buf, name);
        guest_string_append(buf, 0x0020f452u);
    }
    return r == 0;
}
