/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Video mode, palette and the viewport window. */

#include "ef_abi.h"
#include "ef_dos_calls.h"
#include "ef_globals.h"
#include "ef_mem.h"
#ifdef EF_DECOMP_NATIVE
#include "ef_native_menu.h"
#endif

/* 0x757bc, 260 bytes. Blend COUNT palette triples starting at triple START between the palettes FROM and TO into DEST: each 6-bit component becomes (to - from) * T / 50 + from (T is the signed word in EAX); triples of exactly (63, 0, 63) in FROM are left untouched. Sets the palette-dirty byte 0x128548 (registers EAX/EDX/EBX/ECX plus two stack words, ret 8). */
void blend_palette_757bc(int32_t t, uint32_t to, uint32_t from, uint32_t dest, uint32_t count, uint32_t start)
{
    int16_t tt = (int16_t)t;
    int16_t i = (int16_t)start;
    uint16_t n = (uint16_t)count;
    while (n != 0u) {
        uint32_t o = (uint32_t)((int32_t)i * 3);
        uint32_t pf = from + o;
        uint32_t pt = to + o;
        if (!((int8_t)EF_U8(pf) == 0x3f && EF_U8(pf + 1u) == 0u && (int8_t)EF_U8(pf + 2u) == 0x3f)) {
            int32_t c;
            for (c = 0; c < 3; c++) {
                int32_t a = (int8_t)EF_U8(pf + (uint32_t)c);
                int32_t b = (int8_t)EF_U8(pt + (uint32_t)c);
                EF_U8(dest + o + (uint32_t)c) = (uint8_t)(((b - a) * (int32_t)tt / 50 + a) & 0x3f);
            }
        }
        i++;
        n--;
    }
    g_vision_tint_changed = 1u;
}

/* 0x76620, 228 bytes. Set up the view window for the current viewport record (28-byte records at 0x125ad6, index byte 0x12db9e; X = dword +0 high half, Y = dword +0xe high half, both shifted left by byte 0x12b369) over the screen size (width dword 0x15b744, height 0x15b748): set the view origin (0xdc21c), run the box update (0xdc71b), latch the vertical origin (0xce328) and the full-screen box (0xcdf48). */
void setup_viewport_window_76620(void)
{
    uint32_t rec = (uint32_t)g_view_mode * 28u;
    uint32_t w = g_video_width;
    uint32_t sh = g_tactical_display_mode;
    uint32_t x = (uint32_t)((int32_t)EF_U32(0x00125ad6u + rec) >> 16) << sh;
    uint32_t y = (uint32_t)((int32_t)EF_U32(0x00125ae4u + rec) >> 16) << sh;
    set_view_origin_dc21c(y, w - 1u, x, (uint32_t)((int32_t)w >> 1));
    guest_fn_dc71b_x(x, y, 0u, g_video_width - 1u, 0u);
    latch_values_ce328(0u, g_video_width - 1u, 0u, y);
    store_four_dwords_17cf9c(0u, g_video_width - 1u, 0u, g_video_height - 1u);
}

/* 0x767f4, 136 bytes. Reset the 256-entry colour tables: fill 0x1f71e0 with (0x3f, 0, 0x3f), zero the first entry at 0x464060, copy the 256 triples at 0x464060 to 0x1f74e0, set 0x1f88fa to 0x32, 0x425b9c to 0x425b90 - 0x425b94, then expand the table. */
void reset_colour_tables_767f4(void)
{
    int16_t i;
    g_palette_flash_level = 0x32u;
    EF_S32(0x00425b9cu) = EF_S32(0x00425b90u) - EF_S32(0x00425b94u);
    g_current_palette[0] = 0u;
    g_current_palette[1] = 0u;
    g_current_palette[2] = 0u;
    for (i = 0; i < 0x100; i++) {
        uint32_t o = (uint32_t)i * 3u;
        EF_U8(0x001f71e0u + o) = 0x3fu;
        EF_U8(0x001f71e1u + o) = 0u;
        EF_U8(0x001f71e2u + o) = 0x3fu;
    }
    for (i = 0; i < 0x100; i++) {
        uint32_t o = (uint32_t)i * 3u;
        EF_U16(0x001f74e0u + o) = EF_U16(0x00464060u + o);
        EF_U8(0x001f74e2u + o) = EF_U8(0x00464062u + o);
    }
    expand_table_7632c();
}

