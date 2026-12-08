/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Runtime floating-point text formatting: the E/F/G field formatter
 * (0x11d3f0) and its decimal digit conversion (0x120560). */

#include "ef_abi.h"

#include <math.h>
#include <stdint.h>

#define DIGIT_LIMIT 16
#define FIXED_FORMAT 'F'
#define EXPONENT_FORMAT 'E'
#define GENERAL_FORMAT 'G'

/* log10(x) as fldlg2 / fyl2x. */
static double log10_x87(double x);
#pragma aux log10_x87 = "fldlg2" "fxch st(1)" "fyl2x" \
    parm [8087] value [8087] modify exact []

/* fistp of an already integral value. */
static int32_t store_integer(double x);
#pragma aux store_integer = "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [eax] modify exact [eax]

static int is_zero_double(const double *value)
{
    const uint32_t *words = (const uint32_t *)value;
    return (words[1] & 0x7fffffffu) == 0u && words[0] == 0u;
}

/* 0x00120560, 486 bytes. Convert VALUE to NDIGITS decimal digits at BUF
 * (NUL-terminated) and return BUF. *SIGN is -1 for negative values and
 * *DEC receives the decimal exponent. With FMT 'F', NDIGITS counts the
 * digits after the decimal point. Infinities and NaNs are written as text
 * by 0x1204dc. Digit counts are limited to 16 (17 for the final string). */
char *convert_double_digits_120560(double value, int32_t ndigits, int32_t *dec,
                                   int32_t *sign, int32_t fmt, char *buf)
{
    uint16_t mantissa[4];
    char digits[20];
    int32_t estimate = 0;
    double whole;
    const char *src;
    char *dst;
    int32_t rounded;
    uint8_t limited;

    *sign = 0;
    *dec = 0;
    if (format_nonfinite_double(((uint32_t *)&value)[0], ((uint32_t *)&value)[1],
                                (ef_addr32)(uintptr_t)buf) != 0u)
        return buf;
    mantissa[0] = 0;
    mantissa[1] = 0;
    mantissa[2] = 0;
    mantissa[3] = 0;
    if (!is_zero_double(&value)) {
        if (0.0 > value) {
            *sign = -1;
            ((uint8_t *)&value)[7] ^= 0x80u;
        }
        frexp_120a60(0u, 0u, 0u, 0u, value, (ef_addr32)(uintptr_t)dec);
        /* Binary to decimal exponent: |e| * 3 / 10, rounded. */
        estimate = *dec;
        if (estimate < 0)
            estimate = -estimate;
        estimate = (estimate * 3 + 5) / 10;
        if (*dec < 0)
            estimate = -estimate;
        *dec = estimate;
        if (fmt == FIXED_FORMAT)
            ndigits += estimate;
        if (ndigits >= 0) {
            if (ndigits > DIGIT_LIMIT)
                ndigits = DIGIT_LIMIT;
            limited = 0;
            if (0.0 == modf_10d9c6(value, (uint32_t)(uintptr_t)&whole) &&
                ndigits > estimate) {
                limited = 1;
                ndigits = estimate;
            }
            rounded = round_at_decimal_exponent(*dec, value, ndigits,
                                                (ef_addr32)(uintptr_t)mantissa);
            if (rounded != 0) {
                *dec += rounded;
                if (fmt == FIXED_FORMAT || limited != 0)
                    ndigits += rounded;
                if (ndigits < 1)
                    ndigits = 1;
                else if (ndigits > DIGIT_LIMIT)
                    ndigits = DIGIT_LIMIT;
                if (round_at_decimal_exponent(*dec, value, ndigits,
                                              (ef_addr32)(uintptr_t)mantissa) > 0) {
                    ++*dec;
                    ++ndigits;
                }
            }
        }
        if ((mantissa[0] | mantissa[1] | mantissa[2] | mantissa[3]) == 0u) {
            *sign = 0;
            *dec = 0;
            if (fmt == FIXED_FORMAT)
                ndigits -= estimate;
        }
    }
    if (ndigits < 1)
        ndigits = 1;
    else if (ndigits > DIGIT_LIMIT + 1)
        ndigits = DIGIT_LIMIT + 1;
    u64_to_digits_10e2f5((ef_addr32)(uintptr_t)mantissa,
                         (ef_addr32)(uintptr_t)digits, (uint32_t)ndigits);
    src = digits;
    dst = buf;
    while ((*dst++ = *src++) != '\0') {
    }
    return buf;
}

