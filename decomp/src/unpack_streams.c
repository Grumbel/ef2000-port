/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Bit streams of the packed files. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xfa2ce, 22 bytes. Implicit-register fragment (CL = bit count, AL = bit buffer with a trailing 1 sentinel, ESI, EDX as in 0xfa31b; AL/ESI/EDX updated): read CL bits MSB first and return them in AH (starting from 0). */
uint8_t bitstream_read_bits_fa2ce(uint8_t count, uint8_t *buf, uint32_t *esi, int32_t *edx)
{
	uint8_t acc = 0;
	uint8_t al = *buf;
	unsigned carry;
	while (count--) {
		carry = al >> 7;
		al = (uint8_t)(al << 1);
		if (al == 0) {
			if (--*edx < 0)
				refill_ra_state(esi, edx);
			al = EF_U8((*esi)++);
			carry = al >> 7;
			al = (uint8_t)((al << 1) | 1u);
		}
		acc = (uint8_t)((acc << 1) | carry);
	}
	*buf = al;
	return acc;
}

/* 0xfa2e4, 55 bytes. Implicit-register fragment (ESI = data pointer, EDX = byte count; params in that order): the two-byte running checksum (BL += byte; BH += BL per byte) over COUNT bytes. Returns BX zero-extended. */
uint32_t checksum_bytes_fa2e4(uint32_t p, uint32_t count)
{
    uint8_t bl = 0u, bh = 0u;
    uint32_t i;
    for (i = 0; i < count; i++) {
        bl = (uint8_t)(bl + EF_U8(p + i));
        bh = (uint8_t)(bh + bl);
    }
    return ((uint32_t)bh << 8) | bl;
}

/* 0xfa31b, 23 bytes. Implicit-register fragment (ESI = stream pointer, EDX = remaining bytes minus one; both updated): fetch the next two bytes of the buffered stream, refilling when empty; returns them as a little-endian word (first byte in AL). */
uint16_t bitstream_read_word_fa31b(uint32_t *esi, int32_t *edx)
{
	uint8_t lo, hi;
	if (--*edx < 0)
		refill_ra_state(esi, edx);
	lo = EF_U8((*esi)++);
	if (--*edx < 0)
		refill_ra_state(esi, edx);
	hi = EF_U8((*esi)++);
	return (uint16_t)(lo | (hi << 8));
}

/* Bit reader used by the 0x10db7e decoder: shift the next bit out of the byte buffer *AL (reloading it from *ESI when it runs empty), exactly as `add al,al; jne; lods; adc al,al`. */
static uint32_t next_bit_10db7e(uint32_t *esi, uint32_t *eax)
{
	uint32_t al = *eax & 0xffu;
	uint32_t carry = al >> 7;

	al = (al << 1) & 0xffu;
	if (al == 0u) {
		uint32_t b = EF_U8(*esi);

		*esi += 1u;
		al = ((b << 1) | carry) & 0xffu;
		carry = b >> 7;
	}
	*eax = (*eax & 0xffffff00u) | al;
	return carry;
}

/* 0x10db10, 72 bytes. Implicit-register fragment (ESI = source pointer in/out, AL = bit buffer in/out, EBP = frame with the code tables): walk the bit-driven tree at EBP+index-0x810 until a zero node, then look the symbol up at EBP+index-0x610; the escape value 0xff reads two more bits and a byte and returns 0xff plus that value. Result in ECX. */
uint32_t decode_symbol_10db10(uint32_t *esi, uint32_t *eax, uint32_t ebp)
{
	uint32_t edi = 0u;
	uint32_t ecx = 0u;
	uint32_t node;

	for (;;) {
		edi = edi * 2u + next_bit_10db7e(esi, eax);
		node = EF_U8(ebp + edi - 0x810u);
		if (node == 0u) {
			break;
		}
		edi = node;
	}
	ecx = EF_U8(ebp + edi - 0x610u);
	if (ecx != 0xffu) {
		return ecx;
	}
	ecx = 0u;
	ecx = (ecx << 1) | next_bit_10db7e(esi, eax);
	ecx = (ecx << 1) | next_bit_10db7e(esi, eax);
	ecx = (ecx << 8) | EF_U8(*esi);
	*esi += 1u;
	return ecx + 0xffu;
}

