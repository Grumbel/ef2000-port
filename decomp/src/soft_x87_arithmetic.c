/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Software arithmetic on 80-bit extended values. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xee420, 28 bytes. Implicit-register fragment (EAX = index, EBP = record pointer; the original then jumps to 0xee22c): increment the index and replace bits 8..15 of the record's word at +4 (keeping the bits selected by 0xb8ff) with the table byte at 0xedeca + index. */
void set_record_flags_ee420(uint32_t eax, uint32_t ebp)
{
	uint32_t dx;

	eax += 1u;
	dx = EF_U16(ebp + 4u) & 0xb8ffu;
	dx |= (uint32_t)EF_U8(0xedecau + eax) << 8;
	EF_U16(ebp + 4u) = (uint16_t)dx;
}

/* 0xef41f, 38 bytes. Implicit-register fragment (EBP = record pointer; the original clears EDI and jumps to 0xee22c): initialise the record with word +0 = 0x33f, word +4 = 0, word +8 = 0xffff and dword +0x76 = 0xee22c. */
void init_record_ef41f(uint32_t ebp)
{
	EF_U16(ebp) = 0x33fu;
	EF_U16(ebp + 4u) = 0u;
	EF_U16(ebp + 8u) = 0xffffu;
	EF_U32(ebp + 0x76u) = 0xee22cu;
}

/* 0xef942, 14 bytes. At the entry (the routine continues into 0xef957). Implicit-register fragment (EAX = record A, EDX = record B, EBX = output): like 0xef950 but the sign bit of record B is flipped first, i.e. the combination of A and -B. */
void combine_records_negated_ef942(uint32_t a, uint32_t b, uint32_t out)
{
	guest_fn_ef9aa_x(EF_U32(a), EF_U32(a + 4u), EF_U32(b), EF_U32(b + 4u),
	                 ((uint32_t)(EF_U16(b + 8u) ^ 0x8000u) << 16) | EF_U16(a + 8u), out);
}

/* 0xef950, 42 bytes. Combine two 10-byte records (dword, dword, word) at eax and edx with the core routine 0xef9aa and store the 10-byte result at the record in ebx. */
void combine_records_ef950(uint32_t a, uint32_t b, uint32_t out)
{
    guest_fn_ef9aa_x(EF_U32(a), EF_U32(a + 4u), EF_U32(b), EF_U32(b + 4u),
                     ((uint32_t)EF_U16(b + 8u) << 16) | EF_U16(a + 8u), out);
}

/* 0xef97a, 48 bytes. (ret 12) Variant of 0xef950 whose second record comes by value on the stack (dword, dword, word). */
void combine_record_value_ef97a(uint32_t a, uint32_t edx, uint32_t out, uint32_t ecx, uint32_t y0, uint32_t y1, uint32_t y2)
{
    (void)edx;
    (void)ecx;
    guest_fn_ef9aa_x(EF_U32(a), EF_U32(a + 4u), y0, y1, ((y2 & 0xffffu) << 16) | EF_U16(a + 8u), out);
}

/* 0xefb16, 153 bytes. Compare the 80-bit extended values at A (EAX) and B (EDX): 2 if either is a NaN, otherwise -1, 0 or 1 for A below, equal to or above B (+0 and -0 compare equal). */
uint32_t compare_extended_efb16(ef_addr32 a, ef_addr32 b)
{
    uint16_t sa = EF_U16(a + 8u);
    uint16_t sb = EF_U16(b + 8u);
    uint32_t below;
    if ((sa & 0x7fffu) == 0x7fffu && ((EF_U32(a + 4u) << 1) | EF_U32(a)) != 0u)
        return 2u;
    if ((sb & 0x7fffu) == 0x7fffu && ((EF_U32(b + 4u) << 1) | EF_U32(b)) != 0u)
        return 2u;
    if (((sa ^ sb) & 0x8000u) != 0u) {
        uint32_t any = EF_U32(a) | EF_U32(b) | EF_U32(a + 4u) | EF_U32(b + 4u)
                     | ((((uint32_t)sa << 16) | sb) & 0x7fff7fffu);
        if (any == 0u)
            return 0u;
        return (sa & 0x8000u) != 0u ? 0xffffffffu : 1u;
    }
    if (sa != sb) {
        below = sa < sb;
    } else if (EF_U32(a + 4u) != EF_U32(b + 4u)) {
        below = EF_U32(a + 4u) < EF_U32(b + 4u);
    } else if (EF_U32(a) != EF_U32(b)) {
        below = EF_U32(a) < EF_U32(b);
    } else {
        return 0u;
    }
    return (((sa >> 15) ^ below) & 1u) != 0u ? 0xffffffffu : 1u;
}

/* 0xefbaf, 42 bytes. Same wrapper as 0xef950 around the core routine 0xefbd9. */
void combine_records_efbaf(uint32_t a, uint32_t b, uint32_t out)
{
    guest_fn_efbd9_x(EF_U32(a), EF_U32(a + 4u), EF_U32(b), EF_U32(b + 4u),
                     ((uint32_t)EF_U16(b + 8u) << 16) | EF_U16(a + 8u), out);
}