/* 0xcdb20, 277 bytes. Set up the 320x200 video mode: on the first call read the environment string at 0x18f620, flag the options named 0x18f62c, 0x18f634 and 0x18f644 in the bytes 0x146e48..4a, store the driver word 0xfe700 in 0x15b75c and register the exit handler 0xcdc64. Every call selects mode 0x13 (0xfe710), sets the size words 0x15b744/48 to 320 x 200, applies it with 0xfc39c, picks the draw handlers, points the frame base 0x15b758 at 0xa0000 + the DOS base (option 0x146e4a) or at a fresh 0xfc84-byte block (error 0x18f64c), initialises the work buffers and finally calls the two driver hooks 0x15b750 and 0x15b74c (clearing the screen in between). */
void init_video_mode_cdb20(void)
{
    if (EF_U8(0x0015b75eu) == 0u) {
        uint32_t env;
        EF_U8(0x0015b75eu) = 1u;
        env = getenv_9c858(0x0018f620u);
        if (env != 0u) {
            uppercase_string(env);
            if (guest_strcmp(env, 0x0018f62cu) == 0u)
                g_video_use_sequencer = 1u;
            if (guest_strcmp(env, 0x0018f634u) == 0u)
                g_video_use_alternate_copy = 1u;
            if (guest_strcmp(env, 0x0018f644u) == 0u)
                g_video_direct_render = 1u;
        }
        EF_U16(0x0015b75cu) = (uint16_t)get_video_mode_fe700();
        push_handler_9c3cf(0x000cdc64u);
    }
#ifdef EF_DECOMP_NATIVE
    set_and_check_video_mode_fe710(0x13u);
#else
    guest_fn_fe710_s(0x13u);
#endif
    g_video_width = 0x140u;
    g_video_height = 0xc8u;
    build_row_table_fc39c(0xc8u, 0x140u);
    select_draw_handlers_c3a74();
    if (g_video_direct_render != 0u)
        g_video_frame_buffer = g_runtime_segment_base + 0xa0000u;
    if (g_video_frame_buffer == 0u) {
        g_video_frame_buffer = guest_fn_c3f70(0xfc84u);
        if (g_video_frame_buffer == 0u)
            guest_callptr1_x(g_gui_error_hook, 0x0018f64cu);
    }
    init_work_buffers_c3770();
    guest_callptr_eax_x(g_video_prepare_callback, 0u);
    clear_buffer_dc2c0();
    guest_callptr_eax_x(g_video_present_callback, 0u);
}

/* 0xdc2e0, 49 bytes. Wait for the vertical retrace: poll the VGA status port 0x3da (at most 100000 reads each) until the display-enable bit (1) clears and then until the retrace bit (8) is set. */
void wait_vsync_dc2e0(void)
{
    int32_t n = 100000;
    do {
        if ((guest_inp_x(0x3dau) & 1u) == 0u)
            break;
        n--;
    } while (n > 0);
    n = 100000;
    do {
        if ((guest_inp_x(0x3dau) & 8u) != 0u)
            break;
        n--;
    } while (n > 0);
}

/* 0xe40e4, 161 bytes. Allocate (once) the pattern buffer of ([0x15f93c] << 8) + 0x200 bytes, align it to 256 bytes (0x15b958) and fill consecutive runs of it with the values 1, 2, 3, ... whose lengths are the bytes of the list at 0x431ed0 (terminated by a zero). */
void init_pattern_buffer_e40e4(void)
{
    uint32_t p;
    uint32_t i;
    if (EF_U32(0x0015f93cu) == 0u) {
        EF_U8(0x00431ed0u) = 0xffu;
        EF_U32(0x0015f93cu) = 1u;
    }
    if (EF_U32(0x0015f940u) == 0u) {
        uint32_t block = tail_jump_c3f70((EF_U32(0x0015f93cu) << 8) + 0x200u);
        EF_U32(0x0015f940u) = block;
        if (block == 0u)
            guest_callptr1_x(g_gui_error_hook, 0x00190af0u);
        EF_U32(0x0015b958u) = (EF_U32(0x0015f940u) + 0xffu) & 0xffffff00u;
    }
    p = EF_U32(0x0015b958u);
    if (EF_U8(0x00431ed0u) == 0u)
        return;
    i = 0u;
    for (;;) {
        uint8_t next;
        fill_bytes_b3fb0(p, i + 1u, EF_U8(0x00431ed0u + i));
        p += EF_U8(0x00431ed0u + i);
        next = EF_U8(0x00431ed1u + i);
        i++;
        if (next == 0u)
            break;
    }
}

