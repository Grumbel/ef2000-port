/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Fixed-point rotation matrices, angles and directions. */

#include <math.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xceda0, 231 bytes. Move the 3-dword vector at VEC (EAX) along the direction given by the two angle words at ANG (EDX) by SCALE (EBX, low 16 bits): the angles are negated and reduced to 13-bit indexes into the word tables at 0x141e08 and 0x142e08, x/y/z get 15-bit fixed-point products added, then y is clamped to the signed range [dword 0x15b7c0, dword 0x15b7c4]. */
void offset_vector_by_angles_ceda0(ef_addr32 vec, ef_addr32 ang, uint32_t scale)
{
    uint32_t i0 = (uint32_t)(uint16_t)(0u - (uint32_t)EF_U16(ang)) >> 3;
    uint32_t i1 = (uint32_t)(uint16_t)(0u - (uint32_t)EF_U16(ang + 2u)) >> 3;
    uint16_t a0 = EF_U16(0x00141e08u + i0 * 2u);
    int32_t b0 = (int16_t)EF_U16(0x00142e08u + i0 * 2u);
    int32_t c1 = (int16_t)EF_U16(0x00141e08u + i1 * 2u);
    int32_t d1 = (int16_t)EF_U16(0x00142e08u + i1 * 2u);
    int32_t s = (int16_t)scale;
    int32_t tx = (int16_t)(-((c1 * b0) >> 15));
    int32_t ty = (int16_t)(0u - (uint32_t)a0);
    int32_t tz = (int16_t)((b0 * d1) >> 15);
    int32_t y;
    EF_U32(vec) = EF_U32(vec) + (uint32_t)((s * tx) >> 15);
    y = (int32_t)(EF_U32(vec + 4u) + (uint32_t)((s * ty) >> 15));
    EF_U32(vec + 8u) = EF_U32(vec + 8u) + (uint32_t)((s * tz) >> 15);
    EF_U32(vec + 4u) = (uint32_t)y;
    if (y > (int32_t)EF_U32(0x0015b7c4u))
        EF_U32(vec + 4u) = EF_U32(0x0015b7c4u);
    if ((int32_t)EF_U32(0x0015b7c0u) > (int32_t)EF_U32(vec + 4u))
        EF_U32(vec + 4u) = EF_U32(0x0015b7c0u);
}

/* 0xcee88, 180 bytes. Add the direction (from the sine/cosine tables at 0x141e08/0x142e08, indexed by the negated angles A and B divided by 8) scaled by K (fixed point, 15 bits) to the three 16-bit components at VEC. */
void add_direction_offset_cee88(ef_addr32 vec, uint32_t a, uint32_t b, int32_t k)
{
    uint32_t i1 = ((0u - a) & 0xffffu) >> 3;
    uint32_t i2 = ((0u - b) & 0xffffu) >> 3;
    int32_t ta = (int16_t)EF_U16(0x00141e08u + i1 * 2u);
    int32_t tb = (int16_t)EF_U16(0x00142e08u + i1 * 2u);
    int32_t tc = (int16_t)EF_U16(0x00141e08u + i2 * 2u);
    int32_t td = (int16_t)EF_U16(0x00142e08u + i2 * 2u);
    int32_t k16 = (int16_t)k;
    int32_t dx = (int16_t)(-((tc * tb) >> 15));
    int32_t dy = (int16_t)(-ta);
    int32_t dz = (int16_t)((tb * td) >> 15);
    EF_U16(vec) = (uint16_t)((int16_t)EF_U16(vec) + ((dx * k16) >> 15));
    EF_U16(vec + 2u) = (uint16_t)((int16_t)EF_U16(vec + 2u) + ((dy * k16) >> 15));
    EF_U16(vec + 4u) = (uint16_t)((int16_t)EF_U16(vec + 4u) + ((dz * k16) >> 15));
}

