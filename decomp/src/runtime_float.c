/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>

#include "ef_abi.h"
#include "ef_mem.h"

#define TEXT_INF 0x00195a88u /* "inf" */
#define TEXT_NAN 0x00195a8cu /* "nan" */

#define DOUBLE_EXPONENT  0x7ff00000u
#define DOUBLE_SIGN      0x80000000u
#define DOUBLE_MANTISSA  0x000fffffu

/* 0x1204dc, 132 bytes. printf helper: if the double LO:HI (two stack
 * dwords) is an infinity or NaN, write an optional '-' and "inf" or "nan"
 * (four bytes, with the terminator) to OUT and return 1; finite values
 * return 0 and write nothing. Callee pops its 12 bytes of arguments. */
uint32_t format_nonfinite_double(uint32_t lo, uint32_t hi, ef_addr32 out)
{
	if ((hi & DOUBLE_EXPONENT) != DOUBLE_EXPONENT)
		return 0u;
	if ((hi & DOUBLE_SIGN) != 0u) {
		EF_U8(out) = '-';
		out++;
	}
	if ((lo | (hi & DOUBLE_MANTISSA)) == 0u)
		EF_U32(out) = EF_U32(TEXT_INF);
	else
		EF_U32(out) = EF_U32(TEXT_NAN);
	return 1u;
}

#define EXTENDED_BIAS_SHIFT 0x3c00u /* 16383 - 1023 */
#define FPU_ZERO_DIVIDE     0x8304u
#define FPU_INVALID         0x8101u /* AL: invalid-operation flag, AH: signal code */
#define FPU_RAISE           0x000ee43cu /* set status, signal unless masked; EBP = context */

/* 0xeffb4, 128 bytes. Soft-float runtime: widen the double HI:LO to the
 * 80-bit extended format at OUT (explicit integer bit, rebiased
 * exponent, normalized denormals; zero loses its sign). A signalling NaN
 * raises invalid operation through 0xee43c on the emulator context in
 * EBP and becomes quiet. */
/* The caller's EBP: the entry has a standard frame (pragma "frame"), so
 * it is the saved value at [EBP]. */
static uint32_t soft_float_context(void);
#pragma aux soft_float_context = "mov eax,[ebp]" value [eax] modify exact [eax]

void double_to_extended_effb4(uint32_t lo, uint32_t hi, ef_addr32 out)
{
	ef_addr32 context = soft_float_context();
	uint32_t mant_lo = lo << 11;
	uint32_t mant_hi = (hi << 11) | (lo >> 21);
	uint16_t exponent = (uint16_t)((hi >> 20) & 0x7ffu);
	uint16_t sign = (hi & 0x80000000u) != 0u ? 0x8000u : 0u;

	if (exponent == 0u) {
		if ((mant_hi | mant_lo) == 0u) {
			sign = 0u;
		} else {
			exponent = EXTENDED_BIAS_SHIFT + 1u;
			if (mant_hi == 0u) {
				mant_hi = mant_lo;
				mant_lo = 0u;
				exponent -= 32u;
			}
			while ((mant_hi & 0x80000000u) == 0u) {
				mant_hi = (mant_hi << 1) | (mant_lo >> 31);
				mant_lo <<= 1;
				exponent--;
			}
		}
	} else if (exponent == 0x7ffu) {
		exponent = 0x7fffu;
		if ((mant_hi & 0x7fffffffu) != 0u || mant_lo != 0u) {
			guest_callptr_ebp_x(FPU_RAISE, FPU_INVALID, context);
			mant_hi |= 0x40000000u;
		}
		mant_hi |= 0x80000000u;
	} else {
		exponent += EXTENDED_BIAS_SHIFT;
		mant_hi |= 0x80000000u;
	}
	EF_U32(out) = mant_lo;
	EF_U32(out + 4u) = mant_hi;
	EF_U16(out + 8u) = (uint16_t)(sign | exponent);
}

/* 0x120800, 21 bytes. Keep the caller's rounding and precision modes
 * while enabling invalid operation, divide-by-zero and overflow traps. */
#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
void x87_unmask_exceptions(void)
{
    volatile uint16_t control = 0u;

    __asm {
        fstcw control
        fwait
    }
    control &= (uint16_t)~0x000du;
    __asm {
        fldcw control
        fwait
    }
}
#elif defined(EF_DECOMP_NATIVE)
/* Keep the guest control word separate from the host FP environment. */
#include "ef_native_x87.h"
void x87_unmask_exceptions(void)
{
    native_x87_control_word &= (uint16_t)~0x000du;
}
#endif

#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
void guest_fn_10e28a(ef_addr32 source, ef_addr32 destination);
#pragma aux guest_fn_10e28a parm [eax] [edx] modify exact []

/* 0xebea3, 65 bytes. Scale to the requested exponent, round into the
 * destination, then return the correction required by the rounded value. */
int32_t round_at_decimal_exponent(int32_t exponent, volatile double value,
                                  int32_t requested, ef_addr32 destination)
{
    ef_addr32 bits = (ef_addr32)&value;

    if (exponent != requested)
        value = guest_fn_ebee4(EF_U32(bits), EF_U32(bits + 4u), requested - exponent);

    guest_fn_10e28a(bits, destination);
    return adjust_decimal_exponent(requested, destination);
}
#endif

typedef struct soft_extended_record {
    uint32_t low;
    uint32_t high;
    uint16_t exponent;
} soft_extended_record;

typedef char soft_extended_high_offset[(offsetof(soft_extended_record, high) == 4) ? 1 : -1];
typedef char soft_extended_exponent_offset[(offsetof(soft_extended_record, exponent) == 8) ? 1 : -1];

static uint64_t store_extended_product(ef_addr32 record, uint32_t left_low,
                                   uint32_t left_high, uint32_t right_low,
                                   uint32_t right_high, uint32_t exponents);
#pragma aux store_extended_product = \
    "call multiply_soft_extended_efdae" \
    "mov [edi],eax" "mov [edi+4],edx" "mov [edi+8],si" \
    parm [edi] [eax] [edx] [ebx] [ecx] [esi] value [edx eax] \
    modify exact [eax ebx ecx edx esi]

/* 0xf07cd. The software x87 FYL2X path reduces the first operand in
 * place to ln(x), multiplies the second operand by it, then converts
 * the product to base 2 at the emulator's 80-bit precision. */
