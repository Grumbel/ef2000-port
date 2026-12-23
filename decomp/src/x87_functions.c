/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Elementary functions and helpers on the x87 stack. */

#include <math.h>
#include <string.h>
#include "ef_abi.h"
#include "ef_checked_sqrt.h"
#include "ef_globals.h"
#include "ef_guest_double.h"
#include "ef_mem.h"

/* 0xb45b6, 44 bytes. Finish a trig argument reduction: when the FPU reported an incomplete reduction (C2 set), reduce ST0 modulo the extended constant at 0xb4598 with fprem until complete and clear carry; otherwise ST0 is untouched. */
double reduce_angle_b45b6(double st0, uint32_t c2)
{
    long double k = 0.0L;

    if (!c2)
        return st0;
    memcpy(&k, ef_guest_memory_ptr(0x000b4598u), 10);
    return fmod(st0, (double)k);
}

/* 0xdeb1a, 27 bytes. Implicit-register fragment (x87 ST0 = X). Computes S = sqrt(1 - X*X) with 0xa4472 (error code 2); when the square root succeeds returns atan2(X, S) (arcsine), otherwise returns the error result unchanged. */
double asin_deb1a(double x)
{
	uint32_t flag = 0u;
	double s = sqrt_checked_value(1.0 - x * x, 2u, &flag);
	if (flag != 0u)
		return s;
	return atan2_dc1e9(x, s);
}

/* 0xe7df4, 36 bytes. Implicit-register fragment (x87 ST0 = X). Computes S = sqrt(1 - X*X) with 0xa4472 (error code 1); when the square root succeeds returns pi/2 - atan2(X, S), i.e. acos(X) (fsubrp subtracts the result from the 80-bit pi/2 at cs:0xe7dea, 0xc90fdaa22168c000 x 2^0), otherwise returns the error result unchanged. */
double acos_neg_e7df4(double x)
{
	uint32_t flag = 0u;
	double s = sqrt_checked_value(1.0 - x * x, 1u, &flag);
	if (flag != 0u)
		return s;
	return 1.5707963267948966 - atan2_dc1e9(x, s);
}

/* 0xedb2d, 123 bytes. Math error dispatcher (ret 12): X is the offending double, CODE the error kind. CODE 1..3 reports with flags 0x2040|CODE; CODE 4 with X < 0 returns 0.0 without a report; any other case (including CODE 0 and CODE > 4) reports with flags 0x8100|CODE, or 0x1106 when CODE is 6 and X < 0. The report is 0x10e4dd on (X, X) and its result is returned. X is passed to the callee by address of a local copy. */
double math_error_edb2d(double x, uint32_t code)
{
	double v = x;
	uint32_t c = code & 0xffu;
	uint32_t flags;
	if (c >= 1u && c <= 3u) {
		flags = 0x2000u | 0x40u | c;
	} else if (c == 4u && 0.0 > x) {
		return 0.0;
	} else {
		flags = 0x8100u | c;
		if (c == 6u && 0.0 > x)
			flags = 0x1106u;
	}
	return eval_binary_record_10e4dd(flags, (uint32_t)(uintptr_t)&v, (uint32_t)(uintptr_t)&v);
}

double log(double);
/* 0xfa362, 67 bytes. Implicit-register fragment (x87 ST0 = X; the entry forces AL=0x0a, so the natural-log path is taken; the AL=9/0x0b paths at 0xfa389 are reached from other entries). For X > 0 returns ln(X) and sets *flag = 0. Otherwise reports through 0xfa380 -> classify_double_110130(X, 0x0a), sets *flag = 1 and returns the value left in ST0 by that wrapper (not modelled by the void draft; 0.0 here). */
double ln_checked_fa362(double x)
{
	uint32_t bits[2];

	if (x > 0.0)
		return log(x);
	/* The original also returns 1 in AL here; no caller reads it. */
	memcpy(bits, &x, 8);
	classify_double_110130(bits[0], bits[1], 0x0au);
	return 0.0;
}

