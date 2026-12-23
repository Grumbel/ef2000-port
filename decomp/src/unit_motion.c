/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Position, velocity and attitude of the units. */

#include <math.h>
#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_double.h"
#include "ef_mem.h"

/* 0x1debc, 209 bytes. Convert the floating point state of the record R (EAX) into its integer mirror: save the dwords at +9, +0xd and +0x11 to +0x1b, +0x1f and +0x23, then store the doubles at +0x59, +0x61 and +0x51 scaled by 0x1819f8 * 0x181a00 (rounded by 0x9d72c) into +9, +0xd and +0x11, and the doubles at +0x99, +0x89 and +0x81 scaled by 0x181a08 * 0x181a10 (the first negated) as signed words into +0x15, +0x17 and +0x19. */
void mirror_record_floats_1debc(ef_addr32 r)
{
    double c1, c2, c3, c4;
    double a51, a59, a61, a81, a89, a99;
    uint32_t old9 = EF_U32(r + 9u);
    uint32_t oldd = EF_U32(r + 0xdu);
    uint32_t old11 = EF_U32(r + 0x11u);
    c1 = 256.0;
    c2 = 0.4101049868766404;
    c3 = 32768.0;
    c4 = 0.3183098861827565;
    memcpy(&a51, ef_guest_memory_ptr(r + 0x51u), sizeof a51);
    memcpy(&a59, ef_guest_memory_ptr(r + 0x59u), sizeof a59);
    memcpy(&a61, ef_guest_memory_ptr(r + 0x61u), sizeof a61);
    memcpy(&a81, ef_guest_memory_ptr(r + 0x81u), sizeof a81);
    memcpy(&a89, ef_guest_memory_ptr(r + 0x89u), sizeof a89);
    memcpy(&a99, ef_guest_memory_ptr(r + 0x99u), sizeof a99);
    EF_U32(r + 0x1bu) = old9;
    EF_U32(r + 0x1fu) = oldd;
    EF_U32(r + 0x23u) = old11;
    EF_U32(r + 9u) = (uint32_t)(int32_t)truncate_9d72c(a59 * c1 * c2);
    EF_U32(r + 0xdu) = (uint32_t)(int32_t)truncate_9d72c(a61 * c1 * c2);
    EF_U32(r + 0x11u) = (uint32_t)(int32_t)truncate_9d72c(a51 * c1 * c2);
    EF_U16(r + 0x15u) = (uint16_t)(int32_t)truncate_9d72c(-(a99 * c3 * c4));
    EF_U16(r + 0x17u) = (uint16_t)(int32_t)truncate_9d72c(a89 * c3 * c4);
    EF_U16(r + 0x19u) = (uint16_t)(int32_t)truncate_9d72c(a81 * c3 * c4);
}

/* 0x7215c, 205 bytes. For the unit record found by 0x7489c (index in AX, sign-extended), build the 3x3 rotation matrix from the angles at +0x61 (A), +0x69 (C) and +0x71 (B) and store its nine doubles at +0xa1..+0xe1. Does nothing when no record is found. */
void unit_rotation_matrix_7215c(int32_t unit)
{
	ef_addr32 p = lookup_filtered_indexed_object((int32_t)(int16_t)unit);
	double cA, sA, cB, sB, cC, sC, t;
	if (p == 0)
		return;
	cA = cos_b45a2(md_rd_f64(p + 0x61u));
	sA = sin_b45ac(md_rd_f64(p + 0x61u));
	cB = cos_b45a2(md_rd_f64(p + 0x71u));
	sB = sin_b45ac(md_rd_f64(p + 0x71u));
	cC = cos_b45a2(md_rd_f64(p + 0x69u));
	sC = sin_b45ac(md_rd_f64(p + 0x69u));
	t = cA * sC;
	*(double *)ef_guest_memory_ptr(p + 0xa1u) = cA * cC;
	*(double *)ef_guest_memory_ptr(p + 0xa9u) = t * sB - sA * cB;
	*(double *)ef_guest_memory_ptr(p + 0xb1u) = t * cB + sA * sB;
	*(double *)ef_guest_memory_ptr(p + 0xb9u) = sA * cC;
	*(double *)ef_guest_memory_ptr(p + 0xc1u) = sA * sC * sB + cA * cB;
	*(double *)ef_guest_memory_ptr(p + 0xc9u) = sA * sC * cB - cA * sB;
	*(double *)ef_guest_memory_ptr(p + 0xd1u) = -sC;
	*(double *)ef_guest_memory_ptr(p + 0xd9u) = sB * cC;
	*(double *)ef_guest_memory_ptr(p + 0xe1u) = cB * cC;
}

