/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The record of the last hit. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x10710, 61 bytes. Store six parameters in the 0x197c24 block and mark it valid. */
void store_params_10710(uint16_t a, uint16_t b, uint16_t c, uint16_t d, uint16_t stack_e, uint8_t stack_f)
{
    g_hit_shooter = a;
    g_hit_x = b;
    g_runtime_residual_y = stack_e;
    g_hit_z = c;
    g_hit_on_mapped_object = 1;
    g_runtime_residual_x = d;
    g_hit_weapon = stack_f;
}

static void write8(ef_addr32 address, uint8_t value)
{
    *(uint8_t *)ef_guest_memory_ptr(address) = value;
}

static void write16(ef_addr32 address, uint16_t value)
{
    write8(address, (uint8_t)value);
    write8(address + 1u, (uint8_t)(value >> 8));
}

static int32_t shift11_floor(int32_t value)
{
    int32_t quotient = value / 2048;
    return (value < 0 && value % 2048 != 0) ? quotient - 1 : quotient;
}

/* 0x106b0, 94 bytes. Divide both position components by 2^11, then
 * store their residuals centered around -1024. The original preserves
 * only the low 16 bits of each field. */
void pack_runtime_position(int16_t heading, int32_t x,
                           int32_t y, uint8_t code)
{
    int32_t coarse_x = shift11_floor(x);
    int32_t coarse_y = shift11_floor(y);
    write16(0x00197c28, (uint16_t)heading);
    write16(0x00197c2a, (uint16_t)coarse_x);
    write16(0x00197c2c, (uint16_t)coarse_y);
    write16(0x00197c24,
            (uint16_t)((uint32_t)x - ((uint32_t)coarse_x << 11) - 1024u));
    write16(0x00197c26,
            (uint16_t)((uint32_t)y - ((uint32_t)coarse_y << 11) - 1024u));
    write8(0x00121ec6, 0);
    write8(0x00197c2e, code);
}
