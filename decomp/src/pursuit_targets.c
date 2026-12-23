/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Targets and pursuit of the computer's pilots. */

#include <math.h>
#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x24074, 577 bytes. Update unit AX's accumulated threat value (double +0x150) with respect to unit DX (both signed 16-bit ids, units via 0x6a1b4). Does nothing when unit A is missing or A == B; with B missing the selector double 0x1f6fe8 is cleared. If both units belong to the same class row side (word +0x15 of the rows, B's row not 0xff) the value is reset to 0. Otherwise the selector 0x1f6fe8 is set from the angle double 0x1f7018 and the sign of the dot product of the two unit vectors (doubles +0xa1, +0xb9, +0xd1): above 2.0943951 gives 3.0 (negative dot) or 5.0; below 0.7853981634 gives 2.0 or 4.0; otherwise 1.0. Then 0x1f7050 = 2*[0x1f7058] + [0x1f6ff8] + 1 (clamped to 3.0 when negative) and the value becomes cos(angle)*0.1 / (distance*0.0005 + 1) + 0.9 * value, reset to 0 when the selector is 3.0. */
void update_threat_value(uint32_t ax, uint32_t dx)
{
	int32_t a = (int32_t)(int16_t)ax;
	int32_t b = (int32_t)(int16_t)dx;
	uint32_t ua = lookup_indexed_object(a);
	uint32_t ub = lookup_indexed_object(b);
	ef_flight_group *ra;
	ef_flight_group *rb;
	double g, c, dot, sel, v, t, x;

	if (ua == 0u)
		return;
	update_indexed_object_relation((int16_t)a);
	if ((int16_t)a == (int16_t)b)
		return;
	if (ub == 0u) {
		g_pursuit_flight_state = 0.0;
		return;
	}
	if ((EF_S16(ub + 0x28u)) != 0xff) {
		rb = EF_FLIGHT_GROUP(EF_S16(ub + 0x28u));
		ra = EF_FLIGHT_GROUP(EF_S16(ua + 0x28u));
		if ((uint16_t)rb->side == (uint16_t)ra->side) {
			EF_U32(ua + 0x150u) = 0u;
			EF_U32(ua + 0x154u) = 0u;
			return;
		}
	}
	g = g_tactical_target_angle;
	{
		double p, q, r, s, u2, w;
		memcpy(&p, ef_guest_memory_ptr(ub + 0xa1u), 8);
		memcpy(&q, ef_guest_memory_ptr(ua + 0xa1u), 8);
		memcpy(&r, ef_guest_memory_ptr(ub + 0xb9u), 8);
		memcpy(&s, ef_guest_memory_ptr(ua + 0xb9u), 8);
		memcpy(&u2, ef_guest_memory_ptr(ub + 0xd1u), 8);
		memcpy(&w, ef_guest_memory_ptr(ua + 0xd1u), 8);
		dot = p * q + r * s + u2 * w;
	}
	c = 2.0943951024;
	if (g > c) {
		sel = (dot < 0.0) ? 3.0 : 5.0;
	} else {
		c = 0.7853981634000001;
		if (g < c)
			sel = (dot < 0.0) ? 2.0 : 4.0;
		else
			sel = 1.0;
	}
	g_pursuit_flight_state = sel;
	t = g_pursuit_turn_rate;
	x = g_pursuit_relative_turn;
	t = t * 2.0 + x + 1.0;
	g_ai_turn_gain = t;
	if (0.0 > t) {
		t = 3.0;
		g_ai_turn_gain = t;
	}
	x = indexed_object_distance((int16_t)a, (int16_t)b) * 0.0005 + 1.0;
	g = g_tactical_target_angle;
	v = cos_b45a2(g) * 0.1;
	v = v / x;
	memcpy(&t, ef_guest_memory_ptr(ua + 0x150u), 8);
	v = v + t * 0.9;
	memcpy(ef_guest_memory_ptr(ua + 0x150u), &v, 8);
	sel = g_pursuit_flight_state;
	if (sel == 3.0) {
		EF_U32(ua + 0x150u) = 0u;
		EF_U32(ua + 0x154u) = 0u;
	}
}