void log_times_extended_f07cd(ef_addr32 operand, ef_addr32 result)
{
    uint32_t low, high, exponents;

    soft_extended_ln_in_place(operand);
    soft_extended_product_record(operand, result, result);

    low = EF_U32(result);
    high = EF_U32(result + 4u);
    exponents = ((uint32_t)EF_U16(result + 8u) << 16) | 0x3fffu;
    /* Mantissa of log2(e), with its biased exponent in the low word. */
    store_extended_product(result, 0x5c17f0bdu, 0xb8aa3b29u,
                           low, high, exponents);
}

typedef struct soft_extended_accumulator {
    uint32_t low;
    uint32_t high;
    uint32_t exponent;
} soft_extended_accumulator;

typedef char soft_accumulator_high_offset[(offsetof(soft_extended_accumulator, high) == 4) ? 1 : -1];
typedef char soft_accumulator_exponent_offset[(offsetof(soft_extended_accumulator, exponent) == 8) ? 1 : -1];

static uint32_t read_soft_code_word(ef_addr32 address);
static uint32_t read_soft_code_dword(ef_addr32 address);
static void add_soft_coefficient(soft_extended_accumulator *acc,
                                 uint32_t low, uint32_t high,
                                 uint32_t exponents);
static uint64_t return_soft_accumulator(const soft_extended_accumulator *acc);
#pragma aux read_soft_code_word = "movzx eax,word ptr cs:[eax]" \
    parm [eax] value [eax] modify exact [eax]
#pragma aux read_soft_code_dword = "mov eax,cs:[eax]" \
    parm [eax] value [eax] modify exact [eax]
#pragma aux add_soft_coefficient = \
    "mov eax,[edi]" "mov edx,[edi+4]" \
    "call add_soft_extended_ef9aa" \
    "mov [edi],eax" "mov [edi+4],edx" "mov [edi+8],esi" \
    parm [edi] [ebx] [ecx] [esi] modify exact [eax ebx ecx edx esi]
#pragma aux return_soft_accumulator = \
    "mov eax,[edi]" "mov edx,[edi+4]" "mov esi,[edi+8]" \
    parm [edi] value [edx eax] modify exact [eax edx esi]

typedef struct soft_x87_compare_environment {
    uint8_t reserved[4];
    uint16_t status;
    uint16_t reserved6;
    uint16_t tags;
} soft_x87_compare_environment;

typedef struct soft_x87_pop_result {
    uint32_t status_after_compare;
    uint32_t next_slot;
    uint32_t top_bits;
} soft_x87_pop_result;

EF_STATIC_ASSERT(soft_x87_compare_status, offsetof(soft_x87_compare_environment, status) == 4);
EF_STATIC_ASSERT(soft_x87_compare_tags, offsetof(soft_x87_compare_environment, tags) == 8);
EF_STATIC_ASSERT(soft_x87_pop_status, offsetof(soft_x87_pop_result, status_after_compare) == 0);
EF_STATIC_ASSERT(soft_x87_pop_slot, offsetof(soft_x87_pop_result, next_slot) == 4);
EF_STATIC_ASSERT(soft_x87_pop_top, offsetof(soft_x87_pop_result, top_bits) == 8);

extern const uint8_t g_soft_x87_compare_flags[];
extern const uint16_t g_soft_x87_tag_clear;
extern const uint16_t g_soft_x87_tag_empty;
extern const uint16_t g_soft_x87_next_stack_slot;
extern const uint16_t g_soft_x87_stack_top_bits;

static uint32_t read_soft_code_byte(ef_addr32 address);
#pragma aux read_soft_code_byte = "movzx eax,byte ptr cs:[eax]" \
    parm [eax] value [eax] modify exact [eax]

static void pop_soft_x87_comparison(soft_x87_compare_environment *environment,
                                   uint32_t slot, uint32_t condition_index,
                                   soft_x87_pop_result *result);
#pragma aux pop_soft_x87_comparison parm [eax] [edi] [edx] [ecx] \
    modify exact [eax ecx edx]

static void pop_soft_x87_comparison(soft_x87_compare_environment *environment,
                                   uint32_t slot, uint32_t condition_index,
                                   soft_x87_pop_result *result)
{
    uint16_t status = (environment->status & 0xb8ffu)
        | (uint16_t)(read_soft_code_byte(ef_guest_address(&g_soft_x87_compare_flags) + condition_index) << 8);

    environment->status = status;
    environment->tags &= (uint16_t)read_soft_code_word(ef_guest_address(&g_soft_x87_tag_clear) + slot);
    environment->tags |= (uint16_t)read_soft_code_word(ef_guest_address(&g_soft_x87_tag_empty) + slot);
    result->status_after_compare = status;
    result->next_slot = read_soft_code_word(ef_guest_address(&g_soft_x87_next_stack_slot) + slot);
    result->top_bits = read_soft_code_word(ef_guest_address(&g_soft_x87_stack_top_bits) + result->next_slot);
    environment->status &= 0xc7ffu;
}

static void resume_soft_x87_after_compare(void);
/* Keep the intermediate status in DX and the final OR flags live at dispatch. */
#pragma aux resume_soft_x87_after_compare = \
    "inc eax" "push eax" "push ecx" "push edx" "sub esp,12" \
    "mov edx,eax" "mov eax,ebp" "mov ecx,esp" "call pop_soft_x87_comparison" \
    "mov edi,[esp+4]" "mov bx,[esp+8]" "mov edx,[esp+12]" "mov dx,[esp]" \
    "lea esp,[esp+16]" "pop ecx" "pop eax" "or word ptr ds:[ebp+4],bx" \
    "jmp decode_soft_x87_next_ee22c" parm [] modify exact [eax ebx edx edi]

/* 0xee3ce. Record comparison flags, mark the old top empty and pop it. */
void pop_soft_x87_compare_ee3ce(void)
{
    resume_soft_x87_after_compare();
}

/* Keep the guard and following bits from aligning the smaller operand.
 * The 32-bit boundary records only whether the low dword was nonzero. */
static uint32_t soft_alignment_tail(uint64_t mantissa, unsigned gap)
{
    uint32_t low = (uint32_t)mantissa;
    uint32_t high = (uint32_t)(mantissa >> 32);

    if (gap < 32u)
        return gap == 0u ? 0u : low << (32u - gap);
    if (gap == 32u)
        return low != 0u;
    return (high << (64u - gap)) | (low != 0u);
}

