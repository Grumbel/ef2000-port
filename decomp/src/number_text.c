/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Numbers to text and back. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xea49a, 13 bytes. Signed divide helper with implicit registers (EAX = dividend, EDX = divisor, ESI = result pointer): store the quotient at [ESI] and the remainder at [ESI+4]. Parameters are given in that register order. */
void divmod_store_ea49a(int32_t dividend, int32_t divisor, ef_addr32 result)
{
    EF_U32(result) = (uint32_t)(dividend / divisor);
    EF_U32(result + 4u) = (uint32_t)(dividend % divisor);
}

/* 0xebdcc, 75 bytes. Convert the decimal digit string TEXT (digit characters only, low nibble used) to a double stored at OUT: the digits are accumulated into a 64-bit integer which is normalised with the exponent word 0x43300000 (0xebe17) and rounded half up on the first dropped bit. */
void decimal_string_to_double_ebdcc(ef_addr32 text, ef_addr32 out)
{
    uint32_t lo = 0u;
    uint32_t hi = 0u;
    uint32_t expo = 0x43300000u;
    uint32_t c;
    while ((c = EF_U8(text)) != 0u) {
        uint32_t olo = lo;
        uint32_t ohi = hi;
        uint64_t v = ((uint64_t)ohi << 32) | olo;
        v = v * 10u + (c & 0xfu);
        lo = (uint32_t)v;
        hi = (uint32_t)(v >> 32);
        text++;
    }
    if ((lo | hi) != 0u) {
        uint32_t guard = 0u;
        if ((hi & 0xfff00000u) == 0u) {
            do {
                expo -= 0x100000u;
                hi = (hi << 1) | (lo >> 31);
                lo <<= 1;
            } while ((hi & 0xfff00000u) == 0u);
        } else if ((hi & 0xffe00000u) != 0u) {
            uint32_t sticky = 0u;
            do {
                expo += 0x100000u;
                sticky = (guard << 1) | 0u;
                guard = lo & 1u;
                lo = (lo >> 1) | (hi << 31);
                hi >>= 1;
            } while ((hi & 0xffe00000u) != 0u);
            (void)sticky;
            lo += guard;
            if (lo == 0u && guard != 0u)
                hi += 1u;
        }
        hi = (hi & 0xfffffu) | expo;
    }
    EF_U32(out + 4u) = hi;
    EF_U32(out) = lo;
}

/* 0xebe17, 81 bytes. Implicit-register fragment (EDX:EAX = 64-bit mantissa, EDI = exponent field in bits 20 and up, ESI = scratch/sticky): normalize a double mantissa so that its top set bit is at bit 52, adjusting the exponent in EDI by 0x100000 per shift, round using the bits shifted out, then merge the exponent into EDX. A zero mantissa is returned unchanged. */
void normalize_double_ebe17(uint32_t *eax, uint32_t *edx, uint32_t *esi, uint32_t *edi)
{
	uint32_t lo = *eax;
	uint32_t hi = *edx;
	uint32_t st;
	uint32_t carry;
	uint32_t carry2;

	st = lo | hi;
	if (st == 0u) {
		*esi = st;
		return;
	}
	if ((hi & 0xfff00000u) == 0u) {
		do {
			*edi -= 0x100000u;
			hi = (hi << 1) | (lo >> 31);
			lo <<= 1;
		} while ((hi & 0xfff00000u) == 0u);
	} else if ((hi & 0xffe00000u) != 0u) {
		do {
			*edi += 0x100000u;
			st = (st >> 1) | (lo << 31);
			lo = (lo >> 1) | (hi << 31);
			hi >>= 1;
		} while ((hi & 0xffe00000u) != 0u);
		carry = st >> 31;
		st <<= 1;
		carry2 = (lo + carry) < lo ? 1u : 0u;
		lo += carry;
		hi += carry2;
	}
	*eax = lo;
	*esi = st;
	*edx = (hi & 0xfffffu) | *edi;
}

