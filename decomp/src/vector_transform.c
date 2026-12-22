/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0xe99b8, 106 bytes. EAX destination, EDX/EBX/ECX components.
 * EDX/EBX/ECX scratch; ESI/EDI/EBP preserved, plain RET.
 * Keep coefficient loads around stores: destination may alias the matrix. */
void transform_vector_e99b8(ef_addr32 out, int32_t x, int32_t y, int32_t z)
{
    uint32_t a = (uint32_t)x, b = (uint32_t)y, c = (uint32_t)z;
    uint32_t first, second, last_b, last_c, term;

    first = g_rotation_matrix[3] * b;
    term = g_rotation_matrix[0] * a;
    first += term;
    term = g_rotation_matrix[6] * c;
    first += term;
    second = g_rotation_matrix[1] * a;
    EF_U32(out) = first * 2u;

    term = g_rotation_matrix[4] * b;
    second += term;
    term = g_rotation_matrix[7] * c;
    last_c = g_rotation_matrix[8] * c;
    second += term;
    last_b = g_rotation_matrix[5] * b;
    EF_U32(out + 4u) = second * 2u;

    term = g_rotation_matrix[2] * a;
    term += last_b;
    term += last_c;
    EF_U32(out + 8u) = term * 2u;
}
