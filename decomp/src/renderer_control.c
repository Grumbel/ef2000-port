/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Handler stack, setup and view shift of the shape renderer. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#ifndef EF_DECOMP_NATIVE
extern uint16_t g_renderer_handler_stack;
extern uint8_t g_render_queue_kind;
extern ef_addr32 g_renderer_handler_table;
#endif

/* 0xc425a. Start the shared drain at the current top of the stack. */
uint32_t run_handler_stack_c425a(void)
{
    return drain_renderer_handler_stack_c4281(
        ef_guest_address(&g_renderer_handler_stack) + 2u * g_renderer_handler_count);
}

/* 0xc4281. Drain the handler stack from the supplied cursor. Handler kinds
 * are byte offsets into the address table. The callback takes the slot
 * index in ESI and the kind in EBX and may clobber all general registers. */
ef_addr32 drain_renderer_handler_stack_c4281(ef_addr32 cursor)
{
    ef_addr32 base = ef_guest_address(&g_renderer_handler_stack);
    ef_addr32 kinds = ef_guest_address(&g_render_queue_kind);
    ef_addr32 handlers = ef_guest_address(&g_renderer_handler_table);

    while (cursor != base) {
        uint16_t index;
        uint8_t kind;

        cursor -= 2u;
        index = EF_U16(cursor);
        kind = EF_U8(kinds + index);
        guest_callptr_ebxesi_x(EF_U32(handlers + kind), kind, index);
    }
    return cursor;
}

/* 0xc4310, 99 bytes. Map a code address to its replacement handler; unmatched addresses are recorded and routed to 0xc4377. */
uint32_t remap_handler_c4310(uint32_t eax)
{
    uint32_t r;

    if (eax == 0xc5a02u || eax == 0xc5a2eu)
        return 0xc5a53u;
    if (eax == 0xc5a7cu || eax == 0xc5aa8u)
        return 0xc5acdu;
    if (eax == 0xc6834u)
        return 0xc6846u;
    r = alias_code_address_fd404(eax);
    if (r != eax)
        return r;
    r = map_address_fddd2(eax);
    if (r != eax)
        return r;
    r = remap_address_d5c84((int32_t)eax);
    if (r != eax)
        return r;
    EF_U32(0x159068) = eax - 0xc428du;
    return 0xc4377u;
}

/* 0xc4412, 121 bytes. Renderer setup (ret 4): VALUE (stack, byte) is stored in bytes 0x159138 and 0x15908a; the immediate operands of three self-patched instructions at 0xc6438, 0xc6497 and 0xc64e5 are set to 0x15913a and the eight dwords 0x159160, 0x159164, 0x15916c, 0x159170, 0x159178, 0x15917c, 0x159184 and 0x159188 to 0xd2500. */
void setup_renderer_tables_c4412(uint32_t value)
{
	EF_U32(0x000c6438u) = 0x0015913au;
	EF_U32(0x000c6497u) = 0x0015913au;
	EF_U32(0x000c64e5u) = 0x0015913au;
	g_renderer_colour = (uint8_t)value;
	EF_U8(0x0015908au) = (uint8_t)value;
	EF_U32(0x0015916cu) = 0x000d2500u;
	EF_U32(0x00159178u) = 0x000d2500u;
	EF_U32(0x00159170u) = 0x000d2500u;
	EF_U32(0x0015917cu) = 0x000d2500u;
	EF_U32(0x00159184u) = 0x000d2500u;
	EF_U32(0x00159188u) = 0x000d2500u;
	g_polygon_hook = 0x000d2500u;
	EF_U32(0x00159164u) = 0x000d2500u;
}

