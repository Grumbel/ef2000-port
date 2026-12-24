/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Vertex transform and projection of the shape renderer. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#ifndef EF_DECOMP_NATIVE
extern uint32_t g_renderer_rotation_matrix;
#endif

/* 0xc4680, 27 bytes. Stack argument SRC (callee cleanup): shift the three triples at SRC left by 9 into the table at 0x1590c0. */
void shift_triples_to_1590c0_c4680(ef_addr32 src)
{
	shift_triples_c59b7(src, 0x1590c0u, 9u);
}

/* 0xc46bc, 60 bytes. Restore the view position kept by 0xc469b and rebuild
 * the view matrix from the current angles. */
void restore_view(void)
{
    g_scene_input_triplet.x = EF_U32(0x001590b4u);
    g_scene_input_triplet.y = EF_U32(0x001590b8u);
    g_scene_input_triplet.z = EF_U32(0x001590bcu);
    set_view_angles(g_renderer_roll, g_renderer_heading, g_renderer_pitch);
}

/* 0xc46f8, 67 bytes. Implicit-register fragment (EAX = MARGIN, EBX = vertex record pointer; params in that order). Remember the record in dword 0x158f40; when its dword +8 is at least 0x10000 and the point (dwords +0, +4, +8) is not inside the view volume (0xceb40 with MARGIN), project it (0xfc8cc, count 1, list 0x158f40) and report whether bit 0 of the word at +0x20 of the (reloaded) record is set. The original returns this in the zero flag: the result here is 1 for "flag set" (NZ) and 0 otherwise. */
uint32_t project_if_outside_c46f8(uint32_t margin, uint32_t rec)
{
    EF_U32(0x00158f40u) = rec;
    if ((int32_t)EF_U32(rec + 8u) >= 0x10000) {
        if ((point_in_view_volume_ceb40((int32_t)margin, (int32_t)EF_U32(rec + 8u),
                                        (int32_t)EF_U32(rec + 4u), (int32_t)EF_U32(rec)) & 0xffu) == 0u) {
            project_vertices_fc8cc(1u, 0x00158f40u);
            return (EF_U16(EF_U32(0x00158f40u) + 0x20u) & 1u) != 0u;
        }
    }
    return 0u;
}

/* 0xc473c, 15 bytes. Implicit-register fragment (EAX = MARGIN word, ESI = x, EDI = y, EBP = z; params in that order): run the view-volume test 0xceb40 on the point and return its result halved. */
#if defined(__WATCOMC__)
/* Watcom cannot use EBP as a C parameter. Marshal the implicit registers
 * directly and retain SHR's carry result for the original clipping callers.
 * The broad modify list suppresses compiler saves around the explicit RET;
 * the linker entry contract preserves ESI/EDI/EBP. */
uint32_t view_volume_half_c473c(void)
{
    _asm {
        movzx eax, ax
        push esi
        push edi
        push ebp
        push eax
        mov eax, 0xceb40
        call eax
        shr eax, 1
        ret
    }
    return 0u; /* Unreachable: the register adapter returns above. */
}
#else
uint32_t view_volume_half_c473c(uint32_t margin, uint32_t x, uint32_t y, uint32_t z)
{
    return point_in_view_volume_ceb40((int32_t)(margin & 0xffffu), (int32_t)z, (int32_t)y, (int32_t)x) >> 1;
}
#endif

/* 0xc474c, 9 bytes. Implicit-register fragment (EAX, EBX, ECX in that order, all updated): shift each left by 16. */
void shift_left16_three_c474c(uint32_t *eax, uint32_t *ebx, uint32_t *ecx)
{
	*eax <<= 16;
	*ebx <<= 16;
	*ecx <<= 16;
}

/* 0xc486c, 112 bytes. Set the scale pair from the stack argument VALUE (ret 4): for VALUE < 10 word 0x158ed0 = VALUE and word 0x158ed4 = 1 << (VALUE - 2); otherwise 0x158ed0 = VALUE / 10, 0x158ed4 = 1 << (VALUE / 10 - 2) and, when the remainder R is nonzero, 0x158ed4 += (0x158ed4 * 2 - 0x158ed4) * R / 10. */
void set_scale_pair_c486c(uint32_t value)
{
    int32_t v = (int32_t)value;
    int32_t q, rem;
    uint16_t scale;
    if (v < 10) {
        EF_U16(0x00158ed0u) = (uint16_t)v;
        EF_U16(0x00158ed4u) = (uint16_t)(1u << (uint8_t)(v - 2));
        return;
    }
    q = v / 10;
    rem = v % 10;
    EF_U16(0x00158ed0u) = (uint16_t)q;
    scale = (uint16_t)(1u << (uint8_t)(q - 2));
    EF_U16(0x00158ed4u) = scale;
    if (rem != 0) {
        uint16_t dbl = (uint16_t)(scale << 1);
        dbl = (uint16_t)(dbl - EF_U16(0x00158ed4u));
        EF_U16(0x00158ed4u) = (uint16_t)(EF_U16(0x00158ed4u) + (uint16_t)(((int32_t)dbl * rem) / 10));
    }
}

