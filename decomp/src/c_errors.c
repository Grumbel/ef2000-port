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