/* 0x242b8, 243 bytes. Propagate unit A's target record to unit B (AX, DX are signed 16-bit unit ids). Nothing happens if either unit is missing or both class rows (0xca bytes at dword 0x19bb58, indexed by the high word of unit+0x26) have the same word at +0x15. If B's word +0x158 equals the high word of A's dword +0x14, A's 8 bytes at +0x150 are copied to B's +0x15a. Otherwise, unless A's byte +0x16d is 3, B is only updated when its stored double at +0x15a plus the constant at 0x181c90 is below A's double at +0x150 or B cannot be supported (0x238c0); the update copies word +0x16 to B's +0x158 and the double +0x150 to +0x15a and notifies the unit (0x6b444). */
void propagate_target_record_242b8(uint32_t ax, uint32_t dx)
{
	int32_t ua = (int32_t)(int16_t)ax;
	int32_t ub = (int32_t)(int16_t)dx;
	uint32_t a = lookup_filtered_indexed_object(ua);
	uint32_t b = lookup_filtered_indexed_object(ub);
	ef_flight_group *ra;
	ef_flight_group *rb;
	double d1, d2, c;

	if (a == 0u || b == 0u)
		return;
	rb = EF_FLIGHT_GROUP(EF_S16(b + 0x28u));
	ra = EF_FLIGHT_GROUP(EF_S16(a + 0x28u));
	if ((uint16_t)rb->side == (uint16_t)ra->side)
		return;
	if (EF_U16(b + 0x158u) == (uint32_t)(((int32_t)EF_U32(a + 0x14u) >> 16) & 0xffff)) {
		EF_U32(b + 0x15au) = EF_U32(a + 0x150u);
		EF_U32(b + 0x15eu) = EF_U32(a + 0x154u);
		return;
	}
	if (EF_U8(a + 0x16du) == 3u)
		return;
	memcpy(&d1, ef_guest_memory_ptr(b + 0x15au), 8);
	c = 0.2;
	memcpy(&d2, ef_guest_memory_ptr(a + 0x150u), 8);
	if (!(d1 + c < d2) && can_support_238c0(ub) != 0u)
		return;
	EF_U16(b + 0x158u) = EF_U16(a + 0x16u);
	memcpy(ef_guest_memory_ptr(b + 0x15au), ef_guest_memory_ptr(a + 0x150u), 8);
	notify_unit_6b444((int16_t)ub);
}

/* 0x24c40, 533 bytes. Turn to unit AX and fly at its height, but not lower
 * than 200 below the terrain clearance ahead; a missing unit only limits the
 * height. When another aircraft leads the group, take height and speed from
 * the leader, at least the minimum speed. The turn gain is 3 * [0x1f7058] +
 * g_pursuit_relative_turn + 1 (3 when negative); steer with 0x6ebe0 (2.5,
 * 1.3, 0, 0, target range). */