/* 0xc48dc, 112 bytes. Load COUNT 2D vertices (word pairs) starting at SRC (implicit registers ESI = source, ECX = count) into the 48-byte vertex records at dword 0x17bf70: x and y are translated by the words 0x15bdb8/0x15bdbc and scaled left by 0x18 minus the bytes 0x164660/0x164664, depth +8 is set to 0x1000000, flag word +0x20 to 1 and the raw coordinates shifted left 16 stored at +0x18/+0x1c. Parameters in the order source, count. Returns the advanced source pointer (ESI). */
ef_addr32 load_vertices_c48dc(ef_addr32 src, uint32_t count)
{
    ef_addr32 dst = g_renderer_vertex_base;
    ef_addr32 end = src + count * 4u;
    int32_t bx = (int16_t)EF_U16(0x0015bdb8u);
    int32_t dx = (int16_t)EF_U16(0x0015bdbcu);
    uint32_t sx = (0x18u - g_projection_shift_x) & 0x1fu;
    uint32_t sy = (0x18u - g_projection_shift_y) & 0x1fu;
    while (src != end) {
        EF_U32(dst) = (uint32_t)(((int32_t)(int16_t)EF_U16(src) - bx) << sx);
        EF_U32(dst + 4u) = (uint32_t)(((int32_t)(int16_t)EF_U16(src + 2u) - dx) << sy);
        EF_U32(dst + 8u) = 0x1000000u;
        EF_U16(dst + 0x20u) = 1u;
        EF_U32(dst + 0x18u) = (uint32_t)EF_U16(src) << 16;
        EF_U32(dst + 0x1cu) = (uint32_t)EF_U16(src + 2u) << 16;
        src += 4u;
        dst += 0x30u;
    }
    return src;
}

static ef_addr32 decode_renderer_angles(ef_addr32 cursor, ef_addr32 decode_word);
static uint64_t return_renderer_rotation(uint32_t last, ef_addr32 continuation,
                                         ef_addr32 cursor);
#pragma aux decode_renderer_angles = \
    "call edi" "call edi" "call edi" \
    parm [ebx] [edi] value [ebx] modify exact [eax ebx]
#pragma aux return_renderer_rotation = \
    "nop" parm [eax] [edx] [ebx] value [edx eax] modify exact [eax edx ebx]

/* 0xc5261. Decode three angle words, replace them with a pointer to the
 * generated matrix, and advance over the original command's operand area. */
uint64_t append_renderer_rotation_c5261(ef_addr32 cursor, ef_addr32 decode_word,
                                        ef_addr32 continuation)
{
    ef_addr32 angles = decode_renderer_angles(cursor, decode_word);
#ifdef EF_DECOMP_NATIVE
    ef_addr32 matrix = 0x001590c0u;
#else
    ef_addr32 matrix = ef_guest_address(&g_renderer_rotation_matrix);
#endif
    ef_addr32 destination;
    uint32_t entry, last = 0u;

    angles -= 6u;
    build_rotation_matrix_e7a7c(EF_U16(angles), EF_U16(angles + 2u),
                               EF_U16(angles + 4u));
    destination = next_pool_record_e3c20();
    EF_U32(angles) = destination;
    for (entry = 0; entry < 9u; ++entry) {
        last = EF_U32(matrix + 4u * entry);
        EF_U32(destination + 4u * entry) = last;
    }
    return return_renderer_rotation(last, continuation, angles + 0x12u);
}

/* 0xc59b7, 35 bytes. Shift three consecutive dword triples left by SHIFT (CL) with implicit registers (ESI = source, EDI = destination): the three values of each triple go to destination offsets +0, +0xc and +0x18, the destination advancing by 4 and the source by 12 per triple. Parameters are given in the order source, destination, shift. */
void shift_triples_c59b7(ef_addr32 src, ef_addr32 dst, uint32_t shift)
{
    uint32_t i;
    for (i = 0u; i < 3u; i++) {
        EF_U32(dst) = EF_U32(src) << (shift & 31u);
        EF_U32(dst + 0xcu) = EF_U32(src + 4u) << (shift & 31u);
        EF_U32(dst + 0x18u) = EF_U32(src + 8u) << (shift & 31u);
        src += 0xcu;
        dst += 4u;
    }
}