/* 0xef9aa. Align the smaller significand, combine signed magnitudes,
 * and normalize using the emulator's guard and sticky bits. */
uint64_t add_soft_extended_ef9aa(uint32_t left_low, uint32_t left_high,
                                uint32_t right_low, uint32_t right_high,
                                uint32_t exponents)
{
    const uint64_t integer_bit = (uint64_t)1 << 63;
    soft_extended_accumulator result;
    uint64_t smaller = ((uint64_t)left_high << 32) | left_low;
    uint64_t larger = ((uint64_t)right_high << 32) | right_low;
    uint16_t left = (uint16_t)exponents;
    uint16_t right = (uint16_t)(exponents >> 16);
    uint16_t left_exponent = left & 0x7fffu;
    uint16_t right_exponent = right & 0x7fffu;
    uint16_t exponent = right_exponent;
    uint16_t sign = right & 0x8000u;
    uint64_t mantissa;

    if (smaller == 0u && left_exponent == 0u) {
        mantissa = larger;
        result.exponent = (larger == 0u && right_exponent == 0u)
            ? (uint32_t)right << 1 : right;
    } else if (larger == 0u && right_exponent == 0u) {
        mantissa = smaller;
        result.exponent = exponents;
    } else {
        unsigned gap;
        uint32_t tail;
        int carry;

        if (left_exponent > right_exponent) {
            uint64_t swap = larger;

            larger = smaller;
            smaller = swap;
            exponent = left_exponent;
            sign = left & 0x8000u;
        }
        gap = left_exponent > right_exponent
            ? left_exponent - right_exponent : right_exponent - left_exponent;
        if (gap > 64u) {
            mantissa = larger;
        } else {
            tail = soft_alignment_tail(smaller, gap);
            smaller = gap == 64u ? 0u : smaller >> gap;
            if (((left ^ right) & 0x8000u) != 0u) {
                mantissa = smaller - larger;
                carry = 0;
                sign ^= 0x8000u;
                if (smaller < larger || larger == 0u) {
                    if (gap == 64u && (tail & 0x7fffffffu) != 0u)
                        ++mantissa;
                    mantissa = 0u - mantissa;
                    sign ^= 0x8000u;
                }
            } else {
                mantissa = smaller + larger;
                carry = mantissa < larger;
            }

            if (mantissa == 0u && !carry) {
                exponent = 0u;
                sign = 0u;
            } else if (exponent != 0u) {
                if (!carry) {
                    unsigned incoming = tail >> 31;

                    do {
                        if (--exponent == 0u)
                            break;
                        carry = (mantissa & integer_bit) != 0u;
                        mantissa = (mantissa << 1) | incoming;
                        incoming = 0u;
                    } while (!carry);
                }
                if (carry) {
                    int round = (mantissa & 1u) != 0u;

                    ++exponent;
                    mantissa = (mantissa >> 1) | integer_bit;
                    if (exponent == 0x7fffu) {
                        mantissa = integer_bit;
                    } else if (round) {
                        int increment = (tail & 0x7fffffffu) != 0u
                            ? (tail >> 31) != 0u : (mantissa & 1u) != 0u;

                        if (increment && ++mantissa == 0u) {
                            mantissa = integer_bit;
                            ++exponent;
                        }
                    }
                }
            }
        }
        result.exponent = ((uint32_t)(exponent & 0x8000u) << 1) |
                          (exponent & 0x7fffu) | sign;
    }
    result.low = (uint32_t)mantissa;
    result.high = (uint32_t)(mantissa >> 32);
    return return_soft_accumulator(&result);
}

/* 0xefdae. Multiply the integer significands, normalize and round to
 * nearest even before denormalizing. ESI carries both input sign/exponents
 * and the result sign/exponent. */
uint64_t multiply_soft_extended_efdae(uint32_t left_low, uint32_t left_high,
                                     uint32_t right_low, uint32_t right_high,
                                     uint32_t exponents)
{
    soft_extended_accumulator result;
    uint16_t left_exponent = (uint16_t)exponents & 0x7fffu;
    uint16_t right_exponent = (uint16_t)(exponents >> 16) & 0x7fffu;
    uint16_t sign = (uint16_t)(exponents ^ (exponents >> 16)) & 0x8000u;
    int32_t exponent = (int32_t)left_exponent + right_exponent - 0x3ffe;
    uint64_t mantissa = 0;

    if ((left_low | left_high | left_exponent) == 0u) {
        /* The left-zero fast path leaves the other exponent in high ESI. */
        result.exponent = exponents & 0xffff0000u;
    } else if ((right_low | right_high | right_exponent) == 0u ||
               exponent < -64) {
        result.exponent = 0;
    } else {
        const uint64_t integer_bit = (uint64_t)1 << 63;

        if (exponent < 0x7fff) {
            uint64_t bottom = (uint64_t)left_low * right_low;
            uint64_t cross = (uint64_t)left_high * right_low + (bottom >> 32);
            uint64_t middle = (uint64_t)left_low * right_high + (uint32_t)cross;
            uint64_t discarded = ((uint64_t)(uint32_t)middle << 32) | (uint32_t)bottom;

            mantissa = (uint64_t)left_high * right_high + (cross >> 32) + (middle >> 32);
            if ((mantissa & integer_bit) == 0u) {
                mantissa = (mantissa << 1) | (discarded >> 63);
                discarded <<= 1;
                --exponent;
            }
            if (discarded > integer_bit || (discarded == integer_bit && (mantissa & 1u))) {
                if (++mantissa == 0u) {
                    mantissa = integer_bit;
                    ++exponent;
                }
            }
        }
        if (exponent >= 0x7fff) {
            mantissa = integer_bit;
            exponent = 0x7fff;
        } else if (exponent <= 0) {
            /* The paired SHRDs mask CL to five bits, including for counts
             * of 32 and 64. Exponent zero uses a one-bit shift. */
            unsigned shift = exponent == 0 ? 1u : (unsigned)-exponent & 31u;

            mantissa >>= shift;
            exponent = 0;
        }
        result.exponent = sign | (uint16_t)exponent;
    }
    result.low = (uint32_t)mantissa;
    result.high = (uint32_t)(mantissa >> 32);
    return return_soft_accumulator(&result);
}

/* A denormal significand must be shifted before dividing. The exponent
 * wraps in its original 16-bit field while the sign stays separate. */
