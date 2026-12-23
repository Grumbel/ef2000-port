/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Conversions between degrees, angle words, radians and other units. */

#include <math.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* 0x2aa08, 42 bytes. Convert a packed 16.16 pair to doubles and clear the third component. */
void unpack_pair_2aa08(ef_addr32 out, ef_addr32 in)
{
    EF_F64(out) = word_to_scaled_b4230(EF_S16(in));
    EF_F64(out + 8u) = word_to_scaled_b4230(EF_S32(in) >> 16);
    EF_U32(out + 0x10u) = 0;
    EF_U32(out + 0x14u) = 0;
}

/* 0x45fc4, 69 bytes. Scale a double to an angle word, wrapping negatives. */
int32_t scale_to_angle_45fc4(double value)
{
    value = value * 180.0 * 0.3183098861827565;
    if (0.0 > value)
        value = value + 360.0;
    return (int32_t)value;
}

/* 0x4600c, 42 bytes. Negated scaled double truncated to a byte. */
uint8_t scale_to_byte_4600c(double value)
{
    value = -value * 3.2808 * 0.001;
    return (uint8_t)(int32_t)value;
}

/* 0x52eb0, 13 bytes. Scale a float to double. */
double scale_float_52eb0(float value)
{
    return (double)value * 0.4101049868766404;
}

/* 0x88ddc, 115 bytes. Store three scaled doubles as angle words in an output record. */
void store_scaled_angles_88ddc(ef_addr32 out, double a0, double a1, double a2)
{
    int32_t x;
    int32_t y;

    a0 = a0 * 32768.0 * 0.3183098861827565;
    a1 = a1 * 32768.0 * 0.3183098861827565;
    a2 = a2 * 1.942;
    x = (int32_t)(-a0);
    y = (int32_t)a1;
    EF_U16(out + 0xcu) = (uint16_t)x;
    EF_S32(out + 0x26u) = (int32_t)a2;
    EF_U16(out + 0xeu) = (uint16_t)y;
}

/* 0xb4230, 31 bytes. Convert a signed word to a scaled double. */
double word_to_scaled_b4230(int16_t value)
{
    return ((double)value * 2048.0 + 1024.0) * 2.4384;
}

/* 0xb4250, 42 bytes. Convert a double to a scaled integer. */
int32_t double_to_scaled_b4250(double value)
{
    return (int32_t)((value * 0.4101049868766404 + (-1024.0)) * (1.0 / 2048.0));
}

/* 0xb42f0, 113 bytes. Wrap an angle in degrees into its canonical range. */
double wrap_angle_b42f0(double value)
{
    if (value > 31.415926536 || value < -31.415926536)
        value = 0.0;
    while (value > 3.1415926536)
        value = value + (-6.2831853072);
    while (!(value > -3.1415926536))
        value = value + 6.2831853072;
    return value;
}

/* 0xf8250, 19 bytes (ret 8). Degrees to radians with the game's constants
   pi (3.141592654 at 0x1932a4) and 1/180 (0x1932ac); the scaled sin/cos
   wrappers above use the same product. The result is left in ST0; both
   products stay in the x87 register, so 1e308 degrees does not overflow. */
double degrees_to_radians_f8250(double degrees)
{
    return degrees * 3.141592654 * 0.005555555555555555;
}

/* 0xf8278, 29 bytes. sin of the argument scaled by the two constants used in 0xf8250 (0x1932a4 and 0x1932ac). */
double sin_scaled_f8278(double angle)
{
    return sin(angle * 3.141592654 * 0.005555555555555555);
}

/* 0xf8298, 29 bytes. cos of the same scaled argument. */
double cos_scaled_f8298(double angle)
{
    return cos(angle * 3.141592654 * 0.005555555555555555);
}

/* 0xf8314, 78 bytes. Divide a value by a word scaled with 0x1932cc, 0.0 when the divisor is zero. */
double divide_by_scaled_word_f8314(int16_t n, double value)
{
    double scale = (double)n * 0.016666666666666666;

    if (scale != 0.0)
        return value / scale;
    return 0.0;
}
