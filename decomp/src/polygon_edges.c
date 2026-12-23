/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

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

/* Perspective edges keep 1/z, u/z, v/z and shade/z as floats in the step
 * records (+0x10 1/z, +0x18 u/z, +0x20 v/z, +0x28 shade/z, each followed
 * by its per-line change) and divide them back every scan line. */
enum {
    STEP_X = 0x00u, STEP_RZ = 0x10u, STEP_UZ = 0x18u, STEP_VZ = 0x20u, STEP_SZ = 0x28u
};

#define F32(a) (*(float *)ef_guest_memory_ptr((ef_addr32)(a)))

/* x87 fistp under truncation: out of range or NaN gives 0x80000000. */
static int32_t truncate_to_int(double value)
{
    if (!(value > -2147483649.0 && value < 2147483648.0))
        return INT32_MIN;
    return (int32_t)value;
}

static double int_field(ef_addr32 record, uint32_t field)
{
    return (double)(int32_t)EF_U32(record + field);
}

/* 0x101370, 308 bytes. Perspective edge setup between P0 (EBX) and P1
 * (ECX): like 0x10157c, but STEP holds 1/z and, when the flags ask for
 * them, u/z, v/z and shade/z at P0 with their per-line changes. */
int32_t setup_depth_edge_101370(ef_addr32 out, ef_addr32 step, ef_addr32 p0, ef_addr32 p1)
{
    int32_t rows = ((int32_t)EF_U32(p1 + 0x1cu) >> 16) - ((int32_t)EF_U32(p0 + 0x1cu) >> 16);
    float row_count, near_rz, far_rz, per_row;
    double far_exact;

    if (rows <= 0)
        return rows;
    EF_U32(out + EDGE_X) = EF_U32(p0 + 0x18u);
    EF_U32(out + EDGE_Y) = EF_U32(p0 + 0x1cu);
    EF_U32(out + EDGE_U) = EF_U32(p0 + 0x24u);
    EF_U32(out + EDGE_V) = EF_U32(p0 + 0x28u);
    EF_U32(out + EDGE_SHADE) = EF_U32(p0 + 0x2cu);
    EF_U32(out + EDGE_DEPTH) = EF_U32(p0 + 8u);
    EF_U32(step + STEP_X) = (uint32_t)edge_delta(p0, p1, 0x18u, rows);
    row_count = (float)rows;
    near_rz = (float)(1.0 / int_field(p0, 8u));
    far_exact = 1.0 / int_field(p1, 8u);
    far_rz = (float)far_exact;
    per_row = (float)(1.0 / (double)row_count);
    EF_U32(step + STEP_UZ) = 0u;
    EF_U32(step + STEP_VZ) = 0u;
    EF_U32(step + STEP_UZ + 4u) = 0u;
    EF_U32(step + STEP_VZ + 4u) = 0u;
    EF_U32(step + STEP_SZ) = 0u;
    F32(step + STEP_RZ) = near_rz;
    EF_U32(step + STEP_SZ + 4u) = 0u;
    F32(step + STEP_RZ + 4u) = (float)((far_exact - (double)near_rz) * (double)per_row);
    if (EF_U8(p0 + 0x20u) & 2u) {
        F32(step + STEP_UZ) = (float)(int_field(p0, 0x24u) * (double)near_rz);
        F32(step + STEP_VZ) = (float)(int_field(p0, 0x28u) * (double)near_rz);
        F32(step + STEP_UZ + 4u) =
            (float)((int_field(p1, 0x24u) * (double)far_rz -
                     int_field(p0, 0x24u) * (double)near_rz) * (double)per_row);
        F32(step + STEP_VZ + 4u) =
            (float)((int_field(p1, 0x28u) * (double)far_rz -
                     int_field(p0, 0x28u) * (double)near_rz) * (double)per_row);
    }
    if (EF_U8(p0 + 0x20u) & 4u) {
        F32(step + STEP_SZ) = (float)(int_field(p0, 0x2cu) * (double)near_rz);
        F32(step + STEP_SZ + 4u) =
            (float)((int_field(p1, 0x2cu) * (double)far_rz -
                     int_field(p0, 0x2cu) * (double)near_rz) / (double)row_count);
    }
    return rows;
}

/* The edge's 1/z advanced one line, and the fixed-point depth z it gives. */
static void advance_reciprocal_depth(ef_addr32 step, ef_addr32 depth_out)
{
    F32(step + STEP_RZ) = (float)((double)F32(step + STEP_RZ + 4u) + (double)F32(step + STEP_RZ));
    EF_U32(depth_out) = (uint32_t)truncate_to_int(1.0 / (double)F32(step + STEP_RZ));
}

static void advance_float(ef_addr32 field)
{
    F32(field) = (float)((double)F32(field + 4u) + (double)F32(field));
}

/* 0x1011f8, 376 bytes. Step both perspective edges one scan line: 1/z,
 * u/z, v/z and shade/z advance, u, v and shade are divided back out, the
 * depths are refreshed, x steps and the left edge's integer y advances. */
