/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Event records placed on the campaign map. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Original 0xafbc: scatter `count` random probes around (x, y) with spread
 * w (x) and s (y); when the probed 3x3 neighbourhood of the read_buffer_byte
 * map is all ones, spawn a record through 0xbefb8. */
void scatter_probe_afbc(int16_t x, int16_t y, int16_t count, int16_t w, int16_t s)
{
	int32_t i = 0;
	int16_t px = x, py = y;
	int32_t xs, ys, cy, sum, nx;

	if (count <= 0)
		return;
	do {
		int32_t r = (int32_t)(uint16_t)step_generator_a45b3();
		int32_t rem = r % (int32_t)w;
		int32_t half = ((int32_t)w - ((int32_t)w >> 31)) >> 1;

		px = (int16_t)(px + (rem - half));
		r = (int32_t)(uint16_t)step_generator_a45b3();
		rem = r % (int32_t)s;
		half = ((int32_t)s - ((int32_t)s >> 31)) >> 1;
		py = (int16_t)(py + (rem - half));
		xs = px;
		if (xs > 0x18b)
			px = 0x18b;
		else if (xs < 5)
			px = 5;
		ys = py;
		if (ys > 0x18b)
			py = 0x18b;
		else if (ys < 5)
			py = 5;
		nx = px;
		cy = 0x190 - (int32_t)py;
		sum = 0;
		sum += read_buffer_byte((uint32_t)nx, (uint32_t)cy);
		sum += read_buffer_byte((uint32_t)nx, (uint32_t)(cy - 1));
		sum += read_buffer_byte((uint32_t)nx, (uint32_t)(cy + 1));
		sum += read_buffer_byte((uint32_t)(nx - 1), (uint32_t)cy);
		sum += read_buffer_byte((uint32_t)(nx - 1), (uint32_t)(cy - 1));
		sum += read_buffer_byte((uint32_t)(nx - 1), (uint32_t)(cy + 1));
		sum += read_buffer_byte((uint32_t)(nx + 1), (uint32_t)cy);
		sum += read_buffer_byte((uint32_t)(nx + 1), (uint32_t)(cy - 1));
		sum += read_buffer_byte((uint32_t)(nx + 1), (uint32_t)(cy + 1));
		if (sum == 9) {
			int32_t v = (int32_t)(int16_t)g_last_route_event;
			uint32_t rnd = guest_random_word();
			int32_t k = (int32_t)(uint16_t)rnd % 2 + 1;

			g_last_route_event = (uint16_t)spawn_event_record_befb8(
				0x00137960u, 0x00137964u, 0x00137988u, 0x00137980u,
				0x1du, 6u, 1u, 3u, 4u, (uint32_t)(int32_t)(int16_t)k,
				(uint32_t)nx, (uint32_t)(int32_t)py, 0u, (uint32_t)v);
		}
		i++;
	} while ((int16_t)i < count);
}

