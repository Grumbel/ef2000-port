/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Classes of keyboard scan codes. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xbeb20, 353 bytes. Map a keyboard scan code to the 1..23 index of the matching function key, 0 for none. */
uint32_t scan_code_to_function_key_beb20(uint8_t code)
{
    switch (code) {
    case 0x39: return 1;
    case 0x49: return 2;
    case 0x56: return 3;
    case 0x26: return 4;
    case 0x0b: return 5;
    case 0x13: return 6;
    case 0x05: return 7;
    case 0x2b: return 8;
    case 0x44: return 9;
    case 0x45: return 10;
    case 0x46: return 11;
    case 0x47: return 12;
    case 0x4f: return 13;
    case 0x1d: return 14;
    case 0x00: return 15;
    case 0x57: return 16;
    case 0x58: return 17;
    case 0x59: return 18;
    case 0x65: return 19;
    case 0x66: return 20;
    case 0x67: return 21;
    case 0x68: return 22;
    case 0x69: return 23;
    default: return 0;
    }
}

/* 0xcbd30, 451 bytes. Weight for a scan code (0 when unmapped); the original is a binary decision tree. */
uint8_t scan_code_weight_cbd30(uint8_t code)
{
    static const uint8_t ranges[][3] = {
        {0x1, 0x1, 95},
        {0x2, 0x4, 100},
        {0x6, 0x6, 100},
        {0x7, 0x7, 85},
        {0x8, 0x9, 90},
        {0xa, 0xa, 100},
        {0xc, 0xd, 95},
        {0xe, 0xe, 50},
        {0xf, 0xf, 40},
        {0x10, 0x10, 50},
        {0x11, 0x11, 100},
        {0x12, 0x12, 50},
        {0x14, 0x18, 100},
        {0x19, 0x1b, 95},
        {0x1c, 0x1c, 50},
        {0x1e, 0x1e, 40},
        {0x1f, 0x1f, 95},
        {0x20, 0x20, 40},
        {0x21, 0x21, 95},
        {0x22, 0x22, 50},
        {0x23, 0x25, 40},
        {0x27, 0x27, 95},
        {0x28, 0x28, 60},
        {0x29, 0x2a, 100},
        {0x2c, 0x2d, 40},
        {0x2e, 0x2e, 100},
        {0x2f, 0x2f, 85},
        {0x30, 0x30, 50},
        {0x32, 0x32, 90},
        {0x33, 0x33, 95},
        {0x34, 0x34, 90},
        {0x35, 0x35, 100},
        {0x36, 0x36, 95},
        {0x37, 0x37, 100},
        {0x3a, 0x41, 95},
        {0x42, 0x42, 85},
        {0x43, 0x43, 95},
        {0x4a, 0x4a, 40},
        {0x4b, 0x4d, 100},
        {0x4e, 0x4e, 60},
        {0x50, 0x51, 60},
        {0x53, 0x53, 50},
        {0x5a, 0x5b, 60},
        {0x5c, 0x64, 85},
        {0x65, 0x66, 100},
        {0x68, 0x68, 100},
    };
    uint32_t i;

    for (i = 0; i < sizeof(ranges) / sizeof(ranges[0]); i++) {
        if (code >= ranges[i][0] && code <= ranges[i][1])
            return ranges[i][2];
    }
    return 0;
}

/* 0xa60, 57 bytes. First key code with a pending request, else the default 0x3f. */
uint32_t find_pending_key_a60(void)
{
    uint32_t code;

    for (code = 0x80; code < 0xd0; code++)
        if (request_returns_cf_a00(code) != 0)
            return code;
    for (code = 0x60; code < 0x67; code++)
        if (request_returns_cf_a00(code) != 0)
            return code;
    return 0x3f;
}

/* 0xcc8e0, 3 bytes. Returns the ESC scan code. */
uint8_t return_esc_cc8e0(void)
{
    return 0x1b;
}

/* 0xfaa30, 202 bytes. Map a scan code to a key class, 0 if unmapped. */
uint8_t scan_code_class_faa30(uint8_t code)
{
    switch (code) {
    case 0x00: case 0x39: case 0x47: case 0x57: case 0x58:
        return 7;
    case 0x05: case 0x0b: case 0x13: case 0x1d: case 0x26: case 0x2b:
    case 0x49: case 0x4f: case 0x56: case 0x59:
        return 0xa;
    case 0x31:
        return 6;
    case 0x44: case 0x45: case 0x46:
        return 0xb;
    case 0x65:
        return 5;
    case 0x66:
        return 0x12;
    case 0x67:
        return 0x13;
    case 0x68: case 0x69:
        return 9;
    default:
        return 0;
    }
}