/* 0xc5c24, 175 bytes. Rotates a 3-word vector by the matrix at 0x159108 and adds the result to the patched immediates at 0xc8c3f, 0xc8c4b and 0xc8c56. */
void rotate_add_patch_c5c24(ef_addr32 a0)
{
	int32_t v[3];
	uint32_t r[3];
	int i, j;

	for (i = 0; i < 3; i++)
		v[i] = (int16_t)EF_U16(a0 + i * 2);
	for (i = 0; i < 3; i++) {
		r[i] = 0;
		for (j = 0; j < 3; j++)
			r[i] += (uint32_t)(((int64_t)v[j] * (int32_t)EF_U32(0x159108 + i * 12 + j * 4)) >> 9);
	}
	g_renderer_translate_x_operand += r[0];
	g_renderer_translate_y_operand += r[1];
	g_renderer_detail_operand += r[2];
}

/* 0xc5cd3, 139 bytes. Build the rotation matrix for the three angle words at [a0] and multiply it with the matrix at 0x1590e4 / 0x159108, storing the result back to 0x159108. */
void rotate_matrix_c5cd3(ef_addr32 a0)
{
	int i;

	build_rotation_matrix_fcd20(EF_U16(a0), EF_U16(a0 + 2), EF_U16(a0 + 4));
	matrix_mul_fcffb(0x159108, 0x1590e4, 0x15b234);
	for (i = 0; i < 9; i++)
		EF_U32(0x159108 + 4 * i) = EF_U32(0x15b234 + 4 * i);
}

/* 0xc737c, 50 bytes. Project the sum of two 3D points to a 2D screen point (implicit registers ESI = first point, EBX = second point, EDI = destination word pair): depth = (z1 + z2) >> 16, x = ((x1 + x2) >> XS) / depth + word 0x15bdb8, y = ((y1 + y2) >> YS) / depth + word 0x15bdbc, stored as two words; XS and YS are the shift counts at 0xc738b and 0xc73a0, which the video mode patches (0xdc34e; 8 in 320x200); returns the advanced destination pointer. Parameters in the order ESI, EBX, EDI. */
uint32_t project_point_pair_c737c(ef_addr32 p1, ef_addr32 p2, ef_addr32 dst)
{
    int32_t depth = ((int32_t)EF_U32(p2 + 8u) + (int32_t)EF_U32(p1 + 8u)) >> 16;
    int32_t x = (((int32_t)EF_U32(p2) + (int32_t)EF_U32(p1)) >> (EF_U8(0x000c738bu) & 31u)) / depth;
    int32_t y = (((int32_t)EF_U32(p2 + 4u) + (int32_t)EF_U32(p1 + 4u)) >> (EF_U8(0x000c73a0u) & 31u)) / depth;
    EF_U16(dst) = (uint16_t)(x + (int32_t)EF_U16(0x0015bdb8u));
    EF_U16(dst + 2u) = (uint16_t)(y + (int32_t)EF_U16(0x0015bdbcu));
    return dst + 4u;
}

/* 0xc73b0, 85 bytes. Implicit-register fragment (no inputs; outputs EBX, EDI, EBP, EDX are not modelled). Runs project_if_outside_c46f8 with margin 0 on the vertex records whose pointers are stored at 0x15b558, 0x15b55c, 0x15b560 and 0x15b564, stopping at the first one that reports zero. Returns 1 when all four reported non-zero (the original then loads EBX, EDI, EBP and EDX with the four pointers) and 0 otherwise. */
uint32_t project_four_vertices_c73b0(void)
{
	if (project_if_outside_c46f8(0u, g_renderer_projection_vertices[0]) == 0u)
		return 0u;
	if (project_if_outside_c46f8(0u, g_renderer_projection_vertices[1]) == 0u)
		return 0u;
	if (project_if_outside_c46f8(0u, g_renderer_projection_vertices[2]) == 0u)
		return 0u;
	if (project_if_outside_c46f8(0u, g_renderer_projection_vertices[3]) == 0u)
		return 0u;
	return 1u;
}