/* 0xc4565, 183 bytes. Implicit-register fragment (ESI is an in/out pointer): save ESP at 0x159064, copy the camera state words and the 3x3 matrix 0x1590c0 to its shadow at 0x159108, rotate the zero vector with 0xc4755 storing the results into the code immediates 0xc8c3f/0xc8c4b/0xc8c56 (high word of the third also to 0x15912c), then dispatch the word at ESI like 0xc5e56 and return the handler address. */
uint32_t setup_rotation_c4565(uint32_t *esi)
{
	int32_t out[3];
	uint32_t i;

	g_texture_shade_page = g_texture_remap_base;
	g_object_polygon_hook = g_polygon_hook;
	EF_U32(0x159174u) = EF_U32(0x15916cu);
	EF_U32(0x159180u) = EF_U32(0x159178u);
	for (i = 0; i < 9u; i++) {
		EF_U32(0x159108u + 4u * i) = EF_U32(0x1590c0u + 4u * i);
	}
	rotate_camera_vector(0, 0, 0, out);
	g_renderer_translate_x_operand = (uint32_t)out[0];
	g_renderer_translate_y_operand = (uint32_t)out[1];
	g_renderer_detail_operand = (uint32_t)out[2];
	g_shape_detail_distance = (int16_t)((uint32_t)out[2] >> 16);
	return dispatch_word_c5e56(esi);
}

/* 0xc4654, 44 bytes. Stack (ret 0xc): store the three arguments in dwords 0x1590b0 (first), 0x1590ac (second), 0x1590a8 (third) and build the rotation matrix from them (0xe7a7c: EBX third, ESI second, EDI first). */
void set_params_and_run_c4654(uint32_t a, uint32_t b, uint32_t c)
{
    g_renderer_pitch = c;
    g_renderer_heading = b;
    g_renderer_roll = a;
    build_rotation_matrix_e7a7c(c, b, a);
}

/* 0xc5372, 27 bytes. Implicit-register fragment (EBX is an in/out pointer): byte-swap the word at EBX. Returns 1 when the swapped word is 0xc0 (the original then jumps back and stores nothing), otherwise stores it, advances EBX by 2 and returns 0. */
uint32_t swap_word_c5372(uint32_t *ebx)
{
	uint32_t v = EF_U16(*ebx);

	v = ((v & 0xffu) << 8) | (v >> 8);
	if (v == 0xc0u)
		return 1u;
	EF_U16(*ebx) = (uint16_t)v;
	*ebx += 2u;
	return 0u;
}

/* 0xc6800, 11 bytes. Implicit-register fragment (EAX, EDX, EBX pass through unchanged to the callee): call the function pointer at 0x159158 with ECX = 1; the code after it belongs to the next routine. */
void call_hook_159158_c6800(uint32_t eax, uint32_t edx, uint32_t ebx)
{
	guest_callptr4_x(g_renderer_vertex_hook, eax, edx, ebx, 1u);
}

/* 0xc8720, 57 bytes. Implicit-register fragment (ESI is an in/out stream pointer, advanced by 8; returns the handler address). Set the view shift from the signed words at ESI and ESI+2 (second word first), run dispatch_relative_c5f08 on a copy of ESI past them (result discarded), then set the view shift again from the negated words and return the handler at 0x15b270 plus the signed word at ESI+6. */
uint32_t set_view_shift_pair_c8720(uint32_t *esi)
{
	uint32_t p = *esi;
	int32_t a = (int16_t)EF_U16(p);
	int32_t b = (int16_t)EF_U16(p + 2u);
	uint32_t q = p + 4u;
	int32_t op;

	set_view_shift_dc334((uint32_t)b, (uint32_t)a);
	(void)dispatch_relative_c5f08(&q);
	set_view_shift_dc334((uint32_t)-b, (uint32_t)-a);
	op = (int16_t)EF_U16(p + 6u);
	*esi = p + 8u;
	return EF_U32(0x15b270u + (uint32_t)op);
}

/* 0xdc334, 26 bytes. (ret 8: x shift, y shift) Patch the view shift with 0xdc34e (AL = y arg... second stack arg, BL = first stack arg), then rebuild the clip planes with 0xce354. */
void set_view_shift_dc334(uint32_t a, uint32_t b)
{
	patch_view_shift_dc34e(b, a);
	rebuild_clip_planes_ce354();
}

