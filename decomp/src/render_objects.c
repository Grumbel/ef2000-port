/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Objects and faces for the renderer's draw list. */

#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xcf788, 4 bytes. Implicit-register fragment (ESI = record pointer): jumps into 0xcf794, the body of 0xcf78c, with EAX = ESI. Forward the five words of the record at RECORD to cf3a4. */
void draw_line_record(ef_addr32 record)
{
	draw_line_cf3a4(EF_U16(record + 2u), EF_U16(record + 4u), EF_U16(record + 6u), EF_U16(record + 8u), EF_U16(record));
}

/* 0xd2320, 182 bytes. Prepare the shape list of OBJ (list at +0x4c: count, then entry pointers): shift each entry's three coordinates (+0x24, +0x28, +0x2c) by 0x8000, append a copy of the pointer table after the end, and record in the object the index of the entry with the smallest key (+0x1c) at +8, the index of the entry with the largest key (ties broken by +0x18; 0 maps to the count) at +0xc, and the smallest and largest keys at +0x18 and +0x1c. */
void prepare_shape_list_d2320(ef_addr32 obj)
{
    uint32_t list = EF_U32(obj + 0x4cu);
    int32_t count = (int32_t)EF_U32(list);
    int32_t min_key = 0x7fffffff;
    int32_t max_key = (int32_t)0x80000000u;
    int32_t max_lo = (int32_t)0x80000000u;
    int32_t min_idx = 0;
    int32_t max_idx = 0;
    int32_t i;
    for (i = 0; i < count; i++) {
        uint32_t e = EF_U32(list + (uint32_t)(i + 1) * 4u);
        int32_t key;
        EF_U32(e + 0x24u) += 0x8000u;
        EF_U32(e + 0x28u) += 0x8000u;
        EF_U32(e + 0x2cu) += 0x8000u;
        key = (int32_t)EF_U32(e + 0x1cu);
        if (key < min_key) {
            min_key = key;
            min_idx = i;
        }
        if (key >= max_key) {
            if (key > max_key || (int32_t)EF_U32(e + 0x18u) >= max_lo) {
                max_idx = i;
                max_lo = (int32_t)EF_U32(e + 0x18u);
            }
            max_key = key;
        }
        EF_U32(list + (uint32_t)(count + i + 1) * 4u) = e;
    }
    EF_U32(obj + 8u) = (uint32_t)min_idx;
    EF_U32(obj + 0xcu) = (max_idx != 0) ? (uint32_t)max_idx : (uint32_t)count;
    EF_U32(obj + 0x18u) = (uint32_t)min_key;
    EF_U32(obj + 0x1cu) = (uint32_t)max_key;
}

/* 0xd23d8, 162 bytes. Process a render object: count it (0x4209c8), prepare it with 0xd2130 unless 0x158ed8 is set, and when the object is active (flag 8 of +0x2c clear) and its mesh header has at least 3 entries, refresh it (0xd2110 unless flag 1, 0xd2320) and, if the word at +0x1e exceeds the word at +0x1a and the triangle is not clockwise, call the object's handler at +0x20. */
void process_render_object_d23d8(uint32_t obj)
{
    uint32_t mesh;
    g_render_object_count = g_render_object_count + 1u;
    if (EF_U8(0x00158ed8u) == 0u)
        classify_render_bounds_d2130(obj);
    if (EF_U8(obj + 0x2cu) & 8u)
        return;
    if (EF_U16(obj + 0x2cu) & 0x1f0u)
        obj = apply_pending_events_ce944(obj);
    mesh = EF_U32(obj + 0x4cu);
    if (EF_S32(mesh) < 3)
        return;
    g_visible_object_count = g_visible_object_count + 1u;
    if ((EF_U8(obj + 0x2cu) & 1u) == 0u)
        project_object_vertices(obj);
    prepare_shape_list_d2320(obj);
    if ((int16_t)EF_U16(obj + 0x1eu) > (int16_t)EF_U16(obj + 0x1au)) {
        uint32_t tri = (EF_U32(obj + 0xcu) - 1u) * 4u + mesh + 4u;
        if (triangle_is_clockwise_d22d0(tri) == 0u) {
            g_drawn_object_count = g_drawn_object_count + 1u;
            guest_callptr_eax_x(EF_U32(obj + 0x20u), obj);
        }
    }
}