/* 0xc7408, 64 bytes. Implicit-register fragment (no inputs; outputs EBX, EDI, EBP are not modelled). Runs project_if_outside_c46f8 with margin 0 on the vertex records whose pointers are stored at 0x15b558, 0x15b55c and 0x15b560, stopping at the first one that reports zero. Returns 1 when all three reported non-zero (the original then loads EBX, EDI and EBP with the three pointers) and 0 otherwise. */
uint32_t project_three_vertices_c7408(void)
{
	if (project_if_outside_c46f8(0u, g_renderer_projection_vertices[0]) == 0u)
		return 0u;
	if (project_if_outside_c46f8(0u, g_renderer_projection_vertices[1]) == 0u)
		return 0u;
	if (project_if_outside_c46f8(0u, g_renderer_projection_vertices[2]) == 0u)
		return 0u;
	return 1u;
}

/* 0xc89cc, 40 bytes. Implicit-register fragment (params EBX = source point, ESI = output vector, EDI = screen destination): ESI = EBX - camera position (dwords 0x15b590, 0x15b594, 0x15b598), then project the pair (0xc737c, ESI/EBX/EDI). Returns the advanced destination. */
uint32_t project_relative_point_c89cc(uint32_t src, uint32_t out, uint32_t dst)
{
    EF_U32(out) = EF_U32(src) - g_renderer_quad_displacement[0];
    EF_U32(out + 4u) = EF_U32(src + 4u) - g_renderer_quad_displacement[1];
    EF_U32(out + 8u) = EF_U32(src + 8u) - g_renderer_quad_displacement[2];
    return project_point_pair_c737c(out, src, dst);
}

/* 0xc89f4, 40 bytes. As 0xc89cc but ESI = EBX + camera position. */
uint32_t project_offset_point_c89f4(uint32_t src, uint32_t out, uint32_t dst)
{
    EF_U32(out) = EF_U32(src) + g_renderer_quad_displacement[0];
    EF_U32(out + 4u) = EF_U32(src + 4u) + g_renderer_quad_displacement[1];
    EF_U32(out + 8u) = EF_U32(src + 8u) + g_renderer_quad_displacement[2];
    return project_point_pair_c737c(out, src, dst);
}

/* 0xc8c34, 60 bytes. Implicit-register fragment (EDI = output record pointer, advanced by 0x30): add three patched 32-bit immediates (at 0xc8c3f, 0xc8c4b and 0xc8c56, runtime-patched code operands) to the dwords at EDI+0xc, +0x10 and +0x14 and store them at EDI+0, +4 and +8, then clear the word at +0x20. Returns 0 when any addition overflows (the original then jumps to 0xc454a without storing) and 1 otherwise. */
uint32_t add_patched_offsets_c8c34(uint32_t *edi)
{
	uint32_t r = *edi;
	int32_t a = (int32_t)EF_U32(r + 0xcu);
	int32_t b = (int32_t)EF_U32(r + 0x10u);
	int32_t c = (int32_t)EF_U32(r + 0x14u);
	int32_t ia = (int32_t)g_renderer_translate_x_operand;
	int32_t ib = (int32_t)g_renderer_translate_y_operand;
	int32_t ic = (int32_t)g_renderer_detail_operand;
	int64_t sa = (int64_t)a + ia;
	int64_t sb = (int64_t)b + ib;
	int64_t sc = (int64_t)c + ic;

	if (sa != (int32_t)sa || sb != (int32_t)sb || sc != (int32_t)sc)
		return 0u;
	EF_U32(r) = (uint32_t)sa;
	EF_U32(r + 4u) = (uint32_t)sb;
	EF_U32(r + 8u) = (uint32_t)sc;
	EF_U16(r + 0x20u) = 0u;
	*edi = r + 0x30u;
	return 1u;
}

/* 0xc8c78, 63 bytes. Implicit-register fragment (ESI = source vertex words, ECX = count; params in that order): temporarily point the vertex-buffer base 0x17bf70 at 0x159244, load COUNT vertices, build the identity word list 0, 0x30, 0x60, ... at 0x159190 and render it through 0xd2500, then restore the base. */
void render_vertex_list_c8c78(ef_addr32 src, uint32_t count)
{
    uint32_t saved = g_renderer_vertex_base;
    uint32_t i;
    g_renderer_vertex_base = 0x159244u;
    load_vertices_c48dc(src, count);
    for (i = 0; i < count; i++) {
        EF_U16(0x159190u + 2u * i) = (uint16_t)(0x30u * i);
    }
    build_render_list_d2500(0x159190u, count);
    g_renderer_vertex_base = saved;
}

