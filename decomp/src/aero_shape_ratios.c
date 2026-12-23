/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Shape ratios and profiles for the aerodynamic coefficients. */

#include <math.h>
#include <string.h>
#include "ef_abi.h"
#include "ef_checked_sqrt.h"
#include "ef_globals.h"
#include "ef_guest_double.h"
#include "ef_mem.h"

/* 0x10a0d4, 144 bytes. Fill the measurement record DST (doubles) from the bounding box SRC using the 0x11af60-0x11b040 box helpers. */
void box_record_fill_10a0d4(ef_addr32 dst, ef_addr32 src)
{
	*(double *)ef_guest_memory_ptr(dst) = abs_area_11af60(src);
	*(double *)ef_guest_memory_ptr(dst + 0x08) = box_width_11af88(src);
	*(double *)ef_guest_memory_ptr(dst + 0x10) = box_extent_sum_11af9c(src);
	*(double *)ef_guest_memory_ptr(dst + 0x18) = box_shape_ratio_11afb4(src);
	*(double *)ef_guest_memory_ptr(dst + 0x28) = blend_angle_11aff4(src, 0.0);
	*(double *)ef_guest_memory_ptr(dst + 0x30) = blend_angle_11aff4(src, 0.5);
	*(double *)ef_guest_memory_ptr(dst + 0x38) = blend_angle_11aff4(src, 0.25);
	*(double *)ef_guest_memory_ptr(dst + 0x40) = box_measure_11b040(src, g_mach_number);
	EF_U32(dst + 0x48) = 0;
	EF_U32(dst + 0x4c) = 0;
	*(double *)ef_guest_memory_ptr(dst + 0x20) = box_extent_ratio_11afe4(src);
}

/* 0x11afb4, 46 bytes. Box shape ratio for the doubles at BOX: 2 * area (0x11af60) / (extent sum (0x11af9c))^2; the constant 2.0 sits at 0x195814. Returns the result in ST0. */
double box_shape_ratio_11afb4(uint32_t box)
{
    double num = abs_area_11af60(box) * 2.0;
    double ext = box_extent_sum_11af9c(box);
    return num / square_double_b3fd0(ext);
}

/* 0x11b040, 172 bytes. Weighted box measure scaled by the ratio of two box helpers. */
double box_measure_11b040(ef_addr32 obj, double limit)
{
	double k = (1.0 > limit) ? 0.25 : 0.5;
	double m = 1.0 - k;
	double a = md_rd_f64(obj + 0x18) - md_rd_f64(obj + 0x10);
	double b = md_rd_f64(obj + 0x38) - md_rd_f64(obj + 0x30);
	double p = m * md_rd_f64(obj + 0x18) + k * md_rd_f64(obj + 0x10);
	double q = m * md_rd_f64(obj + 0x38) + k * md_rd_f64(obj + 0x30);
	double v = (a * p + b * q) * 2.0 + p * b + a * q;
	double w1 = box_width_11af88(obj);
	double w2 = abs_area_11af60(obj);

	return w1 / w2 * 0.1666666666666666 * v;
}

/* 0x11b134, 122 bytes. EAX = object pointer; stack: a double (the second 8 stack bytes are popped but unused). Computes q = tan(obj[0x30]) / helper_11af14(arg), then (c3 * obj[0x18] * c2) ... as the original: r = (obj[0x18]*q)^2 * (1 + q^2) + c1; result = c2*obj[0x18]*c3 / (a4470(r) + c2). */
double ratio_formula_11b134(uint32_t obj, double arg, double unused)
{
	double t;
	double q;
	double a;
	double r;
	double x;

	(void)unused;
	t = guest_fn_11af14_x(arg);
	q = tan_b45fa(md_rd_f64(obj + 0x30u)) / t;
	a = square_double_b3fd0(q) + 1.0;
	r = square_double_b3fd0(md_rd_f64(obj + 0x18u) * t) * a + 4.0;
	x = guest_fn_a4470(r);
	return (2.0 * md_rd_f64(obj + 0x18u) * 3.1415926536) / (x + 2.0);
}

/* 0x11b3c8, 149 bytes. */
double profile_mix_11b3c8(uint32_t a, uint32_t d, double x, double y)
{
	double h = sqrt_branch_11af14(x);
	double ga = md_rd_f64(a + 0x18u);
	double p = h * ga * 0.035 * (ga * 3.1415926536 * 0.5);
	double q = p / -square_double_b3fd0(h);
	double r = (md_rd_f64(a + 0x40u) * 1.5)
	           / (md_rd_f64(d + 0x18u) - md_rd_f64(d + 0x10u));

	return ratio_formula_11b134(a, x, y) * r + q * 3.0;
}