/* 0xd2500, 129 bytes. Implicit-register fragment (ESI = list of object word offsets, ECX = count; params in that order): fill the render object at 0x420970 (member table at 0x4209d0: count, then the object pointers; fields 0x42099c = 1, 0x420974 = 0, 0x4209bc = table, 0x420990 = 0x1016e0, 0x420994 = the dword 0x15b800[byte... dword 0x15918c]); for each listed object (base dword 0x17bf70 + word) clear flag bits 1 and 2 of byte +0x20, AND its flags dword into the render object's flags (+0x2c) and store its pointer in the table; then run 0xd23d8 on the render object. Returns the advanced list pointer (ESI). */
ef_addr32 build_render_list_d2500(uint32_t list, uint32_t count)
{
    uint32_t ro = 0x00420970u, tbl = 0x004209d0u, i, obj, t = tbl;
    EF_U32(tbl) = count;
    g_current_render_object_prepare = 0x001016e0u;
    g_current_render_object_clip_mask = 1u;
    g_current_render_object_flags = 0u;
    g_current_render_object_vertex_list = tbl;
    g_current_render_object_span = EF_U32(0x0015b800u + g_polygon_span_index * 4u);
    if ((int32_t)count > 0) {
        for (i = 0; i < count; i++) {
            obj = g_renderer_vertex_base + EF_U16(list);
            EF_U8(obj + 0x20u) = (uint8_t)(EF_U8(obj + 0x20u) & 0xf9u);
            list += 2u;
            EF_U32(ro + 0x2cu) = EF_U32(ro + 0x2cu) & EF_U32(obj + 0x20u);
            t += 4u;
            EF_U32(t) = obj;
        }
    }
    process_render_object_d23d8(ro);
    return list;
}

/* 0xd2584, 176 bytes. Build the render object at 0x420970 from COUNT vertex indices (word list at LIST, implicit ESI; COUNT in ECX): set dword 0x42099c = 1, the count at 0x4209d0, 0x420974 = 0, the vertex pointer array 0x4209d0 (pointers stored from +4), the callback 0x1016e0 and the shade table entry selected by dword 0x15907c; every vertex (record in the buffer at dword 0x17bf70 indexed by the word) gets flag 4 set and flag 2 cleared, its dword +0x2c set to the shade value 0x15977c[i] >> 8 << 16, and the object's clip mask (+0x2c) is ANDed with the vertex flags. Finishes with 0xd23d8 on the object. Parameters in the order LIST, COUNT. Returns the advanced list pointer (ESI). */
ef_addr32 build_render_object_d2584(ef_addr32 list, uint32_t count)
{
    uint32_t obj = 0x00420970u;
    uint32_t slot = 0x004209d0u;
    int32_t i;
    g_current_render_object_clip_mask = 1u;
    g_current_render_vertex_count = count;
    g_current_render_object_flags = 0u;
    g_current_render_object_vertex_list = slot;
    g_current_render_object_prepare = 0x001016e0u;
    g_current_render_object_span = EF_U32(((g_renderer_shade_mode >> 2) * 4u) + 0x0015b86cu);
    for (i = 0; i < (int32_t)count; i++) {
        uint32_t v = g_renderer_vertex_base + EF_U16(list);
        uint32_t shade = (uint32_t)((int32_t)EF_U32(0x0015977cu + (uint32_t)i * 4u) >> 8);
        EF_U8(v + 0x20u) = (uint8_t)(EF_U8(v + 0x20u) | 4u);
        EF_U8(v + 0x20u) = (uint8_t)(EF_U8(v + 0x20u) & 0xfdu);
        EF_U32(v + 0x2cu) = shade << 16;
        EF_U32(obj + 0x2cu) = EF_U32(obj + 0x2cu) & EF_U32(v + 0x20u);
        list += 2u;
        EF_U32(slot + 4u) = v;
        slot += 4u;
    }
    process_render_object_d23d8(obj);
    return list;
}