/* 0x10db58, 38 bytes. Implicit-register fragment (AL = bit buffer with trailing 1 sentinel, ESI = byte pointer, EBP = table base, params in that order; AL/ESI updated): same decode as 0xfa1d4 but without refill, using the tables at EBP-0x410 (tree) and EBP-0x210 (symbols). */
uint8_t bitstream_decode_symbol_10db58(uint8_t *buf, uint32_t *esi, uint32_t ebp)
{
	uint8_t al = *buf;
	uint32_t node = 0u;
	uint8_t entry;
	do {
		unsigned carry = al >> 7;
		al = (uint8_t)(al << 1);
		if (al == 0) {
			al = EF_U8((*esi)++);
			carry = al >> 7;
			al = (uint8_t)((al << 1) | 1u);
		}
		node = (node * 2u) + carry;
		entry = EF_U8(ebp + node - 0x410u);
		if (entry != 0u)
			node = entry;
	} while (entry != 0u);
	*buf = al;
	return EF_U8(ebp + node - 0x210u);
}

/* 0x10db7e, 67 bytes. Implicit-register fragment (ESI = source pointer in/out, AL = bit buffer in/out, EBP = decoder table base, ECX preserved): read bits to walk the code tree (bytes at EBP-0x850+index while non-zero), then fetch the extra-bit count from EBP-0x830+index; when it is at least 2, read count-1 more bits into a value starting at 1. Returns the complemented value (EBX). */
uint32_t decode_distance_10db7e(uint32_t *esi, uint32_t *eax, uint32_t ebp, uint32_t ecx)
{
	uint32_t ebx = 0u;
	uint32_t edi = 0u;
	uint32_t cnt;

	do {
		edi = edi * 2u + next_bit_10db7e(esi, eax);
		ebx = EF_U8(ebp + edi - 0x850u);
	} while (ebx != 0u);
	ebx = EF_U8(ebp + edi - 0x830u);
	if ((int8_t)ebx >= 2) {
		cnt = ((ecx & 0xffff0000u) | (ebx & 0xffu)) - 1u;
		ebx = 1u;
		do {
			ebx = ebx * 2u + next_bit_10db7e(esi, eax);
		} while (--cnt != 0u);
	}
	return ~ebx;
}

/* 0x10dbc1, 76 bytes. Implicit-register fragment (ESI = source pointer in/out, AL = bit buffer in/out, EDX and EDI = output pointers in/out, EBP = frame whose dword at EBP-0x854 is used as the loop counter): read a byte N, then two 3-bit widths (+1 each, BH for the plain case and BL for the escape case) and decode 2*N entries: a set flag bit reads a BL-wide value into [EDX] and stores 0 to [EDI], a clear flag bit reads a BH-wide value into [EDI]. */
void decode_pair_table_10dbc1(uint32_t *esi, uint32_t *eax, uint32_t *edx, uint32_t *edi, uint32_t ebp)
{
	uint8_t al;
	uint8_t bh;
	uint8_t bl;
	uint8_t ah;

	EF_U32(ebp - 0x854u) = (uint32_t)EF_U8(*esi) * 2u;
	*esi += 1u;
	al = (uint8_t)*eax;
	bh = (uint8_t)(bitstream_read_bits_10dc0d(3u, &al, esi) + 1u);
	bl = (uint8_t)(bitstream_read_bits_10dc0d(3u, &al, esi) + 1u);
	*eax = (*eax & 0xffffff00u) | al;
	do {
		if (next_bit_10db7e(esi, eax) != 0u) {
			al = (uint8_t)*eax;
			ah = bitstream_read_bits_10dc0d(bl, &al, esi);
			*eax = (*eax & 0xffffff00u) | al;
			EF_U8(*edx) = ah;
			ah = 0;
		} else {
			al = (uint8_t)*eax;
			ah = bitstream_read_bits_10dc0d(bh, &al, esi);
			*eax = (*eax & 0xffffff00u) | al;
		}
		EF_U8(*edi) = ah;
		*edi += 1u;
		*edx += 1u;
		EF_U32(ebp - 0x854u) -= 1u;
	} while (EF_U32(ebp - 0x854u) != 0u);
}