void steer_to_unit_24c40(uint32_t ax)
{
	int32_t id = (int32_t)(int16_t)ax;
	uint32_t u = lookup_indexed_object(id);
	uint32_t player, v;
	ef_flight_group *flight;
	double lim, h, base, c, dx, dy;

	base = g_ai_ground_ahead;
	lim = base + -200.0;
	h = g_ai_height_target;
	if (h > lim)
		g_ai_height_target = lim;
	if (u == 0u)
		return;
	guest_fn_2479c_x(g_current_unit_index, id, 0u);
	player = g_current_object;
	memcpy(&dx, ef_guest_memory_ptr(u + 0x49u), 8);
	memcpy(&c, ef_guest_memory_ptr(player + 0x49u), 8);
	dx = dx - c;
	memcpy(&dy, ef_guest_memory_ptr(u + 0x51u), 8);
	memcpy(&c, ef_guest_memory_ptr(player + 0x51u), 8);
	dy = dy - c;
	h = wrap_angle_b42f0(atan2_b4620(dy, dx));
	g_ai_heading_target = h;
	EF_U32(0x001f7088u) = EF_U32(u + 0x59u);
	EF_U32(0x001f708cu) = EF_U32(u + 0x5du);
	base = g_ai_ground_ahead;
	lim = base + -200.0;
	h = g_ai_height_target;
	if (h > lim)
		g_ai_height_target = lim;
	flight = EF_FLIGHT_GROUP(EF_S16(g_current_object + 0x28u));
	if (!EF_FLIGHT_MEMBER_IS(flight, 0, g_current_unit_index)) {
		v = lookup_filtered_indexed_object(flight->units[0]);
		if (v != 0u && (EF_U8(v + 0x24u) & 2u) == 0u && (EF_U8(v + 0x24u) & 4u) == 0u) {
			EF_U32(0x001f7088u) = EF_U32(v + 0x59u);
			EF_U32(0x001f708cu) = EF_U32(v + 0x5du);
			base = g_ai_ground_ahead;
			lim = base + -200.0;
			h = g_ai_height_target;
			if (h > lim)
				g_ai_height_target = lim;
			EF_U32(0x001f7100u) = EF_U32(v + 0x91u);
			EF_U32(0x001f7104u) = EF_U32(v + 0x95u);
			h = g_speed_demand;
			c = g_ai_minimum_speed;
			if (h < c)
				g_speed_demand = c;
		}
	}
	h = g_pursuit_turn_rate;
	c = g_pursuit_relative_turn;
	h = h * 3.0 + c + 1.0;
	g_ai_turn_gain = h;
	if (0.0 > h) {
		g_ai_turn_gain = 3.0;
	}
	guest_fn_6ebe0_x(0u, 0x40040000u, 0xcccccccdu, 0x3ff4ccccu, 0u, 0u, 0u, 0u, EF_U32(0x001f70a0u), EF_U32(0x001f70a4u));
}

/* 0x24e58, 175 bytes. Pursue object ID (nothing for an unknown object): set
 * up the pursuit geometry in mode 1 and, unless ID is 0xff, turn to the
 * bearing of the object, fly to its height but not lower than 200 below the
 * terrain clearance ahead, and set the speed demand (0x24f24). Always finish
 * with the pursuit controls 0x6d948. */
void pursue_object_24e58(uint32_t id)
{
    int32_t sid = (int16_t)id;
    ef_addr32 obj = lookup_filtered_indexed_object(sid);
    ef_addr32 cur;
    double dx, dy, bearing, v, limit, t;
    double ox, oy, cx, cy;
    if (obj == 0u)
        return;
    guest_fn_2479c_x(g_current_unit_index, sid, 1u);
    if (sid != 0xff) {
        cur = g_current_object;
        memcpy(&ox, ef_guest_memory_ptr(obj + 0x49u), sizeof ox);
        memcpy(&cx, ef_guest_memory_ptr(cur + 0x49u), sizeof cx);
        memcpy(&oy, ef_guest_memory_ptr(obj + 0x51u), sizeof oy);
        memcpy(&cy, ef_guest_memory_ptr(cur + 0x51u), sizeof cy);
        dx = ox - cx;
        dy = oy - cy;
        bearing = atan2_b4620(dy, dx);
        g_ai_heading_target = bearing;
        EF_U32(0x001f7088u) = EF_U32(obj + 0x59u);
        EF_U32(0x001f708cu) = EF_U32(obj + 0x5du);
        t = g_ai_ground_ahead;
        limit = -80.0;
        limit += t;
        v = g_ai_height_target;
        if (v > limit)
            g_ai_height_target = limit;
        guest_fn_24f24_x();
    }
    update_pursuit_controls();
}