/* 0xe4188, 220 bytes. One-time setup of the pattern display: set view origin, latch/patch the 320x200 span, reset runtime state, load the default pattern file at 0x190b0c and init the pattern buffer. */
void init_pattern_display_e4188(void)
{
	ef_addr32 name = 0x190b0cu;
	if (EF_U8(0x15f930u) == 0)
		push_handler_9c3cf(0xe42d8u);
	set_view_origin_dc21c(0xc7u, 0x13fu, 0x63u, 0x9fu);
	latch_values_ce328(0u, 0x13fu, 0u, 0xc7u);
	patch_span_dc71b(0x63u, 0xc7u, 0u, 0x13fu, 0u);
	store_four_dwords_17cf9c(0u, 0x13fu, 0u, 0xc7u);
	update_view_scale_dc314();
	EF_U32(0x15b268u) = 0xc58ccu;
	init_arena_e29a0();
	g_shape_count = 0;
	init_runtime_globals_9d834();
	EF_U32(0x15f938u) = 0;
	reset_handler_cd6fc();
	fill_bytes_b3fb0(0x431ef0u, 0xffffffffu, 0xc8u);
	set_pointer_e3c60();
	EF_U8(0x15f930u) = 1;
	if (name != 0 && EF_U8(name) != 0)
		load_pattern_file_e4010(name);
	init_pattern_buffer_e40e4();
}

/* 0xf2660, 264 bytes. Load the palette pair for the page named EAX. Builds the file name (default path 0x9c980 plus the separator 0x1918c4 when the path is not empty plus the name), and if the file exists (hook 0x132ab4) reads it into 0x464060 with the load hook 0x132ab8, otherwise 0x464063..0x464065 are set to 0xff; bytes 0x464060..0x464062 are cleared in any case. Then the name is split (0xe7fc0) and rebuilt (0xe80d0) with the extension 0x1918d8 after the second default path (separator 0x1918d0), and when that file exists it is loaded into 0x433f34 and dword 0x433f30 is set to 1. */
void load_page_palette_f2660(ef_addr32 name)
{
	uint8_t b[0x12c];
	ef_addr32 base = ef_guest_address(b);

	build_default_path_9c980(base);
	if (b[0] != 0u)
		strcat_9ca57(base, 0x001918c4u);
	strcat_9ca57(base, name);
	if (guest_callptr_eax_ret_x(g_resource_size_hook, base) != 0u) {
		guest_callptr_eaxedx_x(g_resource_load_hook, base, 0x00464060u);
	} else {
		g_current_palette[3] = 0xffu;
		g_current_palette[4] = 0xffu;
		g_current_palette[5] = 0xffu;
	}
	g_current_palette[0] = 0u;
	g_current_palette[1] = 0u;
	g_current_palette[2] = 0u;
	build_default_path_9c980(base);
	if (b[0] != 0u)
		strcat_9ca57(base, 0x001918d0u);
	strcat_9ca57(base, name);
	split_path_e7fc0(base, base + 0x128u, base + 0x90u, base + 0x114u, base + 0x120u);
	make_path_e80d0(base, base + 0x128u, base + 0x90u, base + 0x114u, 0x001918d8u);
	if (guest_callptr_eax_ret_x(g_resource_size_hook, base) != 0u) {
		guest_callptr_eaxedx_x(g_resource_load_hook, base, 0x00433f34u);
		EF_U32(0x00433f30u) = 1u;
	}
}

/* 0xfe700, 14 bytes. BIOS get video mode (int 10h, AH = 0xf): returns the current mode number in AL (EBX, ESI and EDI are preserved). */
uint32_t get_video_mode_fe700(void)
{
#ifdef EF_DECOMP_NATIVE
    return native_video_bios(0xf00u) & 0xffu;
#else
    uint32_t in[7];
    uint32_t out[7];
    uint8_t sregs[12];
    segread_9be0d((uint32_t)(uintptr_t)sregs);
    in[0] = 0x0f00u;
    in[1] = 0u;
    in[2] = 0u;
    in[3] = 0u;
    in[4] = 0u;
    in[5] = 0u;
    in[6] = 0u;
    guest_dos_int_x(0x10u, (uint32_t)(uintptr_t)in, (uint32_t)(uintptr_t)out, (uint32_t)(uintptr_t)sregs);
    return out[0] & 0xffu;
#endif
}

/* 0xfe710, 31 bytes. Set the BIOS video mode MODE (int 10h) and read it back (AH = 0xf): returns 1 when the mode now equals the requested low byte, else 0. Stack argument (ret 4). */
uint32_t set_and_check_video_mode_fe710(uint32_t mode)
{
    uint32_t out[7];
#ifdef EF_DECOMP_NATIVE
    native_video_bios(mode);
    out[0] = native_video_bios(0xf00u);
#else
    run_dos_int_ex(0x10u, mode, 0u, 0u, 0u, out);
    run_dos_int_ex(0x10u, 0x0f00u, 0u, 0u, 0u, out);
#endif
    return ((out[0] - mode) & 0xffu) == 0u ? 1u : 0u;
}

/* Original 0x76370 (688 bytes). Palette fade/tint update for the current
 * screen mode (byte 0x12db9e); returns the blend factor (nominally 25). */
