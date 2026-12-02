/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Rounding of an 80-bit extended value to an integer, used by the x87
 * emulator's integer stores and FRNDINT. The value is a 64-bit mantissa
 * (low dword at +0, high dword at +4, explicit integer bit at the top)
 * and a sign/exponent word at +8 with bias 0x3fff. */

#include "ef_abi.h"
#include "ef_mem.h"

/* x87 rounding control field values (control word bits 10..11). */
#define RC_NEAREST  0x0000u
#define RC_DOWN     0x0400u
#define RC_UP       0x0800u
#define RC_CHOP     0x0c00u

#define EXP_BIAS    0x3fffu

/* Round the mantissa up by UNIT; an overflow of the top bit shifts the
 * carry back in and bumps the exponent. */
static void add_unit_high(ef_addr32 x, uint32_t hi, uint32_t unit)
{
	hi += unit;
	if (hi < unit) {
		hi = (hi >> 1) | 0x80000000u;
		EF_U16(x + 8u) = (uint16_t)(EF_U16(x + 8u) + 1u);
	}
	EF_U32(x + 4u) = hi;
}

/* 0xf023f, 307 bytes. EAX the extended value X, DX the rounding control
 * (bits 10..11 of the control word). Round X in place to an integer.
 * Down and up are first turned into "toward zero" and "away from zero"
 * for the sign of X, chop into "toward zero"; values of 2^63 and more are
 * left alone. ORIGINAL BUGS: rounding to nearest breaks an exact tie on
 * the bit above the last integer bit instead of the last integer bit
 * (1.5 gives 1, 2.5 gives 3), except that a tie whose half bit is the
 * top bit of the low dword always rounds up; rounding away from zero
 * turns zero and every value below one into +/-1. EBX, ECX and EDX are
 * clobbered. */
void round_extended_f023f(ef_addr32 x, uint32_t control)
{
	uint16_t mode = (uint16_t)control;
	uint16_t sign_exp = EF_U16(x + 8u);
	uint32_t exp = sign_exp & 0x7fffu;
	uint32_t lo = EF_U32(x);
	uint32_t hi = EF_U32(x + 4u);
	uint32_t mask, unit, frac;

	if ((mode == RC_DOWN || mode == RC_UP) && (sign_exp & 0x8000u) != 0u)
		mode ^= RC_CHOP;
	if (mode == RC_CHOP)
		mode = RC_DOWN;
	/* From here RC_DOWN rounds toward zero, any mode other than
	 * RC_NEAREST away from zero. */

	if (exp >= EXP_BIAS + 64u)
		return;

	if (exp >= EXP_BIAS + 32u) {
		/* The last integer bit is in the low dword. */
		mask = 0x7fffffffu >> (exp - (EXP_BIAS + 32u));
		unit = mask + 1u;
		frac = lo & mask;
		lo ^= frac;
		EF_U32(x) = lo;
		if (mode == RC_DOWN)
			return;
		if (mode == RC_NEAREST) {
			frac <<= 1;
			if (frac < unit)
				return;
			if (frac == unit &&
			    (unit == 0x80000000u ? (hi & 1u) : (lo & (unit << 1))) == 0u)
				return;
		}
		if (frac == 0u)
			return;
		lo += unit;
		EF_U32(x) = lo;
		if (lo < unit)
			add_unit_high(x, hi, 1u);
		return;
	}

	EF_U32(x) = 0u;
	if (exp >= EXP_BIAS) {
		/* The last integer bit is in the high dword. */
		mask = 0x7fffffffu >> (exp - EXP_BIAS);
		unit = mask + 1u;
		frac = hi & mask;
		hi ^= frac;
		EF_U32(x + 4u) = hi;
		if (mode == RC_DOWN)
			return;
		if (mode == RC_NEAREST) {
			uint32_t twice = (frac << 1) | (lo >> 31);

			if (twice < unit)
				return;
			if (twice == unit && lo == 0u &&
			    (unit == 0x80000000u || (hi & (unit << 1)) == 0u))
				return;
		} else if ((lo | frac) == 0u) {
			return;
		}
		add_unit_high(x, hi, unit);
		return;
	}

	/* |X| < 1: the result is 0 or 1 with the sign of X. */
	if (mode == RC_DOWN ||
	    (mode == RC_NEAREST &&
	     (exp != EXP_BIAS - 1u || (hi == 0x80000000u && lo == 0u)))) {
		EF_U32(x + 4u) = 0u;
		EF_U16(x + 8u) = 0u;
		return;
	}
	EF_U32(x + 4u) = 0x80000000u;
	EF_U16(x + 8u) = (uint16_t)(sign_exp | EXP_BIAS);
}