/* 0x72390, 277 bytes. Move unit ID (AX) one tick: dt = word 0x127d92 * double 0x186a69 (stored at 0x1f7188); the velocity (doubles +0xa1, +0xb9, +0xd1 times the double +0x91, stored at 0x1f7170, 0x1f7178, 0x1f7180) gains the second set +0xb1, +0xc9, +0xe1 times the double +0x99 when the type table byte 0x1285a1 + 0xe5 * (byte +0xe9) is set. Unless bit 0x10 of byte +0x26 is set the position doubles +0x49, +0x51, +0x59 advance by velocity * dt; the bit is then cleared and 0x73d50(ID) runs. */
void move_unit_72390(uint32_t id)
{
    ef_addr32 u = lookup_filtered_indexed_object((int16_t)id);
    double dt, k, m, s, vx, vy, vz, px, py, pz;
    uint32_t type;
    if (u == 0u)
        return;
    {
        int32_t ticks = (int32_t)g_simulation_tick_step;
        k = 0.02;
        dt = (double)ticks * k;
    }
    g_ai_frame_seconds = dt;
    type = (uint32_t)EF_U8(u + 0xe9u) * 0xe5u;
    memcpy(&m, ef_guest_memory_ptr(u + 0x91u), sizeof m);
    memcpy(&vx, ef_guest_memory_ptr(u + 0xa1u), sizeof vx);
    memcpy(&vy, ef_guest_memory_ptr(u + 0xb9u), sizeof vy);
    memcpy(&vz, ef_guest_memory_ptr(u + 0xd1u), sizeof vz);
    vx = vx * m;
    vy = vy * m;
    vz = vz * m;
    if (EF_U8(0x001285a1u + type) != 0u) {
        double ex, ey, ez;
        memcpy(&s, ef_guest_memory_ptr(u + 0x99u), sizeof s);
        memcpy(&ex, ef_guest_memory_ptr(u + 0xb1u), sizeof ex);
        memcpy(&ey, ef_guest_memory_ptr(u + 0xc9u), sizeof ey);
        memcpy(&ez, ef_guest_memory_ptr(u + 0xe1u), sizeof ez);
        vx = ex * s + vx;
        vy = ey * s + vy;
        vz = ez * s + vz;
    }
    memcpy(ef_guest_memory_ptr(0x001f7170u), &vx, sizeof vx);
    memcpy(ef_guest_memory_ptr(0x001f7178u), &vy, sizeof vy);
    memcpy(ef_guest_memory_ptr(0x001f7180u), &vz, sizeof vz);
    if ((EF_U8(u + 0x26u) & 0x10u) == 0u) {
        memcpy(&px, ef_guest_memory_ptr(u + 0x49u), sizeof px);
        memcpy(&py, ef_guest_memory_ptr(u + 0x51u), sizeof py);
        memcpy(&pz, ef_guest_memory_ptr(u + 0x59u), sizeof pz);
        px = vx * dt + px;
        py = vy * dt + py;
        pz = vz * dt + pz;
        memcpy(ef_guest_memory_ptr(u + 0x49u), &px, sizeof px);
        memcpy(ef_guest_memory_ptr(u + 0x51u), &py, sizeof py);
        memcpy(ef_guest_memory_ptr(u + 0x59u), &pz, sizeof pz);
    }
    EF_U8(u + 0x26u) = (uint8_t)(EF_U8(u + 0x26u) & 0xefu);
    store_fixed_point_state_73d50((int16_t)id);
}

