/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Powers, signs, rounding and trigonometry on the x87. */

#include <math.h>
#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x9d72c, 29 bytes. Truncate ST0 toward zero (FPU control word temporarily set to round-to-zero). */
double truncate_9d72c(double value)
{
    return value < 0.0 ? ceil(value) : floor(value);
}

/* 0xb3fd0, 9 bytes. Square of a double. */
double square_double_b3fd0(double x)
{
    return x * x;
}

/* 0xb3fdc, 13 bytes. Cube of a double. */
double cube_double_b3fdc(double x)
{
    return x * x * x;
}

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* 0xb3fec, 192 bytes. (ret 16) pow(x, y) for positive x via exp(y * ln x) (0xfa362 and 0xdcb96); 0.0 for x <= 0. When the product exceeds the threshold at 0x18e85d an error message is sent through 0x132a74. */
double pow_b3fec(double x, double y)
{
    double p;
    if (!(x > 0.0))
        return 0.0;
    EF_F64(0x0041f380u) = x;
    p = guest_fn_fa362_x(x);
    p = y * p;
    if (p > 706.0) {
        uint32_t py[2];
        uint32_t yb[2];
        memcpy(py, &p, 8);
        memcpy(yb, &y, 8);
        /* ORIGINAL BUG: the second dword of the product is read from the saved EDI slot instead of the product's high word; 0 is passed here. */
        guest_callptr7_x(g_gui_error_hook, 0x0018e830u, EF_U32(0x0041f380u), EF_U32(0x0041f384u), yb[0], yb[1], 0u, py[0]);
    }
    return guest_fn_dcb96_x(p);
}

/* 0xb427c, 51 bytes. Absolute value of a double. */
double abs_double_b427c(double value)
{
    if (0.0 >= value)
        return -value;
    return value;
}

/* 0xb42b0, 63 bytes. Sign of a double as +1.0 or -1.0 (zero gives -1.0). */
double sign_double_b42b0(double value)
{
    if (0.0 >= value)
        return -1.0;
    return 1.0;
}

/* 0xb45a2, 10 bytes. fcos on ST0, retried while the FPU reports an incomplete reduction. */
double cos_b45a2(double angle)
{
    return cos(angle);
}

/* 0xb45ac, 10 bytes. fsin on ST0, retried while the FPU reports an incomplete reduction. */
double sin_b45ac(double angle)
{
    return sin(angle);
}

/* 0xb45fa, 21 bytes. tan of ST0 (fptan, popping the pushed 1.0); with bit 0 of 0x1631f0 set the library emulation 0xfa3d4 is used instead. */
double tan_b45fa(double angle)
{
    return tan(angle);
}

/* 0xb4620, 91 bytes. Two-argument arctangent (y, x); 0.0 when both are zero. */
double atan2_b4620(double y, double x)
{
    uint32_t yhi = ((uint32_t *)&y)[1] & 0x7fffffffu;
    uint32_t ylo = ((uint32_t *)&y)[0];
    uint32_t xhi = ((uint32_t *)&x)[1] & 0x7fffffffu;
    uint32_t xlo = ((uint32_t *)&x)[0];

    if (yhi == 0 && ylo == 0 && xhi == 0 && xlo == 0)
        return 0.0;
    return atan2_dc1e9(y, x);
}

/* 0xdc1d4, 21 bytes. atan of ST0 (fld1; fpatan); the emulation path 0x10848c is used when bit 0 of 0x1631f0 is set. */
double atan_dc1d4(double value)
{
    return atan(value);
}

/* 0xdc1e9, 21 bytes. fpatan after an exchange: atan2(st0, st1) of the two x87 registers (ST0 = y, ST1 = x on entry); the emulation path 0x10848c is used when bit 0 of 0x1631f0 is set. */
double atan2_dc1e9(double st0, double st1)
{
    return atan2(st0, st1);
}

/* 0xe86f7, 60 bytes. (ret 8) Floor-like: take the integral part with 0x10d9c6 and add the constant at 0x190c8c when the fractional part is negative. */
double floor_e86f7(double x)
{
    double whole;
    double frac = modf_10d9c6(x, (uint32_t)(uintptr_t)&whole);
    if (frac < 0.0)
        whole += -1.0;
    return whole;
}

/* 0x10d9c6, 25 bytes. (ret 12) modf: truncate x toward zero (0x9d72c), store the integral part through ip and return the fractional part. */
double modf_10d9c6(double x, uint32_t ip)
{
    double whole = trunc(x);
    EF_F64(ip) = whole;
    return x - whole;
}