/* 0xdc34e, 135 bytes. Implicit-register fragment (AL = x shift, BL = y shift, both signed): patch the immediate bytes of the self-modifying code at 0xc682c, 0xc5a77, 0xc5aa3, 0xc59fd, 0xc5a29, 0xdc5e8, 0xdc620, 0x164660, 0x164664, 0xc738b, 0xc73a0, 0x15c090 and 0x15c0a4 by AL/BL (add or sub as the original does), then shift the scale dwords 0x15bdd4 by AL and 0x15bdd8 by BL (left when positive, right when negative). */
void patch_view_shift_dc34e(uint32_t al_in, uint32_t bl_in)
{
	uint8_t al = (uint8_t)al_in;
	uint8_t bl = (uint8_t)bl_in;
	int8_t n;

	EF_U8(0x000c682cu) = (uint8_t)(EF_U8(0x000c682cu) + al);
	EF_U8(0x000c5a77u) = (uint8_t)(EF_U8(0x000c5a77u) - al);
	EF_U8(0x000c5aa3u) = (uint8_t)(EF_U8(0x000c5aa3u) - bl);
	EF_U8(0x000c59fdu) = (uint8_t)(EF_U8(0x000c59fdu) - al);
	EF_U8(0x000c5a29u) = (uint8_t)(EF_U8(0x000c5a29u) - bl);
	EF_U8(0x000dc5e8u) = (uint8_t)(EF_U8(0x000dc5e8u) - al);
	EF_U8(0x000dc620u) = (uint8_t)(EF_U8(0x000dc620u) - bl);
	g_projection_shift_x = (uint8_t)(g_projection_shift_x + al);
	g_projection_shift_y = (uint8_t)(g_projection_shift_y + bl);
	EF_U8(0x000c738bu) = (uint8_t)(EF_U8(0x000c738bu) - al);
	EF_U8(0x000c73a0u) = (uint8_t)(EF_U8(0x000c73a0u) - bl);
	EF_U8(0x0015c090u) = (uint8_t)(EF_U8(0x0015c090u) - al);
	EF_U8(0x0015c0a4u) = (uint8_t)(EF_U8(0x0015c0a4u) - bl);

	n = (int8_t)al;
	if (n < 0) {
		while (n != 0) { EF_U32(0x0015bdd4u) >>= 1; n++; }
	} else {
		while (n != 0) { g_view_scale_x <<= 1; n--; }
	}
	n = (int8_t)bl;
	if (n < 0) {
		while (n != 0) { EF_U32(0x0015bdd8u) >>= 1; n++; }
	} else {
		while (n != 0) { g_view_scale_y <<= 1; n--; }
	}
}

/* 0xdc71b, 73 bytes. (ret 0x14: a, b, c, d, e) Patches 16-bit immediates in the code at 0xdc717 (= b), 0xdc719 (= b - c + 1), 0xdc715 (= c), 0xdc6ff and 0xdc63e (= a), 0xdc6bc and 0xdc606 (= (d + e) >> 1, arithmetic). */
void patch_span_dc71b(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e)
{
	EF_U16(0xdc717u) = (uint16_t)b;
	EF_U16(0xdc719u) = (uint16_t)(b - c + 1u);
	EF_U16(0xdc715u) = (uint16_t)c;
	EF_U16(0xdc6ffu) = (uint16_t)a;
	EF_U16(0xdc63eu) = (uint16_t)a;
	EF_U16(0xdc6bcu) = (uint16_t)((int16_t)(d + e) >> 1);
	EF_U16(0xdc606u) = (uint16_t)((int16_t)(d + e) >> 1);
}

/* 0xc39ac, 68 bytes. Latch the view scroll and leave the pending-scroll mode. */
void leave_scroll_mode_c39ac(void)
{
    g_raster_framebuffer = g_video_frame_target;
    if (EF_U8(0x00146e4bu) == 0)
        return;
    EF_U8(0x00146e4bu) = 0;
    EF_U8(0x0041f3ecu) = 0;
    g_texture_remap_base = g_colour_table_base;
    g_world_remap_table = g_colour_table_base;
    build_row_table_fc39c(g_video_height, g_video_width);
}

