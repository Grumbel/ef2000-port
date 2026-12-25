/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"
#include "ef_mem.h"
#include <math.h>

/* 0x88d30, 0x19 bytes, nine caller functions. Stores are interleaved with
 * loads, preserving the original order when output aliases either input. */
void subtract_scene_vectors(ef_addr32 output, ef_addr32 subtract, ef_addr32 from)
{
    for (unsigned i = 0; i < 3; ++i) {
        ef_addr32 off = i * 8u;
        double a = *(const double *)ef_guest_memory_ptr(from + off);
        double b = *(const double *)ef_guest_memory_ptr(subtract + off);
        *(double *)ef_guest_memory_ptr(output + off) = a - b;
    }
}

/* 0x88d84, 0x0c bytes, three caller functions. Signed integer at +0x26
 * becomes a double scaled by the original global. */
void convert_scene_scalar(ef_addr32 source, ef_addr32 output)
{
    int32_t value = *(const int32_t *)ef_guest_memory_ptr(source + 0x26u);
    *(double *)ef_guest_memory_ptr(output) = (double)value * g_scene_scalar_scale;
}

/* Both converters load signed dwords from [8,0,4], and emit doubles at
 * [0,8,16]. The first multiply uses x87 extended precision, so the host
 * C model remains only a structural draft pending a guest differential. */
static void convert_vector(ef_addr32 source, ef_addr32 output,
                           double first_scale, double second_scale)
{
    const unsigned input_offsets[3] = {8, 0, 4};
    for (unsigned i = 0; i < 3; ++i) {
        int32_t value = *(const int32_t *)ef_guest_memory_ptr(source + input_offsets[i]);
        *(double *)ef_guest_memory_ptr(output + i * 8u) =
            ((double)value * first_scale) * second_scale;
    }
}

/* 0x88c54, 0x2b bytes, eight caller functions. */
void convert_scene_vector(ef_addr32 source, ef_addr32 output)
{
    convert_vector(source, output, g_scene_vector_scale_a, g_scene_vector_scale_b);
}

/* 0x8fa58, 0x2b bytes, three caller functions. The guest's two scale
 * globals at 0x18aa0b / 0x18aa13 are deliberately unaligned. */
void convert_navigation_vector(ef_addr32 source, ef_addr32 output)
{
    convert_vector(source, output,
                   g_navigation_vector_scale_a, g_navigation_vector_scale_b);
}

/* 0x831a4, 89 bytes. Store a vector, halved until every component fits in 16 bits. */
void store_scaled_vector_831a4(ef_addr32 out, int32_t x, int32_t y, int32_t z)
{
    uint32_t mask = (uint32_t)((x >> 15) ^ (x >> 31)) | (uint32_t)((y >> 15) ^ (y >> 31)) | (uint32_t)((z >> 15) ^ (z >> 31));

    if (mask != 0) {
        do {
            x >>= 1;
            y >>= 1;
            mask >>= 1;
            z >>= 1;
        } while (mask != 0);
    }
    EF_U32(out) = (uint32_t)x;
    EF_U32(out + 4u) = (uint32_t)y;
    EF_U32(out + 8u) = (uint32_t)z;
}

/* 0x53330, 32 bytes. Length of a vector of three floats. */
double float_vector_length_53330(float x, float y, float z)
{
    return guest_fn_a4470((double)x * (double)x + (double)y * (double)y + (double)z * (double)z);
}

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* 0x88d90, 74 bytes. Scale a three-double vector in place and store its truncated components. */
void scale_vector_to_ints_88d90(ef_addr32 out, ef_addr32 vec)
{
    double k1 = 256.0;
    double k2 = 0.4101049868766404;

    EF_F64(vec) = EF_F64(vec) * k1 * k2;
    EF_F64(vec + 8u) = EF_F64(vec + 8u) * k1 * k2;
    EF_F64(vec + 0x10u) = EF_F64(vec + 0x10u) * k1 * k2;
    EF_S32(out) = (int32_t)EF_F64(vec + 8u);
    EF_S32(out + 4u) = (int32_t)EF_F64(vec + 0x10u);
    EF_S32(out + 8u) = (int32_t)EF_F64(vec);
}

