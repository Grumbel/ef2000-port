/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Commands and scripts of the front end. */

#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#ifdef EF_DECOMP_NATIVE
#include "ef_native_config.h"
#include "ef_native_menu.h"
#endif

/* 0xa80b0, 308 bytes. Expand the %NAME placeholders of the text at TEXT (EAX) in place: copy characters to a 0x50-byte work buffer and, at every '%', read the word up to the next blank (upper-cased with 0xe7835), look it up in the 0x15-byte name table at 0x419218 (count word 0x4194c4, compared with 0xa4380) and append its value: the string pointer at dword table 0x418708 for entries whose byte 0x41948e is 1, otherwise the number formatted with 0x18d664. An unknown name is reported (through 0x132a74 with 0x18d634 when byte 0x1371f9 is set) or replaced by the text 0x18d658. The result is copied back over TEXT; returns its length. */
uint32_t expand_placeholders_a80b0(ef_addr32 text)
{
#ifdef EF_DECOMP_NATIVE
    /* Literal lines already contain the complete result. Substitution
     * needs the script variables and guest formatter. */
    uint32_t length = 0;
    while (EF_U8(text + length)) {
        if (EF_U8(text + length) == '%')
            native_menu_boundary(0xa80b0u);
        ++length;
    }
    return length;
#else
    char L[0x74];
    uint32_t l = (uint32_t)(uintptr_t)L;
    uint32_t in = 0u;
    int16_t out = 0;
    int16_t cx;
    uint32_t si;
    uint8_t c;
    memset(L, 0, sizeof(L));
    for (;;) {
        c = EF_U8(text + (uint32_t)(int32_t)(int16_t)in);
        if (c == 0u)
            break;
        if (c != 0x25u) {
            in++;
            L[(int16_t)out] = (char)c;
            out++;
            continue;
        }
        in++;
        L[(int16_t)out] = 0;
        si = 0u;
        for (;;) {
            c = EF_U8(text + (uint32_t)(int32_t)(int16_t)in);
            if (c == 0x20u || c == 0u)
                break;
            c = (uint8_t)to_lower_ascii(c);
            in++;
            L[0x50 + (int16_t)si] = (char)c;
            si++;
        }
        L[0x50 + (int16_t)si] = 0;
        cx = 0;
        while (guest_strcmp(l + 0x50u, 0x00419218u + (uint32_t)((int32_t)cx * 0x15)) != 0u
               && cx < g_parser_variable_count)
            cx++;
        if (cx >= g_parser_variable_count) {
            if (g_script_condition_automatic != 0u) {
                (void)guest_sprintf_a4342(l, 0x0018d634u, l + 0x50u);
                guest_callptr1_x(g_gui_error_hook, l);
            } else {
                (void)strcat_9ca57(l, 0x0018d658u);
            }
        } else if (EF_U8(0x0041948eu + (uint32_t)(int32_t)cx) == 1u) {
            (void)strcat_9ca57(l, EF_U32(0x00418708u + (uint32_t)((int32_t)cx * 4)));
        } else {
            (void)guest_sprintf_a4342(l + 0x68u, 0x0018d664u, EF_U32(0x00418708u + (uint32_t)((int32_t)cx * 4)));
            (void)strcat_9ca57(l, l + 0x68u);
        }
        out = (int16_t)strlen_ds(l);
    }
    L[(int16_t)out] = 0;
    copy_string_9d749(text, l);
    return strlen_ds(text);
#endif
}

