/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Vectors turned by a matrix or by angles. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x32414, 155 bytes. Rotate an integer vector by the angle triple (yaw/pitch/roll words) with a 1.15 matrix. */
void rotate_vector_by_angles_32414(ef_addr32 angles, ef_addr32 vec, ef_addr32 out)
{
    int32_t m[9];
    int32_t vx = EF_S32(vec);
    int32_t vy = EF_S32(vec + 4u);
    int32_t vz = EF_S32(vec + 8u);
    ef_addr32 mp = ef_guest_address(m);

    initialize_scene_angle_record(mp);
    update_scene_angle_first(mp, EF_U16(angles + 2u));
    update_scene_angle_second(mp, EF_U16(angles));
    update_scene_angle_third(mp, EF_U16(angles + 4u));
    EF_S32(out) = (m[1] * vy + m[0] * vx + m[2] * vz) >> 15;
    EF_S32(out + 4u) = (m[3] * vx + m[4] * vy + m[5] * vz) >> 15;
    EF_S32(out + 8u) = (m[6] * vx + m[7] * vy + m[8] * vz) >> 15;
}

/* Rotate a vector by a 3x3 matrix of 16.15 coefficients stored column-wise. */
static void rotate_vector_15(ef_addr32 vector, ef_addr32 matrix)
{
    uint32_t x = EF_U32(vector);
    uint32_t y = EF_U32(vector + 4u);
    uint32_t z = EF_U32(vector + 8u);
    uint32_t t0 = EF_U32(matrix + 0x0cu) * y + x * EF_U32(matrix) + z * EF_U32(matrix + 0x18u);
    uint32_t t1 = x * EF_U32(matrix + 4u) + y * EF_U32(matrix + 0x10u) + z * EF_U32(matrix + 0x1cu);
    uint32_t t2 = x * EF_U32(matrix + 8u) + y * EF_U32(matrix + 0x14u) + z * EF_U32(matrix + 0x20u);

    EF_S32(vector) = (int32_t)t0 >> 15;
    EF_S32(vector + 4u) = (int32_t)t1 >> 15;
    EF_S32(vector + 8u) = (int32_t)t2 >> 15;
}

/* 0x6456c, 171 bytes. Rotate a vector by the matrix at 0x1a7c30. */
void rotate_vector_6456c(ef_addr32 vector)
{
    rotate_vector_15(vector, 0x001a7c30u);
}

/* 0x64618, 171 bytes. Rotate a vector by the matrix at 0x1a5bc0. */
void rotate_vector_64618(ef_addr32 vector)
{
    rotate_vector_15(vector, 0x001a5bc0u);
}

/* 0x69680, 189 bytes. Transform (x, y) by the 3x3 matrix at 0x15ffda and add the translation pair. */
void transform_point_69680(ef_addr32 out_xyz, ef_addr32 out_base, int16_t x, int16_t y)
{
    int32_t px = x;
    int32_t py = y;
    uint32_t a = (uint32_t)g_view_rotation_q15[3] * (uint32_t)py + (uint32_t)g_view_rotation_q15[0] * (uint32_t)px + ((uint32_t)g_view_rotation_q15[6] << 10);
    uint32_t b = (uint32_t)g_view_rotation_q15[4] * (uint32_t)py + (uint32_t)g_view_rotation_q15[1] * (uint32_t)px + ((uint32_t)g_view_rotation_q15[7] << 10);
    uint32_t c = (uint32_t)g_view_rotation_q15[2] * (uint32_t)px + (uint32_t)py * (uint32_t)g_view_rotation_q15[5] + ((uint32_t)g_view_rotation_q15[8] << 10);

    EF_U16(out_base) = (uint16_t)g_scene_input_high.x;
    EF_U16(out_base + 2u) = (uint16_t)g_horizon_height;
    EF_U16(out_base + 4u) = (uint16_t)g_scene_input_high.z;
    EF_U16(out_xyz) = (uint16_t)(g_scene_input_high.x + ((int32_t)a >> 11));
    EF_U16(out_xyz + 2u) = (uint16_t)(g_horizon_height + ((int32_t)b >> 11));
    EF_U16(out_xyz + 4u) = (uint16_t)(g_scene_input_high.z + ((int32_t)c >> 11));
}

/* 0xdc7bc, 40 bytes. Load a sine/cosine word pair for an angle (8 angle units per table step). */
void load_sincos_dc7bc(uint32_t angle)
{
    uint32_t index = (angle & 0xffffu) >> 3;

    EF_U16(0x00425f92u) = EF_U16(0x00141e08u + index * 2u);
    EF_U16(0x00425f90u) = EF_U16(0x00142e08u + index * 2u);
}

/* 0xdc7e4, 78 bytes. Rotate (b, a) by the sine/cosine pair at 0x425f90 and store two words. */
void rotate_point_dc7e4(ef_addr32 out, int16_t a, int16_t b)
{
    int32_t sine = EF_S16(0x00425f92u);
    int32_t cosine = EF_S16(0x00425f90u);
    int32_t x = ((int32_t)a * cosine - (int32_t)b * sine) >> 15;
    int32_t y = ((int32_t)b * cosine + (int32_t)a * sine) >> 15;

    EF_U16(out) = (uint16_t)x;
    EF_U16(out + 2u) = (uint16_t)y;
}

/* 0xea9ec, 184 bytes. Transform a 3-vector in place by a 3x3 1.15 matrix (each product divided by 0x8000 separately). */
void transform_vector_by_matrix_ea9ec(ef_addr32 vec, ef_addr32 matrix)
{
    int32_t v0 = EF_S32(vec);
    int32_t v1 = EF_S32(vec + 4u);
    int32_t v2 = EF_S32(vec + 8u);
    int32_t r[3];
    uint32_t j;

    for (j = 0; j < 3; j++) {
        r[j] = (int32_t)(((int64_t)v0 * EF_S32(matrix + j * 4u)) / 0x8000)
             + (int32_t)(((int64_t)v1 * EF_S32(matrix + 0xcu + j * 4u)) / 0x8000)
             + (int32_t)(((int64_t)v2 * EF_S32(matrix + 0x18u + j * 4u)) / 0x8000);
    }
    EF_S32(vec) = r[0];
    EF_S32(vec + 4u) = r[1];
    EF_S32(vec + 8u) = r[2];
}
