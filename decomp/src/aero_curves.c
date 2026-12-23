/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Coefficients of the aerodynamic model from curves and table entries. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* 0x10a1c4, 86 bytes. Coefficients from the three doubles a = SRC+0,
 * b = SRC+8, c = SRC+0x10 with the constants k0..k2 at 0x1950d0. */
void derive_coefficients_10a1c4(uint32_t dst, uint32_t src)
{
    double k1 = 3.1415926536;
    double c_squared;

    EF_F64(dst) = EF_F64(src + 0x10u) * 2.0;
    c_squared = square_double_b3fd0(EF_F64(src + 0x10u));
    EF_F64(dst + 8u) = c_squared * k1;
    EF_F64(dst + 0x18u) = k1 * EF_F64(src + 0x10u) * EF_F64(src + 8u) +
                          EF_F64(src + 0x10u) * 6.2831853072 * EF_F64(src);
    EF_F64(dst + 0x20u) = (EF_F64(src + 8u) + EF_F64(src)) / EF_F64(dst);
    EF_F64(dst + 0x10u) = EF_F64(dst + 8u) * EF_F64(src);
}

/* 0x11ac3c, 35 bytes. Fetch a double from the table at [obj+0xf]; the index is built from three bytes with the multipliers at obj+1 and obj+2 (8-bit arithmetic): (a * [obj+1] * [obj+2] + b * [obj+2] + c) & 0xff. */
double table_double_11ac3c(uint32_t obj, uint32_t a, uint32_t b, uint32_t c)
{
    uint8_t m2 = EF_U8(obj + 2u);
    uint8_t t = (uint8_t)(((uint8_t)((a & 0xffu) * EF_U8(obj + 1u))) * m2);
    uint8_t u = (uint8_t)((b & 0xffu) * m2);
    uint8_t idx = (uint8_t)(t + u + (c & 0xffu));
    return EF_F64(EF_U32(obj + 0xfu) + (uint32_t)idx * 8u);
}

/* 0x11af14, 76 bytes. sqrt(1 - a*a) for |a| <= 1, otherwise
 * sqrt(a*a + k) with k at 0x1957fc (NaN takes the second branch). */
double sqrt_branch_11af14(double a)
{
    if (1.0 >= abs_double_b427c(a))
        return guest_fn_a4470(1.0 - square_double_b3fd0(a));
    return guest_fn_a4470(square_double_b3fd0(a) + (-1.0));
}

/* 0x11b1b0, 36 bytes. Forward the object in EAX and two doubles to 0x11b134; its result stays in ST0. */
double forward_to_11b134_11b1b0(uint32_t obj, double arg, double unused)
{
    return ratio_formula_11b134(obj, arg, unused);
}

/* 0x11b3c0, 7 bytes. Constant double at 0x195864. */
double constant_double_11b3c0(void)
{
    return 0.024;
}

/* 0x11b540, 69 bytes. (ret 8) pow(x * k4, 0.53) * (x * k1 * k2 + k3) with the constants at 0x1958b4, 0x19589c, 0x1958a4 and 0x1958ac. */
double scaled_call_11b540(double x)
{
    double t1 = x * 7.6923076923076925 * 0.8500000000000005 + 5.1;
    return pow_b3fec(x * 2.0, 0.53) * t1;
}

/* 0x11b588, 30 bytes. (ret 8) Call 0x11b540 with the double argument and scale its result by the constant at 0x1958bc. */
double scaled_call_11b588(double x)
{
    return guest_fn_11b540_x(x) * 0.5;
}

/* 0x11b694, 19 bytes. Scaled distance below the reference level. */
double level_below_11b694(ef_addr32 box, double value)
{
    return (g_center_of_gravity[0] - EF_F64(box + 0x40u)) * value / EF_F64(box + 0x10u);
}

/* 0x11b6a8, 19 bytes. Scaled distance above the reference level. */
double level_above_11b6a8(ef_addr32 box, double value)
{
    return (EF_F64(box + 0x40u) - g_center_of_gravity[0]) * value / EF_F64(box + 0x10u);
}

/* 0x11bbdc, 98 bytes. (ret 16) Falloff curve: for a0 above the threshold at 0x19593c return (1 - pow(a0, 2.9) * k2) * k3 (constants 0x195944 and 0x19594c), otherwise -0.35. The second argument is unused. */
double falloff_11bbdc(double a0, double a1)
{
    (void)a1;
    if (a0 > 0.01)
        return (1.0 - pow_b3fec(a0, 2.9) * 0.43) * -0.35;
    return -0.35;
}

/* 0x11bf00, 37 bytes. (ret 16) Linear combination: f(a0) * v[0] + v[1] * a1 with f computed by 0x11bf00's helper 0xb3fd0 and the pair of doubles at EAX. */
double combine_11bf00(uint32_t v, double a0, double a1)
{
    return square_double_b3fd0(a0) * EF_F64(v) + EF_F64(v + 8u) * a1;
}

/* 0x11bfc8, 74 bytes. (ret 16) (((p[0] + k1) * k2 * k3 + k4) * (k5 / f(a0))) * k6 with f = 0x11af14 and the constants at 0x1959a4..0x1959cc. */
double scaled_ratio_11bfc8(uint32_t p, double a0, double a1)
{
    double r = guest_fn_11af14_x(a0);
    double x = (EF_F64(p) + (-0.15)) * 4.0 * 0.21 + 0.19;
    (void)a1;
    return x * (0.2 / r) * 0.5;
}