/* 0xc8d10, 31 bytes. (ret 8) Wrapper for 0xc8d30 that first shifts eax, edx and ebx left by 16. */
void rotate_offset_shift_c8d10(uint32_t eax, uint32_t edx, uint32_t ebx, uint32_t ecx, uint32_t s0, uint32_t s1)
{
    rotate_offset_c8d30(eax << 16, edx << 16, ebx << 16, ecx, s0, s1);
}

/* 0xc8d30, 183 bytes. (ret 8) Offset a 16.16 vector (eax, edx, ebx) by the table-rotated displacement of length s1: two angles (-ecx and -s0, 16-bit, 8192-entry sin/cos tables at 0x141e08/0x142e08) give the x/z/y deltas; the results are stored as 32-bit values at 0xc4756/0xc475c/0xc4762 and their high words at 0x159094/0x159098/0x15909c. */
void rotate_offset_c8d30(uint32_t eax, uint32_t edx, uint32_t ebx, uint32_t ecx, uint32_t s0, uint32_t s1)
{
    uint32_t a = ((0u - ecx) & 0xffffu) >> 3;
    uint32_t b = ((0u - s0) & 0xffffu) >> 3;
    uint32_t len = s1 + s1;
    uint32_t dx = (uint32_t)((int32_t)EF_S16(0x00141e08u + a * 2u) * (int32_t)len);
    int32_t t4 = (int32_t)EF_S16(0x00142e08u + a * 2u);
    int32_t cb = (int32_t)EF_S16(0x00141e08u + b * 2u);
    int32_t t0 = (int32_t)EF_S16(0x00142e08u + b * 2u);
    int32_t k = (int32_t)((uint32_t)(t4 * (int32_t)len)) >> 15;
    eax -= (uint32_t)(cb * k);
    edx -= dx;
    ebx -= (uint32_t)(k * t0);
    g_scene_input_triplet.y = edx;
    g_horizon_height = (uint16_t)((int32_t)edx >> 16);
    g_scene_input_triplet.x = eax;
    g_scene_input_triplet.z = ebx;
    g_scene_input_high.x = (uint16_t)((int32_t)eax >> 16);
    g_scene_input_high.z = (uint16_t)((int32_t)ebx >> 16);
}

/* 0xdc43e, 219 bytes. Implicit-register fragment (EBX, ESI, EDI = three angles; params in that order). Builds eight rotation-matrix words at 0xdc597 (inside the code segment, patched in place) from the sine table at 0x137e08 and cosine table at 0x139e08 (dword entries indexed by (angle >> 1) & 0x7ffc). The three reduced angles are also stored in 0xdc438/0xdc43a/0xdc43c. */
void build_rotation_words_dc43e(uint32_t ebx, uint32_t esi, uint32_t edi)
{
    uint32_t a = (ebx >> 1) & 0x7ffcu;
    uint32_t b = (esi >> 1) & 0x7ffcu;
    uint32_t c = (edi >> 1) & 0x7ffcu;
    uint32_t out = 0x000dc597u;
    int32_t p, q, s_a, c_a, s_b, c_b;
    uint32_t i;
    int16_t w[8];
    EF_U16(0x000dc438u) = (uint16_t)a;
    EF_U16(0x000dc43au) = (uint16_t)b;
    EF_U16(0x000dc43cu) = (uint16_t)c;
    w[0] = (int16_t)((int32_t)EF_U32(0x00139e08u + c) >> 9);
    p = (int32_t)EF_U32(0x00137e08u + (((a + c) & 0xffffu) & 0x7ffcu)) >> 10;
    q = (int32_t)EF_U32(0x00139e08u + (((a + c) & 0xffffu) & 0x7ffcu)) >> 10;
    s_a = (int32_t)EF_U32(0x00137e08u + (((a - c) & 0xffffu) & 0x7ffcu)) >> 10;
    c_a = (int32_t)EF_U32(0x00139e08u + (((a - c) & 0xffffu) & 0x7ffcu)) >> 10;
    w[1] = (int16_t)(p - s_a);
    w[2] = (int16_t)(c_a - q);
    w[3] = (int16_t)(-((int32_t)EF_U32(0x00137e08u + c) >> 9));
    w[4] = (int16_t)(q + c_a);
    w[5] = (int16_t)(p + s_a);
    s_b = (int32_t)EF_U32(0x00137e08u + a) >> 9;
    c_b = (int32_t)EF_U32(0x00139e08u + a) >> 9;
    w[6] = (int16_t)(-s_b);
    w[7] = (int16_t)c_b;
    for (i = 0; i < 8u; i++)
        EF_U16(out + i * 2u) = (uint16_t)w[i];
}