/* 0xefd84, 42 bytes. Same wrapper as 0xef950 around the core routine 0xefdae. */
void combine_records_efd84(uint32_t a, uint32_t b, uint32_t out)
{
    guest_fn_efdae_x(EF_U32(a), EF_U32(a + 4u), EF_U32(b), EF_U32(b + 4u),
                     ((uint32_t)EF_U16(b + 8u) << 16) | EF_U16(a + 8u), out);
}

/* 0xefeff, 5 bytes. The signed entry uses the same truncation as 0xeff04,
 * with a 31-bit magnitude limit instead of the unsigned entry's 32. */
int32_t extended_to_int_efeff(uint32_t rec)
{
    uint16_t exponent = EF_U16(rec + 8u) & 0x7fffu;

    if (exponent > 0x401du)
        return (int32_t)0x80000000u;
    return (int32_t)extended_to_int_eff04(rec);
}

/* 0xeff04, 106 bytes. Convert the 80-bit extended value at P (EAX) to a truncated int32: exponents below 0.5 give 0, magnitudes of 2^32 and above give 0x80000000, otherwise the top mantissa bits shifted down, negated for a set sign. */
uint32_t extended_to_int_eff04(ef_addr32 p)
{
    uint16_t se = EF_U16(p + 8u);
    int32_t e = (int32_t)(se & 0x7fffu) - 0x3ffe;
    uint32_t hi = EF_U32(p + 4u);
    uint32_t r;
    if (e < 0)
        return 0u;
    if (e > 0x20)
        return 0x80000000u;
    if (e == 0)
        r = 0u;
    else if (e == 0x20)
        r = hi;
    else
        r = hi >> (32 - e);
    if ((se & 0x8000u) != 0u)
        r = (uint32_t)(-(int32_t)r);
    return r;
}

/* 0xeff6e, 17 bytes. At the entry (the routine continues into 0xeff87). Implicit-register fragment (EAX = signed 32-bit value, EDX = output record): convert VALUE to the 10-byte extended record at OUT (dword 0, normalised mantissa dword, exponent word); negative values store the magnitude with sign bit and exponent base 0xbfff, positive values use base 0x3fff, zero stores an all-zero record. */
void int_to_extended_eff6e(int32_t value, uint32_t out)
{
	uint32_t mag = (uint32_t)value;
	uint16_t base = 0x3fffu;
	uint32_t bit = 31u;

	if (value < 0) {
		mag = 0u - mag;
		base = 0xbfffu;
	}
	if (mag == 0u) {
		EF_U32(out) = 0u;
		EF_U32(out + 4u) = 0u;
		EF_U16(out + 8u) = 0u;
		return;
	}
	while ((mag >> bit) == 0u)
		bit--;
	EF_U32(out) = 0u;
	EF_U32(out + 4u) = mag << (31u - bit);
	EF_U16(out + 8u) = (uint16_t)(bit + base);
}

/* 0xf0034, 127 bytes. Convert the 80-bit extended value at PTR (EAX) to the bits of a 32-bit float (returned in EAX): round the mantissa to 24 bits (ties to even), re-bias the exponent by 0x3f80, saturate to infinity above 0xfe, flush to 0 below the float range and keep the sign. ORIGINAL BUG: a zero exponent (zero or denormal) returns the masked high mantissa dword without the sign. */
uint32_t extended_to_float_f0034(uint32_t ptr)
{
    uint32_t mask = 0xffffff00u;
    uint32_t hi = EF_U32(ptr + 4u);
    uint32_t lo = EF_U32(ptr);
    uint16_t se = EF_U16(ptr + 8u);
    uint32_t eax = hi;
    uint32_t sign;
    int16_t e;
    if (hi & 0x80u) {
        if ((hi & 0x7fu) == 0u && lo == 0u)
            mask += mask;
        eax = hi + 0x100u;
        if (eax < hi) {
            eax = 0x80000000u;
            se = (uint16_t)(se + 1u);
        }
    }
    eax &= mask;
    sign = (uint32_t)(se >> 15) << 31;
    if ((se & 0x7fffu) == 0u)
        return eax;
    if ((se & 0x7fffu) == 0x7fffu)
        return sign | ((((eax + eax) >> 8) | 0xff000000u) >> 1);
    e = (int16_t)((se & 0x7fffu) + 0xc080u);
    if (e < 0)
        return 0u;
    if (e >= 0xff)
        return sign | (0xff000000u >> 1);
    eax = eax + eax;
    eax = (eax >> 8) | ((uint32_t)(uint16_t)e << 24);
    return sign | (eax >> 1);
}