/* 0x88e50, 71 bytes. Multiply a vector of three doubles by a 3x3 double matrix (column form). */
void matrix_vector_88e50(ef_addr32 out, ef_addr32 vec, ef_addr32 m)
{
    EF_F64(out) = EF_F64(m + 0x18u) * EF_F64(vec + 8u) + EF_F64(m) * EF_F64(vec) + EF_F64(m + 0x30u) * EF_F64(vec + 0x10u);
    EF_F64(out + 8u) = EF_F64(m + 0x20u) * EF_F64(vec + 8u) + EF_F64(m + 8u) * EF_F64(vec) + EF_F64(m + 0x38u) * EF_F64(vec + 0x10u);
    EF_F64(out + 0x10u) = EF_F64(m + 0x28u) * EF_F64(vec + 8u) + EF_F64(m + 0x10u) * EF_F64(vec) + EF_F64(m + 0x40u) * EF_F64(vec + 0x10u);
}

/* 0x88f6c, 71 bytes. Multiply a vector of three doubles by a 3x3 double matrix (row form). */
void matrix_vector_88f6c(ef_addr32 out, ef_addr32 vec, ef_addr32 m)
{
    EF_F64(out) = EF_F64(m + 8u) * EF_F64(vec + 8u) + EF_F64(m) * EF_F64(vec) + EF_F64(m + 0x10u) * EF_F64(vec + 0x10u);
    EF_F64(out + 8u) = EF_F64(m + 0x20u) * EF_F64(vec + 8u) + EF_F64(m + 0x18u) * EF_F64(vec) + EF_F64(m + 0x28u) * EF_F64(vec + 0x10u);
    EF_F64(out + 0x10u) = EF_F64(m + 0x38u) * EF_F64(vec + 8u) + EF_F64(m + 0x30u) * EF_F64(vec) + EF_F64(m + 0x40u) * EF_F64(vec + 0x10u);
}

/* 0x88fb4, 67 bytes. Unit direction vector from a heading (a) and pitch (b): (cos a cos b, sin a cos b, -sin b). */
void direction_vector_88fb4(ef_addr32 out, double a, double b)
{
    EF_F64(out) = cos(a) * cos(b);
    EF_F64(out + 8u) = cos(b) * sin(a);
    EF_F64(out + 16u) = -sin(b);
}

/* 0xb415c, 93 bytes. Distance between two 2D double points, 0.0 when degenerate. */
double distance_2d_b415c(ef_addr32 a, ef_addr32 b)
{
    double sum = square_double_b3fd0(EF_F64(a) - EF_F64(b));

    sum = square_double_b3fd0(EF_F64(a + 8u) - EF_F64(b + 8u)) + sum;
    if (0.0 >= sum)
        return 0.0;
    return guest_fn_a4470(sum);
}

/* 0xb41bc, 116 bytes. Distance between two 3D double points, 0.0 when degenerate. */
double distance_3d_b41bc(ef_addr32 a, ef_addr32 b)
{
    double sum = square_double_b3fd0(EF_F64(a) - EF_F64(b));

    sum = square_double_b3fd0(EF_F64(a + 8u) - EF_F64(b + 8u)) + sum;
    sum = square_double_b3fd0(EF_F64(a + 0x10u) - EF_F64(b + 0x10u)) + sum;
    if (0.0 >= sum)
        return 0.0;
    return guest_fn_a4470(sum);
}

/* 0xb4364, 118 bytes. Length of a 3D vector of doubles, 0.0 when degenerate. */
double vector_length_b4364(ef_addr32 vec)
{
    double sum = square_double_b3fd0(EF_F64(vec));

    sum = square_double_b3fd0(EF_F64(vec + 8u)) + sum;
    sum = square_double_b3fd0(EF_F64(vec + 0x10u)) + sum;
    if (0.0 >= sum)
        return 0.0;
    return guest_fn_a4470(sum);
}