/* 0xa94e4, 321 bytes. Advance the playlist LIST (flag array at +0xe, entry count word +8, played count word +0xa, sequential flag byte +0xd, pending-track word +0x12): when byte 0x1371ff is 0 and a track is pending, step to it (0xa9490) and clear the request; otherwise pick the next entry - the first unplayed one in sequential mode, else a random unplayed one (five random tries, then a linear scan) with the last remaining one chosen directly - mark it played, and once every entry has been played clear all the flags and the counter. */
void advance_playlist_a94e4(uint32_t list)
{
    uint32_t flags, i;
    int16_t idx;
    if (g_parser_state_1371ff == 0u && EF_U16(list + 0x12u) != 0u) {
        step_list_cursor_a9490(list, (int16_t)(EF_U16(list + 0x12u) - 1u));
        EF_U16(list + 0x12u) = 0u;
        return;
    }
    if (EF_U8(list + 0xdu) != 0u) {
        i = 0u;
        while (EF_U8(EF_U32(list + 0xeu) + (uint32_t)(int32_t)(int16_t)i) != 0u)
            i++;
        idx = (int16_t)i;
        step_list_cursor_a9490(list, idx);
        EF_U8(EF_U32(list + 0xeu) + (uint32_t)(int32_t)idx) = 1u;
        EF_U16(list + 0xau) = (uint16_t)(EF_U16(list + 0xau) + 1u);
        if (EF_U16(list + 0xau) == EF_U16(list + 8u)) {
            if ((int16_t)EF_U16(list + 8u) > 0) {
                i = 0u;
                do {
                    EF_U8(EF_U32(list + 0xeu) + (uint32_t)(int32_t)(int16_t)i) = 0u;
                    i++;
                } while ((int16_t)i < (int16_t)EF_U16(list + 8u));
            }
            EF_U16(list + 0xau) = 0u;
        }
        return;
    }
    if ((int32_t)(int16_t)EF_U16(list + 0xau) == (int32_t)(int16_t)EF_U16(list + 8u) - 1) {
        i = 0u;
        while (EF_U8(EF_U32(list + 0xeu) + (uint32_t)(int32_t)(int16_t)i) != 0u)
            i++;
        step_list_cursor_a9490(list, (int16_t)i);
        if ((int16_t)EF_U16(list + 8u) > 0) {
            i = 0u;
            do {
                EF_U8(EF_U32(list + 0xeu) + (uint32_t)(int32_t)(int16_t)i) = 0u;
                i++;
            } while ((int16_t)i < (int16_t)EF_U16(list + 8u));
        }
        EF_U16(list + 0xau) = 0u;
        return;
    } else {
        uint32_t tries = 0u, r;
        flags = EF_U32(list + 0xeu);
        do {
            r = (uint32_t)random_scaled((int16_t)EF_U16(list + 8u));
            tries++;
            if (EF_U8(EF_U32(list + 0xeu) + (uint32_t)(int32_t)(int16_t)r) == 0u)
                break;
        } while ((int16_t)tries < 6);
        if ((int16_t)tries >= 6) {
            do {
                r++;
                if ((int16_t)r >= (int16_t)EF_U16(list + 8u))
                    r = 0u;
            } while (EF_U8(EF_U32(list + 0xeu) + (uint32_t)(int32_t)(int16_t)r) != 0u);
        }
        (void)flags;
        idx = (int16_t)r;
        step_list_cursor_a9490(list, idx);
        EF_U8(EF_U32(list + 0xeu) + (uint32_t)(int32_t)idx) = 1u;
        EF_U16(list + 0xau) = (uint16_t)(EF_U16(list + 0xau) + 1u);
    }
}

/* 0xa9694, 143 bytes. Evaluate up to three variable conditions of a script record (index, operator, value triples at +0, +0xa, +0x14); the first that holds triggers 0xa94e4 on the matching target (+0x1e, +0x22, +0x26) and stops the scan. */
void run_script_conditions_a9694(uint32_t rec)
{
    uint8_t fired = 0u;
    if (compare_variable_a9640(EF_U32(rec), (uint32_t)EF_S16(rec + 4u), EF_S32(rec + 6u)) & 0xffu) {
        guest_fn_a94e4_x(EF_U32(rec + 0x1eu), 1u);
        fired = 1u;
    }
    if (fired == 0u && EF_U32(rec + 0x22u) != 0u) {
        if (compare_variable_a9640(EF_U32(rec + 0xau), (uint32_t)EF_S16(rec + 0xeu), EF_S32(rec + 0x10u)) & 0xffu) {
            /* EDX at the call is the variable value left by 0xa9640. */
            guest_fn_a94e4_x(EF_U32(rec + 0x22u), EF_U32(0x00418708u + EF_U32(rec + 0xau) * 4u));
            fired++;
        }
    }
    if (fired == 0u && EF_U32(rec + 0x26u) != 0u) {
        if (compare_variable_a9640(EF_U32(rec + 0x14u), (uint32_t)EF_S16(rec + 0x18u), EF_S32(rec + 0x1au)) & 0xffu)
            guest_fn_a94e4_x(EF_U32(rec + 0x26u), EF_U32(0x00418708u + EF_U32(rec + 0x14u) * 4u));
    }
}