/* 0xebee4, 231 bytes. Stack (ret 0xc): scale the double X by 2^N-style factors from a table. The special values at 0x195bfc / 0x195c04 are first replaced by the constants at 0x195c0c / 0x195c14; then for |N| above 0x134 X is multiplied (N >= 0) or divided (N < 0) by the double at 0x195c62 and the count reduced by 0xd8; the remainder is consumed greedily against the (word count, double factor) 10-byte table at 0x195c60 and X is multiplied (N >= 0) or divided (N < 0) by the product. Returns X in ST0. */
double scale_by_table_ebee4(double x, int32_t n)
{
#define EF_D(a) (*(double *)ef_guest_memory_ptr(a))
    uint32_t p = 0x00195c60u;
    int32_t e;
    double f = 1.0;
    if (x == EF_D(0x00195bfcu))
        x = EF_D(0x00195c0cu);
    else if (x == EF_D(0x00195c04u))
        x = EF_D(0x00195c14u);
    if (n < 0) {
        e = -n;
        if (e > 0x134) {
            x = x / EF_D(0x00195c62u);
            e -= 0xd8;
        }
    } else {
        e = n;
        if (n > 0x134) {
            x = x * EF_D(0x00195c62u);
            e = n - 0xd8;
        }
    }
    for (;;) {
        int32_t cnt = (int32_t)(int16_t)EF_U16(p);
        if (e >= cnt) {
            f = f * EF_D(p + 2u);
            e -= cnt;
        }
        if (e == 0)
            break;
        if (EF_U16(p) != 1u)
            p += 10u;
    }
    if (n < 0)
        x = x / f;
    else
        x = x * f;
    return x;
#undef EF_D
}

/* 0xed589, 97 bytes. Format EAX as hexadecimal text in the buffer EDX (0xcbd0f, base 16) and right-justify it to EBX characters with leading '0's; the text is terminated at offset EBX. ORIGINAL BUG: digits beyond the width are not handled (the copy then runs below the buffer start). */
void format_hex_padded_ed589(int32_t value, ef_addr32 buf, uint32_t width)
{
	int32_t len = 0, src, dst, fill;

	signed_to_digits_cbd0f(value, buf, 16u);
	while (EF_U8(buf + (uint32_t)len) != 0u)
		len++;
	src = len;
	dst = (int32_t)width - 1;
	fill = dst;
	while (src != 0) {
		src--;
		EF_U8(buf + (uint32_t)dst) = EF_U8(buf + (uint32_t)src);
		dst--;
		fill--;
	}
	for (; fill >= 0; fill--)
		EF_U8(buf + (uint32_t)fill) = 0x30u;
	EF_U8(buf + width) = 0u;
}

/* 0xed5ea, 219 bytes. Format the 16.16 fixed-point VALUE as decimal text at BUF with the precision in dword +8 of the format record FMT (-1 selects 4): optional '-', the integer digits (0xcbd0f on the high word), '.', PREC fraction digits, then round up using bit 15 of the leftover fraction, propagating a carry through 9s. */
void format_fixed_ed5ea(uint32_t buf, int32_t value, uint32_t fmt)
{
    uint32_t v = (uint32_t)value;
    uint32_t p = buf, start, after, n;
    uint8_t c;
    if (value < 0) {
        v = (uint32_t)-value;
        EF_U8(p) = 0x2du;
        p++;
    }
    if (EF_U32(fmt + 8u) == 0xffffffffu)
        EF_U32(fmt + 8u) = 4u;
    (void)signed_to_digits_cbd0f((int32_t)((v >> 16) & 0xffffu), p, 10u);
    start = p;
    while (EF_U8(p) != 0u)
        p++;
    after = p + 1u;
    if (EF_U32(fmt + 8u) != 0u) {
        EF_U8(p) = 0x2eu;
        p = after;
        for (n = 0; (int32_t)n < (int32_t)EF_U32(fmt + 8u); n++) {
            v &= 0x0000ffffu;
            v = v * 10u;
            EF_U8(p) = (uint8_t)(((v >> 16) & 0xffu) + 0x30u);
            p++;
        }
        EF_U8(p) = 0u;
    }
    if (v & 0x8000u) {
        for (;;) {
            if (p == start) {
                EF_U8(start) = 0x31u;
                p = start + 1u;
                for (;;) {
                    c = EF_U8(p);
                    after = p + 1u;
                    if (c != 0x30u)
                        break;
                    p = after;
                }
                if (c == 0x2eu) {
                    EF_U8(p) = 0x30u;
                    p = after + 1u;
                    EF_U8(after) = c;
                    while (EF_U8(p) == 0x30u)
                        p++;
                }
                EF_U8(p) = 0x30u;
                p++;
                EF_U8(p) = 0u;
                break;
            }
            p--;
            if (EF_U8(p) == 0x2eu)
                p--;
            c = EF_U8(p);
            if (c != 0x39u) {
                EF_U8(p) = (uint8_t)(c + 1u);
                break;
            }
            EF_U8(p) = 0x30u;
        }
    }
}

