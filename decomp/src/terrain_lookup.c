/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Height, slope and cells of the terrain. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x28aa8, 214 bytes. Set up the line-of-sight query between the fixed point positions A and B (both 24.8) for an object of KIND: the clearance depends on the kind (0x3c for 5 and 0x12, 0x1e for 4 and 0x13, else 5). When both positions exist the endpoints (B raised by the clearance, A raised by 2) are stored at 0x420904..0x42093a and 0x7b7d8 decides; otherwise the result is 1. Returns the result byte. */
uint8_t setup_line_query_28aa8(ef_addr32 a, ef_addr32 b, uint32_t kind)
{
    uint8_t result = 1u;
    uint8_t k = (uint8_t)kind;
    int32_t clearance;
    int32_t xa, ya, za, xb, yb, zb;
    if (k == 5u || k == 0x12u)
        clearance = 0x3c;
    else if (k == 4u || k == 0x13u)
        clearance = 0x1e;
    else
        clearance = 5;
    if (a == 0u || b == 0u)
        return result;
    xb = (int32_t)EF_U32(b) >> 8;
    yb = (int32_t)EF_U32(b + 4u) >> 8;
    zb = (int32_t)EF_U32(b + 8u) >> 8;
    g_projectile_new_x = (uint32_t)xb;
    g_projectile_new_z = (uint32_t)zb;
    xa = (int32_t)EF_U32(a) >> 8;
    yb += (int16_t)clearance;
    g_projectile_old_x = (uint32_t)xa;
    ya = (int32_t)EF_U32(a + 4u) >> 8;
    za = (int32_t)EF_U32(a + 8u) >> 8;
    g_projectile_new_y = (uint32_t)yb;
    g_projectile_segment[1] = (uint16_t)yb;
    g_projectile_old_z = (uint32_t)za;
    g_projectile_segment[0] = (uint16_t)xb;
    ya += 2;
    g_projectile_segment[2] = (uint16_t)zb;
    g_projectile_old_y = (uint32_t)ya;
    g_projectile_segment[3] = (uint16_t)xa;
    g_projectile_segment[4] = (uint16_t)ya;
    g_projectile_segment[5] = (uint16_t)za;
    result = (uint8_t)draw_marker_line_7b7d8();
    return result;
}

/* 0x7a844, 375 bytes. Populate the 400 x 400 scenery map: for every cell whose id (hi byte plane 0x1f8eb4, lo byte plane 0x1f8eb8) is not 0xff, look the id up in the 6 byte variant table (0x1f8ea4: count word >> 16 at +2, base word >> 16 at +0, flag bits 14.. of +6), pick a random variant (the 16 bit generator 0xa45b3 modulo the count; 0x7a428 selects the active buffer first), and replace the id by the one 0x9de08 produces for that variant (17 byte entries from 0x1f8e9c); cells without a source get 0xffff. An id past the table count (0x1a2e74) is reported through the error hook (0x187bec). Runs inside the state file bracket 0xa1bf4(0x1f8db0, 2) / 0xa1cb4 when byte 0x12afbc is 1 and dword 0x1f8ea0 is 0, reseeds the generator (0xa45a8) and reports progress per column (0x985b0 / 0x985f4). Returns 0. */
uint32_t build_scenery_map_7a844(void)
{
    int32_t col;
    nop_9dddc();
    if (EF_U8(0x0012afbcu) == 1u && g_scenery_stream_slot == 0u)
        open_state_file_a1bf4(0x001f8db0u, 2u);
    reseed_generator_a45a8();
    start_transfer_985b0(2u, 0x0013292cu, 0u, 0x18fu);
    for (col = 0; col < 0x190; col++) {
        uint32_t off;
        update_progress_985f4(2u, col);
        for (off = 0u; off != 0x27100u; off += 0x190u) {
            uint16_t result;
            uint32_t hi = EF_U8(g_active_plane_high + off + (uint32_t)col);
            if (hi != 0xffu) {
                uint32_t lo = EF_U8(g_active_plane_low + off + (uint32_t)col);
                int32_t id = (int32_t)((hi << 8) | lo);
                int32_t count = g_scenery_name_count;
                ef_addr32 ent;
                int32_t n, rem, base;
                uint32_t r;
                if (id >= count)
                    guest_callptr3_x(g_gui_error_hook, 0x00187becu, (uint32_t)id, (uint32_t)count);
                ent = g_active_plane_aux + (uint32_t)id * 6u;
                n = (int32_t)EF_U32(ent + 2u) >> 16;
                r = step_generator_a45b3() & 0xffffu;
                rem = (int32_t)r % n;
                (void)copy_active_buffer_pointer();
                base = (int32_t)EF_U32(ent) >> 16;
                result = (uint16_t)load_page_9de08(g_buffer_pointer_copy + (uint32_t)((rem + base) * 0x11),
                                                  (uint32_t)((EF_U16(ent + 6u) >> 14) & 0xffu));
            } else {
                result = 0xffffu;
            }
            EF_U8(g_active_plane_low + off + (uint32_t)col) = (uint8_t)result;
            EF_U8(g_active_plane_high + off + (uint32_t)col) = (uint8_t)(result >> 8);
        }
    }
    if (EF_U8(0x0012afbcu) == 1u && g_scenery_stream_slot == 0u)
        close_log_handle_a1cb4();
    nop_9dddc();
    return 0u;
}