/* 0x11b4bc, 36 bytes. Returns 1 - pow(1 - ARG, 1.4) (ret 8, one stack double). */
double one_minus_pow_11b4bc(double arg)
{
	return 1.0 - pow_b3fec(1.0 - arg, 1.4);
}

/* 0x11b4e0, 95 bytes. Returns -sin(acos_neg(T)) where T = 1 - ARG clamped to [-1, 1] (lower bound read from the double at 0x195894; ret 8, one stack double). */
double clamped_sin_acos_11b4e0(double arg)
{
	double t = 1.0 - arg;
	if (1.0 < t)
		t = 1.0;
	if (t < -1.0)
		t = -1.0;
	return -sin_b45ac(acos_neg_e7df4(t));
}

/* 0x11b5a8, 156 bytes. EAX=A, EDX=D, EBX=B, ECX=C are guest pointers (A+0x20, B+0x00/0x10, D+0x18 and the double at C are read); stack: two doubles P, Q (ret 0x10). With d = (1-pow(1-B[0x10]/A[0x20],1.4)) - (1-pow(1-B[0]/A[0x20],1.4)), s = clamped_sin_acos(*C) and w = scaled_call_11b588(*C): u = 1 - D[0x18]*0.15/s and the result is ratio_formula_11b134(D, P, Q) * w / Q * u * d. */
double profile_term_11b5a8(uint32_t a, uint32_t d, uint32_t b, uint32_t c, double p, double q)
{
	double r1 = one_minus_pow_11b4bc(md_rd_f64(b + 0x10u) / md_rd_f64(a + 0x20u));
	double r2 = one_minus_pow_11b4bc(md_rd_f64(b) / md_rd_f64(a + 0x20u));
	double diff = r1 - r2;
	double cv = md_rd_f64(c);
	double prod = md_rd_f64(d + 0x18u) * 0.15;
	double s = clamped_sin_acos_11b4e0(cv);
	double u = 1.0 - prod / s;
	double w = scaled_call_11b588(cv);
	return ratio_formula_11b134(d, p, q) * w / q * u * diff;
}

/* 0x11b644, 79 bytes. (as 0x11bf78 but passes C and S to the term in swapped positions and divides by A[0x10]) */
double profile_ratio_11b644(uint32_t a, uint32_t d, uint32_t b, uint32_t c, uint32_t s, double p, double q)
{
	double r = md_rd_f64(b) / md_rd_f64(a);
	double t = profile_term_11b5a8(d, b, c, s, p, q);
	return (t * r * (md_rd_f64(b + 0x40u) - g_center_of_gravity[0])) / md_rd_f64(a + 0x10u);
}

/* 0x11b6bc, 126 bytes. */
double profile_sum_11b6bc(uint32_t a, uint32_t d)
{
	double z = g_mach_number;
	double r = md_rd_f64(d) / md_rd_f64(a) * md_rd_f64(d + 0x10u) / md_rd_f64(a + 0x10u);
	double g1 = level_above_11b6a8(d, ratio_formula_11b134(d, z, 6.0));
	double g2;

	g2 = level_above_11b6a8(a, ratio_formula_11b134(a, z, 6.0));
	return g2 + g1 * r;
}

/* 0x11b73c, 411 bytes. Profile term of object a (doubles at +0x10, +0x18,
 * +0x38, +0x40) for the two scale doubles p1/p2; 0 when the sqrt argument
 * 1 - (cos(a[+0x38]) * p1)^2 is not positive. */
double profile_term_11b73c(uint32_t a, double p1, double p2)
{
	double d1 = md_rd_f64(a + 0x40u) - g_center_of_gravity[0];
	double ang = md_rd_f64(a + 0x38u);
	double g = md_rd_f64(a + 0x18u);
	double t = 1.0 - square_double_b3fd0(cos_b45a2(ang) * p1);
	double inv, m, s, q1, r1, u, v, w, tn2;
	uint32_t flag = 0u;

	if (!(0.0 < t)) {
		return 0.0;
	}
	t = sqrt_checked_value(t, a, &flag);
	inv = 1.0 / md_rd_f64(a + 0x10u);
	m = d1 * 0.5 * inv;
	s = square_double_b3fd0(d1 * inv);
	q1 = ((s * 2.0 + m) * g) / (cos_b45a2(ang) * 2.0 + g);
	(void)cube_double_b3fdc(g);
	tn2 = square_double_b3fd0(tan_b45fa(ang));
	(void)tn2;
	r1 = p2 * -0.7 * cos_b45a2(ang) * q1;
	u = g * t + cos_b45a2(ang) * 6.0;
	/* NOTE: the original recomputes cos() here; value identical. */
	v = (square_double_b3fd0(tan_b45fa(ang)) * cube_double_b3fdc(g)) / u
	    + 3.0 / t;
	w = cos_b45a2(ang) * 6.0 + g;
	return (v / ((square_double_b3fd0(tan_b45fa(ang)) * cube_double_b3fdc(g)) / w
	             + 3.0)) * r1;
}