/* 0x724a8, 305 bytes. Advance the position of unit object OBJ (EDX; NULL or byte 0x122c5c set: nothing) by its velocity for the time since the last call: the signed difference of word 0x1357d6 and the object's word +0x234 (stored back; negative counts as 0, capped at 150) is added to the accumulated word +0x236 (capped: at 150 the update stops there), and unless flag 8 of byte +0x24 is set the doubles +0x49, +0x51, +0x59 are advanced by the unit vector (+0xa1, +0xb9, +0xd1) times the speed (dword +0x12 * 7.857254924047374e-06) times the step (ticks * 0.02, times 5.0 when byte 0x1f9012 is set); a positive height +0x59 is clamped to 0.0. Then the object INDEX (EAX, signed word) is refreshed with 0x73d50. */
void advance_object_position_724a8(uint32_t index, uint32_t obj)
{
	uint32_t dt;
	int32_t diff, total;
	double a, b, v, p;

	if (obj == 0u || g_local_paused != 0u)
		return;
	diff = (int32_t)(int16_t)(g_comms_initial_clock_dx - EF_U16(obj + 0x234u));
	EF_U16(obj + 0x234u) = g_comms_initial_clock_dx;
	dt = (uint32_t)(uint16_t)diff;
	if ((dt & 0x8000u) != 0u)
		dt = 0u;
	if ((int32_t)dt > 0x96)
		dt = 0x96u;
	total = (int32_t)dt + (int32_t)EF_U16(obj + 0x236u);
	if (total >= 0x96) {
		EF_U16(obj + 0x236u) = 0x96u;
		return;
	}
	EF_U16(obj + 0x236u) = (uint16_t)total;
	if ((EF_U8(obj + 0x24u) & 8u) != 0u)
		return;
	a = (double)(int32_t)dt * 0.02;
	b = (double)(int32_t)EF_U32(obj + 0x12u) * 7.857254924047374e-06;
	if (g_time_skip_running != 0u)
		a = a * 5.0;
	memcpy(&v, ef_guest_memory_ptr(obj + 0xa1u), 8);
	memcpy(&p, ef_guest_memory_ptr(obj + 0x49u), 8);
	p = v * b * a + p;
	memcpy(ef_guest_memory_ptr(obj + 0x49u), &p, 8);
	memcpy(&v, ef_guest_memory_ptr(obj + 0xb9u), 8);
	memcpy(&p, ef_guest_memory_ptr(obj + 0x51u), 8);
	p = v * b * a + p;
	memcpy(ef_guest_memory_ptr(obj + 0x51u), &p, 8);
	memcpy(&v, ef_guest_memory_ptr(obj + 0xd1u), 8);
	memcpy(&p, ef_guest_memory_ptr(obj + 0x59u), 8);
	p = b * v * a + p;
	memcpy(ef_guest_memory_ptr(obj + 0x59u), &p, 8);
	if (!(0.0 >= p)) {
		EF_U32(obj + 0x59u) = 0u;
		EF_U32(obj + 0x5du) = 0u;
	}
	store_fixed_point_state_73d50((int32_t)(int16_t)index);
}

/* 0x72f68, 283 bytes. Predict the position of unit UNIT (AX, sign extended) after time DT (stack double): when the turn rate +0x79 exceeds 0.01745 the point moves on an arc (X = q*sin(w*dt), Z = q*(cos(w*dt) - 1) with q = speed(+0x91)/rate), otherwise on a straight line X = speed*dt. The local offset (X, 0, Z) is rotated by the matrix at +0xa1.. and added to the position at +0x49; the three result doubles go to OUT (ret 0xc). */
void predict_unit_position_72f68(int32_t unit, double dt, ef_addr32 out)
{
	ef_addr32 u = lookup_filtered_indexed_object((int32_t)(int16_t)unit);
	double v79, v91, ang, q, x, y, z, r[3];

	if (u == 0u)
		return;
	memcpy(&v79, ef_guest_memory_ptr(u + 0x79u), 8);
	memcpy(&v91, ef_guest_memory_ptr(u + 0x91u), 8);
	ang = v79 * dt;
	if (abs_double_b427c(v79) > 0.01745329252) {
		q = v91 / v79;
		x = q * sin_b45ac(ang);
		y = 0.0;
		z = q * (cos_b45a2(ang) + -1.0);
	} else {
		x = v91 * dt;
		y = 0.0;
		z = 0.0;
	}
	{
		static const uint32_t col[3] = { 0xa1u, 0xb9u, 0xd1u };
		static const uint32_t pos[3] = { 0x49u, 0x51u, 0x59u };
		int i;
		for (i = 0; i < 3; i++) {
			double m0, m1, m2, p;
			memcpy(&m0, ef_guest_memory_ptr(u + col[i]), 8);
			memcpy(&m1, ef_guest_memory_ptr(u + col[i] + 8u), 8);
			memcpy(&m2, ef_guest_memory_ptr(u + col[i] + 16u), 8);
			memcpy(&p, ef_guest_memory_ptr(u + pos[i]), 8);
			r[i] = m0 * x + p + m1 * y + m2 * z;
		}
	}
	memcpy(ef_guest_memory_ptr(out), r, sizeof r);
}