/* 0x10e28a, 107 bytes. Convert the positive double at SOURCE (EAX) to a 64-bit
 * integer at DESTINATION (EDX): restore the hidden mantissa bit, shift left for
 * large exponents or right (round to nearest, ties to even) for small ones. The
 * sign bit is not handled (it is treated as part of the exponent). */
void round_double_to_int64_10e28a(ef_addr32 source, ef_addr32 destination)
{
    uint32_t lo = EF_U32(source);
    uint32_t hi = EF_U32(source + 4u);
    uint32_t e = hi & 0xfff00000u;
    uint32_t ex = e >> 20;
    uint32_t guard = 0u;
    uint32_t sticky = 0u;
    hi = (hi ^ e) ^ 0x100000u;
    if (ex > 0x433u) {
        uint32_t n = ex - 0x433u;
        while (n != 0u) {
            hi = (hi << 1) | (lo >> 31);
            lo <<= 1;
            n--;
        }
    } else if (ex < 0x433u) {
        uint32_t n = 0x433u - ex;
        while (n != 0u) {
            uint32_t cb = hi & 1u;
            uint32_t cc = lo & 1u;
            uint32_t ca = guard & 1u;
            hi >>= 1;
            lo = (lo >> 1) | (cb << 31);
            guard = (guard >> 1) | (cc << 31);
            sticky = sticky * 2u + ca;
            n--;
        }
        if (guard >= 0x80000000u) {
            if (guard != 0x80000000u || sticky != 0u || (lo & 1u) != 0u) {
                lo += 1u;
                if (lo == 0u)
                    hi += 1u;
            }
        }
    }
    EF_U32(destination) = lo;
    EF_U32(destination + 4u) = hi;
}

/* 0x10e2f5, 106 bytes. Convert the unsigned 64-bit value at VALUE_PTR to exactly N decimal digits (zero padded, high digits truncated) at BUF, followed by a zero byte. */
void u64_to_digits_10e2f5(ef_addr32 value_ptr, ef_addr32 buf, uint32_t n)
{
    uint64_t v = ((uint64_t)EF_U32(value_ptr + 4u) << 32) | EF_U32(value_ptr);
    uint32_t i;
    EF_U8(buf + n) = 0u;
    for (i = n; i > 0u; i--) {
        EF_U8(buf + i - 1u) = (uint8_t)(0x30u + (uint32_t)(v % 10u));
        v /= 10u;
    }
}

/* 0x11d27b, 167 bytes. Format a signed value as a sign character plus zero padded decimal digits (at most 3 digits are produced; no terminator is written). OUT in EAX, VALUE in EDX, WIDTH in EBX (0 means 2, or 3 for values of 100 and up), buffer size in ECX. Nothing is written when WIDTH+1 exceeds the buffer size or the digits do not fit. Returns WIDTH+1. */
uint32_t format_signed_11d27b(uint32_t out, int32_t value, int32_t width, int32_t room)
{
    uint8_t sign = '+';
    int32_t digits;
    int32_t div;
    int32_t ret;
    if (value < 0) {
        sign = '-';
        value = -value;
    }
    if (value >= 100) {
        div = 100;
        digits = 3;
    } else if (value >= 10) {
        div = 10;
        digits = 2;
    } else {
        digits = 1;
        div = 1;
    }
    if (width == 0) {
        width = 2;
        if (digits == 3)
            width = digits;
    }
    ret = width + 1;
    if (ret > room)
        return (uint32_t)ret;
    if (digits > width)
        return (uint32_t)(digits + 1);
    EF_U8(out) = sign;
    out++;
    while (width > digits) {
        width--;
        EF_U8(out) = '0';
        out++;
    }
    do {
        EF_U8(out) = (uint8_t)(value / div + 0x30);
        value = value % div;
        div = div / 10;
        out++;
    } while (div != 0);
    return (uint32_t)ret;
}