/* 0x254e4, 268 bytes. Player/leader contact check for the record at 0x1f71bc: look up the unit of its +0x144 word and of its +0x41 word (kind byte +0x16c must be 2 and flag bits 2, 4, 8 of +0x24 clear). If the second unit's mode byte +0x16d is 3 and the record's double +0x15a is positive and +0x150 negative, send message code 0x12 (otherwise return); otherwise compare the unit's double +0x150 with the record's +0x150: not greater sends 0x13, greater sends 0x14 and also sets mode 3 on the object of word 0x1f71c6. Messages go through 0x46254 with the word 0x1f71c6 as source, the +0x41 word as target and two zero stack arguments. */
void check_contact_254e4(void)
{
    ef_addr32 p = g_current_object;
    ef_addr32 u;
    uint32_t flags;
    uint32_t code;
    double m150, m15a;
    if (lookup_filtered_indexed_object((int32_t)EF_U32(p + 0x144u) >> 16) == 0u)
        return;
    u = lookup_filtered_indexed_object((int32_t)EF_U32(g_current_object + 0x41u) >> 16);
    if (u == 0u || EF_U8(u + 0x16cu) != 2u)
        return;
    flags = EF_U8(u + 0x24u);
    if ((flags & 2u) != 0u || (flags & 4u) != 0u || (flags & 8u) != 0u)
        return;
    p = g_current_object;
    if (EF_U8(u + 0x16du) == 3u) {
        memcpy(&m15a, ef_guest_memory_ptr(p + 0x15au), sizeof m15a);
        if (0.0 >= m15a)
            return;
        memcpy(&m150, ef_guest_memory_ptr(p + 0x150u), sizeof m150);
        if (0.0 <= m150)
            return;
        code = 0x12u;
    } else {
        double um150;
        memcpy(&um150, ef_guest_memory_ptr(u + 0x150u), sizeof um150);
        memcpy(&m150, ef_guest_memory_ptr(p + 0x150u), sizeof m150);
        if (um150 <= m150) {
            code = 0x13u;
        } else {
            dispatch_unit_event_46254((uint32_t)g_current_unit_index, (int32_t)EF_U32(p + 0x41u) >> 16, 0x14u, 0u, 0u, 0u);
            guest_fn_2541c_x(g_current_unit_index, 3u);
            return;
        }
    }
    dispatch_unit_event_46254((uint32_t)g_current_unit_index, (int32_t)EF_U32(p + 0x41u) >> 16, code, 0u, 0u, 0u);
}

/* 0x255f0, 461 bytes. Break away from the target named by word +0x146: the
 * heading target is the bearing to it plus half a turn, weighted with
 * exp(-distance * 0.0025), so that a near target is turned away from and a
 * far one approached. The height comes from the unit named by word +0x43;
 * when that is missing, dead or not in air combat stage 1 or 2, the mode is
 * updated (0x2546c) instead. The speed is the type's cruise speed. */
void evade_target_255f0(void)
{
	uint32_t p = g_current_object;
	uint32_t t = lookup_filtered_indexed_object((int32_t)EF_U32(p + 0x144u) >> 16);
	uint32_t u, k;
	double dist, wgt, dx, dy, c, h, lim, base;
	uint8_t kind, sub, fl;

	if (t == 0u)
		return;
	guest_fn_2479c_x(g_current_unit_index, (int32_t)EF_U32(p + 0x144u) >> 16, 0u);
	dist = distance_2d_b415c(p + 0x49u, t + 0x49u);
	wgt = guest_fn_dcb96_x(-dist * 0.0025);
	g_pursuit_skill_weight = wgt;
	p = g_current_object;
	memcpy(&dx, ef_guest_memory_ptr(t + 0x49u), 8);
	memcpy(&c, ef_guest_memory_ptr(p + 0x49u), 8);
	dx = dx - c;
	memcpy(&dy, ef_guest_memory_ptr(t + 0x51u), 8);
	memcpy(&c, ef_guest_memory_ptr(p + 0x51u), 8);
	dy = dy - c;
	h = wrap_angle_b42f0(atan2_b4620(dy, dx) + wgt * 3.1415926536);
	g_ai_heading_target = h;
	u = lookup_filtered_indexed_object((int32_t)EF_U32(g_current_object + 0x41u) >> 16);
	if (u == 0u) {
		update_current_mode_2546c();
		return;
	}
	kind = EF_U8(u + 0x16cu);
	sub = EF_U8(u + 0x16du);
	fl = EF_U8(u + 0x24u);
	if (kind != 2u || (sub != 2u && sub != 1u) || (fl & 2u) != 0u || (fl & 4u) != 0u || (fl & 8u) != 0u) {
		update_current_mode_2546c();
		return;
	}
	EF_U32(0x001f7088u) = EF_U32(u + 0x59u);
	EF_U32(0x001f708cu) = EF_U32(u + 0x5du);
	base = g_ai_ground_ahead;
	lim = base + -200.0;
	h = g_ai_height_target;
	if (h > lim)
		g_ai_height_target = lim;
	p = g_current_object;
	k = EF_U8(p + 0xe9u);
	memcpy(ef_guest_memory_ptr(0x001f7100u), ef_guest_memory_ptr(0x00128591u + k * 0xe5u), 8);
	if (EF_U16(p + 0x146u) != EF_U16(u + 0x146u)) {
		memcpy(&c, ef_guest_memory_ptr(p + 0x15au), 8);
		if (0.0 > c)
			EF_U16(p + 0x146u) = EF_U16(u + 0x146u);
	}
	g_ai_turn_gain = 1.0;
	guest_fn_6ebe0_x(0u, 0x40040000u, 0xcccccccdu, 0x3ff4ccccu, 0u, 0u, 0u, 0u, EF_U32(0x001f70a0u), EF_U32(0x001f70a4u));
}

