/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Integer lengths, limits and parts of numbers. */

#include <math.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x3c74, 96 bytes. Integer length of a 3D integer vector, at least 1. */
int32_t vector_length_3c74(int32_t x, int32_t y, int32_t z)
{
    double sum = (double)x * (double)x;

    sum = (double)y * (double)y + sum;
    sum = (double)z * (double)z + sum;
    if (1.0 > sum)
        return 1;
    return (int32_t)guest_fn_a4470(sum);
}

/* 0x3cd4, 27 bytes. Signed maximum of three registers (EAX, EDX, EBX). */
int32_t max3_signed(int32_t a, int32_t b, int32_t c)
{
    int32_t m = a > b ? a : b;
    return m > c ? m : c;
}

/* 0x757b0, 10 bytes. Zero becomes 1. */
uint32_t nonzero_or_one(uint32_t value)
{
    return value == 0 ? 1u : value;
}

/* 0xcf94a, 7 bytes. Absolute value. */
uint32_t abs_cf94a(int32_t value)
{
    if (value < 0)
        return 0u - (uint32_t)value;
    return (uint32_t)value;
}

/* 0xea864, 9 bytes. Store three dwords. */
void store_triple_ea864(ef_addr32 destination, uint32_t a, uint32_t b, uint32_t c)
{
    EF_U32(destination) = a;
    EF_U32(destination + 4u) = b;
    EF_U32(destination + 8u) = c;
}

/* 0xea884, 71 bytes. Length of an integer 3D vector as a float, 0.0 for a negative sum. */
float int_vector_length_ea884(ef_addr32 vec)
{
    int32_t sum = EF_S32(vec + 4u) * EF_S32(vec + 4u);

    sum += EF_S32(vec) * EF_S32(vec);
    sum += EF_S32(vec + 8u) * EF_S32(vec + 8u);
    if (sum < 0)
        return 0.0f;
    return (float)(uint16_t)guest_square_root_of(sum);
}

/* 0xea8cc, 66 bytes. (ret 4) Scale the three signed 32-bit components at EAX by the float whose bits are passed on the stack, truncating each product toward zero (0x9d72c). */
void scale_vector3_ea8cc(uint32_t vec, uint32_t scale_bits)
{
    float s;
    uint32_t i;
    s = *(float *)&scale_bits;
    for (i = 0u; i < 3u; i++)
        EF_S32(vec + i * 4u) = (int32_t)trunc((double)EF_S32(vec + i * 4u) * (double)s);
}

/* 0xf83d0, 79 bytes. Distance between two integer 2D points, 0.0 when coincident. */
double int_distance_2d_f83d0(int32_t x1, int32_t x2, int32_t y1, int32_t y2)
{
    int32_t dy = y2 - y1;
    int32_t dx = x2 - x1;
    double sum = (double)(dx * dx + dy * dy);

    if (sum != 0.0)
        return guest_fn_a4470(sum);
    return 0.0;
}

#ifdef __WATCOMC__
/* The guest needs the signed divide's zero and quotient overflow traps. */
static int32_t divide_signed_product(int32_t a, int32_t b, int32_t divisor);
#pragma aux divide_signed_product = "imul edx" "idiv ebx" \
    parm [eax] [edx] [ebx] value [eax] modify exact [eax edx]
#endif

/* 0xfddb0, 7 bytes. (a * b) / c with a signed 64-bit intermediate. */
int32_t muldiv_fddb0(int32_t a, int32_t b, int32_t c)
{
#ifdef __WATCOMC__
    return divide_signed_product(a, b, c);
#else
    return (int32_t)(((int64_t)a * (int64_t)b) / (int64_t)c);
#endif
}

/* 0x1115f0, 10 bytes. Upper three bytes of a dword. */
uint32_t dword_shr8_1115f0(ef_addr32 stack_ptr)
{
    return EF_U32(stack_ptr) >> 8;
}