/* 0xdc519, 126 bytes. Build the rotation words for the angles (EDI=a0, EBX=a1, ESI=0) and copy eight sign-extended words from the table at 0xdc597 into the immediates of the code at 0xdc5b6..0xdc6d9. */
void patch_rotation_immediates_dc519(uint32_t a0, uint32_t a1)
{
	uint32_t w[8];
	int i;

	build_rotation_words_dc43e(a1, 0, a0);
	for (i = 0; i < 8; i++)
		w[i] = (uint32_t)(int32_t)(int16_t)EF_U16(0xdc597 + 2 * i);
	EF_U32(0xdc682) = w[0];
	EF_U32(0xdc68b) = w[1];
	EF_U32(0xdc5d7) = w[1];
	EF_U32(0xdc696) = w[2];
	EF_U32(0xdc5e0) = w[2];
	EF_U32(0xdc6c5) = w[3];
	EF_U32(0xdc6ce) = w[4];
	EF_U32(0xdc60f) = w[4];
	EF_U32(0xdc6d9) = w[5];
	EF_U32(0xdc618) = w[5];
	EF_U32(0xdc661) = w[6];
	EF_U32(0xdc5b6) = w[6];
	EF_U32(0xdc66a) = w[7];
	EF_U32(0xdc5bf) = w[7];
}

static uint32_t project_axis_fc8cc(int32_t v, uint32_t shift, int32_t depth, uint32_t center)
{
    uint32_t lo = (uint32_t)v << (shift & 31u);
    int32_t hi = v >> ((0u - shift) & 31u);
    int64_t num = ((int64_t)hi << 32) | lo;
    int32_t q = (int32_t)(num / depth);
    return ((uint32_t)q << 8) + center;
}

/* 0xfc8cc, 210 bytes. Cdecl-style (COUNT, LIST; ret 8): project COUNT (byte) vertex records whose pointers are listed at LIST: skip those already flagged (word +0x20 bit 0), otherwise flag them and divide the x and y fields (+0, +4) shifted left by the bytes 0x164660/0x164664 (plus 8 when the depth dword +8 is below 0x800000) by the depth (+8 >> 8) and store the screen position (<< 8, plus the centre dwords 0x164658/0x16465c) in +0x18 and +0x1c. */
void project_vertices_fc8cc(uint32_t count, uint32_t list)
{
    uint8_t n = (uint8_t)count;
    do {
        uint32_t v = EF_U32(list);
        uint32_t d;
        list += 4u;
        if (EF_U16(v + 0x20u) & 1u)
            continue;
        d = EF_U32(v + 8u);
        EF_U16(v + 0x20u) = (uint16_t)(EF_U16(v + 0x20u) | 1u);
        if ((d & 0xff800000u) != 0u) {
            int32_t depth = (int32_t)d >> 8;
            EF_U32(v + 0x18u) = project_axis_fc8cc((int32_t)EF_U32(v), g_projection_shift_x, depth, EF_U32(0x00164658u));
            EF_U32(v + 0x1cu) = project_axis_fc8cc((int32_t)EF_U32(v + 4u), g_projection_shift_y, depth, EF_U32(0x0016465cu));
        } else {
            int32_t depth = (int32_t)d;
            EF_U32(v + 0x18u) = project_axis_fc8cc((int32_t)EF_U32(v), (uint32_t)(g_projection_shift_x + 8u) & 0xffu, depth, EF_U32(0x00164658u));
            EF_U32(v + 0x1cu) = project_axis_fc8cc((int32_t)EF_U32(v + 4u), (uint32_t)(g_projection_shift_y + 8u) & 0xffu, depth, EF_U32(0x0016465cu));
        }
    } while (--n != 0u);
}