/* 0x2611c, 512 bytes. Like 0x24c40, but fly beside unit AX: pursuit geometry
 * mode 3, the bearing turned by a quarter, a turn gain three times as high
 * and 0x6ebe0 (5.0, 0.0, 2.5, 0.3, 0.0 x3, 1000.0). */
void steer_beside_unit_2611c(uint32_t ax)
{
	int32_t id = (int32_t)(int16_t)ax;
	uint32_t u = lookup_indexed_object(id);
	uint32_t player, v;
	ef_flight_group *flight;
	double lim, h, base, c, dx, dy;

	if (u == 0u)
		return;
	guest_fn_2479c_x(g_current_unit_index, id, 3u);
	player = g_current_object;
	memcpy(&dx, ef_guest_memory_ptr(u + 0x49u), 8);
	memcpy(&c, ef_guest_memory_ptr(player + 0x49u), 8);
	dx = dx - c;
	memcpy(&dy, ef_guest_memory_ptr(u + 0x51u), 8);
	memcpy(&c, ef_guest_memory_ptr(player + 0x51u), 8);
	dy = dy - c;
	h = wrap_angle_b42f0(atan2_b4620(dy, dx) + -1.5707963268);
	g_ai_heading_target = h;
	EF_U32(0x001f7088u) = EF_U32(u + 0x59u);
	EF_U32(0x001f708cu) = EF_U32(u + 0x5du);
	base = g_ai_ground_ahead;
	lim = base + -200.0;
	h = g_ai_height_target;
	if (h > lim)
		g_ai_height_target = lim;
	flight = EF_FLIGHT_GROUP(EF_S16(g_current_object + 0x28u));
	if (!EF_FLIGHT_MEMBER_IS(flight, 0, g_current_unit_index)) {
		v = lookup_filtered_indexed_object(flight->units[0]);
		if (v != 0u && (EF_U8(v + 0x24u) & 4u) == 0u && (EF_U8(v + 0x24u) & 8u) == 0u &&
		    ((EF_U8(v + 0x24u) & 2u) == 0u || (uint8_t)unit_is_a_players((int32_t)EF_U32(v + 0x14u) >> 16) != 0u)) {
			EF_U32(0x001f7088u) = EF_U32(v + 0x59u);
			EF_U32(0x001f708cu) = EF_U32(v + 0x5du);
			base = g_ai_ground_ahead;
			lim = base + -200.0;
			h = g_ai_height_target;
			if (h > lim)
				g_ai_height_target = lim;
			EF_U32(0x001f7100u) = EF_U32(v + 0x91u);
			EF_U32(0x001f7104u) = EF_U32(v + 0x95u);
			h = g_speed_demand;
			c = g_ai_minimum_speed;
			if (h < c)
				g_speed_demand = c;
		}
	}
	h = g_pursuit_turn_rate;
	c = g_pursuit_relative_turn;
	h = 3.0 * (h * 3.0 + c + 1.0);
	g_ai_turn_gain = h;
	if (0.0 > h) {
		g_ai_turn_gain = 3.0;
	}
	guest_fn_6ebe0_x(0u, 0x40140000u, 0u, 0x40040000u, 0x33333333u, 0x3fd33333u, 0u, 0u, 0u, 0x408f4000u);
}