void advance_depth_edges_1011f8(void)
{
    double z;

    advance_reciprocal_depth(LEFT_STEP, LEFT_EDGE + EDGE_DEPTH);
    advance_reciprocal_depth(RIGHT_STEP, RIGHT_EDGE + EDGE_DEPTH);
    advance_float(LEFT_STEP + STEP_UZ);
    advance_float(LEFT_STEP + STEP_VZ);
    advance_float(LEFT_STEP + STEP_SZ);
    z = 1.0 / (double)F32(LEFT_STEP + STEP_RZ);
    EF_U32(LEFT_EDGE + EDGE_U) = (uint32_t)truncate_to_int((double)F32(LEFT_STEP + STEP_UZ) * z);
    EF_U32(LEFT_EDGE + EDGE_V) = (uint32_t)truncate_to_int((double)F32(LEFT_STEP + STEP_VZ) * z);
    EF_U32(LEFT_EDGE + EDGE_SHADE) =
        (uint32_t)truncate_to_int(z * (double)F32(LEFT_STEP + STEP_SZ));
    advance_float(RIGHT_STEP + STEP_UZ);
    advance_float(RIGHT_STEP + STEP_VZ);
    advance_float(RIGHT_STEP + STEP_SZ);
    z = 1.0 / (double)F32(RIGHT_STEP + STEP_RZ);
    EF_U32(RIGHT_EDGE + EDGE_U) = (uint32_t)truncate_to_int((double)F32(RIGHT_STEP + STEP_UZ) * z);
    EF_U32(RIGHT_EDGE + EDGE_V) = (uint32_t)truncate_to_int((double)F32(RIGHT_STEP + STEP_VZ) * z);
    EF_U32(LEFT_EDGE + EDGE_X) += EF_U32(LEFT_STEP + STEP_X);
    EF_U32(RIGHT_EDGE + EDGE_X) += EF_U32(RIGHT_STEP + STEP_X);
    EF_U16(LEFT_EDGE + EDGE_Y + 2u) = (uint16_t)(EF_U16(LEFT_EDGE + EDGE_Y + 2u) + 1u);
    EF_U32(RIGHT_EDGE + EDGE_SHADE) =
        (uint32_t)truncate_to_int(z * (double)F32(RIGHT_STEP + STEP_SZ));
}

/* 0x1010f4, 258 bytes. Step both edges of a polygon with constant depth
 * gradient one line: 1/z advances and gives the fixed-point depth, while
 * x, u, v and shade step linearly as in 0x101040. */
void advance_flat_depth_edges_1010f4(void)
{
    ef_addr32 left_rz_out = LEFT_EDGE + EDGE_DEPTH;

    F32(LEFT_STEP + STEP_RZ) =
        (float)((double)F32(LEFT_STEP + STEP_RZ + 4u) + (double)F32(LEFT_STEP + STEP_RZ));
    F32(RIGHT_STEP + STEP_RZ) =
        (float)((double)F32(RIGHT_STEP + STEP_RZ + 4u) + (double)F32(RIGHT_STEP + STEP_RZ));
    EF_U32(left_rz_out) = (uint32_t)truncate_to_int(1.0 / (double)F32(LEFT_STEP + STEP_RZ));
    EF_U16(LEFT_EDGE + EDGE_Y + 2u) = (uint16_t)(EF_U16(LEFT_EDGE + EDGE_Y + 2u) + 1u);
    EF_U32(LEFT_EDGE + EDGE_X) += EF_U32(LEFT_STEP);
    EF_U32(LEFT_EDGE + EDGE_U) += EF_U32(LEFT_STEP + 4u);
    EF_U32(LEFT_EDGE + EDGE_V) += EF_U32(LEFT_STEP + 8u);
    EF_U32(LEFT_EDGE + EDGE_SHADE) += EF_U32(LEFT_STEP + 0xcu);
    EF_U32(RIGHT_EDGE + EDGE_X) += EF_U32(RIGHT_STEP);
    EF_U32(RIGHT_EDGE + EDGE_U) += EF_U32(RIGHT_STEP + 4u);
    EF_U32(RIGHT_EDGE + EDGE_V) += EF_U32(RIGHT_STEP + 8u);
    EF_U32(RIGHT_EDGE + EDGE_SHADE) += EF_U32(RIGHT_STEP + 0xcu);
    EF_U32(RIGHT_EDGE + EDGE_DEPTH) =
        (uint32_t)truncate_to_int(1.0 / (double)F32(RIGHT_STEP + STEP_RZ));
}

/* 0x10162c, 91 bytes. Return 1 when the minimum and maximum of the vertices' z field have the same integer part (high 16 bits). */
uint8_t vertex_depth_range_flat_10162c(ef_addr32 object)
{
    ef_addr32 list = EF_U32(object + 0x4cu);
    int32_t count = EF_S32(list);
    int32_t min_z = 0x7fffffff;
    int32_t max_z = (int32_t)0x80000000;
    int32_t i;

    for (i = 0; i < count; i++) {
        int32_t z = EF_S32(EF_U32(list + 4u + (uint32_t)i * 4u) + 8u);
        if (z < min_z)
            min_z = z;
        if (z > max_z)
            max_z = z;
    }
    return (uint8_t)((uint16_t)((uint32_t)min_z >> 16) == (uint16_t)((uint32_t)max_z >> 16));
}
