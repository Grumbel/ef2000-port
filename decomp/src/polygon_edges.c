/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"

/* Edge records written by the setup routines; the left and right edges
 * sit at 0x485fe8 and 0x485fd0, their per-line steps at 0x486d70 and
 * 0x486d40. */
enum {
    EDGE_X = 0x00u, EDGE_Y = 0x04u, EDGE_U = 0x08u, EDGE_V = 0x0cu,
    EDGE_SHADE = 0x10u, EDGE_DEPTH = 0x14u
};

#define LEFT_EDGE 0x00485fe8u
#define RIGHT_EDGE 0x00485fd0u
#define LEFT_STEP 0x00486d70u
#define RIGHT_STEP 0x00486d40u

static int32_t edge_delta(uint32_t p0, uint32_t p1, uint32_t field, int32_t rows)
{
    return ((int32_t)EF_U32(p1 + field) - (int32_t)EF_U32(p0 + field)) / rows;
}

/* 0x10157c, 174 bytes. Affine edge setup between the vertex records P0
 * (EBX) and P1 (ECX): ROWS = the integer y (+0x1c >> 16) of P1 minus P0;
 * when ROWS <= 0 return it unchanged, otherwise copy P0's x, y, u, v,
 * shade and depth (+0x18, +0x1c, +0x24, +0x28, +0x2c, +8) into OUT (EAX)
 * and store the per-line x step in STEP (EDX), plus u/v steps when P0
 * flag 2 is set and the shade step when flag 4 is set (zero otherwise). */
int32_t setup_affine_edge_10157c(ef_addr32 out, ef_addr32 step, ef_addr32 p0, ef_addr32 p1)
{
    int32_t rows = ((int32_t)EF_U32(p1 + 0x1cu) >> 16) - ((int32_t)EF_U32(p0 + 0x1cu) >> 16);

    if (rows <= 0)
        return rows;
    EF_U32(out + EDGE_X) = EF_U32(p0 + 0x18u);
    EF_U32(out + EDGE_Y) = EF_U32(p0 + 0x1cu);
    EF_U32(out + EDGE_U) = EF_U32(p0 + 0x24u);
    EF_U32(out + EDGE_V) = EF_U32(p0 + 0x28u);
    EF_U32(out + EDGE_SHADE) = EF_U32(p0 + 0x2cu);
    EF_U32(out + EDGE_DEPTH) = EF_U32(p0 + 8u);
    EF_U32(step + 4u) = 0u;
    EF_U32(step + 8u) = 0u;
    EF_U32(step + 0xcu) = 0u;
    EF_U32(step) = (uint32_t)edge_delta(p0, p1, 0x18u, rows);
    if (EF_U8(p0 + 0x20u) & 2u) {
        EF_U32(step + 4u) = (uint32_t)edge_delta(p0, p1, 0x24u, rows);
        EF_U32(step + 8u) = (uint32_t)edge_delta(p0, p1, 0x28u, rows);
    }
    if (EF_U8(p0 + 0x20u) & 4u)
        EF_U32(step + 0xcu) = (uint32_t)edge_delta(p0, p1, 0x2cu, rows);
    return rows;
}

/* 0x101040, 180 bytes. Step both affine edges one scan line: the left
 * edge's integer y (word 0x485fee) advances by one, and x, u, v and
 * shade of both edges add their per-line steps. The right edge keeps
 * its y. EAX is left with the last step; every other register is kept. */
void advance_affine_edges_101040(void)
{
    EF_U16(LEFT_EDGE + EDGE_Y + 2u) = (uint16_t)(EF_U16(LEFT_EDGE + EDGE_Y + 2u) + 1u);
    EF_U32(LEFT_EDGE + EDGE_X) += EF_U32(LEFT_STEP);
    EF_U32(LEFT_EDGE + EDGE_U) += EF_U32(LEFT_STEP + 4u);
    EF_U32(LEFT_EDGE + EDGE_V) += EF_U32(LEFT_STEP + 8u);
    EF_U32(LEFT_EDGE + EDGE_SHADE) += EF_U32(LEFT_STEP + 0xcu);
    EF_U32(RIGHT_EDGE + EDGE_X) += EF_U32(RIGHT_STEP);
    EF_U32(RIGHT_EDGE + EDGE_U) += EF_U32(RIGHT_STEP + 4u);
    EF_U32(RIGHT_EDGE + EDGE_V) += EF_U32(RIGHT_STEP + 8u);
    EF_U32(RIGHT_EDGE + EDGE_SHADE) += EF_U32(RIGHT_STEP + 0xcu);
}
