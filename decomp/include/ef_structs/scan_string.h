/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_SCAN_STRING_H
#define EF_SCAN_STRING_H

#include "ef_types.h"

typedef struct {
    ef_addr32 read;
    ef_addr32 unget;
    ef_addr32 cursor;
    uint32_t width;
    uint8_t flags;
    uint8_t reserved[3];
} ef_scan_string;

EF_STATIC_ASSERT(scan_string_read_offset, offsetof(ef_scan_string, read) == 0);
EF_STATIC_ASSERT(scan_string_unget_offset, offsetof(ef_scan_string, unget) == 4);
EF_STATIC_ASSERT(scan_string_cursor_offset, offsetof(ef_scan_string, cursor) == 8);
EF_STATIC_ASSERT(scan_string_width_offset, offsetof(ef_scan_string, width) == 0xc);
EF_STATIC_ASSERT(scan_string_flags_offset, offsetof(ef_scan_string, flags) == 0x10);

#endif
