/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"

static ef_world_grid_cell *grid_row(int16_t cell)
{
    return (ef_world_grid_cell *)((uint8_t *)ef_guest_memory_ptr(g_world_grid_base)
                                  + (int32_t)cell * 0xca);
}

/* 0x2bab0, 48 bytes. Bearing to a grid row from a point. */
double grid_distance_to_point(ef_addr32 point, int16_t cell)
{
    const double *p = ef_guest_memory_ptr(point);
    const ef_world_grid_cell *row = grid_row(cell);
    volatile double dx = row->position_a - p[0];
    volatile double dy = row->position_b - p[1];

    return atan2_b4620(dy, dx);
}

/* 0x2bae0, 91 bytes. Scale both positions before computing their distance. */
double scaled_grid_distance_to_point(ef_addr32 point, int16_t cell)
{
    const double *p = ef_guest_memory_ptr(point);
    const ef_world_grid_cell *row = grid_row(cell);
    volatile double a[3];
    volatile double b[3];

    a[0] = p[0] * g_grid_distance_scale;
    a[1] = p[1] * g_grid_distance_scale;
    a[2] = p[2] * g_grid_distance_scale;
    b[0] = row->position_a * g_grid_distance_scale;
    b[1] = row->position_b * g_grid_distance_scale;
    b[2] = row->position_c * g_grid_distance_scale;
    return distance_2d_b415c((ef_addr32)(uintptr_t)a, (ef_addr32)(uintptr_t)b);
}
