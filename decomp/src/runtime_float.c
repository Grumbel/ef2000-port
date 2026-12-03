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
#endif

#if defined(__WATCOMC__) && !defined(__GNUC__) && !defined(__clang__)
double guest_fn_ebee4(uint32_t low, uint32_t high, int32_t exponent);
void guest_fn_10e28a(ef_addr32 source, ef_addr32 destination);
#pragma aux guest_fn_ebee4 parm routine [] value [8087] modify exact []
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
    "call soft_extended_product_registers" \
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

static void evaluate_extended_polynomial(ef_addr32 record, ef_addr32 coefficients,
                                         uint32_t degree);
#pragma aux evaluate_extended_polynomial = \
    "mov eax,[edi]" "mov edx,[edi+4]" "movzx esi,word ptr [edi+8]" \
    "call soft_extended_polynomial_registers" \
    "mov [edi],eax" "mov [edi+4],edx" "mov [edi+8],si" \
    parm [edi] [ecx] [ebx] modify exact [eax ebx edx esi]

/* 0xf0ffe. Evaluate x * P(x*x), with each operation rounded to the
 * software extended format. Keep x intact until the final product. */
uint64_t evaluate_odd_extended_polynomial_f0ffe(ef_addr32 operand,
                                               ef_addr32 coefficients,
                                               uint32_t degree)
{
    soft_extended_record temporary;
    ef_addr32 square = (ef_addr32)&temporary;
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
