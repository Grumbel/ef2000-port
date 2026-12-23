/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Addresses of code used as data. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xd1f88, 53 bytes. Store the four resource addresses 0xd3c50, 0xff498, 0xd4250 and 0xff81c at 0x15b87c..0x15b888. */
void set_resource_addresses_d1f88(void)
{
    EF_U32(0x0015b87cu) = 0x000d3c50u;
    EF_U32(0x0015b880u) = 0x000ff498u;
    EF_U32(0x0015b884u) = 0x000d4250u;
    EF_U32(0x0015b888u) = 0x000ff81cu;
}

/* 0xd3c50, 84 bytes. Select the wide-span renderer or its shared textured tail. */
void redraw_wide_span_d3c50(void)
{
    int32_t a;
    int32_t b;
    int32_t d;

    if ((int16_t)((uint16_t)g_texture_right_x - (uint16_t)g_texture_left_x) < 0x10)
        goto textured;
    a = g_texture_left_depth_fixed >> 8;
    b = g_texture_right_depth_fixed >> 8;
    g_texture_left_depth = a;
    g_texture_right_depth = b;
    if (a >= 0x20000 || b >= 0x20000)
        goto textured;
    d = a - b;
    if (d < 0)
        d = -d;
    if (d > 0x800) {
        guest_fn_d3900_w();
        return;
    }
textured:
    /* Original branches enter d3cb2 after d3c50's PUSH EBP.
     * Calling d3cb0 supplies the same saved EBP for that shared body. */
    guest_fn_d3cb0_w();
}

/* 0xd5c84, 22 bytes. Map an address inside the range 0xd3900..0xd5c84 to 0xc454a; any other value is returned unchanged. */
uint32_t remap_address_d5c84(int32_t addr)
{
    if (addr >= 0xd3900 && addr <= 0xd5c84) {
        return 0x000c454au;
    }
    return (uint32_t)addr;
}

/* 0xfd404, 276 bytes. Redirect any of a fixed set of code addresses to the shared handler 0xfd52f. */
uint32_t alias_code_address_fd404(uint32_t address)
{
    static const uint32_t aliases[] = { 0xfd59f,0xfd5bd,0xfd619,0xfd637,0xfd695,0xfd6b2,0xfd731,0xfd7b0,0xfd7ce,0xfd82a,0xfd848,0xfd8a6,0xfd8c4,0xfd926,0xfd943,0xfd9e9,0xfda07,0xfda64,0xfda82,0xfdadf,0xfdafc,0xfdb5d,0xfdb7b,0xfdbf8,0xfdc16,0xfdc73,0xfdc91,0xfdcee,0xfdd0c,0xfdd69,0xfdd86 };
    uint32_t i;

    for (i = 0; i < sizeof(aliases) / sizeof(aliases[0]); i++) {
        if (address == aliases[i])
            return 0x000fd52fu;
    }
    return address;
}
