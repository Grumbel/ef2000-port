/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Rotation matrices and angles in double precision. */

#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_double.h"
#include "ef_mem.h"

/* 0x88e98, 209 bytes. Build the 3x3 rotation matrix for the three angles A, B, C (doubles on the stack) and store its nine doubles at OUT+0..0x40. */
void rotation_matrix_88e98(double a, double b, double c, ef_addr32 out)
{
	double cA = cos_b45a2(a), sA = sin_b45ac(a);
	double cB = cos_b45a2(b), sB = sin_b45ac(b);
	double sC = sin_b45ac(c), cC = cos_b45a2(c);
	double u = cA * sB;
	double v = sA * sB;
	*(double *)ef_guest_memory_ptr(out) = cA * cB;
	*(double *)ef_guest_memory_ptr(out + 0x08u) = u * sC - sA * cC;
	*(double *)ef_guest_memory_ptr(out + 0x10u) = u * cC + sA * sC;
	*(double *)ef_guest_memory_ptr(out + 0x18u) = sA * cB;
	*(double *)ef_guest_memory_ptr(out + 0x20u) = v * sC + cA * cC;
	*(double *)ef_guest_memory_ptr(out + 0x28u) = v * cC - cA * sC;
	*(double *)ef_guest_memory_ptr(out + 0x30u) = -sB;
	*(double *)ef_guest_memory_ptr(out + 0x38u) = cB * sC;
	*(double *)ef_guest_memory_ptr(out + 0x40u) = cB * cC;
}

/* 0x88ff8, 103 bytes. Unsigned angle between the unit vectors A (EAX) and B (EDX): the dot product (0xb43dc) clamped to [-1, 1], its arccosine (0xe7df4), wrapped by 0xb42f0 and made positive by 0xb427c. */
double angle_between_88ff8(ef_addr32 a, ef_addr32 b)
{
    double d = dot_product_b43dc(a, b);
    if (!(1.0 >= d))
        d = 1.0;
    if (!(d >= -1.0))
        d = -1.0;
    return abs_double_b427c(wrap_angle_b42f0(acos_neg_e7df4(d)));
}

/* 0xe9e7c, 264 bytes. Build a 3x3 double rotation matrix at OUT (EAX) from the three Euler angles X, Y, Z (stack doubles in this order, ret 0x18). Row-major entries at +0x00..+0x40 (nine doubles). */
void euler_to_matrix_e9e7c(ef_addr32 out, double x, double y, double z)
{
	double sz = sin_b45ac(z), cz = cos_b45a2(z);
	double cy = cos_b45a2(y), sy = sin_b45ac(y);
	double sx = sin_b45ac(x), cx = cos_b45a2(x);
	double a = sz * cy;
	double m[9];

	m[0] = cz * cx - a * sx;
	m[1] = -cz * sx - a * cx;
	m[2] = sz * sy;
	m[3] = cz * cy * sx + sz * cx;
	m[4] = cz * cy * cx - sz * sx;
	m[5] = -cz * sy;
	m[6] = sx * sy;
	m[7] = sy * cx;
	m[8] = cy;
	memcpy(ef_guest_memory_ptr(out), m, sizeof m);
}

/* 0x11c4ec, 152 bytes. Builds a 3x3 double rotation matrix from two angles. */
void build_matrix_11c4ec(ef_addr32 out, ef_addr32 rec)
{
	double a = md_rd_f64(rec + 0x58);
	double b = md_rd_f64(rec + 0x60);
	double fa = cos_b45a2(a);
	double ga = sin_b45ac(a);
	double fb = cos_b45a2(b);
	double gb = sin_b45ac(b);
	double v[9];
	int i;

	v[0] = fb;
	v[1] = 0.0;
	v[2] = -gb;
	v[3] = -ga * gb;
	v[4] = fa;
	v[5] = -ga * fb;
	v[6] = fa * gb;
	v[7] = ga;
	v[8] = fa * fb;
	for (i = 0; i < 9; i++)
		*(double *)ef_guest_memory_ptr((ef_addr32)(out + i * 8)) = v[i];
}