/* 0x10dc0d, 16 bytes. Implicit-register fragment (CL = bit count, AL = bit buffer with trailing 1 sentinel, ESI = byte pointer, params in that order; AL/ESI updated): like 0xfa2ce but without refill; reads CL bits MSB first and returns them in AH. */
uint8_t bitstream_read_bits_10dc0d(uint8_t count, uint8_t *buf, uint32_t *esi)
{
	uint8_t acc = 0;
	uint8_t al = *buf;
	do {
		unsigned carry = al >> 7;
		al = (uint8_t)(al << 1);
		if (al == 0) {
			al = EF_U8((*esi)++);
			carry = al >> 7;
			al = (uint8_t)((al << 1) | 1u);
		}
		acc = (uint8_t)((acc << 1) | carry);
	} while (--count != 0);
	*buf = al;
	return acc;
}

/* 0x10dc1d, 30 bytes. Implicit-register fragment (ESI = data pointer, ECX = byte count; params in that order): the two-byte running checksum used by the compressed streams. Per byte: BL += byte; BH += BL. Returns BX (zero-extended). ORIGINAL BUG: a count of 0 or 1 makes the LOOP instruction run 2^32 times; not modelled, the word loop is skipped. */
uint32_t checksum_bytes_10dc1d(uint32_t p, uint32_t count)
{
    uint8_t bl = 0u, bh = 0u;
    uint32_t words = count >> 1, i;
    for (i = 0; i < words; i++) {
        uint8_t al = EF_U8(p + i * 2u), ah = EF_U8(p + i * 2u + 1u);
        bl = (uint8_t)(bl + al);
        bh = (uint8_t)(bh + bl);
        bl = (uint8_t)(bl + ah);
        bh = (uint8_t)(bh + bl);
    }
    if (count & 1u) {
        bl = (uint8_t)(bl + EF_U8(p + words * 2u));
        bh = (uint8_t)(bh + bl);
    }
    return ((uint32_t)bh << 8) | bl;
}

/* 0x10dfec, 161 bytes. Decode four byte planes from a run list: for each plane P (0..3, destination base DST + P) read a word run count, then per run a skip (words, scaled by 4 bytes) and a word count, and split that many source words into DST with 0x10e08d (low byte at DST, high byte at DST + 4, 8 bytes per word). The destination and source pointers advance as in the original (EDI by 8 per word, ESI by 2 per word). */
void decode_planes_10dfec(ef_addr32 dst, ef_addr32 src)
{
	uint32_t plane;

	for (plane = 0; plane < 4u; plane++) {
		uint32_t edi = dst + plane;
		uint32_t runs = EF_U16(src);

		src += 2u;
		while (runs != 0u) {
			uint32_t skip = EF_U16(src);
			uint32_t count;

			src += 2u;
			edi += skip << 2;
			count = EF_U16(src);
			src += 2u;
			split_words_10e08d(src, edi, count);
			src += count * 2u;
			edi += count * 8u;
			runs--;
		}
	}
}

/* 0x10e08d, 17 bytes. Implicit-register fragment (ESI = source words, EDI = destination, ECX = count; params in that order): split each source word into its low byte at DEST and its high byte at DEST + 4, advancing the destination by 8 per word. */
void split_words_10e08d(uint32_t src, uint32_t dst, uint32_t count)
{
    uint32_t i;
    for (i = 0; i < count; i++) {
        EF_U8(dst + i * 8u) = EF_U8(src + i * 2u);
        EF_U8(dst + i * 8u + 4u) = EF_U8(src + i * 2u + 1u);
    }
}