/* 0x7ae88, 213 bytes. Look up the cell of the plane map for the position (X, Z) (both in units of 2048; wrapped to 400 with the original off-by-one correction for negative remainders): combine the bytes of the two planes (0x1f8eb4, 0x1f8eb8) into a word, remember it at 0x1f8ec2 and, unless it is 0xffff, run 0xd0470 for it with the cell centre coordinates. Returns 0 for an empty cell. */
uint32_t lookup_plane_cell_7ae88(uint32_t mode, int32_t x, uint32_t y, int32_t z)
{
    int32_t gx = x >> 11;
    int32_t gz = 0x18f - (z >> 11);
    int32_t col = gx % 0x190;
    int32_t row = gz % 0x190;
    uint32_t off;
    uint32_t v;
    select_plane_source((int32_t)mode);
    if (col < 0)
        col += 0x18f;
    if (row < 0)
        row += 0x18f;
    off = (uint32_t)(col * 400);
    v = ((uint32_t)EF_U8(g_active_plane_high + off + (uint32_t)row) << 8) | EF_U8(g_active_plane_low + off + (uint32_t)row);
    EF_U16(0x001f8ec2u) = 0u;
    if ((uint16_t)v == 0xffffu)
        return 0u;
    EF_U16(0x001f8ec2u) = (uint16_t)v;
    return segment_hits_object_d0470((int16_t)v, (int32_t)((uint32_t)(gx * 2 + 1) << 10), (int32_t)y, (int32_t)((uint32_t)((0x18f - gz) * 2 + 1) << 10));
}

/* 0x7af60, 221 bytes. Like 0x7ae88 for the query in progress: returns 1 while the endpoint word 0x420908 is non-negative, otherwise looks up the plane map cell for (X, Z) and, unless it is empty (0xffff), runs 0xd0278 for it with the cell centre coordinates. */
uint32_t lookup_plane_cell_7af60(uint32_t mode, int32_t x, uint32_t y, int32_t z)
{
    int32_t gx;
    int32_t gz;
    int32_t col;
    int32_t row;
    uint32_t off;
    uint32_t v;
    if (g_projectile_old_y >= 0)
        return 1u;
    select_plane_source((int32_t)mode);
    gx = x >> 11;
    gz = 0x18f - (z >> 11);
    col = gx % 0x190;
    row = gz % 0x190;
    if (col < 0)
        col += 0x18f;
    if (row < 0)
        row += 0x18f;
    off = (uint32_t)(col * 400);
    v = ((uint32_t)EF_U8(g_active_plane_high + off + (uint32_t)row) << 8) | EF_U8(g_active_plane_low + off + (uint32_t)row);
    if ((uint16_t)v == 0xffffu)
        return 0u;
    return hit_tile_shape_d0278((int16_t)v, (int32_t)((uint32_t)(gx * 2 + 1) << 10), (int32_t)y, (int32_t)((uint32_t)((0x18f - gz) * 2 + 1) << 10));
}