/* 0x0011d3f0, 548 bytes. Format *VALUE into the WIDTH-byte field at OUT
 * (right-aligned, no terminator) in FMT 'E', 'F' or 'G' with PRECISION
 * digits. PLUS forces a '+' sign. SCALE is a FORTRAN-style kP scale
 * factor, EXP_CHAR (0 = none) and EXP_WIDTH describe the exponent. A field
 * that does not fit is filled with '*'. Returns OUT. */
char *format_float_field_11d3f0(char *out, const double *value, int32_t precision,
                                uint8_t plus, int32_t width, int32_t scale,
                                int32_t exp_width, uint8_t exp_char, uint8_t fmt)
{
    char digits[20];
    double magnitude;
    double scaled;
    int32_t dec;
    int32_t sign;
    int32_t ndigits;
    int32_t length;
    uint8_t mode;
    char *cursor;

    if (format_nonfinite_double(((const uint32_t *)value)[0],
                                ((const uint32_t *)value)[1],
                                (ef_addr32)(uintptr_t)digits) != 0u) {
        char *dst = out;
        length = 0;
        while (digits[length] != '\0') {
            if (length < width)
                *dst = digits[length];
            ++dst;
            ++length;
        }
        goto finish;
    }
    mode = fmt;
    if (mode == GENERAL_FORMAT) {
        magnitude = fabs(*value);
        if (!is_zero_double(&magnitude)) {
            int32_t exponent;
            magnitude = log10_x87(magnitude);
            exponent = store_integer(truncate_9d72c(floor_e86f7(magnitude)));
            if (exponent < -4 || precision <= exponent) {
                mode = EXPONENT_FORMAT;
            } else {
                if (!(0.0 > magnitude))
                    ++exponent;
                scale = 0;
                mode = FIXED_FORMAT;
                precision -= exponent;
            }
        } else {
            scale = 0;
            mode = FIXED_FORMAT;
        }
    }
    if (mode == EXPONENT_FORMAT &&
        (-precision >= scale || precision + 2 <= scale))
        goto overflow;
    ndigits = precision;
    if (fmt == EXPONENT_FORMAT) {
        if (scale > 0)
            ndigits = precision + 1;
        else if (scale < 0)
            ndigits = scale + precision;
    }
    scaled = *value;
    if (!is_zero_double(&scaled) && mode != EXPONENT_FORMAT && scale != 0)
        scaled = scale_by_table_ebee4(0u, 0u, 0u, 0u, scaled, scale);
    convert_double_digits_120560(scaled, ndigits, &dec, &sign, mode, digits);
    cursor = out;
    if (sign != 0)
        *cursor++ = '-';
    else if (plus != 0)
        *cursor++ = '+';
    if (mode == EXPONENT_FORMAT) {
        cursor = (char *)(uintptr_t)layout_digits_11d322(
            (uint32_t)(uintptr_t)cursor, (uint32_t)(uintptr_t)digits,
            scale, ndigits - scale);
        length = (int32_t)(cursor - out);
        if (exp_char != 0 && length < width) {
            *cursor++ = (char)exp_char;
            ++length;
        }
        if (!is_zero_double(&scaled))
            dec -= scale;
        length += (int32_t)format_signed_11d27b((uint32_t)(uintptr_t)cursor, dec,
                                                exp_width, width - length);
    } else if (width < dec + 1 + ndigits + (int32_t)(cursor - out)) {
        length = width + 1;
    } else {
        cursor = (char *)(uintptr_t)layout_digits_11d322(
            (uint32_t)(uintptr_t)cursor, (uint32_t)(uintptr_t)digits,
            dec, ndigits);
        length = (int32_t)(cursor - out);
    }
finish:
    if (length > width)
        goto overflow;
    right_align_number_11d385((uint32_t)(uintptr_t)out, length, width);
    return out;
overflow:
    fill_bytes_b3fb0((ef_addr32)(uintptr_t)out, '*', (uint32_t)width);
    return out;
}