/* 0xbefb8, 1145 bytes. Spawn an event record of KIND s0 (0x1b/0x1c/0x1d; other kinds do nothing): allocate the 0x1b-byte record and its 0x7c-byte sub-record, fill both from the arguments and link the record into the list with bc570 (EAX/EDX/EBX = a/b/c). Kind 0x1c additionally builds a 0x19-byte position block whose Z span comes from the first 0xff entry of the node found by find_node_by_pair. Returns s9 + 1. */
uint32_t spawn_event_record_befb8(uint32_t a, uint32_t b, uint32_t c, uint32_t d,
	uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4,
	uint32_t s5, uint32_t s6, uint32_t s7, uint32_t s8, uint32_t s9)
{
	uint8_t kind = (uint8_t)s0;
	int16_t px = (int16_t)s6;
	int16_t py = (int16_t)s7;
	uint32_t rec;
	uint32_t sub;

	if (kind != 0x1bu && kind != 0x1cu && kind != 0x1du)
		return s9 + 1u;
	rec = guest_fn_cc6c0_x(0x1bu, 0x0018ec88u);
	EF_U8(rec + 9u) = (kind == 0x1bu) ? 0u : (kind == 0x1cu) ? 2u : 1u;
	EF_U8(rec + 0xau) = kind;
	EF_U8(rec + 0x12u) = 1u;
	EF_U8(rec + 0xbu) = (uint8_t)s2;
	EF_U16(rec + 0x10u) = (uint16_t)s9;
	EF_U8(rec + 0xcu) = 0u;
	EF_U8(rec + 0xdu) = 0u;
	EF_U16(rec + 0xeu) = (kind == 0x1bu) ? 0u : 0xffffu;
	sub = guest_fn_cc6c0_z(0x7cu, 0x0018eca0u, (uint32_t)EF_U8(rec + 0x12u));
	EF_U32(rec + 0x13u) = sub;
	fill_bytes_b3fb0(sub, 0u, 0x7cu);
	EF_U8(sub) = (uint8_t)s1;
	EF_U8(sub + 1u) = (uint8_t)s5;
	EF_U8(sub + 2u) = (uint8_t)s3;
	EF_U8(sub + 3u) = 0u;
	EF_U32(sub + 0x69u) = 0u;
	EF_U32(sub + 0x24u) = 0u;
	EF_U32(sub + 0x78u) = 0u;
	EF_U32(sub + 0x3bu) = 0u;
	EF_U32(sub + 0x51u) = 0u;
	EF_U32(sub + 0x74u) = 0u;
	if (kind == 0x1cu) {
		uint32_t x;
		uint32_t node;
		uint16_t found = 1u;

		EF_U16(sub + 0x1au) = 0u;
		EF_U16(sub + 0x1cu) = 1u;
		EF_U16(sub + 0x1eu) = 0u;
		x = guest_fn_cc6c0_z(0x19u, 0x0018ed24u, 0x19u);
		EF_U32(sub + 0x20u) = x;
		EF_U32(x) = (uint32_t)(int32_t)px;
		EF_U32(x + 4u) = (uint32_t)(int32_t)py;
		node = find_node_by_pair(px, py, c);
		if (node != 0u) {
			int16_t i = (int16_t)(EF_U16(node + 0x2au) - 1u);

			while (i >= 0 && found != 0u) {
				uint32_t entry = EF_U32(node + 0x2cu) + (uint32_t)((int32_t)i * 0x15);

				if (EF_U8(entry) == 0xffu) {
					EF_U16(x + 8u) = EF_U16(entry + 7u);
					EF_U16(x + 0xau) = EF_U16(entry + 9u);
					found = 0u;
				}
				i--;
			}
		}
		if (found != 0u) {
			EF_U16(x + 8u) = 0x64u;
			EF_U16(x + 0xau) = 0xff9cu;
		}
		EF_U16(x + 0xcu) = 0u;
		EF_U16(x + 0xeu) = 0u;
		EF_U16(x + 0x10u) = (uint16_t)g_campaign_hour;
		EF_U16(x + 0x12u) = (uint16_t)g_campaign_minute;
		EF_U16(x + 0x14u) = EF_U16(0x001379a4u);
		EF_U16(x + 0x16u) = 0u;
		EF_U8(x + 0x18u) = (uint8_t)(0xeu + ((uint16_t)node_has_negative_flag_cc468((uint8_t)s2, d) != 0u));
		EF_U32(sub + 8u) = EF_U32(x);
		EF_U32(sub + 0xcu) = EF_U32(x + 4u);
		EF_U16(sub + 0x14u) = EF_U16(x + 8u);
		EF_U16(sub + 0x16u) = EF_U16(x + 0xau);
		guest_fn_bc570_x(rec, a, b);
		return s9 + 1u;
	}
	if (kind == 0x1bu)
		init_event_record_bb324(sub + 0x55u, (uint32_t)EF_U8(sub), s4);
	build_waypoint_route_b5d8c(rec, (int16_t)px, (int16_t)py, (int16_t)s8);
	guest_fn_bc570_x(rec, a, b);
	return s9 + 1u;
}

/* 0xa9a8, 67 bytes. Smaller of (table byte + 1) and (random % 3 + 2). */
int32_t pick_count_a9a8(void)
{
    int32_t limit = (int32_t)(half_word_9c960() & 0xffffu) % 3 + 2;
    int32_t entry = (int32_t)EF_U8(0x001264e7u + (uint32_t)g_combat_skill_level * 5u) + 1;

    return entry < limit ? entry : limit;
}

/* 0xab2c, 72 bytes. Random value in [a - b, a + b], clamped to 10..0x186. */
uint32_t random_clamped_ab2c(int16_t center, int16_t spread)
{
    int32_t modulus = (int32_t)spread * 2 + 1;
    int32_t random = (int32_t)(half_word_9c960() & 0xffffu);
    int32_t value = random % modulus + (int32_t)center - (int32_t)spread;

    if ((int16_t)value > 0x18f)
        return 0x186;
    if ((int16_t)value < 0)
        return 0xa;
    return (uint32_t)value;
}
