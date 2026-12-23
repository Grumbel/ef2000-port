/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Five numbered output files and their names. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xa7900, 72 bytes. Open a resource through the first free one of five slots (name A). */
int32_t open_slot_a7900(uint32_t stack_arg)
{
    uint32_t i;

    for (i = 0; i < 5; i++) {
        if (EF_U32(0x001371a4u + i * 4u) == 0) {
            uint32_t h = guest_fn_bc36a_w(stack_arg, 0x0018d52cu);
            EF_U32(0x001371a4u + i * 4u) = h;
            if (h == 0)
                return -1;
            return (int32_t)(i + 0x64u);
        }
    }
    return -1;
}

/* 0xa7948, 72 bytes. Open a resource through the first free one of five slots (name B). */
int32_t open_slot_a7948(uint32_t stack_arg)
{
    uint32_t i;

    for (i = 0; i < 5; i++) {
        if (EF_U32(0x001371a4u + i * 4u) == 0) {
            uint32_t h = guest_fn_bc36a_w(stack_arg, 0x0018d530u);
            EF_U32(0x001371a4u + i * 4u) = h;
            if (h == 0)
                return -1;
            return (int32_t)(i + 0x64u);
        }
    }
    return -1;
}

/* 0xbc471, 105 bytes. Build a temp file name "t" + four hex digits + "_" + two hex digits + ".tmp". */
void make_temp_name_bc471(ef_addr32 name, uint32_t index)
{
    uint32_t id = guest_fn_fa89a_x();
    uint32_t pos;

    EF_U8(name) = 't';
    for (pos = 4; pos != 0; pos--) {
        EF_U8(name + pos) = (uint8_t)guest_fn_bc465_x(id & 0xfu);
        id >>= 4;
    }
    EF_U8(name + 5u) = '_';
    EF_U8(name + 6u) = (uint8_t)guest_fn_bc465_x((index >> 4) & 0xfu);
    EF_U8(name + 8u) = '.';
    EF_U8(name + 9u) = 't';
    EF_U8(name + 0xau) = 'm';
    EF_U8(name + 0xbu) = 'p';
    EF_U8(name + 0xcu) = 0;
    EF_U8(name + 7u) = (uint8_t)guest_fn_bc465_x(index & 0xfu);
}