/* 0x15c071, 83 bytes. Implicit-register fragment (in: ECX = depth (16.16), ESI = x, EDI = y, EBX = output address; out: EAX): perspective-project; if the depth is outside 16..20000 store -1 to *OUT and return 0, else store two words (screen x,y offset by 0x15bdb8/0x15bdbc) and return 1. */
uint32_t project_point_15c071(uint32_t depth, int32_t x, int32_t y, ef_addr32 outp)
{
    int32_t d = (int32_t)depth >> 16;
    int32_t q;
    int64_t p;
    if (d < 0x10 || d > 0x4e20) {
        EF_U32(outp) = 0xffffffffu;
        return 0;
    }
    q = (int32_t)((int64_t)0x100000000LL / d);
    p = (int64_t)(x >> (EF_U8(0x0015c090u) & 31u)) * q;
    EF_U16(outp) = (uint16_t)((uint32_t)(p >> 32) + (uint32_t)EF_U16(0x0015bdb8u));
    p = (int64_t)(y >> (EF_U8(0x0015c0a4u) & 31u)) * q;
    EF_U16(outp + 2u) = (uint16_t)((uint32_t)(p >> 32) + (uint32_t)EF_U16(0x0015bdbcu));
    return 1;
}

/* 0x15c0ea, 38 bytes. Stack-argument wrapper (ret 0x10): rotate the vector (C, B, A) through 0xc4755 and project it with 0x15c071 into OUTP; returns the projection result. */
uint32_t rotate_project_15c0ea(uint32_t a, uint32_t b, uint32_t c, ef_addr32 outp)
{
    int32_t r[3];
    rotate_camera_vector((int32_t)c, (int32_t)b, (int32_t)a, r);
    return project_point_15c071((uint32_t)r[2], r[0], r[1], outp);
}

/* 0x16000c, 80 bytes. Draw a line between two points, given as words in world
 * coordinates, with a colour (A20) and a dot pattern or second colour (A24):
 * fill in the two-vertex shape at 0x16005c, set up its transform and run it.
 * The original's 0xc4565 ends in a jump into the shape interpreter. The C form
 * only returns the handler, so the native build starts the stream here. */
void setup_rotation_args_16000c(uint32_t a8, uint32_t ac, uint32_t a10, uint32_t a14,
	uint32_t a18, uint32_t a1c, uint32_t a20, uint32_t a24)
{
	uint32_t esi = 0x16005c;
	EF_U16(0x160062) = (uint16_t)a1c;
	EF_U16(0x160064) = (uint16_t)a18;
	EF_U16(0x160066) = (uint16_t)a14;
	EF_U16(0x160068) = (uint16_t)a10;
	EF_U16(0x16006a) = (uint16_t)ac;
	EF_U16(0x16006c) = (uint16_t)a8;
	EF_U16(0x160072) = (uint16_t)a24;
	EF_U16(0x160070) = (uint16_t)a20;
	setup_rotation_c4565(&esi);
#ifdef EF_DECOMP_NATIVE
	run_placed_stream(0x16005cu);
#endif
}

/* 0x1600c4, 74 bytes. Implicit-register fragment (ESI, EDI, EBP = signed 16.16 vector components; ESI and EBP are updated through the pointers): length of the vector. Each component is made absolute, rounded to an integer part (+0x8000 >> 16) and squared; the integer square root of the sum is stored in ESI, and in EBP with the sign of the original EBP. */
void vector_length_1600c4(uint32_t *esi, uint32_t edi, uint32_t *ebp)
{
	uint32_t sum;
	uint32_t v;
	uint32_t sgn;
	uint32_t r;

	v = *esi;
	sgn = (uint32_t)((int32_t)v >> 31);
	v = (v ^ sgn) - sgn;
	v = (uint32_t)((int32_t)(v + 0x8000u) >> 16);
	sum = v * v;
	v = edi;
	sgn = (uint32_t)((int32_t)v >> 31);
	v = (v ^ sgn) - sgn;
	v = (uint32_t)((int32_t)(v + 0x8000u) >> 16);
	sum += v * v;
	v = *ebp;
	sgn = (uint32_t)((int32_t)v >> 31);
	v = (v ^ sgn) - sgn;
	v = (uint32_t)((int32_t)(v + 0x8000u) >> 16);
	sum += v * v;
	r = integer_sqrt(sum);
	*ebp = (r ^ sgn) - sgn;
	*esi = r;
}

/* 0x160122, 52 bytes. Stack-argument wrapper (ret 0x14: MARGIN, Z, Y, X, OUT): shift X, Y, Z left by 16 and rotate them through 0xc474c/0xc4755, store the three results at OUT, then run the view-volume test with MARGIN; the low bit shifted out of the test result drives the return (-1 if it was clear, else 0). */
int32_t rotate_view_test_160122(uint32_t margin, uint32_t z, uint32_t y, uint32_t x, ef_addr32 out)
{
    int32_t r[3];
    uint32_t t;
    rotate_camera_vector((int32_t)(x << 16), (int32_t)(y << 16), (int32_t)(z << 16), r);
    EF_U32(out) = (uint32_t)r[0];
    EF_U32(out + 4u) = (uint32_t)r[1];
    EF_U32(out + 8u) = (uint32_t)r[2];
    t = point_in_view_volume_ceb40((int32_t)(margin & 0xffffu), r[2], r[1], r[0]);
    return (t & 1u) ? 0 : -1;
}