/* 0xcef3c, 264 bytes. Advance the 3-dword position V (EAX) by SCALE (EBX) along the direction given by the two angle words at ANG (EDX; a = +0, b = +2), using the sine table at 0x141e08 and cosine table at 0x142e08 (words indexed by angle >> 3): x += SCALE * (sin(a+b) - sin(a-b)) >> 16, y += SCALE * 2 sin(a) >> 16, z += SCALE * (cos(a+b) + cos(a-b)) >> 16. Afterwards y is clamped between (dword 0x15b7c0 << 8) and (dword 0x15b7c4 << 8). */
void advance_position_cef3c(uint32_t v, uint32_t ang, uint32_t scale)
{
    uint32_t a = EF_U16(ang), b = EF_U16(ang + 2u);
    uint32_t i1 = ((a + b) & 0xffffu) >> 3;
    uint32_t i2 = ((a - b) & 0xffffu) >> 3;
    uint32_t ia = a >> 3;
    int32_t c1 = (int16_t)EF_U16(0x00142e08u + i1 * 2u);
    int32_t c2 = (int16_t)EF_U16(0x00142e08u + i2 * 2u);
    int32_t s1 = (int16_t)EF_U16(0x00141e08u + i1 * 2u);
    int32_t s2 = (int16_t)EF_U16(0x00141e08u + i2 * 2u);
    int32_t sa = (int16_t)EF_U16(0x00141e08u + ia * 2u);
    int64_t p;
    int32_t m;
    p = (int64_t)(int32_t)scale * (int64_t)(s1 - s2);
    EF_U32(v) = EF_U32(v) + (uint32_t)(p >> 16);
    p = (int64_t)(int32_t)scale * (int64_t)(sa * 2);
    EF_U32(v + 4u) = EF_U32(v + 4u) + (uint32_t)(p >> 16);
    p = (int64_t)(int32_t)scale * (int64_t)(c1 + c2);
    EF_U32(v + 8u) = EF_U32(v + 8u) + (uint32_t)(p >> 16);
    m = (int32_t)(EF_U32(0x0015b7c4u) << 8);
    if (m < (int32_t)EF_U32(v + 4u))
        EF_U32(v + 4u) = (uint32_t)m;
    m = (int32_t)(EF_U32(0x0015b7c0u) << 8);
    if (m > (int32_t)EF_U32(v + 4u))
        EF_U32(v + 4u) = (uint32_t)m;
}

/* 0xd08fc, 160 bytes. 3x3 fixed-point matrix product OUT = A * B (OUT = EAX, A = EDX, B = EBX; nine dwords each, row major, results arithmetically shifted right by 15). The product is built in a temporary so OUT may alias an input. */
void matrix_multiply_d08fc(uint32_t out, uint32_t a, uint32_t b)
{
    int32_t t[9];
    uint32_t r, c;
    for (r = 0; r < 3u; r++) {
        for (c = 0; c < 3u; c++) {
            int32_t s = (int32_t)(EF_U32(a + r * 12u) * EF_U32(b + c * 4u))
                      + (int32_t)(EF_U32(a + r * 12u + 4u) * EF_U32(b + 12u + c * 4u))
                      + (int32_t)(EF_U32(a + r * 12u + 8u) * EF_U32(b + 24u + c * 4u));
            t[r * 3u + c] = s >> 15;
        }
    }
    for (r = 0; r < 9u; r++)
        EF_U32(out + r * 4u) = (uint32_t)t[r];
}

/* 0xd099c, 66 bytes. Transpose the 3x3 matrix of dwords at SRC into DST. */
void transpose_matrix3_d099c(ef_addr32 dst, ef_addr32 src)
{
    uint32_t t[9];
    int32_t i;
    for (i = 0; i < 3; i++) {
        t[i] = EF_U32(src + (uint32_t)i * 12u);
        t[i + 3] = EF_U32(src + (uint32_t)i * 12u + 4u);
        t[i + 6] = EF_U32(src + (uint32_t)i * 12u + 8u);
    }
    for (i = 0; i < 9; i++)
        EF_U32(dst + (uint32_t)i * 4u) = t[i];
}

static int32_t sin32_e7a7c(uint32_t off)
{
	return (int32_t)EF_U32(0x00137e08u + (off & 0x7ffcu));
}