/* 0xd2634, 205 bytes. Textured variant of 0xd2584: build the render object at 0x420970 from COUNT vertex indices (word list at LIST, implicit ESI; count in ECX; parameters in the order LIST, COUNT) with the span routine 0xd3cb0 when dword 0x158f0c is set, else 0xff3bc (stored at object +0x24); every vertex gets its texture coordinates (+0x24 / +0x28 = word pair 0x15997c[i] << 9), flag 2 set and flag 4 cleared, and the clip mask is ANDed with the vertex flags. Finishes with 0xd23d8. Returns the advanced list pointer (ESI). */
ef_addr32 build_textured_object_d2634(ef_addr32 list, uint32_t count)
{
    uint32_t obj = 0x00420970u;
    uint32_t slot = 0x004209d0u;
    int32_t i;
    g_current_render_object_clip_mask = 1u;
    g_current_render_object_flags = 0u;
    g_current_render_object_vertex_list = slot;
    g_current_render_vertex_count = count;
    g_current_render_object_prepare = 0x001016e0u;
    EF_U32(obj + 0x24u) = g_renderer_fixed_texture_mode != 0u ? 0x000d3cb0u : 0x000ff3bcu;
    for (i = 0; i < (int32_t)count; i++) {
        uint32_t v = g_renderer_vertex_base + EF_U16(list);
        EF_U32(v + 0x24u) = (uint32_t)EF_U16(0x0015997cu + (uint32_t)i * 4u) << 9;
        EF_U32(v + 0x28u) = (uint32_t)EF_U16(0x0015997eu + (uint32_t)i * 4u) << 9;
        EF_U8(v + 0x20u) = (uint8_t)((EF_U8(v + 0x20u) | 2u) & 0xfbu);
        EF_U32(obj + 0x2cu) = EF_U32(obj + 0x2cu) & EF_U32(v + 0x20u);
        list += 2u;
        EF_U32(slot + 4u) = v;
        slot += 4u;
    }
    process_render_object_d23d8(obj);
    return list;
}

/* 0xd2704, 191 bytes. Implicit-register fragment (ESI = list of object word offsets, ECX = count; params in that order): as 0xd2500 but with the fixed value 0xffdb0 in 0x420994, and each object also gets its fields +0x24 / +0x28 from the word pairs at 0x15997c[4 * i] / 0x15997e[4 * i] shifted left 9, and flag bit 1 set, bit 2 cleared. Returns the advanced list pointer (ESI). */
ef_addr32 build_render_list_d2704(uint32_t list, uint32_t count)
{
    uint32_t ro = 0x00420970u, tbl = 0x004209d0u, i, obj, t = tbl;
    g_current_render_object_clip_mask = 1u;
    g_current_render_object_flags = 0u;
    g_current_render_object_vertex_list = tbl;
    EF_U32(tbl) = count;
    g_current_render_object_prepare = 0x001016e0u;
    g_current_render_object_span = 0x000ffdb0u;
    if ((int32_t)count > 0) {
        for (i = 0; i < count; i++) {
            uint8_t fl;
            obj = g_renderer_vertex_base + EF_U16(list);
            EF_U32(obj + 0x24u) = (uint32_t)EF_U16(0x0015997cu + i * 4u) << 9;
            EF_U32(obj + 0x28u) = (uint32_t)EF_U16(0x0015997eu + i * 4u) << 9;
            fl = (uint8_t)(EF_U8(obj + 0x20u) | 2u);
            EF_U8(obj + 0x20u) = (uint8_t)(fl & 0xfbu);
            EF_U32(ro + 0x2cu) = EF_U32(ro + 0x2cu) & EF_U32(obj + 0x20u);
            list += 2u;
            t += 4u;
            EF_U32(t) = obj;
        }
    }
    process_render_object_d23d8(ro);
    return list;
}