/* 0xb43dc, 21 bytes. Dot product of two 3D double vectors. */
double dot_product_b43dc(ef_addr32 a, ef_addr32 b)
{
    return EF_F64(a + 8u) * EF_F64(b + 8u) + EF_F64(a) * EF_F64(b) + EF_F64(a + 0x10u) * EF_F64(b + 0x10u);
}

/* 0xb4424, 68 bytes. Normalise a 3D vector into out; false when it is too short. */
uint8_t normalize_vector_b4424(ef_addr32 out, ef_addr32 in)
{
    double len = vector_length_b4364(in);
    double inv;

    if (!(len >= 1e-06))
        return 0;
    inv = 1.0 / len;
    EF_F64(out) = EF_F64(in) * inv;
    EF_F64(out + 8u) = EF_F64(in + 8u) * inv;
    EF_F64(out + 0x10u) = inv * EF_F64(in + 0x10u);
    return 1;
}

/* 0xb4468, 50 bytes. Projection of a vector onto the unit direction of another. */
void project_vector_b4468(ef_addr32 out, ef_addr32 dir, ef_addr32 vec)
{
    double unit[3];
    double d;

    normalize_vector_b4424(ef_guest_address(unit), dir);
    d = dot_product_b43dc(ef_guest_address(unit), vec);
    EF_F64(out) = unit[0] * d;
    EF_F64(out + 8u) = unit[1] * d;
    EF_F64(out + 0x10u) = d * unit[2];
}

/* 0xb449c, 49 bytes. Component of a vector perpendicular to a direction. */
void reject_vector_b449c(ef_addr32 out, ef_addr32 dir, ef_addr32 vec)
{
    double proj[3];

    project_vector_b4468(ef_guest_address(proj), dir, vec);
    EF_F64(out) = EF_F64(vec) - proj[0];
    EF_F64(out + 8u) = EF_F64(vec + 8u) - proj[1];
    EF_F64(out + 0x10u) = EF_F64(vec + 0x10u) - proj[2];
}

/* 0xb4508, 71 bytes. out = transpose(mat) * vec for a 3x3 double matrix stored by rows. */
void matrix_transpose_mul_vector_b4508(ef_addr32 out, ef_addr32 vec, ef_addr32 mat)
{
    uint32_t i;

    for (i = 0; i < 3; i++) {
        EF_F64(out + i * 8u) = EF_F64(mat + (3u + i) * 8u) * EF_F64(vec + 8u) + EF_F64(mat + i * 8u) * EF_F64(vec) +
                               EF_F64(mat + (6u + i) * 8u) * EF_F64(vec + 16u);
    }
}

/* 0xb4550, 71 bytes. out = mat * vec for a 3x3 double matrix stored by rows. */
void matrix_mul_vector_b4550(ef_addr32 out, ef_addr32 vec, ef_addr32 mat)
{
    uint32_t i;

    for (i = 0; i < 3; i++) {
        EF_F64(out + i * 8u) = EF_F64(mat + (3u * i + 1u) * 8u) * EF_F64(vec + 8u) + EF_F64(mat + 3u * i * 8u) * EF_F64(vec) +
                               EF_F64(mat + (3u * i + 2u) * 8u) * EF_F64(vec + 16u);
    }
}

/* 0x11c484, 101 bytes. Project the record at EDX into the coordinate triple at EAX: v = (s[0x50] - s[0x48] * tan(s[0x58])) / (1 + tan^2) - k80; dst[+0x10] = v, dst[+8] = -v * tan(s[0x58]) - k78, dst[+0] = s[0x40] - k70 (constants at 0x433080, 0x433078, 0x433070). */
void project_triple_11c484(uint32_t dst, uint32_t src)
{
    double t = tan_b45fa(EF_F64(src + 0x58u));
    double v = (EF_F64(src + 0x50u) - EF_F64(src + 0x48u) * t) / (1.0 + square_double_b3fd0(t)) - g_center_of_gravity[2];
    EF_F64(dst + 0x10u) = v;
    EF_F64(dst + 8u) = (-v) * tan_b45fa(EF_F64(src + 0x58u)) - g_center_of_gravity[1];
    EF_F64(dst) = EF_F64(src + 0x40u) - g_center_of_gravity[0];
}