static int32_t cos32_e7a7c(uint32_t off)
{
	return (int32_t)EF_U32(0x00139e08u + (off & 0x7ffcu));
}

static int32_t mulshift24_e7a7c(int32_t a, int32_t b)
{
	return (int32_t)(((int64_t)a * (int64_t)b) >> 24);
}

/* 0xe7a7c, 459 bytes. Higher precision rotation matrix builder: the angles in EBX, ESI, EDI (halved and masked to table offsets, kept as words at 0x15ffd4/6/8) index the dword sine/cosine tables at 0x137e08/0x139e08; products use 64-bit multiplies shifted by 24. Nine entries go to 0x1590c0..0x1590e0, then three rows of three are shifted right by 9 into 0x15ffda/0x15ffde/0x15ffe2 (stride 12). */
void build_rotation_matrix_e7a7c(uint32_t ebx, uint32_t esi, uint32_t edi)
{
	uint32_t x0 = (ebx >> 1) & 0x7ffcu, x1 = (esi >> 1) & 0x7ffcu, x2 = (edi >> 1) & 0x7ffcu;
	int32_t p0, s, d, t0, t1, c0, c1;
	uint32_t i;

	EF_U16(0x0015ffd4u) = (uint16_t)x0;
	EF_U16(0x0015ffd6u) = (uint16_t)x1;
	EF_U16(0x0015ffd8u) = (uint16_t)x2;
	p0 = sin32_e7a7c(x0);
	EF_U32(0x0015ffd0u) = (uint32_t)p0;
	s = sin32_e7a7c(x1 + x2);
	d = sin32_e7a7c(x1 - x2);
	EF_U32(0x001590ccu) = (uint32_t)(-((mulshift24_e7a7c(s + d, p0) + s - d) >> 1));
	EF_U32(0x001590c8u) = (uint32_t)((mulshift24_e7a7c(s - d, p0) + s + d) >> 1);
	s = cos32_e7a7c(x1 + x2);
	d = cos32_e7a7c(x1 - x2);
	EF_U32(0x001590d4u) = (uint32_t)((mulshift24_e7a7c(s + d, p0) + s - d) >> 1);
	EF_U32(0x001590c0u) = (uint32_t)((-mulshift24_e7a7c(d - s, p0) + s + d) >> 1);
	t0 = sin32_e7a7c(x0 - x2);
	c0 = cos32_e7a7c(x0 - x2);
	t1 = sin32_e7a7c(x0 + x2);
	c1 = cos32_e7a7c(x0 + x2);
	EF_U32(0x001590c4u) = (uint32_t)((t1 - t0) >> 1);
	EF_U32(0x001590d0u) = (uint32_t)((c1 + c0) >> 1);
	t0 = sin32_e7a7c(x0 - x1);
	c0 = cos32_e7a7c(x0 - x1);
	t1 = sin32_e7a7c(x0 + x1);
	c1 = cos32_e7a7c(x0 + x1);
	EF_U32(0x001590d8u) = (uint32_t)(-((t1 - t0) >> 1));
	EF_U32(0x001590dcu) = (uint32_t)(-p0);
	EF_U32(0x001590e0u) = (uint32_t)((c0 + c1) >> 1);
	for (i = 0u; i < 36u; i += 12u) {
		EF_U32(0x0015ffdau + i) = (uint32_t)((int32_t)EF_U32(0x001590c0u + i) >> 9);
		EF_U32(0x0015ffdeu + i) = (uint32_t)((int32_t)EF_U32(0x001590c4u + i) >> 9);
		EF_U32(0x0015ffe2u + i) = (uint32_t)((int32_t)EF_U32(0x001590c8u + i) >> 9);
	}
}

static int32_t sin_tab_e95c0(uint32_t angle)
{
	return (int32_t)EF_U32(0x00141e06u + 2u * ((angle & 0xffffu) >> 3)) >> 16;
}

static int32_t cos_tab_e95c0(uint32_t angle)
{
	return (int32_t)EF_U32(0x00142e06u + 2u * ((angle & 0xffffu) >> 3)) >> 16;
}

