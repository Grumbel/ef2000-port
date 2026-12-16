/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"

typedef union parsed_decimal {
    double value;
    struct {
        uint32_t low;
        uint32_t high;
    } words;
} parsed_decimal;

#ifdef EF_DECOMP_NATIVE
#define g_decimal_overflow_value \
    (*(const parsed_decimal *)ef_guest_memory_ptr(0x00195bf4u))
#else
extern const parsed_decimal g_decimal_overflow_value;
#endif

static int is_decimal_digit(uint8_t character)
{
    return character >= '0' && character <= '9';
}

static int32_t read_decimal_exponent(const uint8_t **cursor)
{
    const uint8_t *start = *cursor;
    const uint8_t *digit = start + 1;
    int32_t exponent = 0;
    int negative = *digit == '-';

    if (*digit == '+' || negative)
        ++digit;
    if (!is_decimal_digit(*digit))
        return 0;

    do {
        if (exponent < 1000)
            exponent = exponent * 10 + (*digit - '0');
        ++digit;
    } while (is_decimal_digit(*digit));
    *cursor = digit;
    return negative ? -exponent : exponent;
}

/* 0x9d55d. Parse the runtime's ASCII decimal form and return a binary64. */
double parse_decimal_9d55d(ef_addr32 text, ef_addr32 end_pointer)
{
    enum { max_significant_digits = 17 };
    const uint8_t *start = ef_guest_memory_ptr(text);
    const uint8_t *cursor = start;
    const uint8_t *end = start;
    char digits[max_significant_digits + 1];
    uint32_t count = 0;
    uint32_t fraction_digits = 0;
    int32_t exponent = 0;
    int32_t magnitude;
    int negative;
    int saw_digit = 0;
    int saw_point = 0;
    parsed_decimal result;

    while (*cursor == ' ' || (*cursor >= 9 && *cursor <= 13))
        ++cursor;

    negative = *cursor == '-';
    if (*cursor == '+' || negative)
        ++cursor;

    for (;;) {
        uint8_t character = *cursor;
        if (character == '.' && !saw_point) {
            saw_point = 1;
        } else if (is_decimal_digit(character)) {
            saw_digit = 1;
            fraction_digits += saw_point;
            if (count != 0 || character != '0') {
                if (count < max_significant_digits)
                    digits[count] = character;
                ++count;
            }
        } else {
            break;
        }
        ++cursor;
    }

    if (saw_digit) {
        if (*cursor == 'e' || *cursor == 'E')
            exponent = read_decimal_exponent(&cursor);
        end = cursor;
    }

    exponent = (int32_t)((uint32_t)exponent - fraction_digits);
    if (count > max_significant_digits) {
        exponent = (int32_t)((uint32_t)exponent + count - max_significant_digits);
        count = max_significant_digits;
    }
    while (count != 0 && digits[count - 1] == '0') {
        exponent = (int32_t)((uint32_t)exponent + 1u);
        --count;
    }

    result.words.low = 0;
    result.words.high = 0;
    if (count != 0) {
        digits[count] = '\0';
        decimal_string_to_double_ebdcc(ef_guest_address(digits),
                                       ef_guest_address(&result));
        magnitude = (int32_t)((uint32_t)exponent + count - 1u);
        if (magnitude > 308) {
            report_error_14_ebe79();
            result = g_decimal_overflow_value;
            if (negative)
                result.words.high ^= 0x80000000u;
        } else if (magnitude < -308) {
            report_error_14_ebe79();
            result.words.low = 0;
            result.words.high = 0;
        } else {
            if (exponent != 0)
                result.value = guest_fn_ebee4(result.words.low, result.words.high, exponent);
            if (negative)
                result.words.high ^= 0x80000000u;
        }
    }

    if (end_pointer != 0)
        EF_U32(end_pointer) = ef_guest_address(end);
    return result.value;
}