static uint16_t normalize_soft_division_operand(uint64_t *mantissa, uint16_t exponent)
{
    if (exponent == 0u) {
        do {
            *mantissa <<= 1;
            --exponent;
        } while ((*mantissa >> 63) == 0u);
    }
    return exponent;
}

/* Return the high 64 quotient bits, truncating as the software divider
 * does. The extra leading bit is present when the ratio is at least one. */
static uint64_t divide_soft_significands(uint64_t numerator, uint64_t denominator,
                                         int has_integer_bit)
{
    uint64_t remainder = numerator;
    uint64_t quotient = 0;
    unsigned bits = 64;

    if (has_integer_bit) {
        remainder -= denominator;
        quotient = 1u;
        --bits;
    }
    while (bits-- != 0u) {
        int carry = (remainder >> 63) != 0u;

        remainder <<= 1;
        quotient <<= 1;
        if (carry || remainder >= denominator) {
            remainder -= denominator;
            quotient |= 1u;
        }
    }
    return quotient;
}

static uint32_t pack_soft_division_exponent(uint32_t exponent)
{
    uint32_t shifted = exponent << 1;

    return (shifted & 0xffff0000u) | (exponent & 0x7fffu) |
           ((exponent >> 31) << 15);
}

/* 0xefbd9. Divide the extended significands and preserve the emulated
 * x87 exception status and the original exponent arithmetic. */
uint64_t divide_soft_extended_efbd9(uint32_t left_low, uint32_t left_high,
                                   uint32_t right_low, uint32_t right_high,
                                   uint32_t exponents)
{
    const uint64_t integer_bit = (uint64_t)1 << 63;
    soft_extended_accumulator result;
    uint64_t numerator = ((uint64_t)left_high << 32) | left_low;
    uint64_t denominator = ((uint64_t)right_high << 32) | right_low;
    uint16_t left_exponent = (uint16_t)exponents & 0x7fffu;
    uint16_t right_exponent = (uint16_t)(exponents >> 16) & 0x7fffu;
    uint32_t sign = ((exponents << 16) ^ exponents) & 0x80000000u;
    uint64_t quotient = 0;

    if (denominator == 0u && right_exponent == 0u) {
        ef_addr32 context = soft_float_context();

        if (numerator == 0u && left_exponent == 0u) {
            guest_callptr_ebp_x(FPU_RAISE, FPU_INVALID, context);
            quotient = integer_bit | (integer_bit >> 1);
            result.exponent = (exponents & 0xffff0000u) | 0xffffu;
        } else {
            guest_callptr_ebp_x(FPU_RAISE, FPU_ZERO_DIVIDE, context);
            quotient = integer_bit;
            result.exponent = exponents | 0x7fffu;
        }
    } else if (numerator == 0u && left_exponent == 0u) {
        result.exponent = exponents & 0xffff0000u;
    } else {
        int16_t exponent;

        left_exponent = normalize_soft_division_operand(&numerator, left_exponent);
        right_exponent = normalize_soft_division_operand(&denominator, right_exponent);
        exponent = (int16_t)(left_exponent - right_exponent + 0x3fff);
        if (exponent == 0x7fff) {
            quotient = integer_bit;
            result.exponent = (exponents >> 16) | 0x7fffu;
        } else if (exponent < -64) {
            result.exponent = 0u;
        } else {
            int has_integer_bit = numerator >= denominator;
            uint32_t exponent_word = sign | (uint16_t)(exponent - 1);

            quotient = divide_soft_significands(numerator, denominator, has_integer_bit);
            exponent_word += has_integer_bit;
            exponent = (int16_t)exponent_word;
            if (exponent <= 0) {
                unsigned shift = exponent == 0 ? 1u : (unsigned)-exponent & 31u;

                quotient >>= shift;
                exponent_word &= 0xffff0000u;
            }
            result.exponent = pack_soft_division_exponent(exponent_word);
        }
    }
    result.low = (uint32_t)quotient;
    result.high = (uint32_t)(quotient >> 32);
    return return_soft_accumulator(&result);
}

/* 0xf0fac. Evaluate a highest-degree-first coefficient table in CS
 * using the software extended multiply and add for every Horner step. */
uint64_t evaluate_soft_extended_polynomial_f0fac(uint32_t low, uint32_t high,
                                                uint32_t degree,
                                                ef_addr32 coefficients,
                                                uint32_t exponent)
{
    soft_extended_accumulator acc;
    uint32_t argument_exponent = (exponent & 0xffffu) << 16;

    acc.low = read_soft_code_dword(coefficients);
    acc.high = read_soft_code_dword(coefficients + 4u);
    acc.exponent = read_soft_code_word(coefficients + 8u);
    do {
        uint32_t coefficient_low, coefficient_high, coefficient_exponent;

        store_extended_product(ef_guest_address(&acc), acc.low, acc.high, low, high,
                               argument_exponent | (uint16_t)acc.exponent);
        coefficients += 10u;
        coefficient_low = read_soft_code_dword(coefficients);
        coefficient_high = read_soft_code_dword(coefficients + 4u);
        coefficient_exponent = read_soft_code_word(coefficients + 8u);
        add_soft_coefficient(&acc, coefficient_low, coefficient_high,
                             (coefficient_exponent << 16) | (uint16_t)acc.exponent);
    } while (--degree != 0u);
    return return_soft_accumulator(&acc);
}

static void evaluate_extended_polynomial(ef_addr32 record, ef_addr32 coefficients,
                                         uint32_t degree);
#pragma aux evaluate_extended_polynomial = \
    "mov eax,[edi]" "mov edx,[edi+4]" "movzx esi,word ptr [edi+8]" \
    "call evaluate_soft_extended_polynomial_f0fac" \
    "mov [edi],eax" "mov [edi+4],edx" "mov [edi+8],si" \
    parm [edi] [ecx] [ebx] modify exact [eax ebx edx esi]

/* 0xf0ffe. Evaluate x * P(x*x), with each operation rounded to the
 * software extended format. Keep x intact until the final product. */