/* 0xe95c0, 444 bytes. Build the 3x3 rotation matrix for the angles A (EAX), B (EDX), C (EBX) from the sine/cosine tables at 0x141e06/0x142e06 (product-to-sum identities, fixed point 15 bits) into dwords 0x464440..0x464460; 0x46445c holds sin(A). */
void build_rotation_matrix_e95c0(uint32_t a, uint32_t b, uint32_t c)
{
	int32_t p, q0, q1, q2, q3, r, m, t;
	uint32_t bc = b + c, bmc = b - c;

	p = sin_tab_e95c0(a);
	q0 = (sin_tab_e95c0(bc) + sin_tab_e95c0(bmc)) >> 1;
	q1 = (sin_tab_e95c0(bc) - sin_tab_e95c0(bmc)) >> 1;
	q2 = (cos_tab_e95c0(bmc) - cos_tab_e95c0(bc)) >> 1;
	q3 = (cos_tab_e95c0(bmc) + cos_tab_e95c0(bc)) >> 1;
	g_rotation_matrix[0] = (uint32_t)(((q2 * p) >> 15) + q3);
	m = sin_tab_e95c0(a + c);
	g_rotation_matrix[1] = (uint32_t)(-((m - sin_tab_e95c0(a - c)) >> 1));
	g_rotation_matrix[2] = (uint32_t)(((q1 * p) >> 15) - q0);
	r = (cos_tab_e95c0(a + c) + cos_tab_e95c0(a - c)) >> 1;
	g_rotation_matrix[4] = (uint32_t)r;
	t = ((q3 * p) >> 15) + q2;
	g_rotation_matrix[5] = (uint32_t)(-t);
	g_rotation_matrix[3] = (uint32_t)(q1 - ((q0 * p) >> 15));
	g_rotation_matrix[7] = (uint32_t)p;
	g_rotation_matrix[6] = (uint32_t)((sin_tab_e95c0(a + b) - sin_tab_e95c0(a - b)) >> 1);
	g_rotation_matrix[8] = (uint32_t)((cos_tab_e95c0(a - b) + cos_tab_e95c0(a + b)) >> 1);
}

/* 0xe977c, 463 bytes. Sibling of 0xe95c0 with a different angle order: builds the rotation matrix for A (EAX), B (EDX), C (EBX) into dwords 0x464440..0x464460 (0x46445c holds -sin(A), 0x464458 is negated). */
void build_rotation_matrix_e977c(uint32_t a, uint32_t b, uint32_t c)
{
	int32_t p, u0, u1, v, w;
	uint32_t bc = b + c, bmc = b - c;

	p = sin_tab_e95c0(a);
	u1 = (sin_tab_e95c0(bc) + sin_tab_e95c0(bmc)) >> 1;
	u0 = (sin_tab_e95c0(bc) - sin_tab_e95c0(bmc)) >> 1;
	w = (cos_tab_e95c0(bc) + cos_tab_e95c0(bmc)) >> 1;
	v = (cos_tab_e95c0(bmc) - cos_tab_e95c0(bc)) >> 1;
	g_rotation_matrix[0] = (uint32_t)(w - ((p * v) >> 15));
	g_rotation_matrix[4] = (uint32_t)((cos_tab_e95c0(a - c) + cos_tab_e95c0(a + c)) >> 1);
	g_rotation_matrix[1] = (uint32_t)((sin_tab_e95c0(a + c) - sin_tab_e95c0(a - c)) >> 1);
	g_rotation_matrix[2] = (uint32_t)(((u0 * p) >> 15) + u1);
	g_rotation_matrix[5] = (uint32_t)(((w * p) >> 15) - v);
	g_rotation_matrix[3] = (uint32_t)(u0 - ((u1 * p) >> 15));
	g_rotation_matrix[6] = (uint32_t)(-((sin_tab_e95c0(a + b) - sin_tab_e95c0(a - b)) >> 1));
	g_rotation_matrix[7] = (uint32_t)(-p);
	g_rotation_matrix[8] = (uint32_t)((cos_tab_e95c0(a - b) + cos_tab_e95c0(a + b)) >> 1);
}