/* 0x11b8d8, 119 bytes. */
double profile_diff_11b8d8(uint32_t a, uint32_t d, double x, double y)
{
	double local0 = md_rd_f64(d) / md_rd_f64(a) * 2.0;
	double p1 = square_double_b3fd0((g_center_of_gravity[0] - md_rd_f64(d + 0x40u))
	                                / md_rd_f64(a + 0x10u)) * local0;
	double p2 = ratio_formula_11b134(d, x, 6.0) * p1;

	return profile_term_11b73c(a, x, y) - p2;
}

/* 0x11b950, 91 bytes. */
double profile_diff_clamped_11b950(uint32_t a, uint32_t d, double x, double y)
{
	if (x < 0.9) {
		return profile_diff_11b8d8(a, d, x, y);
	}
	return profile_diff_11b8d8(a, d, 0.9, y);
}

/* 0x11b9ac, 61 bytes. EAX=A, EDX=D, EBX=B, ECX=C pointers; stack: pointer E, then two doubles P, Q (ret 0x14). Returns (double at B / double at A) * profile_term_11b5a8(D, B, E, C, P, Q) (EAX, EDX, EBX, ECX of the callee in that order). */
double profile_term_ratio_11b9ac(uint32_t a, uint32_t d, uint32_t b, uint32_t c, uint32_t e, double p, double q)
{
	double ratio = md_rd_f64(b) / md_rd_f64(a);
	return ratio * profile_term_11b5a8(d, b, e, c, p, q);
}

/* 0x11b9ec, 95 bytes. EAX = pointer to a reference double (divisor), EDX = object pointer. Computes t = (C3 - exp(-(obj[0x20] + C1) * C2)) * C4 * obj[8], result = t / pow(obj[0x10], K) * (obj[8] / *EAX) with K = 0x3fe55810624dd2f2; also stores the result at 0x432ac8 and returns it in ST0. */
double scaled_pow_formula_11b9ec(uint32_t ref, uint32_t obj)
{
	double t;
	double k;
	double y;
	double res;
	uint32_t kb[2] = { 0x624dd2f2u, 0x3fe55810u };

	memcpy(&k, kb, 8);
	t = -(md_rd_f64(obj + 0x20u) + 1.9) * 0.2702702702702703;
	t = guest_fn_dcb96_x(t);
	t = 0.98 - t;
	t = t * 2.0;
	y = md_rd_f64(obj + 0x10u);
	t = t * md_rd_f64(obj + 8u);
	res = (t / pow_b3fec(y, k)) * (md_rd_f64(obj + 8u) / md_rd_f64(ref));
	g_side_per_sideslip = res;
	return res;
}

/* 0x11ba4c, 45 bytes. EAX = reference pointer, EDX = object pointer; stack: two doubles (arg, unused), callee cleanup. Result = ratio_formula_11b134(obj, arg, 6.0) * c(0x195924) * obj[0] / ref[0]. */
double ratio_scaled_11ba4c(uint32_t ref, uint32_t obj, double arg, double unused)
{
	(void)unused;
	return ratio_formula_11b134(obj, arg, 6.0) * -1.0 * md_rd_f64(obj) / md_rd_f64(ref);
}

/* 0x11ba7c, 54 bytes. Sum of the scaled ratio (ref, obj, arg) and the
 * scaled power formula (ref, obj2). Second stack double is unused. */
double ratio_sum_11ba7c(uint32_t ref, uint32_t obj, uint32_t obj2, double arg, double unused)
{
	double local;
	local = ratio_scaled_11ba4c(ref, obj, arg, 6.0);
	(void)unused;
	return scaled_pow_formula_11b9ec(ref, obj2) + local;
}

/* 0x11bab4, 65 bytes. EAX = reference pointer, EDX = object pointer; stack: two doubles (a, b), callee cleanup. Result = ratio_scaled_11ba4c(ref, obj, a, b) * (obj[0x40] - c(0x433070)) / ref[8]. */
double ratio_offset_11bab4(uint32_t ref, uint32_t obj, double a, double b)
{
	double local = md_rd_f64(obj + 0x40u) - g_center_of_gravity[0];

	return ratio_scaled_11ba4c(ref, obj, a, b) * local / md_rd_f64(ref + 8u);
}