uint64_t evaluate_odd_extended_polynomial_f0ffe(ef_addr32 operand,
                                               ef_addr32 coefficients,
                                               uint32_t degree)
{
    soft_extended_record temporary;
    ef_addr32 square = ef_guest_address(&temporary);
    uint32_t low = EF_U32(operand);
    uint32_t high = EF_U32(operand + 4u);
    uint32_t exponent = EF_U16(operand + 8u);

    store_extended_product(square, low, high, low, high,
                           (exponent << 16) | exponent);
    evaluate_extended_polynomial(square, coefficients, degree);

    exponent = (exponent << 16) | temporary.exponent;
    return store_extended_product(operand, temporary.low, temporary.high,
                                  low, high, exponent);
}

extern uint8_t g_soft_log_numerator_coefficients;
extern uint8_t g_soft_log_denominator_coefficients;

static void divide_soft_records(soft_extended_accumulator *left,
                                const soft_extended_accumulator *right,
                                ef_addr32 context);
#pragma aux divide_soft_records = \
    "push ebp" "mov ebp,esi" \
    "movzx esi,word ptr [edx+8]" "shl esi,16" "mov si,[edi+8]" \
    "mov ebx,[edx]" "mov ecx,[edx+4]" "mov eax,[edi]" "mov edx,[edi+4]" \
    "call divide_soft_extended_efbd9" "pop ebp" \
    "mov [edi],eax" "mov [edi+4],edx" "mov [edi+8],esi" \
    parm [edi] [edx] [esi] modify exact [eax ebx ecx edx esi]

static void multiply_soft_records(soft_extended_accumulator *left,
                                  const soft_extended_accumulator *right)
{
    uint32_t exponents = (right->exponent << 16) | (uint16_t)left->exponent;

    store_extended_product(ef_guest_address(left), left->low, left->high,
                           right->low, right->high, exponents);
}

static void add_soft_records(soft_extended_accumulator *left,
                             const soft_extended_accumulator *right)
{
    uint32_t exponents = (right->exponent << 16) | (uint16_t)left->exponent;

    add_soft_coefficient(left, right->low, right->high, exponents);
}

static void write_soft_record(ef_addr32 operand,
                                  const soft_extended_accumulator *value)
{
    EF_U32(operand) = value->low;
    EF_U32(operand + 4u) = value->high;
    EF_U16(operand + 8u) = (uint16_t)value->exponent;
}

static void read_soft_record(soft_extended_accumulator *value, ef_addr32 operand)
{
    value->low = EF_U32(operand);
    value->high = EF_U32(operand + 4u);
    value->exponent = EF_U16(operand + 8u);
}

extern uint8_t g_soft_atan_coefficients;

static const soft_extended_accumulator pi_over_two = {0x2168c235u, 0xc90fdaa2u, 0x3fffu};

/* 0xf03cc. The software FPATAN entry handles axes before dividing. Its
 * zero tests inspect only the exponent, as does its negative-angle fixup. */
void soft_extended_atan2(ef_addr32 y, ef_addr32 x, ef_addr32 result)
{
    ef_addr32 context = soft_float_context();
    uint16_t y_exponent = EF_U16(y + 8u);
    uint16_t x_exponent = EF_U16(x + 8u);
    soft_extended_accumulator angle;

    if ((y_exponent & 0x7fffu) == 0u) {
        if ((x_exponent & 0x8000u) != 0u) {
            angle = pi_over_two;
            angle.exponent = 0x4000u;
        } else {
            angle.low = 0u;
            angle.high = 0u;
            angle.exponent = 0u;
        }
        write_soft_record(result, &angle);
    } else if ((x_exponent & 0x7fffu) == 0u) {
        angle = pi_over_two;
        angle.exponent |= y_exponent & 0x8000u;
        write_soft_record(result, &angle);
    } else {
        soft_extended_accumulator denominator, adjustment = pi_over_two;
        int8_t angle_exponent_high;

        read_soft_record(&angle, y);
        read_soft_record(&denominator, x);
        divide_soft_records(&angle, &denominator, context);
        write_soft_record(result, &angle);
        soft_extended_atan_in_place(result);
        angle_exponent_high = (int8_t)EF_U8(result + 9u);

        if ((y_exponent & 0x8000u) == 0u && angle_exponent_high < 0) {
            adjustment.exponent = 0x4000u;
        } else if ((y_exponent & 0x8000u) != 0u && angle_exponent_high > 0) {
            adjustment.exponent = 0xc000u;
        } else {
            return;
        }
        read_soft_record(&angle, result);
        add_soft_records(&angle, &adjustment);
        write_soft_record(result, &angle);
    }
}

/* 0xf0482. Use the reciprocal above unity and the tangent subtraction
 * identity above tan(pi/12) before evaluating the odd atan polynomial. */
void soft_extended_atan_in_place(ef_addr32 operand)
{
    static const soft_extended_accumulator one = {0, 0x80000000u, 0x3fffu};
    static const soft_extended_accumulator minus_one = {0, 0x80000000u, 0xbfffu};
    static const soft_extended_accumulator sqrt_three = {0xc265539eu, 0xddb3d742u, 0x3fffu};
    static const soft_extended_accumulator pi_over_six = {0x6b9b2c23u, 0x860a91c1u, 0x3ffeu};

    ef_addr32 context = soft_float_context();
    uint16_t sign = EF_U16(operand + 8u) & 0x8000u;
    soft_extended_accumulator reduced;
    int use_reciprocal;
    int reduce_by_pi_over_six;

    EF_U8(operand + 9u) &= 0x7fu;
    read_soft_record(&reduced, operand);
    if (reduced.exponent == one.exponent && reduced.high == one.high && reduced.low == 0u) {
        reduced = pi_over_two;
        reduced.exponent = 0x3ffeu | sign;
        write_soft_record(operand, &reduced);
        return;
    }
    use_reciprocal = reduced.exponent >= one.exponent;
    if (use_reciprocal) {
        soft_extended_accumulator reciprocal = one;

        divide_soft_records(&reciprocal, &reduced, context);
        reduced = reciprocal;
        write_soft_record(operand, &reduced);
    }

    /* The original compares the reduced exponent as an unsigned word. */
    reduce_by_pi_over_six = (uint16_t)reduced.exponent > 0x3ffdu ||
        ((uint16_t)reduced.exponent == 0x3ffdu &&
         (reduced.high > 0x8930a2f4u ||
          (reduced.high == 0x8930a2f4u && reduced.low > 0xf66ab09bu)));
    if (reduce_by_pi_over_six) {
        soft_extended_accumulator denominator = reduced;

        add_soft_records(&denominator, &sqrt_three);
        multiply_soft_records(&reduced, &sqrt_three);
        add_soft_records(&reduced, &minus_one);
        divide_soft_records(&reduced, &denominator, context);
        write_soft_record(operand, &reduced);
    }

    evaluate_odd_extended_polynomial_f0ffe(operand, ef_guest_address(&g_soft_atan_coefficients), 8u);
    if (reduce_by_pi_over_six) {
        read_soft_record(&reduced, operand);
        add_soft_records(&reduced, &pi_over_six);
        write_soft_record(operand, &reduced);
    }
    if (use_reciprocal) {
        soft_extended_accumulator minus_pi_over_two = pi_over_two;

        minus_pi_over_two.exponent |= 0x8000u;
        read_soft_record(&reduced, operand);
        add_soft_records(&reduced, &minus_pi_over_two);
        reduced.exponent ^= 0x8000u;
        write_soft_record(operand, &reduced);
    }
    if (sign != 0u)
        EF_U8(operand + 9u) ^= 0x80u;
}