/* 0xf017a, 69 bytes. Convert the single precision float BITS to an 80-bit extended value at OUT (mantissa at +0/+4, sign and exponent at +8). ORIGINAL BUG: zero and denormal inputs store the raw float bits in the mantissa high word and a zero exponent, and a NaN whose only fraction bit is the top one becomes an infinity. */
void float_to_extended_f017a(uint32_t bits, ef_addr32 out)
{
    uint32_t e = (bits >> 23) & 0xffu;
    uint32_t lo = 0u;
    uint32_t hi = bits;
    uint32_t ex = 0u;
    if (e != 0u) {
        hi = bits << 8;
        if (e == 0xffu) {
            ex = 0x7fffu;
            hi &= 0x7fffffffu;
            if (hi != 0u)
                hi |= 0x40000000u;
        } else {
            ex = e + 0x3f80u;
        }
        ex = ((bits >> 31) << 15) | (ex & 0x7fffu);
        hi |= 0x80000000u;
    }
    EF_U32(out) = lo;
    EF_U32(out + 4u) = hi;
    EF_U16(out + 8u) = (uint16_t)ex;
}

/* 0xf05e5, 102 bytes. 80-bit extended divide in place: [a] /= [b].
 * Returns the quotient sign/overflow word left in EDI (0 for trivial cases). */
uint32_t ext_div_f05e5(ef_addr32 a, ef_addr32 b)
{
	uint32_t r[6];
	if (EF_U16(a + 8) == 0 && EF_U32(a + 4) == 0 && EF_U32(a) == 0)
		return 0;
	if (EF_U16(b + 8) == 0 && EF_U32(b + 4) == 0 && EF_U32(b) == 0) {
		EF_U32(a) = 0;
		EF_U32(a + 4) = 0;
		EF_U16(a + 8) = 0;
		return 0;
	}
	r[0] = EF_U32(a);
	r[1] = EF_U32(a + 4);
	r[2] = EF_U32(b);
	r[3] = EF_U32(b + 4);
	r[4] = EF_U16(a + 8);
	r[5] = EF_U16(b + 8);
	mantissa_div_f064b(r);
	EF_U32(a) = r[0];
	EF_U32(a + 4) = r[1];
	EF_U16(a + 8) = (uint16_t)r[4];
	return r[5];
}

/* 0xf064b, 123 bytes. Software mantissa division fragment. r[] holds
 * eax,edx,ebx,ecx,esi,edi in and out (dividend edx:eax, divisor ecx:ebx,
 * esi/edi = sign|exponent words). */
void divide_soft_mantissa_with_remainder(uint32_t *r)
{
	uint32_t eax = r[0], edx = r[1], ebx = r[2], ecx = r[3], esi = r[4], edi = r[5];
	uint32_t esi_o = esi, edi_o = edi;
	int32_t d;
	esi &= 0x7fff;
	edi &= 0x7fff;
	d = (int32_t)(esi - edi);
	if (d < 0) {
		edi = 0;
	} else {
		uint32_t cf;
		esi = (uint32_t)d;
		edi = 0;
		for (;;) {
			uint64_t dv = ((uint64_t)edx << 32) | eax;
			uint64_t ds = ((uint64_t)ecx << 32) | ebx;
			int sub_again;
			if (dv >= ds) {
				dv -= ds;
				eax = (uint32_t)dv;
				edx = (uint32_t)(dv >> 32);
				cf = 1;
			} else {
				cf = 0;
			}
			for (;;) {
				edi = edi + edi + cf;
				esi--;
				if ((int32_t)esi < 0)
					goto normalize;
				sub_again = (edx >> 31) & 1;
				edx = (edx << 1) | (eax >> 31);
				eax <<= 1;
				if (sub_again) {
					dv = ((uint64_t)edx << 32) | eax;
					dv -= ds;
					eax = (uint32_t)dv;
					edx = (uint32_t)(dv >> 32);
					cf = 1;
					continue;
				}
				if (edx & 0x80000000u)
					break;
				cf = 0;
			}
		}
normalize:
		esi = 0;
		if (eax != 0 || edx != 0) {
			while (!(edx & 0x80000000u)) {
				edx = (edx << 1) | (eax >> 31);
				eax <<= 1;
				esi--;
			}
			esi += edi_o & 0x7fff;
		}
	}
	ecx = edi_o;
	ebx = esi_o & 0x8000;
	esi |= ebx;
	if (edx == 0)
		esi = 0;
	ebx = (ebx & 0xffff0000u) | ((ebx ^ ecx) & 0xffff);
	if (ebx & 0x8000)
		edi = 0u - edi;
	r[0] = eax; r[1] = edx; r[2] = ebx; r[3] = ecx; r[4] = esi; r[5] = edi;
}

void mantissa_div_f064b(uint32_t *r)
{
    divide_soft_mantissa_with_remainder(r);
}

/* 0xeff7f, 53 bytes. Convert an unsigned 32-bit integer to an 80-bit extended value at dest. */
void uint_to_extended_eff7f(uint32_t value, ef_addr32 destination)
{
    uint32_t mantissa = 0;
    uint32_t exponent = 0;

    if (value != 0) {
        uint32_t n = 31;

        while ((value >> n) == 0)
            n--;
        mantissa = value << (31u - n);
        exponent = n + 0x3fffu;
    }
    EF_U32(destination) = 0;
    EF_U32(destination + 4u) = mantissa;
    EF_U16(destination + 8u) = (uint16_t)exponent;
}