/* 0x160156, 52 bytes. Same as 0x160122 but without the left shift by 16 of X, Y, Z (enters 0xc4755 directly). */
int32_t rotate_view_test_160156(uint32_t margin, uint32_t z, uint32_t y, uint32_t x, ef_addr32 out)
{
    int32_t r[3];
    uint32_t t;
    rotate_camera_vector((int32_t)x, (int32_t)y, (int32_t)z, r);
    EF_U32(out) = (uint32_t)r[0];
    EF_U32(out + 4u) = (uint32_t)r[1];
    EF_U32(out + 8u) = (uint32_t)r[2];
    t = point_in_view_volume_ceb40((int32_t)(margin & 0xffffu), r[2], r[1], r[0]);
    return (t & 1u) ? 0 : -1;
}

/* 0x16018a, 203 bytes. Implicit-global fragment: append one entry to the table set indexed by word 0x146e52: bytes 0x149e58 (byte 0x1600b8), 0x149658 (byte at pointer 0x1600ac), 0x14a658 (0); dwords 0x150e58/0x152e58/0x154e58 (the three dwords at pointer 0x1600b0), 0x156e58 (pointer 0x1600ac); words 0x14ae58 (low word of dword 0x1600a8), 0x14fe58 (absolute value of the high word of the third dword), 0x14be58/0x14ce58/0x14de58 (three words at pointer 0x1600b4) and 0x14ee58 (low word of dword 0x1600bc). Then run the insertion routine 0xc552e when all three words are zero, else 0xc565e, with ESI = the index. */
void append_table_entry_16018a(void)
{
    uint32_t src = g_script_record_world_position;
    uint32_t d0 = EF_U32(src), d1 = EF_U32(src + 4u), d2 = EF_U32(src + 8u);
    uint8_t value = EF_U8(g_script_record_parameters);
    uint32_t idx = g_render_queue_count;
    uint32_t wp;
    uint16_t w0, w1, w2;
    int16_t hi = (int16_t)(d2 >> 16);
    EF_U8(0x00149e58u + idx) = EF_U8(0x001600b8u);
    EF_U8(0x00149658u + idx) = value;
    EF_U8(0x0014a658u + idx) = 0u;
    EF_U32(0x00150e58u + idx * 4u) = d0;
    EF_U32(0x00152e58u + idx * 4u) = d1;
    EF_U32(0x00154e58u + idx * 4u) = d2;
    EF_U32(0x00156e58u + idx * 4u) = g_script_record_parameters;
    EF_U16(0x0014ae58u + idx * 2u) = (uint16_t)(uint32_t)g_script_record_identifier;
    EF_U16(0x0014fe58u + idx * 2u) = (uint16_t)(hi < 0 ? -hi : hi);
    /* Preload all three words here, after the aliasing table writes. */
    wp = g_script_record_rotation;
    w0 = EF_U16(wp);
    w1 = EF_U16(wp + 2u);
    w2 = EF_U16(wp + 4u);
    EF_U16(0x0014be58u + idx * 2u) = w0;
    EF_U16(0x0014ce58u + idx * 2u) = w1;
    EF_U16(0x0014de58u + idx * 2u) = w2;
    EF_U16(0x0014ee58u + idx * 2u) = (uint16_t)g_script_record_page;
    if ((uint16_t)(w0 | w1 | w2) == 0u)
        scale_entry_c552e(g_render_queue_count);
    else
        scale_entry_c565e(g_render_queue_count);
}

/* 0xc469b, 33 bytes. Keep the current view position in 0x1590b4..0x1590bc. */
void save_view_position(void)
{
    EF_U32(0x001590b4u) = (uint32_t)g_scene_input_triplet.x;
    EF_U32(0x001590b8u) = (uint32_t)g_scene_input_triplet.y;
    EF_U32(0x001590bcu) = (uint32_t)g_scene_input_triplet.z;
}

/* 0x16010e, 20 bytes. Signed word at +0x10 of the record found by id. */
int32_t record_word_16010e(uint32_t stack_id)
{
    ef_addr32 record = guest_fn_b3f58_id(stack_id);

    return EF_S16(record + 0x10u);
}