static uint32_t e9b38_mul24(uint32_t m, int32_t w)
{
	int64_t p = (int64_t)(int32_t)m * (int64_t)w;
	return (uint32_t)(p >> 24);
}

/* 0xe9b38, 188 bytes. Builds the rotation matrix at 0x1590e4 (via 0xfcd20) from three angles, then adds the three signed words at the source pointer, each scaled by one matrix row, to the vector (x, y, z) at the last argument (fixed point, product >> 24). */
void rotate_add_words_e9b38(ef_addr32 words, uint32_t ang_edi, uint32_t ang_esi, uint32_t ang_ebx, ef_addr32 vec)
{
	uint32_t x, y, z;
	uint32_t i;
	build_rotation_matrix_fcd20(ang_ebx, ang_esi, ang_edi);
	x = EF_U32(vec);
	y = EF_U32(vec + 4u);
	z = EF_U32(vec + 8u);
	for (i = 0; i < 3; i++) {
		int32_t w = (int16_t)EF_U16(words + 2u * i);
		x += e9b38_mul24(EF_U32(0x001590e4u + 12u * i), w);
		y += e9b38_mul24(EF_U32(0x001590e8u + 12u * i), w);
		z += e9b38_mul24(EF_U32(0x001590ecu + 12u * i), w);
	}
	EF_U32(vec) = x;
	EF_U32(vec + 4u) = y;
	EF_U32(vec + 8u) = z;
}

/* 0xfcd20, 402 bytes. Variant of 0xe7a7c (angles in EBX, ESI, EDI) that stops after the nine matrix entries, written to 0x1590e4..0x159104, with the halved table offsets kept as words at 0x17bf80/82/84 and sin(A) at 0x17bf7c. */
void build_rotation_matrix_fcd20(uint32_t ebx, uint32_t esi, uint32_t edi)
{
	uint32_t x0 = (ebx >> 1) & 0x7ffcu, x1 = (esi >> 1) & 0x7ffcu, x2 = (edi >> 1) & 0x7ffcu;
	int32_t p0, s, d, t0, t1, c0, c1;

	EF_U16(0x0017bf80u) = (uint16_t)x0;
	EF_U16(0x0017bf82u) = (uint16_t)x1;
	EF_U16(0x0017bf84u) = (uint16_t)x2;
	p0 = sin32_e7a7c(x0);
	EF_U32(0x0017bf7cu) = (uint32_t)p0;
	s = sin32_e7a7c(x1 + x2);
	d = sin32_e7a7c(x1 - x2);
	EF_U32(0x001590f0u) = (uint32_t)((-mulshift24_e7a7c(s + d, p0) + s - d) >> 1);
	EF_U32(0x001590ecu) = (uint32_t)((mulshift24_e7a7c(s - d, p0) - s - d) >> 1);
	s = cos32_e7a7c(x1 + x2);
	d = cos32_e7a7c(x1 - x2);
	EF_U32(0x001590f8u) = (uint32_t)(-((mulshift24_e7a7c(s + d, p0) + d - s) >> 1));
	EF_U32(0x001590e4u) = (uint32_t)((mulshift24_e7a7c(d - s, p0) + s + d) >> 1);
	t0 = sin32_e7a7c(x0 - x2);
	c0 = cos32_e7a7c(x0 - x2);
	t1 = sin32_e7a7c(x0 + x2);
	c1 = cos32_e7a7c(x0 + x2);
	EF_U32(0x001590e8u) = (uint32_t)((-(t1 - t0)) >> 1);
	EF_U32(0x001590f4u) = (uint32_t)((c1 + c0) >> 1);
	t0 = sin32_e7a7c(x0 - x1);
	c0 = cos32_e7a7c(x0 - x1);
	t1 = sin32_e7a7c(x0 + x1);
	c1 = cos32_e7a7c(x0 + x1);
	EF_U32(0x001590fcu) = (uint32_t)((t1 - t0) >> 1);
	EF_U32(0x00159100u) = (uint32_t)p0;
	EF_U32(0x00159104u) = (uint32_t)((c0 + c1) >> 1);
}