/* 0x11d322, 99 bytes. Lay out a decimal digit string as "intdigits.fracdigits" at out: copy up to intdigits digits from src, pad with zeros, add the point, pad leading fractional zeros when intdigits is negative, then copy and zero-pad frac digits. Returns the end pointer. */
uint32_t layout_digits_11d322(uint32_t out, uint32_t src, int32_t intdigits, int32_t frac)
{
    int32_t n = intdigits;
    if (frac == 0 && intdigits <= 0) {
        EF_U8(out++) = '0';
        EF_U8(out++) = '.';
        return out;
    }
    while (n > 0) {
        uint8_t c = EF_U8(src);
        if (c == 0u)
            break;
        src++;
        n--;
        EF_U8(out++) = c;
    }
    while (n > 0) {
        n--;
        EF_U8(out++) = '0';
    }
    EF_U8(out++) = '.';
    while (frac > 0 && n != 0) {
        n++;
        EF_U8(out++) = '0';
        frac--;
    }
    while (frac > 0) {
        uint8_t c = EF_U8(src);
        if (c == 0u)
            break;
        src++;
        EF_U8(out++) = c;
        frac--;
    }
    while (frac != 0) {
        frac--;
        EF_U8(out++) = '0';
    }
    return out;
}

/* 0x11d385, 107 bytes. Right-align the len-byte text at buf inside width bytes: move it to the end, then fix a leading "." or sign+"." by inserting a zero, and fill the freed leading bytes with spaces. */
void right_align_number_11d385(uint32_t buf, int32_t len, int32_t width)
{
    uint8_t first;
    uint8_t second;
    if (len == width)
        return;
    second = EF_U8(buf + 1u);
    {
        uint32_t src = buf + (uint32_t)len;
        uint32_t dst = buf + (uint32_t)width;
        do {
            src--;
            dst--;
            EF_U8(dst) = EF_U8(src);
            width--;
        } while (src != buf);
    }
    first = EF_U8(buf);
    if (first == '.') {
        width--;
        EF_U8(buf + (uint32_t)width) = '0';
    } else if ((first == '+' || first == '-') && second == '.') {
        EF_U8(buf + (uint32_t)width) = '0';
        width--;
        EF_U8(buf + (uint32_t)width) = EF_U8(buf);
    }
    fill_bytes_b3fb0(buf, 0x20u, (uint32_t)width);
}

/* 0x8b328, 99 bytes. Format a number right-aligned into a field of the given width, with ',' every 3 digits. */
ef_addr32 format_number_commas_8b328(ef_addr32 dest, int32_t width, int32_t value)
{
    ef_addr32 p = dest + (uint32_t)width;
    int32_t left = width - 1;
    uint32_t digits = 0;

    if (left < 0)
        return dest;
    p--;
    EF_U8(p) = 0;
    if (left > 0) {
        do {
            uint8_t ch;

            digits++;
            if ((digits & 3u) == 0) {
                ch = ',';
            } else {
                ch = (uint8_t)(value % 10 + 0x30);
                value = value / 10;
            }
            left--;
            p--;
            EF_U8(p) = ch;
        } while (left > 0 && value > 0);
    }
    guest_string_copy(dest, p);
    return dest;
}

/* 0xcbcc5, 74 bytes. Convert an unsigned number to text in the given base (digits 0-9, a-z) at dst, returning dst. */
ef_addr32 utoa_cbcc5(uint32_t value, ef_addr32 dst, uint32_t base)
{
    static const char digits[] = "0123456789abcdefghijklmnopqrstuvwxyz";
    uint8_t tmp[0x28];
    uint32_t n = 1u;
    uint32_t out = dst;
    uint8_t c;
    tmp[0] = 0u;
    do {
        uint32_t q = value / base;
        tmp[n++] = (uint8_t)digits[value % base];
        value = q;
    } while (value != 0u);
    do {
        n--;
        c = tmp[n];
        EF_U8(out++) = c;
    } while (c != 0u);
    return dst;
}

/* 0xcbd0f, 27 bytes. Signed decimal prefix, then the digit conversion. */
ef_addr32 signed_to_digits_cbd0f(int32_t value, ef_addr32 buffer, uint32_t base)
{
    ef_addr32 start = buffer;

    if (base == 10 && value < 0) {
        value = -value;
        EF_U8(buffer) = 0x2d;
        buffer++;
    }
    guest_fn_cbcc5(value, buffer, base);
    return start;
}

/* 0x10e4d3, 10 bytes. Run 0x10e4dd with the second argument also in EBX. */
void run_with_ebx_10e4d3(uint32_t a, uint32_t b)
{
    guest_fn_10e4dd_s(a, b, b);
}