/* Shared body of 0xd2c84 / 0xd2d7c: like 0xd2704 with the coordinate shift 9 when dword 0x158f0c is set (else 0x10) and a caller-chosen handler value in render object +0x24 (0x420994). */
static ef_addr32 build_render_list_shifted(uint32_t list, uint32_t count, uint32_t handler)
{
    uint32_t ro = 0x00420970u, tbl = 0x004209d0u, i, obj, t = tbl;
    uint32_t sh = g_renderer_fixed_texture_mode != 0u ? 9u : 0x10u;
    g_current_render_object_clip_mask = 1u;
    g_current_render_object_flags = 0u;
    g_current_render_object_vertex_list = tbl;
    EF_U32(tbl) = count;
    EF_U32(ro + 0x20u) = 0x001016e0u;
    EF_U32(ro + 0x24u) = handler;
    if ((int32_t)count > 0) {
        for (i = 0; i < count; i++) {
            uint8_t fl;
            obj = g_renderer_vertex_base + EF_U16(list);
            EF_U32(obj + 0x24u) = (uint32_t)EF_U16(0x0015997cu + i * 4u) << sh;
            fl = (uint8_t)(EF_U8(obj + 0x20u) | 2u);
            EF_U32(obj + 0x28u) = (uint32_t)EF_U16(0x0015997eu + i * 4u) << sh;
            EF_U8(obj + 0x20u) = (uint8_t)(fl & 0xfbu);
            list += 2u;
            EF_U32(ro + 0x2cu) = EF_U32(ro + 0x2cu) & EF_U32(obj + 0x20u);
            t += 4u;
            EF_U32(t) = obj;
        }
    }
    process_render_object_d23d8(ro);
    return list;
}

/* 0xd2c84, 245 bytes. Implicit-register fragment (ESI = list of object word offsets, ECX = count; params in that order): build the render list with handler value 0xffe78. Returns the advanced list pointer (ESI). */
ef_addr32 build_render_list_d2c84(uint32_t list, uint32_t count)
{
    return build_render_list_shifted(list, count, 0x000ffe78u);
}

/* 0xd2d7c, 267 bytes. As 0xd2c84 but the handler value is the dword 0x15b884 when dword 0x158f0c is set, else 0x15b888. Returns the advanced list pointer (ESI). */
ef_addr32 build_render_list_d2d7c(uint32_t list, uint32_t count)
{
    return build_render_list_shifted(list, count, g_renderer_fixed_texture_mode != 0u ? EF_U32(0x0015b884u) : EF_U32(0x0015b888u));
}