/* 0x88d08, 37 bytes. Copy six dwords from EDX to EAX. */
void copy_24_bytes(ef_addr32 destination, ef_addr32 source)
{
    uint32_t i;
    for (i = 0; i < 6; ++i)
        EF_U32(destination + i * 4u) = EF_U32(source + i * 4u);
}

/* 0x91c00, 30 bytes. Sum of squares of three signed words (AX, DX, BX)
 * passed in EAX to 0xe2b60. */
uint32_t length_squared_word_triple(int16_t x, int16_t y, int16_t z)
{
    int32_t sum = (int32_t)x * x + (int32_t)y * y + (int32_t)z * z;
    return guest_square_root_of(sum);
}

/* 0xb3988, 100 bytes. Approximate length from two components: max - max/32 - max/128 + 3/8 min + 3/128 min... */
int32_t approx_length_b3988(uint32_t first, uint32_t second)
{
    int32_t x = (int32_t)abs_cf94a(first);
    int32_t y = (int32_t)abs_cf94a(second);
    int32_t high = x > y ? x : y;
    int32_t low = x > y ? y : x;
    int32_t low_scaled = low + (low >> 1);
    return (high - (high >> 5) - (high >> 7)) + (low_scaled >> 2) + (low_scaled >> 6);
}

/* 0xb3b1c, 90 bytes. Quadrant-aware wrapper around 0xb3ae0 (angle of the vector
 * EAX/EDX, 16-bit angle units). The third quadrant gives 0x8000..0xc000, never
 * a negative number; only the fourth (x < 0, y > 0) does that. */
int32_t angle_of_b3b1c(int32_t x, int32_t y)
{
    if (x == 0) {
        if (y < 0)
            return 0x8000;
        return 0;
    }
    if (y == 0)
        return x < 0 ? 0xc000 : 0x4000;
    if (x < 0) {
        if (y < 0)
            return (int32_t)(ratio_lookup_b3ae0((uint32_t)-x, (uint32_t)-y) ^ 0x8000u);
        return -(int32_t)ratio_lookup_b3ae0((uint32_t)-x, (uint32_t)y);
    }
    if (y >= 0)
        return (int32_t)ratio_lookup_b3ae0((uint32_t)x, (uint32_t)y);
    return 0x8000 - (int32_t)ratio_lookup_b3ae0((uint32_t)x, (uint32_t)-y);
}

/* 0xb43f4, 47 bytes. Cross product EDX x EBX into EAX (three doubles each). */
void cross_product_doubles(ef_addr32 out, ef_addr32 a, ef_addr32 b)
{
    const double *va = (const double *)ef_guest_memory_ptr(a);
    const double *vb = (const double *)ef_guest_memory_ptr(b);
    double *vo = (double *)ef_guest_memory_ptr(out);
    vo[0] = va[1] * vb[2] - va[2] * vb[1];
    vo[1] = va[2] * vb[0] - va[0] * vb[2];
    vo[2] = va[0] * vb[1] - va[1] * vb[0];
}

/* 0xb44d0, 25 bytes. out = a + b for three doubles (EDX + EBX into EAX). */
void add_vectors_doubles(ef_addr32 out, ef_addr32 a, ef_addr32 b)
{
    const double *va = (const double *)ef_guest_memory_ptr(a);
    const double *vb = (const double *)ef_guest_memory_ptr(b);
    double *vo = (double *)ef_guest_memory_ptr(out);
    vo[0] = va[0] + vb[0];
    vo[1] = va[1] + vb[1];
    vo[2] = va[2] + vb[2];
}

/* 0xb44ec, 25 bytes. out = a - b for three doubles (EDX - EBX into EAX). */
void sub_vectors_doubles(ef_addr32 out, ef_addr32 a, ef_addr32 b)
{
    const double *va = (const double *)ef_guest_memory_ptr(a);
    const double *vb = (const double *)ef_guest_memory_ptr(b);
    double *vo = (double *)ef_guest_memory_ptr(out);
    vo[0] = va[0] - vb[0];
    vo[1] = va[1] - vb[1];
    vo[2] = va[2] - vb[2];
}