static double rd_f64_73d50(ef_addr32 base, uint32_t off)
{
	double d;
	memcpy(&d, ef_guest_memory_ptr(base + off), 8);
	return d;
}

static uint32_t magic_low_73d50(double v)
{
	double t = v + 4503603922337792.0;
	uint64_t bits;
	memcpy(&bits, &t, 8);
	return (uint32_t)bits;
}

/* 0x73d50, 397 bytes. Convert the unit (AX, sign extended) record's floating point velocity/orientation fields to fixed point words using the add-2^52 rounding trick; the low dwords land at +0x12 (dword), +0x0c, +0x0e, +0x10 (words), +0x00, +0x04, +0x08 (dwords). When the byte at +0xe9 is zero the positions include the +0xa1/+0xb1/+0xb9/+0xc9/+0xd1/+0xe1 offsets scaled by 3.4834 and -1.0683. */
void store_fixed_point_state_73d50(int32_t unit)
{
	ef_addr32 u;
	double t20, t28, t18, t10, t08, t30, t00;
	const double c1 = 0.3183098861827565, c2 = 0.4101049868766404;
	const double k1 = 3.483428571428572, k2 = -1.068251428571429;

	u = lookup_filtered_indexed_object((int32_t)(int16_t)unit);
	if (u == 0u)
		return;
	t20 = rd_f64_73d50(u, 0x91u) * 65536.0 * 1.942;
	t28 = -rd_f64_73d50(u, 0x69u) * c1 * 32767.0;
	t18 = rd_f64_73d50(u, 0x61u) * c1 * 32767.0;
	t10 = -rd_f64_73d50(u, 0x71u) * c1 * 32767.0;
	if (EF_U8(u + 0xe9u) == 0u) {
		double x = rd_f64_73d50(u, 0x49u) + rd_f64_73d50(u, 0xa1u) * k1 + rd_f64_73d50(u, 0xb1u) * k2;
		double y = rd_f64_73d50(u, 0x51u) + rd_f64_73d50(u, 0xb9u) * k1 + rd_f64_73d50(u, 0xc9u) * k2;
		double z = rd_f64_73d50(u, 0x59u) + rd_f64_73d50(u, 0xd1u) * k1 + rd_f64_73d50(u, 0xe1u) * k2;
		t08 = x * c2 * 256.0;
		t30 = y * c2 * 256.0;
		t00 = z * c2 * 256.0;
	} else {
		t08 = rd_f64_73d50(u, 0x49u) * c2 * 256.0;
		t30 = rd_f64_73d50(u, 0x51u) * c2 * 256.0;
		t00 = rd_f64_73d50(u, 0x59u) * c2 * 256.0;
	}
	EF_U32(u + 0x12u) = magic_low_73d50(t20);
	EF_U16(u + 0x0cu) = (uint16_t)magic_low_73d50(t28);
	EF_U16(u + 0x0eu) = (uint16_t)magic_low_73d50(t18);
	EF_U16(u + 0x10u) = (uint16_t)magic_low_73d50(t10);
	EF_U32(u) = magic_low_73d50(t30);
	EF_U32(u + 4u) = magic_low_73d50(t00);
	EF_U32(u + 8u) = magic_low_73d50(t08);
}