/* 0xa9724, 277 bytes. Handle the command line TEXT (EAX). When 0x1371ff is set only a leading '%' matters (it sets 0x137200). Otherwise clear 0x1371ee/0x1371fb, build "<0x18d780><text><0x18d784>" in a local buffer, split it on white space (ctype table 0x195af0, bit 2) into an argv array whose slot 0 is the program name at 0x137209, run the option parser 0x3ea0c (argc in EAX, argv in EDX), reset the display if it set 0x41955d, and finally call 0x28744 when 0x1371fb was set by the parser. */
void parse_command_line_a9724(ef_addr32 text)
{
#ifdef EF_DECOMP_NATIVE
	/* Native builds keep the original stack buffers in guest RAM. */
	uint8_t *buf = ef_guest_memory_ptr(native_menu_frame() + 0xf00u);
	uint32_t *argv = ef_guest_memory_ptr(native_menu_frame() + 0xf70u);
#define GUEST_LOCAL(pointer) (native_menu_frame() + 0xf00u + \
	(uint32_t)((const uint8_t *)(pointer) - (const uint8_t *)ef_guest_memory_ptr(native_menu_frame() + 0xf00u)))
#else
	uint8_t buf[0x64];
	uint32_t argv[0x10];
#define GUEST_LOCAL(pointer) (ef_guest_address(pointer))
#endif
	uint32_t argc;
	uint8_t *p;

	if (g_parser_state_1371ff != 0u) {
		if (EF_U8(text) == 0x25u)
			g_parser_state_137200 = 1u;
		return;
	}
	g_menu_presentation_disabled = 0u;
	g_parser_state_1371fb = 0u;
	memset(buf, 0, 0x64u);
	memcpy(buf, ef_guest_memory_ptr(0x0018d780u), 4);
	strcat_9ca57(GUEST_LOCAL(buf), text);
	strcat_9ca57(GUEST_LOCAL(buf), 0x0018d784u);
	argv[0] = 0x00137209u;
	argc = 1u;
	p = buf;
	if (buf[0] != 0u) {
		do {
			while ((EF_U8(0x00195af0u + (uint8_t)(*p + 1u)) & 2u) != 0u)
				p++;
			if (*p == 0u)
				break;
			argv[argc++] = GUEST_LOCAL(p);
			for (;;) {
				uint8_t sp = (uint8_t)(EF_U8(0x00195af0u + (uint8_t)(*p + 1u)) & 2u);
				uint8_t *next = p + 1;
				if (sp != 0u) {
					*p = 0u;
					p = next;
					break;
				}
				p = next;
			}
		} while (*p != 0u);
	}
	EF_U8(0x0041955du) = 0u;
	handle_mission_command((int32_t)argc, GUEST_LOCAL(argv));
#undef GUEST_LOCAL
	if (EF_U8(0x0041955du) != 0u) {
		set_black_palette_d65e8();
		flip_video_page();
		clear_screen_buffer();
		flip_video_page();
	}
	if (g_parser_state_1371fb != 0u) {
		write_save_slot();
		g_parser_state_1371fb = 0u;
	}
}