/* 0x7b08c, 221 bytes. Scale two 3-double vectors (A = EAX, B = EDX; components used in the order +8, +0x10, +0) by the double at 0x187c60, truncate each to an integer and store them as the dwords 0x420910/0x420904/0x420918 and 0x420914/0x420908/0x42091c (the +0x10 and second-vector +0x10 values minus 10) and as the words 0x420930..0x42093a, then call 0x7b7d8 and return its result. */
uint32_t store_scaled_vectors_7b08c(uint32_t a, uint32_t b)
{
    double s = 0.4101049868766404;
    int32_t i0 = (int32_t)truncate_9d72c(*(double *)ef_guest_memory_ptr(a + 8u) * s);
    int32_t i1 = (int32_t)truncate_9d72c(*(double *)ef_guest_memory_ptr(a + 0x10u) * s);
    int32_t i2 = (int32_t)truncate_9d72c(*(double *)ef_guest_memory_ptr(a) * s);
    int32_t i3 = (int32_t)truncate_9d72c(*(double *)ef_guest_memory_ptr(b + 8u) * s);
    int32_t i4 = (int32_t)truncate_9d72c(*(double *)ef_guest_memory_ptr(b + 0x10u) * s);
    int32_t i5 = (int32_t)truncate_9d72c(*(double *)ef_guest_memory_ptr(b) * s);
    g_projectile_new_x = (uint32_t)i0;
    g_projectile_new_y = (uint32_t)(i1 - 10);
    g_projectile_new_z = (uint32_t)i2;
    g_projectile_old_x = (uint32_t)i3;
    g_projectile_old_y = (uint32_t)(i4 - 10);
    g_projectile_old_z = (uint32_t)i5;
    g_projectile_segment[0] = (uint16_t)i0;
    g_projectile_segment[1] = (uint16_t)(i1 - 10);
    g_projectile_segment[2] = (uint16_t)i2;
    g_projectile_segment[3] = (uint16_t)i3;
    g_projectile_segment[4] = (uint16_t)(i4 - 10);
    g_projectile_segment[5] = (uint16_t)i5;
    return draw_marker_line_7b7d8();
}

/* 0x7b16c, 196 bytes. Look up the map cell under the point (X = EDX, Y = EBX, 11-bit cell size) for plane MODE (EAX, 0x7aac0): the cell column is X >> 11 and the row 0x18f - (Y >> 11), both wrapped into 0..0x18f (a negative remainder gets 0x18f added, as the original does). The tile id is built from the two plane bytes (hi from 0x1f8eb4, lo from 0x1f8eb8, 400 bytes per row); 0xffff gives 0, otherwise the result is the 0xcfa9c distance of the point to the cell centre. */
uint32_t cell_distance_at_7b16c(uint32_t mode, int32_t x, int32_t y)
{
    int32_t cx = x >> 11;
    int32_t ry = 0x18f - (y >> 11);
    int32_t col = cx % 0x190;
    int32_t row = ry % 0x190;
    uint32_t id;
    select_plane_source((int32_t)mode);
    if (col < 0)
        col += 0x18f;
    if (row < 0)
        row += 0x18f;
    {
        uint32_t off = (uint32_t)col * 400u + (uint32_t)row;
        id = ((uint32_t)EF_U8(g_active_plane_high + off) << 8) | EF_U8(g_active_plane_low + off);
    }
    if ((uint16_t)id == 0xffffu)
        return 0u;
    return page_point_distance_cfa9c((uint32_t)(int32_t)(int16_t)id,
                                      (uint32_t)((cx * 2 + 1) << 10),
                                      (uint32_t)(((y >> 11) * 2 + 1) << 10),
                                      (uint32_t)x, (uint32_t)y);
}