/* 0xd35b0, 276 bytes. Queue effect object P: reset the build state at 0x420974/0x42099c/0x4209bc/0x4209d0/0x4209d4, clear flag bits 1-2 of P+0x20, then (while fewer than 200 slots are used, counter at 0x17d2c0) fill a 0x6ec-byte slot at 0x486db0: 20 dwords from 0x420970, 12 dwords from P, a double scaled from the int at slot+0x8c, and two value pairs from the node chain at 0x4209bc. Over the limit it reports through the function pointer at 0x132a74. Returns P (ret 4). */
ef_addr32 queue_effect_slot_d35b0(ef_addr32 p)
{
	uint32_t n, i;
	ef_addr32 slot, node;
	uint32_t v;
	int32_t iv;
	double d, scale;

	g_current_render_object_clip_mask = 1u;
	g_current_render_object_flags = 0u;
	g_current_render_object_vertex_list = 0x004209d0u;
	EF_U8(p + 0x20u) = (uint8_t)(EF_U8(p + 0x20u) & 0xf9u);
	g_current_render_vertex_count = 1u;
	EF_U32(0x004209d4u) = p;
	n = EF_U8(0x0017d2c0u);
	if (n >= 0xc8u) {
		guest_callptr3_x(g_gui_error_hook, 0x0018f7e0u, n, 0xc8u);
		return p;
	}
	slot = 0x00486db0u + n * 0x6ecu;
	EF_U8(0x0017d2c0u) = (uint8_t)(n + 1u);
	for (i = 0; i < 20u; i++)
		EF_U32(slot + 0x684u + i * 4u) = EF_U32(0x00420970u + i * 4u);
	EF_U32(slot) = 1u;
	EF_U32(slot + 0x6d4u) = 0x000d37f4u;
	for (i = 0; i < 12u; i++)
		EF_U32(slot + 0x84u + i * 4u) = EF_U32(p + i * 4u);
	EF_U32(slot + 0x6d0u) = slot;
	iv = EF_S32(slot + 0x8cu);
	{
		uint32_t lo = EF_U32(0x0018f80cu), hi = EF_U32(0x0018f810u);
		uint64_t bits = ((uint64_t)hi << 32) | lo, out;
		memcpy(&scale, &bits, 8);
		d = (double)iv * scale;
		memcpy(&out, &d, 8);
		EF_U32(slot + 0x6d8u) = (uint32_t)out;
		EF_U32(slot + 0x6dcu) = (uint32_t)(out >> 32);
	}
	node = EF_U32(g_current_render_object_vertex_list + 4u);
	v = EF_U32(node + 0x18u);
	EF_U32(slot + 0x694u) = v;
	EF_U32(slot + 0x698u) = v;
	node = EF_U32(g_current_render_object_vertex_list + 4u);
	v = EF_U32(node + 0x1cu);
	EF_U32(slot + 0x6e0u) = 1u;
	EF_U32(slot + 0x69cu) = v;
	EF_U32(slot + 0x6a0u) = v;
	EF_U32(slot + 0x6e8u) = g_span_probe_colour;
	return p;
}

/* 0xd36c4, 302 bytes. (ret 4) Allocate the next 0x6ec byte entry (byte counter 0x17d2c0, table 0x486db0, at most 200) for the object s0: clear flag bits 1-2 of byte s0+0x20, set up the scratch state at 0x4209xx, copy 0x50 bytes from 0x420970 to entry+0x684 and 0x30 bytes from s0 to entry+0x84, then fill the entry's links and extents. Over the limit the error handler at 0x132a74 is called. Returns s0. */
uint32_t alloc_object_entry_d36c4(uint32_t s0)
{
	uint32_t i, n;
	ef_addr32 e, q;
	int32_t v;
	uint64_t bits;
	double d, k;

	g_current_render_object_clip_mask = 1u;
	g_current_render_object_flags = 0u;
	g_current_render_object_vertex_list = 0x004209d0u;
	EF_U8(s0 + 0x20u) = (uint8_t)(EF_U8(s0 + 0x20u) & 0xf9u);
	g_current_render_vertex_count = 1u;
	EF_U32(0x004209d4u) = s0;
	n = EF_U8(0x0017d2c0u);
	if ((int32_t)n >= 0xc8) {
		guest_callptr3_x(g_gui_error_hook, 0x0018f814u, n, 0xc8u);
		return s0;
	}
	e = 0x00486db0u + n * 0x6ecu;
	EF_U8(0x0017d2c0u) = (uint8_t)(n + 1u);
	for (i = 0; i < 0x14u; i++)
		EF_U32(e + 0x684u + i * 4u) = EF_U32(0x00420970u + i * 4u);
	EF_U32(e) = 1u;
	EF_U32(e + 0x6d4u) = 0x000d3844u;
	for (i = 0; i < 0xcu; i++)
		EF_U32(e + 0x84u + i * 4u) = EF_U32(s0 + i * 4u);
	EF_U32(e + 0x6d0u) = e;
	v = (int32_t)EF_U32(e + 0x8cu);
	k = 1.0 / 65536.0;
	d = (double)v * k;
	memcpy(&bits, &d, sizeof bits);
	EF_U32(e + 0x6d8u) = (uint32_t)bits;
	EF_U32(e + 0x6dcu) = (uint32_t)(bits >> 32);
	q = EF_U32(g_current_render_object_vertex_list + 4u);
	EF_U32(e + 0x694u) = EF_U32(q + 0x18u);
	q = EF_U32(g_current_render_object_vertex_list + 4u);
	EF_U32(e + 0x698u) = EF_U32(q + 0x18u) + 1u;
	q = EF_U32(g_current_render_object_vertex_list + 4u);
	EF_U32(e + 0x69cu) = EF_U32(q + 0x1cu);
	q = EF_U32(g_current_render_object_vertex_list + 4u);
	EF_U32(e + 0x6e0u) = 4u;
	EF_U32(e + 0x6a0u) = EF_U32(q + 0x1cu) + 1u;
	EF_U32(e + 0x6e8u) = g_span_probe_colour;
	return s0;
}