/* 0xa99c0, 229 bytes. Load the saved state named EAX (number). Reports the error text 0x18d798 when byte 0x1371ed is already set. Builds the file name from the default path (0xa7b70), the optional 0xa7b80 prefix and the number (formats 0x18d7cc and 0x18d7dc), saves the current state (0xa98d0), formats the number with 0x18d7e8 into a second buffer, opens that with 0xa7900 and falls back to the name buffer (0x9ccb8, error format 0x18d7f0). The file is read (0xaaa50) and closed (0x9ce84), dword 0x419200 is copied to 0x4191f8 and byte 0x1371ed is set to 2. */
void load_saved_state_a99c0(uint32_t number)
{
	char name[0x98];
	char alt[0x98];
	uint32_t h;

	if (g_parser_state_1371ed != 0u)
		guest_callptr1_x(g_gui_error_hook, 0x0018d798u);
	if (getenv_langdir() != 0u) {
		uint32_t r80 = getenv_langdir();
		uint32_t r70 = guest_fn_a7b70_x();
		guest_sprintf_a4342(ef_guest_address(name), 0x0018d7ccu, r70, r80, number);
	} else {
		guest_sprintf_a4342(ef_guest_address(name), 0x0018d7dcu, guest_fn_a7b70_x(), number);
	}
	save_state_a98d0();
	guest_sprintf_a4342(ef_guest_address(alt), 0x0018d7e8u, number);
	h = (uint32_t)open_slot_a7900(ef_guest_address(alt));
	if (h == 0xffffffffu) {
		h = open_resource_9ccb8((uint32_t)(uintptr_t)name);
		if (h == 0xffffffffu)
			guest_callptr2_x(g_gui_error_hook, 0x0018d7f0u, (uint32_t)(uintptr_t)name);
	}
	load_flow_stream_aaa50(h);
	close_request_9ce84(h);
	g_current_menu_strip = g_parser_group_head;
	g_parser_state_1371ed = 2u;
}

/* 0xab060, 80 bytes. Find the node at 0x4191d4 in the group lists and write its two indices (words from a zeroed pair) plus one byte at 0x41955f to the handle in eax. */
void write_node_position_ab060(uint32_t handle)
{
    uint32_t pos[2];
    ef_addr32 p = (uint32_t)(uintptr_t)pos;
    pos[0] = 0u;
    pos[1] = 0u;
    find_node_position_aafe8(p, p + 4u, g_script_branch_target);
    write_handle_a7a1c(handle, 2u, p);
    write_handle_a7a1c(handle, 2u, p + 4u);
    write_handle_a7a1c(handle, 1u, 0x0041955fu);
}

/* 0xab174, 233 bytes. Read a (group, item, kind) selector from the stream HANDLE (EAX): word A, word B and byte C (0xa79d4). A kind above 2 or a group B not below word 0x4194c2 clears byte 0x41955f and stops; otherwise the byte is set to C, the B-th element of the linked list headed by dword 0x419200 is taken (link at +0), its item count (word +0xc) must exceed A, and the A-th element (link at +1) of its sub-list (dword +8) is stored in dword 0x4191d4 (clearing the byte 0x41955f when the item index is out of range). */
void read_selector_ab174(uint32_t handle)
{
    uint16_t a = 0u, b = 0u;
    uint8_t c = 0u;
    uint32_t node = g_parser_group_head;
    int32_t i;
    guest_fn_a79d4(handle, 2u, (uint32_t)(uintptr_t)&a);
    guest_fn_a79d4(handle, 2u, (uint32_t)(uintptr_t)&b);
    guest_fn_a79d4(handle, 1u, (uint32_t)(uintptr_t)&c);
    if (c > 2u) {
        g_script_branch_countdown = 0u;
        return;
    }
    g_script_branch_countdown = c;
    if ((int16_t)b >= (int16_t)g_parser_group_count) {
        g_script_branch_countdown = 0u;
        return;
    }
    if ((int16_t)b > 0) {
        i = 0;
        do {
            i++;
            node = EF_U32(node);
        } while ((int16_t)i < (int16_t)b);
    }
    if ((int16_t)a >= (int16_t)EF_U16(node + 0xcu)) {
        g_script_branch_countdown = 0u;
        return;
    }
    node = EF_U32(node + 8u);
    if ((int16_t)a > 0) {
        i = 0;
        do {
            i++;
            node = EF_U32(node + 1u);
        } while ((int16_t)i < (int16_t)a);
    }
    g_script_branch_target = node;
}

