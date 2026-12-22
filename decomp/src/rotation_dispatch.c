/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0xe994c, 106 bytes. EAX flags, EDX/EBX/ECX angles; plain RET.
 * ECX/ESI/EDI/EBP preserved, EAX/EDX/EBX scratch. Callers 80b95
 * and 83a66 reload vector components before their transform calls. */
void build_rotation_e994c(uint32_t flags, uint32_t a, uint32_t b, uint32_t c)
{
    uint32_t first, second;

    if ((flags & 1u) != 0u)
        build_rotation_matrix_e95c0(a, b, c);
    else
        build_rotation_matrix_e977c(a, b, c);
    if ((flags & 2u) == 0u)
        return;

    first = g_rotation_matrix[3];
    second = g_rotation_matrix[1];
    g_rotation_matrix[1] = first;
    g_rotation_matrix[3] = second;
    first = g_rotation_matrix[6];
    second = g_rotation_matrix[2];
    g_rotation_matrix[2] = first;
    g_rotation_matrix[6] = second;
    first = g_rotation_matrix[7];
    second = g_rotation_matrix[5];
    g_rotation_matrix[5] = first;
    g_rotation_matrix[7] = second;
}