/* 0x2631c, 182 bytes. Per-frame update of the selected target when FLAG (EAX) is set: run 0x73084 and 0x2479c on the two signed high words at 0x1f71c6 (A) and 0x1f71ce (B); if 0x6a1b4(B) is zero finish with 0x24f94 and 0x24f24, otherwise a value from 0x6a5f0(A, B) above the double 0x181e88 calls 0x2541c(A, 2) and returns, else the ratio of the doubles 0x1f7000 / 0x19b2c8 picks 0x2611c(B) (below the double 0x181e90) or 0x24c40(B) before 0x24f24. */
void update_target_2631c(uint32_t flag)
{
    int32_t a;
    int32_t b;
    double c1;
    double c2;
    double num;
    double den;
    if (flag == 0u)
        return;
    place_dummy_plane_73084(flag); /* FLAG is also the source record */
    a = g_current_unit_index;
    b = g_excluded_object_index;
    guest_fn_2479c_x(a, b, 0u);
    b = g_excluded_object_index;
    if (lookup_indexed_object(b) == 0u) {
        guest_fn_24f94_x();
    } else {
        a = g_current_unit_index;
        b = g_excluded_object_index;
        c1 = 6000.0;
        if (guest_fn_6a5f0_x(a, b) > c1) {
            guest_fn_2541c_x(g_current_unit_index, 2u);
            return;
        }
        num = g_target_route_range;
        den = g_target_axis_offset;
        c2 = 35.0;
        if (num / den < c2)
            steer_beside_unit_2611c(g_excluded_object_index);
        else
            steer_to_unit_24c40(g_excluded_object_index);
    }
    guest_fn_24f24_x();
}

/* 0x26670, 133 bytes. Set a target position (X = EDX, Y = EBX, Z = ECX) on the scene object INDEX (EAX, signed word, looked up with 0x8ffe8): remember it in dwords 0x19b388/0x19b38c/0x19b390 and in the object (+0x54, +0x58, +0x5c), store the offsets from the object position (X - dword +0, Z - dword +8) in 0x19b380/0x19b384 and, for objects whose byte +0x3b is clear, the heading data (dword +0x12 in 0x19b394, word +0xe in 0x19b39a and its sine/cosine table entries in 0x19b398/0x19b39c). Finally clear the part flags (0x266f8). */
void set_object_target_26670(uint32_t index, uint32_t x, uint32_t y, uint32_t z)
{
    uint32_t obj = lookup_scene_node((int32_t)(int16_t)index);
    if (obj == 0u)
        return;
    EF_U32(0x0019b388u) = x;
    EF_U32(0x0019b38cu) = y;
    EF_U32(obj + 0x58u) = y;
    EF_U32(0x0019b390u) = z;
    EF_U32(obj + 0x5cu) = z;
    EF_U32(obj + 0x54u) = x;
    g_steer_offset_x = x - EF_U32(obj);
    g_steer_offset_z = z - EF_U32(obj + 8u);
    if (EF_U8(obj + 0x3bu) == 0u) {
        uint32_t heading = EF_U16(obj + 0xeu);
        EF_U32(0x0019b394u) = EF_U32(obj + 0x12u);
        EF_U16(0x0019b39au) = (uint16_t)heading;
        EF_U16(0x0019b398u) = EF_U16(0x00141e08u + (heading >> 3) * 2u);
        EF_U16(0x0019b39cu) = EF_U16(0x00142e08u + (heading >> 3) * 2u);
    }
    clear_part_flags_266f8(obj);
}