/* 0xabe44, 127 bytes. Split the string at STR (EAX) into whitespace-separated tokens (character class table 0x195af0 indexed by c+1, flag 2 = blank); after clearing the 0x150-byte token buffer at 0x41eab0 (0xabe24) each token is copied to its start, so on return the buffer holds the last token of the string. */
void copy_last_token_abe44(ef_addr32 str)
{
    ef_addr32 p = str;
    uint32_t n;
    uint32_t i;
    uint8_t c;
    clear_block_abe24();
    if (EF_U8(p) == 0u)
        return;
    for (;;) {
        n = 0u;
        for (;;) {
            i = n & 0xffffu;
            c = EF_U8(p + i);
            if (c == 0u || (EF_U8(0x00195af0u + (uint8_t)(c + 1u)) & 2u) != 0u)
                break;
            EF_U8(0x0041eab0u + i) = c;
            n++;
        }
        EF_U8(0x0041eab0u + (n & 0xffffu)) = 0u;
        p += n & 0xffffu;
        while ((EF_U8(0x00195af0u + (uint8_t)(EF_U8(p) + 1u)) & 2u) != 0u)
            p++;
        if (EF_U8(p) == 0u)
            return;
    }
}

/* 0xac2e4, 289 bytes. Register the text file NAME in the recent-file list (21-byte names at 0x41e960, count word 0x41eecc, limit 16 with error 0x18dbac; names above 8 characters give error 0x18dbe4): a name already present (0x9d524 == 0) ends the call; otherwise it is appended and, when FLAG is set, also stored in the first free slot of the second list at 0x41eab0. The file is then loaded (0xf819c), the widgets and id tables are rebuilt and the list-changed byte 0x137255 is set. */
void add_recent_file_ac2e4(uint32_t name, uint32_t flag)
{
    uint16_t n = g_registered_callback_count;
    uint16_t i;
    if (n >= 0x10u)
        guest_callptr2_x(g_gui_error_hook, 0x0018dbacu, 0x10u);
    if (guest_string_length(name) > 8u)
        guest_callptr2_x(g_gui_error_hook, 0x0018dbe4u, 8u);
    n = g_registered_callback_count;
    for (i = 0; i < n; i++) {
        if (ascii_stricmp_9d524(0x0041e960u + (uint32_t)i * 0x15u, name) == 0u)
            return;
        n = g_registered_callback_count;
    }
    copy_string_9d749(0x0041e960u + (uint32_t)g_registered_callback_count * 0x15u, name);
    if ((uint8_t)flag != 0u) {
        uint32_t k = 0u;
        while (EF_U8(0x0041eab0u + k * 0x15u) != 0u && k < 0x10u)
            k++;
        if (k < 0x10u)
            copy_string_9d749(0x0041eab0u + k * 0x15u, name);
    }
    g_gui_window = 0u;
    reload_text_file_f819c(name);
    lay_out_all_window_components();
    clear_gui_window_order();
    rebuild_gui_window_order();
    g_title_state_flag = 1u;
    g_registered_callback_count = (uint16_t)(g_registered_callback_count + 1u);
}

