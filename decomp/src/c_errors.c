/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The error variables and limits of the C library. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xe2fd5, 6 bytes. Address of the seed of the random generator (0xe2fdb). */
uint32_t random_seed_address(void)
{
    return 0x0015f76cu;
}

/* 0xeb24e, 11 bytes. Set the 0x17d400 limit to 0x8000. */
void set_limit_eb24e(void)
{
    EF_U32(0x0017d400u) = 0x8000u;
}

/* 0xebd30, 6 bytes. Address of errno. */
uint32_t errno_address(void)
{
    return 0x00484484u;
}

/* 0xebd36, 6 bytes. Address of the DOS error number. */
uint32_t doserrno_address(void)
{
    return 0x00484480u;
}

/* 0xebe79, 7 bytes. Report error code 14. */
void report_error_14_ebe79(void)
{
    guest_fn_ebe6d(0xe);
}

/* 0xebe6d, 12 bytes. Set errno. */
void set_errno(uint32_t value)
{
    ef_addr32 slot = guest_fn_ebd30(value);
    EF_U32(slot) = value;
}

/* 0xebe90, 12 bytes. Set the DOS error number. */
void set_doserrno(uint32_t value)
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
    set_doserrno(lo);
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
    set_errno(out);
    return -1;
}