/* 0x74228, 393 bytes. Transform the origin of record EAX by an attitude from the scene table. The attitude is five words found through the scene group named 0x186ba4 (or 0x186bb8 when dword +0x12 is nonzero) and the word key at +0x20 (0 or 0xffff means none); a missing entry falls back to the words at 0x12853c. With dword +0x12 equal to zero every word is halved. The words build a rotation matrix (0xd0b68 clears the 36-byte record, 0xd0ebc and 0xd0dbc apply words 4 and 3), the first three words form a vector that the 3x3 matrix maps, and each result is divided by 0x6900 and added to record dwords +0, +4 and +8; the sums go to 0x21443c, 0x214440 and 0x214444. */
void transform_by_attitude_74228(ef_addr32 rec)
{
	uint32_t mat_u[12];
	uint8_t *mat = (uint8_t *)mat_u;
	int16_t w[5];
	int32_t m[9];
	int32_t w0, w1, w2;
	uint32_t grp, ent;
	uint16_t key;
	int i;

	grp = guest_fn_a1a40_key(EF_U32(rec + 0x12u) == 0u ? 0x00186ba4u : 0x00186bb8u);
	ent = 0u;
	if (grp != 0u) {
		key = EF_U16(rec + 0x20u);
		if (key != 0u && key != 0xffffu)
			ent = find_scene_named_entry((int16_t)((int32_t)EF_U32(rec + 0x1eu) >> 16), grp);
	}
	if (ent == 0u)
		ent = 0x0012853cu;
	for (i = 0; i < 5; i++)
		w[i] = (int16_t)EF_U16(ent + (uint32_t)i * 2u);
	if (EF_U32(rec + 0x12u) == 0u) {
		for (i = 0; i < 5; i++)
			w[i] = (int16_t)(w[i] >> 1);
	}
	initialize_scene_angle_record(ef_guest_address(mat));
	update_scene_angle_first(ef_guest_address(mat), (uint16_t)w[4]);
	update_scene_angle_second(ef_guest_address(mat), (uint16_t)w[3]);
	memcpy(m, mat, sizeof m);
	w0 = w[0];
	w1 = w[1];
	w2 = w[2];
	EF_U32(0x0021443cu) = (uint32_t)((m[0] * w0 + m[1] * w1 + m[2] * w2) / 0x6900 + (int32_t)EF_U32(rec));
	g_flyby_camera_y = (int32_t)((m[3] * w0 + m[4] * w1 + m[5] * w2) / 0x6900 + (int32_t)EF_U32(rec + 4u));
	g_flyby_camera_z = (int32_t)((m[6] * w0 + m[7] * w1 + m[8] * w2) / 0x6900 + (int32_t)EF_U32(rec + 8u));
}

/* 0x74d98, 320 bytes. Apply an impulse to unit AX (signed 16-bit id) from the force vector pair A (EDX) and B (EBX) (pointers to three doubles each; nothing when the unit is missing, either pointer is NULL or the double 0x1a5b30 is not positive). Both vectors are converted for the unit (0x6a538), their cross product (0xb43f4) O is taken and the unit's doubles +0x81, +0x79, +0x89 are increased by O0 * 0.05 / m, O1 * 0.05 / m and O2 * 0.003 / m (m = double 0x128569 + 0xe5 * byte unit+0xe9). For the player's aircraft g_player_external_moment also gets O0 * 10.0 / [0x1a5b30], O1 / [0x1a5b30] and O2 / [0x1a5b30] added. */
void apply_impulse_74d98(uint32_t ax, ef_addr32 va, ef_addr32 vb)
{
	int32_t id = (int32_t)(int16_t)ax;
	uint32_t unit = lookup_filtered_indexed_object(id);
	double t0[3], t1[3], o[3], g, m, c1, v, w, inv;

	if (unit == 0u)
		return;
	g = g_frame_seconds;
	if (0.0 >= g)
		return;
	if (va == 0u || vb == 0u)
		return;
	guest_fn_6a538_x(va, ef_guest_address(t1), id);
	guest_fn_6a538_x(vb, ef_guest_address(t0), id);
	cross_product_doubles(ef_guest_address(o), ef_guest_address(t1), ef_guest_address(t0));
	memcpy(&m, ef_guest_memory_ptr(0x00128569u + (uint32_t)EF_U8(unit + 0xe9u) * 0xe5u), 8);
	c1 = 0.05;
	v = o[0] * c1 / m;
	memcpy(&w, ef_guest_memory_ptr(unit + 0x81u), 8);
	w = v + w;
	memcpy(ef_guest_memory_ptr(unit + 0x81u), &w, 8);
	v = c1 * o[1] / m;
	memcpy(&w, ef_guest_memory_ptr(unit + 0x79u), 8);
	w = v + w;
	memcpy(ef_guest_memory_ptr(unit + 0x79u), &w, 8);
	v = o[2] * 0.003 / m;
	memcpy(&w, ef_guest_memory_ptr(unit + 0x89u), 8);
	w = v + w;
	memcpy(ef_guest_memory_ptr(unit + 0x89u), &w, 8);
	if ((uint16_t)ax == (uint16_t)g_watched_unit) {
		inv = 1.0 / g;
		v = o[0] * 10.0 * inv;
		g_player_external_moment[0] = v + g_player_external_moment[0];
		v = o[1] * inv;
		g_player_external_moment[1] = v + g_player_external_moment[1];
		v = inv * o[2];
		g_player_external_moment[2] = v + g_player_external_moment[2];
	}
}