/* 0xac408, 372 bytes. Show the text EAX in the front-end: error hook 0x18dc14 when byte 0x137254 is clear, then reset the display state (0xabec4, 0xc8fdc, 0xc90c0, 0xc8e38, 0xa4e6c), run the page callbacks for 0x18dc40 (0xac240) and 0xaca94. An empty text runs the callbacks for each of the up to sixteen 0x15-byte records at 0x41eab0 whose first byte is nonzero. Otherwise (clearing the block 0xabe24 first when byte 0x41f2e7 is set) the text is split into words at characters whose class byte (table 0x195af0 indexed by char + 1) has bit 1 set and every word is passed to the callbacks together with 0x41f2e7. Finally restore the display (0xc8f38, 0xc90e0, 0xc8e58), set byte 0x13727d, clear dword 0x41eea0 and the 0x59-byte record 0x41f284 and word 0x41eec2, then drain the event queue (0xce064) and clear the pending key bytes. ORIGINAL BUG: the word buffer is only 12 bytes; a longer word overruns it (a larger buffer is used here). */
void show_text_ac408(ef_addr32 text)
{
	char word[256];
	uint32_t i, n;
	uint8_t c;

	if (g_title_initialized == 0u)
		guest_callptr1_x(g_gui_error_hook, 0x0018dc14u);
	guest_tail_abec4(0u);
	clear_byte_c8fdc();
	clear_gui_picture_name();
	clear_gui_palette_name();
	clear_gui_window_order();
	run_page_callbacks_ac240(0x0018dc40u, 0u);
	set_word_41eeda();
	if (EF_U8(text) == 0u) {
		for (i = 0; i < 0x10u && EF_U8(0x0041eab0u + i * 0x15u) != 0u; i++)
			run_page_callbacks_ac240(0x0041eab0u + i * 0x15u, 0u);
	} else {
		if (g_ui_reset_flag != 0u)
			clear_block_abe24();
		while (EF_U8(text) != 0u) {
			n = 0u;
			while ((c = EF_U8(text + n)) != 0u && (EF_U8(0x00195af0u + (uint8_t)(c + 1u)) & 2u) == 0u) {
				if (n < sizeof word - 1u)
					word[n] = (char)c;
				n++;
			}
			word[n < sizeof word - 1u ? n : sizeof word - 1u] = 0;
			run_page_callbacks_ac240(ef_guest_address(word), g_ui_reset_flag);
			text += n;
			while ((EF_U8(0x00195af0u + (uint8_t)(EF_U8(text) + 1u)) & 2u) != 0u)
				text++;
		}
	}
	load_fixed_files_c8f38();
	show_splash_c90e0();
	load_dataset_files_c8e58();
	g_title_redraw_pending = 1u;
	g_gui_window = 0u;
	set_whole_screen_clip();
	fill_bytes_b3fb0(ef_guest_address(&g_gui_pointer), 0u, (uint32_t)sizeof(g_gui_pointer));
	g_pointer_motion_level = 0u;
	use_whole_screen_view();
	g_gui_menu_open = 0u;
	if (g_help_window_open != 0u)
		open_help_window();
	g_key_scancode = 0u;
	g_gui_key = 0u;
	while ((guest_fn_ce064_x() & 0xffffu) != 0u)
		;
}