static int32_t md_fx14(int32_t a, int32_t b)
{
	int64_t p = (int64_t)a * (int64_t)b;
	return (int32_t)((p >> 14) + ((p >> 13) & 1));
}

/* 0x118770, 277 bytes. Convert the two angle values D and E (x 0xc90f in 14-bit fixed point) through 0x11f538 into sine/cosine style pairs, combine them with A, B and C into a rotated vector, store 0xe52ee-scaled results: *OUT1 = scaled atan2_fixed of the vector, *OUT2 = scaled converted D, *OUT3 = scaled converted E. Stack arguments: E, OUT1, OUT2, OUT3 (callee cleans 0x10). */
void angles_from_vector_118770(int32_t a, int32_t b, int32_t c, int32_t d, int32_t e, ef_addr32 out1, ef_addr32 out2, ef_addr32 out3)
{
	uint32_t l[8];
	int32_t ca, cb, t1, t2, x, y, r;

	ca = md_fx14(d, 0xc90f);
	cb = md_fx14(e, 0xc90f);
	store_derived_pair_11f538(ef_guest_address(&l[3]), (uint32_t)ca);
	store_derived_pair_11f538(ef_guest_address(&l[5]), (uint32_t)cb);
	t1 = md_fx14((int32_t)l[4], b);
	t2 = md_fx14((int32_t)l[3], c);
	l[7] = (uint32_t)t1;
	l[1] = (uint32_t)(t1 - t2);
	x = md_fx14((int32_t)l[3], b) + md_fx14((int32_t)l[4], c);
	l[2] = (uint32_t)x;
	y = md_fx14((int32_t)l[6], a) - md_fx14((int32_t)l[5], (int32_t)l[1]);
	l[0] = (uint32_t)y;
	r = atan2_fixed_11f368(x, y);
	EF_U32(out1) = (uint32_t)md_fx14(r, 0xe52ee);
	EF_U32(out2) = (uint32_t)md_fx14(ca, 0xe52ee);
	EF_U32(out3) = (uint32_t)md_fx14(cb, 0xe52ee);
}

/* 0x11f368, 248 bytes. Fixed-point arctangent of A (EAX) over B (EDX), angle units of 0x10000 per turn: 0 for (0, 0); with |A| < |B| the table lookup (0x11f308) of (A << 14) / B, offset by +0xc90f when only B is negative and by -0xc90f when both are negative; otherwise 0x6487 (or -0x6487 for negative A) minus the lookup of (B << 14) / A. */
int32_t atan2_fixed_11f368(int32_t a, int32_t b)
{
    int32_t sa;
    int32_t sb;
    uint32_t flag = 0u;
    int32_t q;
    int32_t r;
    if (a == 0 && b == 0)
        return 0;
    if (a < 0) {
        sa = -a;
        flag = 1u;
    } else {
        sa = a;
    }
    if (b < 0) {
        sb = -b;
        flag |= 2u;
    } else {
        sb = b;
    }
    if (sa < sb) {
        q = (int32_t)(((int64_t)a << 14) / b);
        r = trig_lookup_11f308(q);
        switch (flag) {
        case 0: case 1:
            return r;
        case 2:
            return r + 0xc90f;
        case 3:
            return r - 0xc90f;
        default:
            return 0;
        }
    }
    if (flag > 3u)
        return 0;
    q = (int32_t)(((int64_t)b << 14) / a);
    r = trig_lookup_11f308(q);
    if ((flag & 1u) == 0u)
        return 0x6487 - r;
    return -0x6487 - r;
}

/* Rotate columns ia and ib of every row of the matrix by the angle (13-bit table index). */
static void rotate_columns(ef_addr32 m, uint32_t ia, uint32_t ib, uint16_t angle)
{
    uint32_t idx = (uint32_t)angle >> 3;
    int32_t x = EF_S16(0x00142e08u + idx * 2u);
    int32_t y = EF_S16(0x00141e08u + idx * 2u);
    uint32_t row;

    for (row = 0; row < 3; row++) {
        ef_addr32 pa = m + (row * 3u + ia) * 4u;
        ef_addr32 pb = m + (row * 3u + ib) * 4u;
        int32_t a = EF_S32(pa);
        int32_t b = EF_S32(pb);
        int32_t new_a = (a * x - b * y) >> 15;
        int32_t new_b = (a * y + b * x) >> 15;

        EF_S32(pb) = new_b;
        EF_S32(pa) = (int32_t)(int16_t)new_a;
    }
}