int32_t update_screen_palette_76370(uint32_t xIndex, uint32_t yIndex)
{
    int32_t a = EF_S32(0x00142e06u + ((xIndex & 0xffffu) >> 3) * 2u) >> 31;
    int32_t b = EF_S32(0x00142e06u + ((yIndex & 0xffffu) >> 3) * 2u) >> 31;
    int32_t factor = (int32_t)((int16_t)a * (int32_t)(int16_t)b) / 0x19 + 0x19;
    uint8_t mode, slot;

    if (EF_U8(0x001f88eau) != g_view_mode)
        g_vision_tint_changed = 1u;
    if ((int16_t)factor != EF_S16(0x0012855cu) || g_vision_tint_changed != 0u) {
        EF_U16(0x0012855cu) = (uint16_t)factor;
        EF_U16(0x001f88eau) = (uint16_t)g_view_mode;
    }
    blend_palette_757bc((int16_t)factor, 0x001f74e0u, 0x001f71e0u, 0x001f74e0u, 0x100u, 0u);
    if (g_palette_flash_level != 0u) {
        blend_palette_758c0(g_palette_flash_level, 0x001f74e0u, 0x001f74e0u, 0x3fu, 0x3fu, 0x3fu);
        g_palette_flash_level = (uint8_t)(g_palette_flash_level + 1u);
        if (g_palette_flash_level > 0x32u)
            g_palette_flash_level = 0u;
    }
    mode = g_view_mode;
    if (mode == 0x0cu || (mode >= 0x12u && mode <= 0x16u) || mode == 0x1bu || mode == 0x20u ||
        mode == 0x29u || mode == 0x30u || mode == 0x35u || mode == 0x36u || mode == 0x46u ||
        mode == 0x47u) {
        slot = g_vision_fade_mode;
        if (slot == 1u) {
            claim_ui_slot_801e4(0x41, 1u, 0u);
            blend_palette_758c0((uint16_t)g_vision_fade[1], 0x001f74e0u,
                                0x001f74e0u, 0x3fu, 0u, 0u);
        } else if (slot == 2u) {
            claim_ui_slot_801e4(0x41, 1u, 0u);
            blend_palette_758c0((uint16_t)g_vision_fade[0], 0x001f74e0u,
                                0x001f74e0u, 0u, 0u, 0u);
        }
    }
    mode = g_view_mode;
    if (mode == 0x10u || mode == 0x21u) {
        if (g_alternate_palette_active == 0u) {
            apply_palette_d663c(0x00425190u);
            g_alternate_palette_active = 1u;
        }
        return factor;
    }
    if ((g_campaign_render_flags & 0x80u) != 0u && g_map_grid_shown != 0u &&
        g_scene_transition_flags == 0u &&
        (mode == 0x12u || mode == 0x0cu || mode == 0x13u || mode == 0x14u || mode == 0x36u ||
         mode == 0x15u || mode == 0x16u || mode == 0x29u || mode == 0x18u)) {
        if (g_alternate_palette_active == 0u) {
            apply_palette_d663c(0x00425190u);
            g_alternate_palette_active = 1u;
        }
        return factor;
    }
    if (g_vision_tint_changed != 0u) {
        fade_palette_76948();
        apply_palette_d663c(0x001f74e0u);
        g_vision_tint_changed = 0u;
        g_alternate_palette_active = 0u;
        return factor;
    }
    if (g_alternate_palette_active != 0u) {
        apply_palette_d663c(0x001f74e0u);
        g_vision_tint_changed = 0u;
        g_alternate_palette_active = 0u;
    }
    return factor;
}

/* 0xe4264, 116 bytes. Reset the engine state unless already in state 0 or 2. */
void reset_engine_e4264(void)
{
    uint8_t state = EF_U8(0x0015f930u);

    if (state == 0 || state == 2)
        return;
    if (EF_U32(0x001590a4u) != 0)
        EF_U32(0x001590a4u) = 0;
    EF_U32(0x0015f90cu) = 0;
    reset_parser_state_9d938();
    reset_buffer_e2a1c();
    update_ring_b3d74();
    free_table_blocks_cd7a0();
    guest_fn_b3fb0(0x00431ef0u, 0xff, 0xc8);
    g_shape_count = 0;
    EF_U32(0x0015f938u) = 0;
    EF_U8(0x0015f930u) = 2;
}

/* 0xcdc64, 40 bytes. Re-apply the stored video mode if it differs from the current one. */
void restore_video_mode_cdc64(void)
{
    guest_fn_cdc38_w();
    if ((uint16_t)guest_fn_fe700_w() != EF_U16(0x0015b75cu))
        guest_fn_fe710_s(EF_S16(0x0015b75cu));
}
