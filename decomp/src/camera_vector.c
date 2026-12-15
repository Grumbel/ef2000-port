/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"

#ifndef EF_DECOMP_NATIVE
extern int32_t g_renderer_rotation_matrix[3][3];
#endif

typedef struct EF_PACKED ef_camera_rotation_result {
    int32_t x;
    int32_t y;
    int32_t z;
    uint64_t final_product;
} ef_camera_rotation_result;

EF_STATIC_ASSERT(camera_rotation_x, offsetof(ef_camera_rotation_result, x) == 0);
EF_STATIC_ASSERT(camera_rotation_y, offsetof(ef_camera_rotation_result, y) == 4);
EF_STATIC_ASSERT(camera_rotation_z, offsetof(ef_camera_rotation_result, z) == 8);
EF_STATIC_ASSERT(camera_rotation_final_product, offsetof(ef_camera_rotation_result, final_product) == 12);
EF_STATIC_ASSERT(camera_rotation_result_size, sizeof(ef_camera_rotation_result) == 20);

static int32_t camera_dot_product(const int32_t row[3], int32_t x, int32_t y,
                                  int32_t z, uint64_t *final_product)
{
    uint64_t sum = (uint64_t)((int64_t)row[0] * x) +
                   (uint64_t)((int64_t)row[1] * y);

    *final_product = (uint64_t)((int64_t)row[2] * z);
    return (int32_t)((sum + *final_product) >> 25);
}

static void rotate_relative_body(int32_t x, int32_t y, int32_t z,
                                 ef_camera_rotation_result *result);
#ifdef __WATCOMC__
#pragma aux rotate_relative_body parm [eax] [ebx] [ecx] [edx] modify exact [eax edx]
#endif

static void rotate_relative_body(int32_t x, int32_t y, int32_t z,
                                 ef_camera_rotation_result *result)
{
    uint64_t product;

    result->x = camera_dot_product(g_renderer_rotation_matrix[0], x, y, z, &product);
    result->y = camera_dot_product(g_renderer_rotation_matrix[1], x, y, z, &product);
    result->z = camera_dot_product(g_renderer_rotation_matrix[2], x, y, z, &product);
    result->final_product = product;
}

void rotate_camera_vector(int32_t x, int32_t y, int32_t z, int32_t *out)
{
    ef_camera_rotation_result result;

    rotate_relative_body((int32_t)((uint32_t)x - g_scene_input_triplet.x),
                         (int32_t)((uint32_t)y - g_scene_input_triplet.y),
                         (int32_t)((uint32_t)z - g_scene_input_triplet.z), &result);
    out[0] = result.x;
    out[1] = result.y;
    out[2] = result.z;
}

#ifdef __WATCOMC__
static uint64_t rotate_camera_registers(uint32_t x, uint32_t y, uint32_t z);
#pragma aux rotate_camera_registers = \
    "sub esp,14h" "mov edx,esp" "call rotate_relative_body" \
    "pop esi" "pop edi" "pop ebp" "pop eax" "pop edx" \
    parm [eax] [ebx] [ecx] value [edx eax] modify exact [eax edx esi edi ebp]

/* 0xc4755. The hybrid enters this body after subtracting the live origin. */
uint64_t rotate_camera_relative(uint32_t x, uint32_t y, uint32_t z)
{
    return rotate_camera_registers(x, y, z);
}
#endif
