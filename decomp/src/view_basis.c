/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Fixed-point view basis built from a direction vector. */

#include "ef_abi.h"
#include "ef_mem.h"

#define EF_F32(a) (*(float *)ef_guest_memory_ptr((ef_addr32)(a)))
#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define VIEW_BASIS 0x001a5bc0u /* 3x3 int32, rows of (right, forward, up) */
#define MIN_LENGTH 0x00185b54u
#define UNIT_SCALE 0x00185b5cu

/* fistp of an already integral value. */
static int32_t store_integer(double x);
#pragma aux store_integer = "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [eax] modify exact [eax]
#ifdef EF_DECOMP_NATIVE
static int32_t store_integer(double x)
{
    return (int32_t)__builtin_rint(x);
}
#endif

/* 0x53330: sqrt(x*x + y*y + z*z) of three stack floats (ret 12). */
double guest_fn_53330_s(float x, float y, float z);
#pragma aux guest_fn_53330_s parm routine [] value [8087] modify [eax]
#ifdef EF_DECOMP_NATIVE
#define guest_fn_53330_s float_vector_length_53330
#endif

static double fixed(int32_t value)
{
    return convert_signed_short_scale((int16_t)value);
}

static int32_t scaled(double value)
{
    return store_integer(truncate_9d72c(value));
}

/* a*b - c*d with the single-precision temporaries of the original. */
static float cross_term(int32_t a, int32_t b, int32_t c, int32_t d)
{
    float first;
    float second;

    first = (float)fixed(b);
    first = (float)(fixed(a) * first);
    second = (float)fixed(d);
    return (float)(first - fixed(c) * second);
}

/* 0x00053350, 709 bytes (ret 12). Build the view basis at 0x1a5bc0 from
 * the direction (X, Y, Z): forward is the scaled unit direction, right is
 * forward x old up and up is right x forward, each scaled by the constant
 * at 0x185b5c and truncated. Nothing changes when the direction or the
 * right vector is shorter than the limit at 0x185b54. The argument slots
 * are reused as scratch, as in the original. */
void build_view_basis_53350(float x, float y, float z)
{
    int32_t m[9];
    double length;
    double inverse;
    float unit_scale = EF_F32(UNIT_SCALE);
    int32_t old_up0 = EF_S16(VIEW_BASIS + 0x08u);
    int32_t old_up1 = EF_S16(VIEW_BASIS + 0x14u);
    int32_t old_up2 = EF_S16(VIEW_BASIS + 0x20u);
    float saved;

    length = guest_fn_53330_s(x, y, z);
    saved = (float)length;
    if (length < EF_F64(MIN_LENGTH))
        return;
    inverse = 1.0 / saved;
    m[1] = scaled(x * inverse * unit_scale);
    m[4] = scaled(y * inverse * unit_scale);
    m[7] = scaled(z * inverse * unit_scale);
    x = cross_term(old_up2, m[4], old_up1, m[7]);
    y = cross_term(old_up0, m[7], old_up2, m[1]);
    z = cross_term(old_up1, m[1], old_up0, m[4]);

    length = guest_fn_53330_s(x, y, z);
    saved = (float)length;
    if (length < EF_F64(MIN_LENGTH))
        return;
    inverse = 1.0 / saved;
    m[0] = scaled(x * inverse * EF_F32(UNIT_SCALE));
    m[3] = scaled(y * inverse * EF_F32(UNIT_SCALE));
    m[6] = scaled(z * inverse * EF_F32(UNIT_SCALE));
    x = cross_term(m[7], m[3], m[4], m[6]);
    y = cross_term(m[1], m[6], m[7], m[0]);
    z = cross_term(m[4], m[0], m[1], m[3]);
    m[2] = scaled(x * EF_F32(UNIT_SCALE));
    m[5] = scaled(y * EF_F32(UNIT_SCALE));
    m[8] = scaled(z * EF_F32(UNIT_SCALE));
    {
        int i;
        for (i = 0; i < 9; i++)
            EF_S32(VIEW_BASIS + (uint32_t)i * 4u) = m[i];
    }
}