/* 0xac5f8, 391 bytes. Main frame step of the front-end state machine (AL = loop flag). Leaves a pending redraw state (byte 0x41f2e4), then repeats until a result code is produced or, with AL clear, once: move the pending key byte 0x41f833 to 0x41f2e6; when word 0x41eeda is set update the record 0x41f284 (0xacb68, 0xf8248 -> dword 0x41eea4, 0xacbe4, 0xacfb8, 0xf1c58) and take the result of 0xf18a4; handle the pending key (0x58 runs the save-slot search 0xac57c when bytes 0x41f7ba or 0x41f7c6 are set; 0xf1a70 supplies the result when none exists yet); apply the selection (0xf1d54), relabel (0xabc34), 0xa6038, run the entry callbacks (0xabde4) and 0xac780 when flagged; redraw (0xc9fc4) and let byte 0x41f2e8 override the result. With AL set the engine is reset (0xe4264) at the end and result 0x3e7 reports the fatal text 0x18dc54. Returns the result code. */
uint32_t run_frame_step_ac5f8(uint32_t al)
{
	uint32_t result = 0u, t;
	uint8_t loop = (uint8_t)al;

	g_gui_window = 0u;
	if (g_ui_state_byte_41f2e4 != 0u) {
		gui_clear_screen();
		apply_palette_d663c(0x004195d0u);
		redraw_ca17c();
		g_ui_state_byte_41f2e4 = 0u;
	}
	g_frontend_pending_latch = 0u;
	if (loop != 0u)
		g_key_scancode = 0u;
	g_gui_key = 0u;
	do {
		if (g_key_scancode != 0u) {
			g_gui_key = g_key_scancode;
			g_key_scancode = 0u;
		}
		result = 0u;
		g_status_text_pending = 0u;
		if (g_named_entry_enabled != 0u) {
			latch_previous_pointer(ef_guest_address(&g_gui_pointer));
			g_gui_clock = elapsed_centiseconds();
			guest_fn_acbe4_x(ef_guest_address(&g_gui_pointer));
			guest_fn_acfb8_x(ef_guest_address(&g_gui_pointer));
			dispatch_window_events(ef_guest_address(&g_gui_pointer));
			result = guest_fn_f18a4_x(ef_guest_address(&g_gui_pointer));
		}
		if (g_gui_key != 0u) {
			if (g_gui_key == 0x58u && ((g_keyboard_held_keys[42] | g_keyboard_held_keys[54]) != 0u))
				find_free_save_slot_ac57c();
			t = guest_fn_f1a70_x();
			if (result == 0u)
				result = t;
			g_gui_key = 0u;
		}
		if (g_named_entry_enabled != 0u) {
			close_menu_on_outside_click();
			if (g_help_window_open != 0u)
				update_help_window();
			if (EF_U8(0x0013727cu) != 0u)
				draw_all_gui_windows();
		}
		if (g_gui_modal == 0u)
			run_entry_callbacks_abde4();
		if (g_status_text_pending != 0u)
			show_status_ac780();
		present_frame_c9fc4();
		if (g_frontend_pending_latch != 0u)
			result = g_frontend_pending_latch;
		g_ui_state_byte_41f2e4 = 0u;
	} while (result == 0u && loop != 0u);
	if (loop != 0u)
		stop_3d_engine();
	if (result == 0x3e7u)
		report_fatal_ac7c8(0x0018dc54u);
	return result;
}

/* 0xac780, 37 bytes. Tail fragment of the preceding routine (reached when its test succeeds; the original jumps back to the return at 0xac77e otherwise): when the word at 0x41eed2 equals 1, clear the registered callbacks and the UI state, show the text at 0x41f262 and finish by tail-calling the redraw. */
void show_status_ac780(void)
{
	if (g_status_text_pending != 1u)
		return;
	guest_tail_abec4(0u);
	clear_ui_state_ac16c();
	show_text_ac408(0x41f262u);
	redraw_ca17c();
}

/* 0xc90e0, 230 bytes. Show the splash picture named by the string at 0x41ef06 (dropped when 0x9d524 rejects the name): allocate the 0x3e800-byte picture buffer 0x41eeac on first use, load "<default path><name><suffix>" through the driver call 0xc34cc, copy a 640x400 block into the buffer with 0xeb1f0, blit it with 0xe9a24 and refresh the screen (0xc3974 before, 0xc39ac after). */
void show_splash_c90e0(void)
{
    char buf[0x90];
    uint32_t b = (uint32_t)(uintptr_t)buf;
    if (EF_U8(0x0041ef06u) == 0u)
        return;
    if (ascii_stricmp_9d524(0x0041ef06u, 0x0018efdcu) == 0u) {
        EF_U8(0x0041ef06u) = 0u;
        return;
    }
    if (g_gui_background_bitmap == 0u) {
        g_gui_background_bitmap = arena_take_e29e8(0x0003e800u);
        if (g_gui_background_bitmap == 0u)
            guest_callptr1_x(g_gui_error_hook, 0x0018efe0u);
    }
    draw_to_frame_a();
    build_path_9c9c0(b, 0x0018f010u);
    strcat_9ca57(b, 0x0041ef06u);
    strcat_9ca57(b, 0x0018f01cu);
    if ((start_driver_c34cc(b) & 0xffffu) == 0u)
        guest_callptr2_x(g_gui_error_hook, 0x0018f024u, b);
    get_screen_rows_eb1f0(0u, 0u, 0x280u, 0x190u, g_gui_background_bitmap);
    copy_blocks_e9a24(0x2d0u, 0x00425cbcu, 0x00419600u);
    leave_scroll_mode_c39ac();
}