/* 0x10e4dd, 219 bytes. Evaluate a binary-operation record: FLAGS (EAX) selects the operation kind (bits 0x40, 0x80, then 0x100, 0x800, 0x200, 0x400 give kinds 1,2,3,4,6,5), the handler is the dword at 0x17d49c[FLAGS & 0x1f], and FLAGS bits 0x1000/0x2000/0x4000/0x8000 pick the result operand (-const at 0x195bf4, 0.0, 1.0, +const, else the double at B). A, B are 8-byte operands copied into the record; 0x45b60 evaluates it and its double result is returned. */
double eval_binary_record_10e4dd(uint32_t flags, uint32_t a, uint32_t b)
{
    uint32_t rec[10];
    uint32_t kind = 0u; /* ORIGINAL BUG: ESI is uninitialised when no kind bit is set */
    uint32_t lo, hi;
    rec[2] = EF_U32(a);
    rec[3] = EF_U32(a + 4u);
    rec[4] = EF_U32(b);
    rec[5] = EF_U32(b + 4u);
    if (flags & 0x40u)
        kind = 1u;
    else if (flags & 0x80u)
        kind = 2u;
    else if (flags & 0x100u)
        kind = 3u;
    else if (flags & 0x800u)
        kind = 4u;
    else if (flags & 0x200u)
        kind = 6u;
    else if (flags & 0x400u)
        kind = 5u;
    rec[0] = kind;
    rec[1] = EF_U32(0x0017d49cu + (flags & 0x1fu) * 4u);
    if (flags & 0x1000u) {
        lo = EF_U32(0x00195bf4u);
        hi = EF_U32(0x00195bf8u) ^ 0x80000000u;
    } else if (flags & 0x2000u) {
        lo = 0u;
        hi = 0u;
    } else if (flags & 0x4000u) {
        lo = 0u;
        hi = 0x3ff00000u;
    } else if (flags & 0x8000u) {
        lo = EF_U32(0x00195bf4u);
        hi = EF_U32(0x00195bf8u);
    } else {
        lo = EF_U32(b);
        hi = EF_U32(b + 4u);
    }
    rec[6] = lo;
    rec[7] = hi;
    return object_double_value_45b60(ef_guest_address(rec));
}

/* 0x110130, 60 bytes. Wrapper for 0x10e4dd on the double (S0, S1): control word (S2 & 0x1f) with 0x1080 when S2 is not 8 and the value is +/-0, otherwise 0x1040 (ret 12). */
void classify_double_110130(uint32_t s0, uint32_t s1, uint32_t s2)
{
    uint32_t v[2];
    uint32_t w = s2 & 0x1fu;
    v[0] = s0;
    v[1] = s1;
    if (w != 8u && (s1 & 0x7fffffffu) == 0u && s0 == 0u)
        w |= 0x1080u;
    else
        w |= 0x1040u;
    run_with_ebx_10e4d3(w, (uint32_t)(uintptr_t)v);
}

/* 0x118b10, 76 bytes. Convert the double whose bits are EDX:EAX (EAX = low dword, EDX = high dword) to the bits of a float (returned in EAX): rounds at the 2^29 bit, overflow gives infinity with the sign, a zero or too-small exponent gives plain 0 (sign dropped). */
uint32_t double_bits_to_float_118b10(uint32_t lo, uint32_t hi)
{
    uint64_t v;
    uint32_t sign;
    if ((hi & 0x7ff00000u) == 0u)
        return 0u;
    sign = hi & 0x80000000u;
    v = (((uint64_t)hi << 32) | lo) << 1;
    v += 0x20000000u;
    hi = (uint32_t)(v >> 32);
    lo = (uint32_t)v;
    if (hi == 0u || hi >= 0x8fe00000u)
        return 0x7f800000u | sign;
    if (hi < 0x70200000u)
        return 0u;
    hi -= 0x70000000u;
    v = (((uint64_t)hi << 32) | lo) << 2;
    return (uint32_t)(v >> 32) | sign;
}

/* 0x120a07, 38 bytes. x87 fragment: ftst ST0 and pop it, then push the constant at 0x17ee4a (double, when bit 10 of EBX is set) or 0x17ee52 (float), negated when ST0 was negative. */
double signed_constant_120a07(double st0, uint32_t ebx)
{
    double k;

    if (ebx & 0x400u)
        k = md_rd_f64(0x0017ee4au);
    else {
        uint32_t bits = EF_U32(0x0017ee52u);
        float f;
        memcpy(&f, &bits, sizeof f);
        k = (double)f;
    }
    return (st0 < 0.0) ? -k : k;
}

/* 0x120a2d, 37 bytes. x87 fragment: load the 80-bit extended value at ESI into the stack slot selected by EBX (slot = EBX & 7 when bit 10 of EBX is set, else 0), replacing the value that was there. Returns the loaded value. */
double load_extended_120a2d(uint32_t esi, uint32_t ebx)
{
    long double v = 0.0L;

    (void)ebx;
    memcpy(&v, ef_guest_memory_ptr((ef_addr32)esi), 10);
    return (double)v;
}

/* 0x120a60, 111 bytes. C frexp(x, int *exp): for a non-zero value store (biased exponent - 0x3fe) to *EXP and return the value with its exponent field replaced by 0x3fe (mantissa in [0.5, 1)); for zero store 0 and return the value unchanged. */
double frexp_120a60(double x, ef_addr32 exp_out)
{
	uint8_t b[8];
	uint32_t lo;
	uint32_t hi;
	int32_t e = 0;
	uint16_t w;

	memcpy(b, &x, 8);
	memcpy(&lo, b, 4);
	memcpy(&hi, b + 4, 4);
	if ((hi & 0x7fffffffu) != 0u || lo != 0u) {
		memcpy(&w, b + 6, 2);
		e = (int32_t)((w & 0x7ff0u) >> 4) - 0x3fe;
		w = (uint16_t)((w & 0x800fu) | 0x3fe0u);
		memcpy(b + 6, &w, 2);
		memcpy(&x, b, 8);
	}
	EF_S32(exp_out) = e;
	return x;
}
