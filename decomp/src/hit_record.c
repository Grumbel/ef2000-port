/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The record of the last hit. */

#include "ef_abi.h"
#include "ef_globals.h"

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
