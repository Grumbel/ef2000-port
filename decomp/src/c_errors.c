/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The error variables and limits of the C library. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xe2fd5, 6 bytes. */
uint32_t get_address_e2fd5(void)
{
    return 0x0015f76cu;
}

/* 0xeb24e, 11 bytes. Set the 0x17d400 limit to 0x8000. */
void set_limit_eb24e(void)
{
    EF_U32(0x0017d400u) = 0x8000u;
}

/* 0xebd30, 6 bytes. */
uint32_t get_address_ebd30(void)
{
    return 0x00484484u;
}

/* 0xebd36, 6 bytes. */
uint32_t get_address_ebd36(void)
{
    return 0x00484480u;
}

/* 0xebe79, 7 bytes. Report error code 14. */
void report_error_14_ebe79(void)
{
    guest_fn_ebe6d(0xe);
}

/* 0xebe6d, 12 bytes. Store EAX through the pointer returned by 0xebd30. */
void store_through_ebd30(uint32_t value)
{
    ef_addr32 slot = guest_fn_ebd30(value);
    EF_U32(slot) = value;
}

/* 0xebe90, 12 bytes. As 0xebe6d with 0xebd36. */
void store_through_ebd36(uint32_t value)
{
    ef_addr32 slot = guest_fn_ebd36(value);
    EF_U32(slot) = value;
}

/* 0x1101e8, 102 bytes. Store the low DOS error byte at 0x484480, translate through the signed-byte table at 0x17d5a8 (or use the high byte for extended errors), then store errno at 0x484484. Always returns -1. */
int32_t report_dos_error_1101e8(uint32_t code)
{
    uint8_t lo = (uint8_t)code;
    uint8_t idx = lo;
    uint32_t out;
    store_through_ebd36(lo);
    if (code < 0x100u) {
        if (g_dos_error_version >= 3u) {
            if (lo == 0x50u)
                idx = 0x0eu;
            else if (lo >= 0x22u)
                idx = 0x13u;
            else if (lo >= 0x20u)
                idx = 0x05u;
        }
        if (idx > 0x13u)
            idx = 0x13u;
        out = (uint32_t)(int32_t)(int8_t)EF_U8(0x0017d5a8u + idx);
    } else {
        out = (code >> 8) & 0xffu;
    }
    store_through_ebd30(out);
    return -1;
}