/* 0x7bb00, 251 bytes. Look up the terrain record under a world position and publish its slope and heading in a global triple. */
ef_addr32 terrain_slope_at_7bb00(ef_addr32 pos)
{
	int32_t x = EF_S32(pos);
	int32_t z = EF_S32(pos + 8u);
	int32_t row = 0x18f - (z >> 11);
	ef_addr32 rec = 0u;
	uint32_t m;

	select_plane_source(0);
	m = map_value_7ae0c(x, z);
	if ((uint16_t)m != 0xffffu) {
		rec = collision_surface_cfc68((int16_t)m, (x >> 11) * 2 + 1 << 10, (0x18f - row) * 2 + 1 << 10, x, z);
	}
	if (rec != 0u) {
		double v = (double)(int16_t)EF_U16(rec + 2u) * 3.0517578125e-05;
		double ang;
		int32_t a;
		if (!(1.0 >= v))
			v = 1.0;
		if (!(v >= -1.0))
			v = -1.0;
		ang = asin_deb1a(v) * 32768.0 * 0.3183098861827565 + -16384.0;
		a = (int32_t)truncate_9d72c(ang);
		EF_U16(0x001f8ebcu) = (uint16_t)a;
		EF_U16(0x001f8ebeu) = (uint16_t)angle_of_b3b1c((int16_t)EF_U16(rec), (int16_t)EF_U16(rec + 4u));
		EF_U16(0x001f8ec0u) = 0u;
		rec = 0x001f8ebcu;
	}
	return rec;
}

/* 0x85bc8, 168 bytes. Classify the map cell at POS (two 16-bit coordinates): look up the cell byte in the grid at 0x134d8a (rows of 40, 10 units per cell). When the mode byte at 0x125846 is 3 and 0x1a666b is clear, returns 0 if the cell is flagged negative, 1 if flagged positive, otherwise 2 (group lists at 0x137980). Otherwise maps the cell byte through a jump table: 0 and 5 give 1, 1 gives 0, 2..4 give 2, above 5 gives 4. */
uint8_t classify_cell_85bc8(ef_addr32 pos)
{
    int32_t row = (400 - (int16_t)EF_U16(pos)) / 10;
    int32_t col = (int16_t)EF_U16(pos + 2u) / 10;
    uint8_t cell = EF_U8(0x00134d8au + (uint32_t)(row * 40 + col));
    if (g_frontend_connection_mode == 3u && g_local_player == 0u) {
        if ((uint16_t)group_flag_negative_cc1ac(0u, cell, 0x00137980u) != 0u)
            return 0u;
        if ((uint16_t)group_flag_positive_cc22c(0u, cell, 0x00137980u) != 0u)
            return 1u;
        return 2u;
    }
    switch (cell) {
    case 0:
    case 5:
        return 1u;
    case 1:
        return 0u;
    case 2:
    case 3:
    case 4:
        return 2u;
    default:
        return 4u;
    }
}

#define W_D7CB8(a) EF_U16(0x00420e00u + (a))