/* 0x11baf8, 135 bytes. EAX = reference A, EDX = object D, EBX = box B; stack: doubles P, Q and R, callee cleanup. */
double ratio_rotated_11baf8(uint32_t a, uint32_t d, uint32_t b, double p, double q, double r)
{
	double t = (md_rd_f64(b + 0x20u) - md_rd_f64(b)) * md_rd_f64(d + 0x10u);
	double u = md_rd_f64(b + 0x38u) - md_rd_f64(b + 0x30u);
	double w;
	double x;
	double y;
	double s;

	t = t + md_rd_f64(b) * u;
	w = t - (md_rd_f64(b + 0x18u) - md_rd_f64(b + 0x10u)) * md_rd_f64(b + 0x20u);
	x = w * (1.0 / (u - md_rd_f64(b + 0x18u) + md_rd_f64(b + 0x10u)));
	y = md_rd_f64(d + 0x40u) - g_center_of_gravity[0];
	s = sin_b45ac(r);
	s = y * s + x * cos_b45a2(r);
	return ratio_scaled_11ba4c(a, d, p, q) * s / md_rd_f64(a + 8u);
}

/* 0x11bb80, 92 bytes. EAX = A; stack: doubles X and Y, callee cleanup. */
double ratio_inverse_11bb80(uint32_t a, double x, double y)
{
	double g = md_rd_f64(a + 0x18u);
	double f1 = ratio_formula_11b134(a, x, y) / g;
	double f2 = ratio_formula_11b134(a, x, y) / g * 1.1 / f1;

	return 1.0 / (f2 * (g * 3.1415926536));
}

/* 0x11bc40, 130 bytes. EAX = A, EDX = D; stack: double X, callee cleanup. */
double falloff_scaled_11bc40(uint32_t a, uint32_t d, double x)
{
	double h = sqrt_branch_11af14(x);
	double f = falloff_11bbdc(x, 6.0);
	double m = md_rd_f64(d + 8u) * 2.0 * (1.0 / md_rd_f64(a + 8u));
	double n = 2.0 * m;
	double s = sin_b45ac(md_rd_f64(a + 0x48u));
	double q = 1.0 - n * s;
	double r = square_double_b3fd0(m * s) * 3.0 + q;

	return r * (1.0 / h * f);
}

/* 0x11be48, 183 bytes. EAX = reference A, EDX = object D, EBX = box B; stack: doubles P and Q, callee cleanup. */
double ratio_combo_11be48(uint32_t a, uint32_t d, uint32_t b, double p, double q)
{
	double t = (md_rd_f64(b + 0x20u) - md_rd_f64(b)) * md_rd_f64(d + 0x10u);
	double u = md_rd_f64(b + 0x38u) - md_rd_f64(b + 0x30u);
	double w;
	double x;
	double y;
	double ang = g_angle_of_attack;
	double z;
	double v;

	t = t + md_rd_f64(b) * u;
	w = t - (md_rd_f64(b + 0x18u) - md_rd_f64(b + 0x10u)) * md_rd_f64(b + 0x20u);
	x = w * (1.0 / (u - md_rd_f64(b + 0x18u) + md_rd_f64(b + 0x10u)));
	z = 2.0 / square_double_b3fd0(md_rd_f64(a + 8u));
	y = md_rd_f64(d + 0x40u) - g_center_of_gravity[0];
	v = y * cos_b45a2(ang) + (-sin_b45ac(ang)) * (-x);
	return ratio_scaled_11ba4c(a, d, p, q) * (square_double_b3fd0(v) * z);
}

/* 0x11bf28, 78 bytes. EAX/EDX/EBX forwarded; stack: doubles P and Q, dword V, doubles A0 and A1, callee cleanup. */
double ratio_combo_sum_11bf28(uint32_t a, uint32_t d, uint32_t b, double p, double q, uint32_t v, double a0, double a1)
{
	double first = ratio_combo_11be48(a, d, b, p, q);

	return combine_11bf00(v, a0, a1) + first;
}

/* 0x11bf78, 77 bytes. (EAX = A, EDX = D, EBX = B, ECX = C guest pointers; stack: dword S, doubles P and Q; ret 0x14) Returns profile_term(D, B, S, C, P, Q) * (B[0] / A[0]) * (B[0x40] - K) / A[8], K being the double at 0x433070. */
double profile_ratio_11bf78(uint32_t a, uint32_t d, uint32_t b, uint32_t c, uint32_t s, double p, double q)
{
	double r = md_rd_f64(b) / md_rd_f64(a);
	double t = profile_term_11b5a8(d, b, s, c, p, q);
	return (t * r * (md_rd_f64(b + 0x40u) - g_center_of_gravity[0])) / md_rd_f64(a + 8u);
}