/* 0xcd2e8, 166 bytes. Add DELTA to the 16-bit progress value of the current entry (clamped to 100, stored in the table at 0x41f700). When the value crosses a 25-step boundary, run the text for the new step on the page at 0x41f708. Returns 1 when the value reached 100 (or the entry at 0x15b628 is empty). */
uint32_t add_progress_cd2e8(uint32_t delta)
{
    uint32_t p = g_step_script_cursor;
    int32_t idx;
    int32_t v;
    int32_t before;
    int32_t after;
    uint32_t t;
    if (EF_U16(p) == 0u)
        return 1u;
    idx = (int16_t)EF_U16(p + 4u);
    v = (int16_t)EF_U16(g_step_script_values + (uint32_t)idx * 2u);
    before = v / 25;
    v += (int16_t)delta;
    if (v > 100)
        v = 100;
    after = v / 25;
    p = g_step_script_cursor;
    idx = (int16_t)EF_U16(p + 4u);
    EF_U16(g_step_script_values + (uint32_t)idx * 2u) = (uint16_t)v;
    if (before != after) {
        t = p + (uint32_t)(after * 2 + 4);
        t += (uint32_t)((int32_t)(int16_t)EF_U16(t) * 2);
        run_text_on_page_9e494((uint32_t)(int16_t)EF_U16(0x0041f708u), t);
    }
    return v == 100;
}

/* 0xe93dc, 272 bytes. Run the text parser over the script TEXT (EAX, stored at 0x464380; DL goes to byte 0x1600a6): the cursor 0x464384 starts at dword 0x1600a0, the line counter word 0x16007c at 1. Complains through the error hook when the parser mode byte 0x1600a4 is 0 (0x1912c0) or 2 (0x191304). Then loops: skip blanks and tabs, count CR LF pairs as lines, hand every other token to 0xe882c (a zero result makes the whole run fail) and skip the rest of its line. Returns 1 when all tokens parsed. */
uint8_t parse_script_text_e93dc(ef_addr32 text, uint32_t flag)
{
    uint8_t ok = 1u;
    uint16_t line = 1u;
    ef_addr32 cur;
    g_cfg_descriptors = text;
    EF_U8(0x001600a6u) = (uint8_t)flag;
    cur = EF_U32(0x001600a0u);
    g_cfg_cursor = cur;
    g_cfg_line_number = 1u;
    if (g_text_parser_mode == 0u)
        guest_callptr1_x(g_gui_error_hook, 0x001912c0u);
    if (g_text_parser_mode == 2u)
        guest_callptr1_x(g_gui_error_hook, 0x00191304u);
    line = g_cfg_line_number;
    cur = g_cfg_cursor;
    while (EF_U8(cur) != 0u) {
        uint8_t c = EF_U8(cur);
        if (c == 0x20u || c == 0x09u) {
            cur++;
            continue;
        }
        g_cfg_cursor = cur;
        g_cfg_line_number = line;
        if (c == 0x0du) {
            cur++;
            line++;
            if (EF_U8(cur) == 0x0au)
                cur++;
            continue;
        }
        if (parse_config_line_e882c() == 0u) {
#ifdef EF_DECOMP_NATIVE
            if (!native_config_line_reported())
                native_config_boundary();
#endif
            ok = 0u;
        }
        line = g_cfg_line_number;
        cur = g_cfg_cursor;
        while (EF_U8(cur) != 0u && EF_U8(cur) != 0x0du)
            cur++;
        if (EF_U8(cur) == 0x0du) {
            cur++;
            line++;
            if (EF_U8(cur) == 0x0au)
                cur++;
        }
    }
    g_cfg_line_number = line;
    g_cfg_cursor = cur;
    return ok;
}
