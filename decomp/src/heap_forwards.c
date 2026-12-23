/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Calls that forward to the heap functions. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x9d088. Free a text stream (0xc3f80). */
uint32_t free_text_stream(uint32_t a)
{
    return guest_tail_c3f80(a);
}

/* 0xc3f70. Allocate SIZE bytes from the C heap (0xfc795); 0 when there is no
 * room. */
uint32_t c_malloc(uint32_t a)
{
    return guest_tail_fc795(a);
}

/* 0xc3f78. Copy a string into the C heap (0xfc354). */
uint32_t c_strdup(uint32_t a)
{
    return guest_tail_fc354(a);
}

/* 0xc3f80. Free a block of the C heap (0xfa9d2). */
uint32_t c_free(uint32_t a)
{
    return guest_tail_fa9d2(a);
}

/* 0xcc768. Free a block from 0xcc6c0 or 0xcc744 (0xc3f80). */
uint32_t free_checked(uint32_t a)
{
    return guest_tail_c3f80(a);
}

/* 0x10d1f4, 9 bytes. */
uint32_t block_start_10d1f4(ef_addr32 block)
{
    return ((EF_U32(block - 4u) & 0xfffffffeu)) - 4u;
}

/* 0x11c0a4. Allocate AL units of 64 bytes from the C heap (0xc3f70). */
uint32_t allocate_64_byte_units(uint32_t a)
{
    return guest_tail_c3f70((a & 0xffu) << 6);
}