/* 0xd7cb8, 474 bytes. Run a fixed XOR-mixing pass over the word block at 0x420e80 (words at +2..+0x10), load the extra words at 0x420e92..0x420ea0 from 0x15baf2..0x15bb00, call 0xc4a50 on the block, mix the first eight words a second (different) way and finish with 0xd7bf0. All work is on 16-bit values. */
void mix_word_block_d7cb8(void)
{
	uint16_t ax, bx, cx, dx, si, di;

	ax = W_D7CB8(0x8e); dx = W_D7CB8(0x82); si = W_D7CB8(0x86);
	bx = ax; dx ^= ax; ax = W_D7CB8(0x8a); W_D7CB8(0x82) = dx;
	bx ^= dx; cx = dx; W_D7CB8(0x8e) = bx; di = ax; cx ^= bx; si ^= ax;
	ax = W_D7CB8(0x90); bx = W_D7CB8(0x84); W_D7CB8(0x82) = cx; W_D7CB8(0x86) = si;
	di ^= si; dx = si; W_D7CB8(0x8a) = di; cx = ax; dx ^= di; bx ^= ax;
	ax = W_D7CB8(0x8c); di = W_D7CB8(0x88); W_D7CB8(0x86) = dx; W_D7CB8(0x84) = bx;
	cx ^= bx; si = bx; W_D7CB8(0x90) = cx; dx = ax; di ^= ax;
	ax = EF_U16(0x0015bafeu); si ^= cx; W_D7CB8(0x92) = ax;
	ax = EF_U16(0x0015bb00u); W_D7CB8(0x84) = si; W_D7CB8(0x94) = ax;
	ax = EF_U16(0x0015bafau); W_D7CB8(0x88) = di; W_D7CB8(0x96) = ax;
	ax = EF_U16(0x0015bafcu); bx = di; W_D7CB8(0x98) = ax;
	ax = EF_U16(0x0015baf6u); dx ^= di; W_D7CB8(0x9a) = ax;
	ax = EF_U16(0x0015baf8u); W_D7CB8(0x8c) = dx; W_D7CB8(0x9c) = ax;
	ax = EF_U16(0x0015baf2u); bx ^= dx; W_D7CB8(0x9e) = ax;
	ax = EF_U16(0x0015baf4u); W_D7CB8(0x88) = bx; W_D7CB8(0xa0) = ax;
	guest_fn_c4a50(0x00420e80u);

	ax = W_D7CB8(0x8e); cx = W_D7CB8(0x82); dx = W_D7CB8(0x86);
	si = ax; cx ^= ax; ax = W_D7CB8(0x8a); W_D7CB8(0x82) = cx;
	si ^= cx; di = cx; W_D7CB8(0x8e) = si; bx = ax; di ^= si; dx ^= ax;
	ax = W_D7CB8(0x90); si = W_D7CB8(0x84); W_D7CB8(0x82) = di; W_D7CB8(0x86) = dx;
	bx ^= dx; cx = dx; W_D7CB8(0x8a) = bx; di = ax; cx ^= bx; si ^= ax;
	ax = W_D7CB8(0x8c); bx = W_D7CB8(0x88); W_D7CB8(0x86) = cx; W_D7CB8(0x84) = si;
	di ^= si; dx = si; W_D7CB8(0x90) = di; cx = ax; dx ^= di; bx ^= ax;
	W_D7CB8(0x84) = dx; si = bx; cx ^= bx; W_D7CB8(0x88) = bx;
	si ^= cx; W_D7CB8(0x8c) = cx; W_D7CB8(0x88) = si;
	shift_window_d7bf0();
}
#undef W_D7CB8

/* 0xd8528, 231 bytes. Compute the five projected corner words 0x15baf2/f6/fa/fe (and the constants 0x15baf4, 0x15bb00 = 0, 0x15baf8 = 0x15bafc = 0x15bdcc + 1) of the view rectangle from the window words at 0x420e76..0x420e7e, the scale pair 0x420eaa/0x420eac and the range 0x15bdcc. */
void compute_view_corners_d8528(void)
{
    int32_t a = (int16_t)(uint16_t)g_horizon_far_point[1];
    int32_t b = g_horizon_slope_sine;
    int32_t c = g_horizon_slope_cosine;
    int32_t d0 = (int16_t)(uint16_t)g_horizon_far_point[0];
    int32_t one = (int32_t)g_view_clip_bottom + 1;
    int32_t e = (int16_t)(uint16_t)g_horizon_near_point[1];
    int32_t f = (int16_t)(uint16_t)g_horizon_near_point[0];
    int32_t k;
    EF_U16(0x0015bb00u) = 0u;
    EF_U16(0x0015baf4u) = 0u;
    EF_U16(0x0015bafcu) = (uint16_t)(EF_U16(0x0015bdccu) + 1u);
    EF_U16(0x0015baf8u) = (uint16_t)(EF_U16(0x0015bdccu) + 1u);
    k = (c * 5) >> 15;
    EF_U16(0x0015baf2u) = (uint16_t)((a * b) / c + d0 - k);
    EF_U16(0x0015baf6u) = (uint16_t)(d0 - ((one - a) * b) / c - k);
    EF_U16(0x0015bafau) = (uint16_t)(f - ((one - e) * b) / c - k);
    EF_U16(0x0015bafeu) = (uint16_t)((e * b) / c + f - k);
}