/* 0xf0810. Reduce the significand around sqrt(1/2), evaluate the
 * rational approximation in the squared ratio, then restore the exponent's
 * contribution with the two original split log(2) constants. */
void soft_extended_ln_in_place(ef_addr32 operand)
{
    static const soft_extended_accumulator half = {0, 0x80000000u, 0x3ffeu};
    static const soft_extended_accumulator minus_half = {0, 0x80000000u, 0xbffeu};
    static const soft_extended_accumulator log2_correction = {0x0865435cu, 0xde8082e3u, 0xbff2u};
    static const soft_extended_accumulator log2_main = {0, 0xb1800000u, 0x3ffeu};
    ef_addr32 context = soft_float_context();
    int32_t exponent_delta = (int32_t)EF_U16(operand + 8u) - 0x3ffe;
    soft_extended_accumulator reduced, ratio, denominator, square, result;

    EF_U16(operand + 8u) = 0x3ffeu;
    reduced.low = EF_U32(operand);
    reduced.high = EF_U32(operand + 4u);
    reduced.exponent = 0x3ffeu;
    ratio = reduced;
    add_soft_records(&ratio, &minus_half);

    if (reduced.high > 0xb504f333u ||
        (reduced.high == 0xb504f333u && reduced.low > 0xf9de6484u)) {
        add_soft_records(&ratio, &minus_half);
    } else {
        reduced = ratio;
        write_soft_record(operand, &reduced);
        --exponent_delta;
    }

    denominator = reduced;
    denominator.exponent = (uint16_t)(denominator.exponent - 1u);
    add_soft_records(&denominator, &half);
    divide_soft_records(&ratio, &denominator, context);

    square = ratio;
    multiply_soft_records(&square, &ratio);
    write_soft_record(operand, &square);
    denominator = square;
    evaluate_extended_polynomial(ef_guest_address(&denominator),
                                 ef_guest_address(&g_soft_log_denominator_coefficients), 3u);
    result = square;
    evaluate_extended_polynomial(ef_guest_address(&result),
                                 ef_guest_address(&g_soft_log_numerator_coefficients), 2u);
    divide_soft_records(&result, &denominator, context);
    multiply_soft_records(&result, &square);
    multiply_soft_records(&result, &ratio);
    add_soft_records(&result, &ratio);

    if (exponent_delta != 0) {
        soft_extended_accumulator delta, term;

        int_to_extended_eff6e(exponent_delta, operand);
        delta.low = EF_U32(operand);
        delta.high = EF_U32(operand + 4u);
        delta.exponent = EF_U16(operand + 8u);
        term = delta;
        multiply_soft_records(&term, &log2_correction);
        add_soft_records(&term, &result);
        result = delta;
        multiply_soft_records(&result, &log2_main);
        add_soft_records(&result, &term);
    }
    write_soft_record(operand, &result);
}

extern uint8_t g_soft_sine_coefficients;
extern uint8_t g_soft_cosine_coefficients;
extern uint16_t g_soft_trig_coefficient_skip;

static int soft_trig_uses_cosine(unsigned octant)
{
    return ((octant + 1u) & 2u) != 0u;
}

/* 0xf0aa8. Reduce modulo pi/4, reflect odd octants, then select the
 * sine or cosine approximation and apply the sign for the output octant.
 * Tangent evaluates both components and divides them. */
uint32_t evaluate_soft_extended_trig_f0aa8(ef_addr32 operand, uint32_t operation)
{
    static const soft_extended_accumulator pi_over_four = {0x2168c235u, 0xc90fdaa2u, 0x3ffeu};
    static const soft_extended_accumulator minus_pi_over_four = {0x2168c235u, 0xc90fdaa2u, 0xbffeu};
    static const soft_extended_accumulator one = {0, 0x80000000u, 0x3fffu};
    ef_addr32 context = soft_float_context();
    uint32_t reduction[6];
    soft_extended_accumulator remainder, cosine = one, result;
    unsigned octant;
    int16_t exponent_delta;
    int tangent = (uint8_t)operation == 1u;

    read_soft_record(&remainder, operand);
    reduction[0] = remainder.low;
    reduction[1] = remainder.high;
    reduction[2] = pi_over_four.low;
    reduction[3] = pi_over_four.high;
    reduction[4] = remainder.exponent;
    reduction[5] = pi_over_four.exponent;
    divide_soft_mantissa_with_remainder(reduction);
    remainder.low = reduction[0];
    remainder.high = reduction[1];
    remainder.exponent = (uint16_t)reduction[4];
    write_soft_record(operand, &remainder);

    octant = reduction[5];
    if ((remainder.exponent & 0x8000u) != 0u) {
        add_soft_records(&remainder, &pi_over_four);
        write_soft_record(operand, &remainder);
        --octant;
    }
    octant = (octant + (operation & 2u)) & 7u;
    if ((octant & 1u) != 0u) {
        add_soft_records(&remainder, &minus_pi_over_four);
        remainder.exponent ^= 0x8000u;
        write_soft_record(operand, &remainder);
    }

    exponent_delta = (int16_t)(remainder.exponent - 0x3ffeu);
    if (exponent_delta >= -32) {
        unsigned index = exponent_delta < 0 ? (unsigned)-exponent_delta : 0u;
        unsigned skip, degree;

        if (index > 8u)
            index = 8u;
        skip = read_soft_code_word(ef_guest_address(&g_soft_trig_coefficient_skip) + 2u * index);
        degree = 8u - skip;
        if (soft_trig_uses_cosine(octant) || tangent) {
            cosine = remainder;
            multiply_soft_records(&cosine, &remainder);
            evaluate_extended_polynomial(ef_guest_address(&cosine),
                ef_guest_address(&g_soft_cosine_coefficients) + 10u * skip, degree);
        }
        if (!soft_trig_uses_cosine(octant) || tangent) {
            evaluate_odd_extended_polynomial_f0ffe(operand,
                ef_guest_address(&g_soft_sine_coefficients) + 10u * skip, degree);
            read_soft_record(&remainder, operand);
        }
    }

    result = soft_trig_uses_cosine(octant) ? cosine : remainder;
    if ((octant & 4u) != 0u)
        result.exponent ^= 0x8000u;
    if (tangent) {
        unsigned cosine_octant = octant + 2u;
        soft_extended_accumulator divisor =
            soft_trig_uses_cosine(cosine_octant) ? cosine : remainder;

        if ((cosine_octant & 4u) != 0u)
            divisor.exponent ^= 0x8000u;
        if ((divisor.low | divisor.high | (divisor.exponent & 0x7fffu)) == 0u) {
            result.low = 0u;
            result.high = 0x80000000u;
            result.exponent |= 0x7fffu;
        } else {
            divide_soft_records(&result, &divisor, context);
        }
    }
    write_soft_record(operand, &result);
    return result.low;
}

