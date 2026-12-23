/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Projecting a point of a vertical plane onto the screen. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Operands of 0xdc5a9. The original patches them into the instructions:
 * 0xdc519 the rotation terms, 0xdc34e the shifts for the video mode and
 * 0xdc71b the screen centre. */
#define DEPTH_FROM_Y  EF_U32(0x000dc5b6u)
#define DEPTH_FROM_X  EF_U32(0x000dc5bfu)
#define COLUMN_FROM_Y EF_U32(0x000dc5d7u)
#define COLUMN_FROM_X EF_U32(0x000dc5e0u)
#define COLUMN_SHIFT  EF_U8(0x000dc5e8u)
#define COLUMN_CENTRE EF_U16(0x000dc606u)
#define ROW_FROM_Y    EF_U32(0x000dc60fu)
#define ROW_FROM_X    EF_U32(0x000dc618u)
#define ROW_SHIFT     EF_U8(0x000dc620u)
#define ROW_CENTRE    EF_U16(0x000dc63eu)

#define MIN_DEPTH     0x20
#define SCREEN_LIMIT  0x3e80

static uint16_t project_axis(uint32_t sum, uint32_t shift, int32_t depth, uint16_t centre)
{
    int32_t offset = ((int32_t)sum >> (shift & 31u)) / depth;

    if (offset > SCREEN_LIMIT)
        offset = SCREEN_LIMIT;
    if (offset < -SCREEN_LIMIT)
        offset = -SCREEN_LIMIT;
    return (uint16_t)(offset + centre);
}

/* 0xdc5a9, 158 bytes. Rotate the point X, Y of a vertical plane by the
 * current view and store its screen column and row as two words at DST.
 * Three stack arguments (ret 0xc). */
#pragma aux pair_word_dc5a9 parm routine [] modify [eax ecx edx]
void pair_word_dc5a9(int32_t x, int32_t y, ef_addr32 dst)
{
    uint32_t ux = (uint32_t)x;
    uint32_t uy = (uint32_t)y;
    int32_t depth = (int32_t)(uy * DEPTH_FROM_Y + ux * DEPTH_FROM_X) >> 16;

    if (depth < MIN_DEPTH)
        depth = MIN_DEPTH;
    EF_U16(dst) = project_axis(uy * COLUMN_FROM_Y + ux * COLUMN_FROM_X,
                               COLUMN_SHIFT, depth, COLUMN_CENTRE);
    EF_U16(dst + 2u) = project_axis(uy * ROW_FROM_Y + ux * ROW_FROM_X,
                                    ROW_SHIFT, depth, ROW_CENTRE);
}