/* 0x75344, 327 bytes. AX = unit index. Looks up the unit object and sets its integer vector fields at +0x1e8, +0x1ec and +0x1f0 (and zeroes +0x1f4, +0x1f8, +0x1fc) from a per-type offset record, scaled by constants. */
void update_unit_vector_75344(int16_t unit)
{
	ef_addr32 obj = lookup_filtered_indexed_object((int32_t)unit);
	double d0 = 0.0, d8 = 0.0, d10 = 0.0;
	double k1, k2;

	if (obj == 0) return;
	{
		ef_addr32 rec = EF_FLIGHT_GROUP(EF_S16(obj + 0x28))->target_points;
		if (rec != 0) {
			ef_addr32 rec2;
			uint32_t el;
			d0 = word_to_scaled_b4230((int32_t)EF_S16(rec));
			d8 = word_to_scaled_b4230(EF_S32(rec) >> 16);
			d10 = 0.0;
			rec2 = EF_FLIGHT_GROUP(EF_S16(obj + 0x28))->target_points;
			el = (uint32_t)EF_U8(obj + 0x2a) * 3u;
			d0 = (double)EF_S16(rec2 + 0x18u + el * 2u) * 2.4384 + d0;
			d8 = (double)EF_S16(rec2 + 0x1au + el * 2u) * 2.4384 + d8;
		}
	}
	k1 = 0.4101049868766404;
	k2 = 256.0;
	EF_S32(obj + 0x1e8) = (int32_t)truncate_9d72c(d8 * k1 * k2);
	EF_U32(obj + 0x1f4) = 0;
	EF_S32(obj + 0x1ec) = (int32_t)truncate_9d72c(d10 * k1 * k2);
	EF_U32(obj + 0x1f8) = 0;
	EF_U32(obj + 0x1fc) = 0;
	EF_S32(obj + 0x1f0) = (int32_t)truncate_9d72c(k2 * (k1 * d0));
}

/* 0x70698, 67 bytes. Clear the motion accumulators and set the default scale limits. */
void hold_on_ground_70698(void)
{
    EF_U32(0x001f7100u) = 0;
    EF_U32(0x001f7104u) = 0;
    EF_U32(0x001f70b0u) = 0;
    EF_U32(0x001f70b4u) = 0;
    guest_fn_6e8d8_w(0, 0, 0, 0, 2.5);
    EF_U32(0x001f7110u) = 0;
    EF_U32(0x001f7114u) = 0;
    guest_fn_6eaf4_w(0, 0, 0, 0, 1.3);
}

/* 0x752d0, 113 bytes. Copy the waypoint selected by the unit's index into the unit. */
void load_waypoint_752d0(int16_t unit_id)
{
    ef_addr32 unit = lookup_filtered_indexed_object(unit_id);
    ef_addr32 list;
    ef_addr32 node;
    uint32_t position = 0;
    uint32_t index;

    if (unit == 0)
        return;
    list = EF_FLIGHT_GROUP(EF_S16(unit + 0x28u))->attack_route;
    if (list == 0)
        return;
    node = EF_U32(list);
    if (node != 0) {
        index = EF_U8(unit + 0x2au);
        while ((int32_t)position < (int32_t)index) {
            node = EF_U32(node + 4u);
            position++;
            if (node == 0)
                break;
        }
    }
    if (node == 0)
        return;
    EF_U32(unit + 0x1e4u) = EF_U32(node);
    EF_U32(unit + 0x201u) = EF_U32(node + 8u);
    EF_U32(unit + 0x205u) = EF_U32(node + 0xcu);
}

/* 0x8cc40, 171 bytes. Set a unit's base speed from its type and add 2 when the trigger fires. */
void set_unit_speed_8cc40(int16_t unit_id)
{
    ef_addr32 unit = lookup_filtered_indexed_object((int32_t)unit_id);
    uint8_t speed;

    if (unit == 0)
        return;
    speed = EF_U8(0x00128647u + (uint32_t)EF_U8(unit + 0xe9u) * 0xe5u);
    EF_U8(unit + 0x140u) = speed;
    if (EF_U8(unit + 0x2au) == 0)
        EF_FLIGHT_GROUP(EF_S16(unit + 0x28u))->ecm_power = speed;
    if (((uint32_t)query_indexed_object_feature((int32_t)unit_id, 0x23u) & 0xffu) != 0xffu) {
        EF_U8(unit + 0x140u) = (uint8_t)(EF_U8(unit + 0x140u) + 2u);
        if (EF_U8(unit + 0x2au) == 0)
            EF_FLIGHT_GROUP(EF_S16(unit + 0x28u))->ecm_power =
                (uint8_t)(EF_FLIGHT_GROUP(EF_S16(unit + 0x28u))->ecm_power + 2u);
    }
}