extern uint8_t g_soft_exp2_fraction_factors;

/* 0xf0cec. Split the argument into sixteenths and a remainder. The
 * rational approximation evaluates 2^remainder; the factor table restores
 * the removed bits before the final subtraction. */
void soft_extended_exp2_minus_one(ef_addr32 operand)
{
    static const soft_extended_accumulator minus_one = {0, 0x80000000u, 0xbfffu};
    static const soft_extended_accumulator even_constant = {0x1bf21f8cu, 0xa6829a79u, 0x4003u};
    static const soft_extended_accumulator odd_linear = {0x09d7bfdbu, 0xec96f0d6u, 0x3ffau};
    static const soft_extended_accumulator odd_constant = {0xe536e187u, 0xe6d5051au, 0x4001u};
    ef_addr32 context = soft_float_context();
    ef_addr32 factor_address = ef_guest_address(&g_soft_exp2_fraction_factors);
    soft_extended_accumulator remainder, odd, even, denominator;
    uint32_t fraction_bits = 0u;
    unsigned negate_exponent = 0u;
    uint16_t sign;

    read_soft_record(&remainder, operand);
    sign = (uint16_t)remainder.exponent & 0x8000u;
    remainder.exponent &= 0x7fffu;
    EF_U8(operand + 9u) &= 0x7fu;
    if ((remainder.low | remainder.high | remainder.exponent) != 0u) {
        uint64_t mantissa;
        uint16_t exponent;

        if (sign != 0u) {
            add_soft_records(&remainder, &minus_one);
            remainder.exponent ^= 0x8000u;
            write_soft_record(operand, &remainder);
            negate_exponent = 1u;
        }
        mantissa = ((uint64_t)remainder.high << 32) | remainder.low;
        exponent = (uint16_t)(remainder.exponent + 4u);
        if (exponent >= 0x3fffu) {
            unsigned shift = exponent - 0x3ffeu;

            /* The reduction shifts a 96-bit register pair and discards
             * any bits above its 32-bit factor mask. */
            if (shift >= 64u) {
                if (shift < 96u)
                    fraction_bits = (uint32_t)(mantissa << (shift - 64u));
                mantissa = 0u;
            } else {
                fraction_bits = (uint32_t)(mantissa >> (64u - shift));
                mantissa <<= shift;
            }
            exponent = 0x3ffeu;
        }
        if (mantissa == 0u) {
            exponent = 0u;
        } else {
            while ((mantissa >> 63) == 0u) {
                mantissa <<= 1;
                --exponent;
            }
            exponent -= 4u;
        }
        remainder.low = (uint32_t)mantissa;
        remainder.high = (uint32_t)(mantissa >> 32);
        remainder.exponent = exponent;
        write_soft_record(operand, &remainder);
    }

    odd = remainder;
    multiply_soft_records(&odd, &remainder);
    even = odd;
    add_soft_records(&even, &even_constant);
    multiply_soft_records(&odd, &odd_linear);
    add_soft_records(&odd, &odd_constant);
    multiply_soft_records(&odd, &remainder);
    denominator = odd;
    denominator.exponent ^= 0x8000u;
    add_soft_records(&denominator, &even);
    add_soft_records(&odd, &even);
    divide_soft_records(&odd, &denominator, context);
    write_soft_record(operand, &odd);

    while (fraction_bits != 0u) {
        if ((fraction_bits & 1u) != 0u) {
            soft_extended_accumulator factor;

            factor.low = read_soft_code_dword(factor_address);
            factor.high = read_soft_code_dword(factor_address + 4u);
            factor.exponent = read_soft_code_word(factor_address + 8u);
            multiply_soft_records(&factor, &odd);
            odd = factor;
            write_soft_record(operand, &odd);
        }
        fraction_bits >>= 1;
        factor_address += 10u;
    }
    odd.exponent = (uint16_t)(odd.exponent - negate_exponent);
    EF_U16(operand + 8u) = (uint16_t)odd.exponent;
    add_soft_records(&odd, &minus_one);
    write_soft_record(operand, &odd);
}

extern uint16_t g_soft_x87_tag_masks;

enum soft_x87_conditions {
    SOFT_X87_C0 = 0x01u,
    SOFT_X87_C1 = 0x02u,
    SOFT_X87_C2 = 0x04u,
    SOFT_X87_C3 = 0x40u
};

enum soft_x87_tag_mask_offsets {
    SOFT_X87_ZERO_TAG = 0,
    SOFT_X87_SPECIAL_TAG = 4,
    SOFT_X87_EMPTY_TAG = 6
};

/* 0xf06c6. Examine the selected x87 record, refresh its tag, and
 * report the class and sign in the saved condition codes. */
