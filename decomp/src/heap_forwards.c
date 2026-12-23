/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Calls that forward to the heap functions. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x9d088, tail jump. Forward to 0xc3f80. */
uint32_t tail_jump_9d088(uint32_t a)
{
    return guest_tail_c3f80(a);
}

/* 0xc3f70, tail jump. Forward to 0xfc795. */
uint32_t tail_jump_c3f70(uint32_t a)
{
    return guest_tail_fc795(a);
}

/* 0xc3f78, tail jump. Forward to 0xfc354. */
uint32_t tail_jump_c3f78(uint32_t a)
{
    return guest_tail_fc354(a);
}

/* 0xc3f80, tail jump. Forward to 0xfa9d2. */
uint32_t tail_jump_c3f80(uint32_t a)
{
    return guest_tail_fa9d2(a);
}

/* 0xcc768, tail jump. Forward to 0xc3f80. */
uint32_t tail_jump_cc768(uint32_t a)
{
    return guest_tail_c3f80(a);
}

/* 0x10d1f4, 9 bytes. */
uint32_t block_start_10d1f4(ef_addr32 block)
{
    return ((EF_U32(block - 4u) & 0xfffffffeu)) - 4u;
}

/* 0x11c0a4, tail jump. Forward to 0xc3f70. */
uint32_t tail_jump_11c0a4(uint32_t a)
{
    return guest_tail_c3f70((a & 0xffu) << 6);
}