/* 0xd0dbc, 254 bytes. Rotate the matrix's second and third columns by an angle. */
void update_scene_angle_second(ef_addr32 record, uint16_t value)
{
    rotate_columns(record, 1, 2, value);
}

/* 0xd0ebc, 251 bytes. Rotate the matrix's first and third columns by an angle. */
void update_scene_angle_first(ef_addr32 record, uint16_t value)
{
    rotate_columns(record, 0, 2, value);
}

/* 0xd0fb8, 251 bytes. Rotate the matrix's first and second columns by an angle. */
void update_scene_angle_third(ef_addr32 record, uint16_t value)
{
    rotate_columns(record, 0, 1, value);
}

#if defined(__WATCOMC__)
static void copy_record9_save_flags(void);
#pragma aux copy_record9_save_flags = 0x9c __modify []
static void copy_record9_restore_flags(void);
#pragma aux copy_record9_restore_flags = 0x9d __modify []
#endif

/* 0xd0858, 55 bytes. Copy a 9-dword record; retain EAX and EFLAGS. */
ef_addr32 copy_record9_d0858(ef_addr32 destination, ef_addr32 source)
{
#if defined(__WATCOMC__)
    volatile uint32_t *dst = (volatile uint32_t *)(uintptr_t)destination;
    volatile uint32_t *src = (volatile uint32_t *)(uintptr_t)source;
    uint32_t row, column;

    copy_record9_save_flags();
    for (row = 0; row < 3u; ++row)
        for (column = 0; column < 3u; ++column)
            dst[column * 3u + row] = src[column * 3u + row];
    copy_record9_restore_flags();
    return ef_guest_address(dst);
#else
    EF_U32(destination) = EF_U32(source);
    EF_U32(destination + 0xcu) = EF_U32(source + 0xcu);
    EF_U32(destination + 0x18u) = EF_U32(source + 0x18u);
    EF_U32(destination + 4u) = EF_U32(source + 4u);
    EF_U32(destination + 0x10u) = EF_U32(source + 0x10u);
    EF_U32(destination + 0x1cu) = EF_U32(source + 0x1cu);
    EF_U32(destination + 8u) = EF_U32(source + 8u);
    EF_U32(destination + 0x14u) = EF_U32(source + 0x14u);
    EF_U32(destination + 0x20u) = EF_U32(source + 0x20u);
    return destination;
#endif
}

/* 0xd13ac, 46 bytes. -0xb3b1c(-dword +0x14, low word of 0xe2b60(dword+8 squared + dword+0x20 squared)). */
int32_t angle_d13ac(ef_addr32 record)
{
    int32_t sum = EF_S32(record + 8u) * EF_S32(record + 8u) + EF_S32(record + 0x20u) * EF_S32(record + 0x20u);
    uint32_t length = guest_square_root_of(sum) & 0xffffu;
    return -(int32_t)angle_of_b3b1c((uint32_t)(-EF_S32(record + 0x14u)), length);
}

/* 0xd13dc, 14 bytes. Heading of the rotation matrix RECORD: the angle
 * (0xb3b1c) of its dwords +8 and +0x20. */
uint32_t matrix_heading(ef_addr32 record)
{
    return (uint32_t)angle_of_b3b1c(EF_U32(record + 8u), EF_U32(record + 0x20u));
}

/* 0xd13ec, 39 bytes. -0xb3b1c(dword +0xc, (dword+0 * dword+0x20 - dword+8 * dword+0x18) >> 15). */
int32_t angle_d13ec(ef_addr32 record)
{
    int32_t cross = EF_S32(record) * EF_S32(record + 0x20u) - EF_S32(record + 8u) * EF_S32(record + 0x18u);
    return -(int32_t)angle_of_b3b1c(EF_U32(record + 0xcu), (uint32_t)(cross >> 15));
}