uint8_t examine_soft_extended_f06c6(ef_addr32 operand, uint32_t stack_offset)
{
    ef_addr32 context = soft_float_context();
    ef_addr32 masks = ef_guest_address(&g_soft_x87_tag_masks) + stack_offset;
    uint16_t tags = EF_U16(context + 8u);
    uint16_t empty_mask = (uint16_t)read_soft_code_word(masks + SOFT_X87_EMPTY_TAG);
    uint8_t conditions = SOFT_X87_C3 | SOFT_X87_C0;

    if ((tags & empty_mask) != empty_mask) {
        uint16_t exponent;
        uint32_t low, high;
        uint16_t tag = 0u;

        tags &= (uint16_t)~empty_mask;
        EF_U16(context + 8u) = tags;
        exponent = EF_U16(operand + 8u);
        conditions = (exponent & 0x8000u) != 0u ? SOFT_X87_C1 : 0u;
        exponent &= 0x7fffu;
        if (exponent == 0u) {
            low = EF_U32(operand);
            high = EF_U32(operand + 4u);
            conditions |= SOFT_X87_C3;
            if ((low | high) == 0u) {
                tag = (uint16_t)read_soft_code_word(masks + SOFT_X87_ZERO_TAG);
            } else {
                conditions |= SOFT_X87_C2;
            }
        } else if (exponent == 0x7fffu) {
            EF_U16(context + 8u) |=
                (uint16_t)read_soft_code_word(masks + SOFT_X87_SPECIAL_TAG);
            conditions |= SOFT_X87_C0;
            if (EF_U32(operand) == 0u && EF_U32(operand + 4u) == 0x80000000u)
                conditions |= SOFT_X87_C2;
        } else {
            conditions |= SOFT_X87_C2;
            if ((EF_U8(operand + 7u) & 0x80u) == 0u) {
                conditions |= SOFT_X87_C3;
                tag = (uint16_t)read_soft_code_word(masks + SOFT_X87_SPECIAL_TAG);
            }
        }
        EF_U16(context + 8u) |= tag;
    }
    EF_U16(context + 4u) = (EF_U16(context + 4u) & 0xb8ffu) |
                          ((uint16_t)conditions << 8);
    return conditions;
}

static uint32_t signal_double_overflow(uint32_t high, ef_addr32 context);
#pragma aux signal_double_overflow = \
    "push ebp" "mov ebp,ebx" "mov eax,8408h" \
    "call raise_soft_float_exception" "pop ebp" \
    parm [edx] [ebx] value [edx] modify exact [eax ebx ecx edx esi edi]

/* 0xf00b3. Round the extended significand before rebiasing its exponent.
 * Preserve the emulator's second rounding for subnormals and the status
 * update and callback used for overflow. */
uint64_t soft_extended_to_double_bits_f00b3(ef_addr32 operand)
{
    const uint64_t integer_bit = (uint64_t)1 << 63;
    soft_extended_accumulator value;
    uint64_t mantissa, fraction, sign;
    uint16_t exponent;

    read_soft_record(&value, operand);
    mantissa = ((uint64_t)value.high << 32) | value.low;
    exponent = (uint16_t)value.exponent;

    if ((mantissa & 0x400u) != 0u) {
        uint32_t discarded = (uint32_t)mantissa & 0x3ffu;

        mantissa += 0x800u;
        if (mantissa < 0x800u) {
            mantissa = integer_bit;
            ++exponent;
        }
        if (discarded == 0u)
            mantissa &= ~(uint64_t)0xfffu;
    }
    mantissa &= ~(uint64_t)0x7ffu;
    sign = ((uint64_t)exponent & 0x8000u) << 48;
    exponent = (uint16_t)((exponent & 0x7fffu) - 0x3c00u);
    fraction = mantissa & (integer_bit - 1u);

    if (exponent < 0x7ffu) {
        if (exponent == 0u)
            return sign | (fraction >> 12);
        return sign | ((uint64_t)exponent << 52) | (fraction >> 11);
    }
    if (exponent >= 0xc400u) {
        if ((int16_t)exponent < -52)
            return 0u;
        {
            unsigned shift = 12 - (int16_t)exponent;
            /* The last denormal shift reaches a masked x86 count of zero
             * after moving the high dword into the low result register. */
            if (shift == 64u)
                shift = 32u;
            return (mantissa >> shift) + ((mantissa >> (shift - 1u)) & 1u);
        }
    }

    {
        uint64_t result = sign | ((uint64_t)0x7ffu << 52) | (fraction >> 11);

        if (exponent != 0x43ffu) {
            uint32_t high = signal_double_overflow((uint32_t)(result >> 32),
                                                   soft_float_context());

            result = ((uint64_t)high << 32) | (uint32_t)result;
        }
        return result;
    }
}

extern ef_addr32 g_soft_float_signal_callback;

uint64_t call_segmented_soft_float_signal(uint32_t signal, uint32_t high,
                                          ef_addr32 context, uint32_t saved_bx);
static uint64_t return_soft_signal_registers(uint32_t signal, uint32_t high, uint32_t saved_bx);
#pragma aux return_soft_signal_registers = \
    "nop" parm [eax] [edx] [ebx] value [edx eax] modify exact [eax ebx edx]
#pragma aux call_segmented_soft_float_signal = \
    "push ebp" "mov ebp,ecx" \
    "push esi" "push edi" "push ecx" "push es" "push ds" \
    "sub esp,108" \
    "mov cx,ss" "mov es,cx" \
    "mov esi,ebp" "mov edi,esp" "mov ecx,27" "cld" "rep movsd" \
    "call dword ptr g_soft_float_signal_callback" \
    "mov cx,ds" "mov es,cx" "mov cx,ss" "mov ds,cx" \
    "mov esi,esp" "mov edi,ebp" "mov ecx,27" "cld" "rep movsd" \
    "add esp,108" \
    "pop ds" "pop es" "pop ecx" "pop edi" "pop esi" "pop ebp" \
    parm [eax] [edx] [ecx] [ebx] value [edx eax] modify exact [eax ebx edx]

/* 0xee43c. Record the exception before checking its mask. The segmented
 * callback sees an editable stack copy of the complete x87 environment. */
uint64_t raise_soft_float_exception(uint32_t signal, uint32_t high, uint32_t saved_bx)
{
    ef_addr32 context = soft_float_context();
    uint8_t exceptions = (uint8_t)signal;

    EF_U8(context + 4u) |= exceptions;
    if ((EF_U8(context) & exceptions) == 0u)
        return call_segmented_soft_float_signal((signal >> 8) & 0xffu, high, context, saved_bx);
    return return_soft_signal_registers(signal, high, saved_bx);
}