/* 0xe1570, 337 bytes. Install the draw routine table (dwords 0x136ba0..0x136bc4, code addresses) for the renderer mode in byte 0x13579a: 0, 1 and 2 select three sets of routines (modes 1 and 2 also fill 0x136bb0, mode 2 additionally 0x136bb4/b8), any other mode only sets 0x136ba0 to the default 0xe1568. */
void install_render_table_e1570(void)
{
    switch (g_network_driver_mode) {
    case 0:
        g_comms_start_hook = 0x000ecb84u;
        g_comms_stop_hook = 0x000ecb80u;
        g_comms_shutdown_hook = 0x000ed108u;
        g_comms_send_hook = 0x000ecdf8u;
        g_comms_poll_hook = 0x000ecb8cu;
        EF_U32(0x00136bc4u) = 0x000e156cu;
        EF_U32(0x00136ba0u) = 0x000ed090u;
        break;
    case 1:
        g_comms_start_hook = 0x000e0c40u;
        g_comms_stop_hook = 0x000e0c94u;
        EF_U32(0x00136bb0u) = 0x000e105cu;
        g_comms_shutdown_hook = 0x000e0a90u;
        g_comms_send_hook = 0x000e0e84u;
        g_comms_poll_hook = 0x000e0cc0u;
        EF_U32(0x00136bc4u) = 0x000e156cu;
        EF_U32(0x00136ba0u) = 0x000e0984u;
        break;
    case 2:
        g_comms_start_hook = 0x000e0c40u;
        g_comms_stop_hook = 0x000e0c94u;
        EF_U32(0x00136bb0u) = 0x000e105cu;
        g_comms_shutdown_hook = 0x000e0a64u;
        EF_U32(0x00136bb4u) = 0x000e12d4u;
        EF_U32(0x00136bb8u) = 0x000e0a64u;
        g_comms_send_hook = 0x000e0e84u;
        g_comms_poll_hook = 0x000e0cc0u;
        EF_U32(0x00136bc4u) = 0x000e156cu;
        EF_U32(0x00136ba0u) = 0x000e11fcu;
        break;
    default:
        EF_U32(0x00136ba0u) = 0x000e1568u;
        break;
    }
}

/* 0x8f9e8, 111 bytes. Install the table of nine handler addresses at 0x158f4c. */
void install_handlers_8f9e8(void)
{
    g_renderer_object_handlers[0] = 0x8e0f0u;
    g_renderer_object_handlers[1] = 0x8e1acu;
    g_renderer_object_handlers[2] = 0x8e1fcu;
    g_renderer_object_handlers[3] = 0x8e2b8u;
    g_renderer_object_handlers[4] = 0x8e430u;
    g_renderer_object_handlers[5] = 0x8e374u;
    g_renderer_object_handlers[6] = 0x8e494u;
    g_renderer_object_handlers[7] = 0x8e518u;
    g_renderer_object_handlers[8] = 0x8e584u;
}

/* 0xcf78c, 53 bytes. Draw the line whose colour and end points are in the
 * record at 0x4208e4. */
void draw_current_line(void)
{
    ef_addr32 r = 0x004208e4u;

    draw_line_cf3a4(EF_U16(r + 2u), EF_U16(r + 4u), EF_U16(r + 6u), EF_U16(r + 8u), EF_U16(r));
}