/* 0xd8610, 140 bytes. Rescale the pair of words at 0x15baf2/0x15baf6: save the old values to 0x15bafe/0x15bafa, then recompute them from the ratio of the words at 0x420e7a, 0x420eaa and 0x420eac (and 0x420e78) with the extent 0x15bdcc. */
void rescale_window_d8610(void)
{
    int32_t a = (int32_t)g_horizon_far_point[1];
    int32_t b = (int32_t)g_horizon_slope_sine;
    int32_t c = (int32_t)g_horizon_slope_cosine;
    int32_t d = (int32_t)g_horizon_far_point[0];
    int32_t t;
    int32_t margin;
    int32_t ext;
    int32_t y;
    EF_U16(0x0015bafeu) = EF_U16(0x0015baf2u);
    EF_U16(0x0015bafau) = EF_U16(0x0015baf6u);
    t = d + (a * b) / c;
    ext = ((int32_t)g_view_clip_bottom + 1 - a) * b;
    margin = (c * 5) >> 15;
    EF_U16(0x0015baf2u) = (uint16_t)(t - margin);
    y = d - ext / c - margin;
    EF_U16(0x0015baf6u) = (uint16_t)y;
}

/* 0x7ae0c, 123 bytes. Read the 16-bit value at wrapped (a, b) of the 0x190x0x190 two-plane map. */
uint32_t map_value_7ae0c(int32_t a, int32_t b)
{
    int32_t column = (a >> 11) % 0x190;
    int32_t row = 0x18f - (b >> 11);
    uint32_t offset;

    if (column < 0)
        column += 0x18f;
    row %= 0x190;
    if (row < 0)
        row += 0x18f;
    offset = (uint32_t)column * 400u + (uint32_t)row;
    return ((uint32_t)EF_U8(g_active_plane_high + offset) << 8) | EF_U8(g_active_plane_low + offset);
}

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* 0x7b040, 76 bytes. Scale a 2D double point, look up the cell value and return it negated and scaled. */
double lookup_scaled_cell_7b040(ef_addr32 point)
{
    double k = 0.4101049868766404;
    int32_t iy = (int32_t)truncate_9d72c(EF_F64(point + 8u) * k);
    int32_t ix = (int32_t)truncate_9d72c(k * EF_F64(point));
    int32_t r = (int32_t)guest_fn_7b16c_x(0, (uint32_t)iy, (uint32_t)ix);

    return (double)(-r) * 2.4384;
}

/* 0xd7c40, 118 bytes. */
void copy_block_d7c40(void)
{
    uint32_t i;
    for (i = 0; i < 8; ++i)
        EF_U16(0x00420e92u + i * 2u) = EF_U16(0x0015baf2u + i * 2u);
    guest_fn_c4a50(0x00420e80u);
    guest_fn_d7bf0();
}

/* 0xd7e94, 118 bytes. */
void permute_block_d7e94(void)
{
    EF_U16(0x0015bb02u) = g_terrain_current_quad_index;
    EF_U16(0x0015bb06u) = EF_U16(0x0015bafeu);
    EF_U16(0x0015bb08u) = EF_U16(0x0015bb00u);
    EF_U16(0x0015bb0au) = EF_U16(0x0015bafau);
    EF_U16(0x0015bb0cu) = EF_U16(0x0015bafcu);
    EF_U16(0x0015bb0eu) = EF_U16(0x0015baf6u);
    EF_U16(0x0015bb10u) = EF_U16(0x0015baf8u);
    EF_U16(0x0015bb12u) = EF_U16(0x0015baf2u);
    EF_U16(0x0015bb14u) = EF_U16(0x0015baf4u);
    render_terrain_quad(0x0015bb02u);
}