/* 0xc39f0, 54 bytes. Enter the pending-scroll mode with the given latch value. */
void enter_scroll_mode_c39f0(uint32_t value, uint32_t width, uint32_t height)
{
    uint32_t base = g_colour_table_base + 0x4000u;

    EF_U8(0x00146e4bu) = 1;
    g_texture_remap_base = base;
    g_world_remap_table = base;
    g_raster_framebuffer = value;
    EF_U8(0x0041f3ecu) = 1;
    build_row_table_fc39c(height, width);
}

/* 0xc3a74, 79 bytes. Choose the drawing handlers from two mode flags. */
void select_draw_handlers_c3a74(void)
{
    g_video_present_callback = 0x000c3f1cu;
    g_video_prepare_callback = 0x000c399cu;
    g_video_copy_callback = 0x000e9a24u;
    if (g_video_use_alternate_copy != 0)
        g_video_copy_callback = 0x000fc3d0u;
    if (g_video_direct_render != 0)
        g_video_present_callback = 0x000c3a70u;
}

/* 0xc448b, 191 bytes. Install the graphics dispatch pointers (including the patched code words). */
void install_graphics_dispatch_c448b(void)
{
    g_renderer_shade_mode = 0;
    EF_U32(0x000c6438u) = 0x0015908au;
    EF_U32(0x000c6497u) = 0x00159138u;
    EF_U32(0x000c64e5u) = 0x00159138u;
    EF_U32(0x0015916cu) = 0x000d2584u;
    EF_U32(0x00159178u) = 0x000d2634u;
    EF_U32(0x00159170u) = 0x000d2584u;
    EF_U32(0x0015917cu) = 0x000d2634u;
    EF_U32(0x00159184u) = 0x000d2a7cu;
    EF_U32(0x00159188u) = 0x000d2d7cu;
    g_polygon_hook = 0x000d2500u;
    EF_U32(0x00159164u) = 0x000d2500u;
    g_renderer_vertex_hook = 0x000c64d0u;
    EF_U32(0x0015915cu) = 0x000c6482u;
    EF_U32(0x0015b434u) = 0x000c660cu;
    EF_U32(0x0015b438u) = 0x000c669cu;
    EF_U32(0x0015b43cu) = 0x000c672cu;
    EF_U32(0x0015b32cu) = 0x000c6d64u;
    g_renderer_vertex_base = 0x00164870u;
    guest_fn_d1f88_x();
}

/* 0xc58cc, 38 bytes. Reset three clip bounds; both stack arguments are ignored. */
void reset_clip_bounds_c58cc(uint32_t stack_a, uint32_t stack_b)
{
    (void)stack_a;
    (void)stack_b;
    EF_U32(0x0015b258u) = 0;
    EF_U32(0x0015b25cu) = 0x7fff;
    EF_U32(0x0015b260u) = 0;
}

/* 0xdc3d5, 91 bytes. Reset the scale factors and the patched shift counts to 8. */
void reset_scale_dc3d5(void)
{
    g_view_scale_x = 0x100;
    g_view_scale_y = 0x100;
    EF_U8(0x000c5a77u) = 8;
    EF_U8(0x000c5aa3u) = 8;
    EF_U8(0x000c59fdu) = 8;
    EF_U8(0x000c5a29u) = 8;
    EF_U8(0x000dc5e8u) = 8;
    EF_U8(0x000dc620u) = 8;
    g_projection_shift_x = 8;
    g_projection_shift_y = 8;
    EF_U8(0x000c738bu) = 8;
    EF_U8(0x000c73a0u) = 8;
    EF_U8(0x0015c090u) = 8;
    EF_U8(0x0015c0a4u) = 8;
    EF_U8(0x000c682cu) = 8;
}
