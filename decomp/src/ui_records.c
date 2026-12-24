/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Lists of names, directories and UI records. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x7a66c, 204 bytes. Load or build a directory list for PATH (EAX) into the save buffer: with the flag 0x12afc8 set the count comes from the buffer (0x7a5a0), otherwise from listing PATH with the mask 0x187bc4 (0x32de8, 13 byte names at 0x19e5f0); the count is written back (0x7a584) and added to the word of the current section record ([0x1f8ea4]; 6 words per record, selected by its first word). For each entry take the name from the buffer (0x7a54c) or parse it from the listing with 0xdf26f(format 0x187bcc), append it to the pool (0x7a51c), copy it into the 0x11 byte slot [0x1f8e98] of the table at [0x1f8e9c], mark word +0xf of that slot with 1 and advance the slot counter. */
void load_directory_list_7a66c(ef_addr32 path)
{
    char name[0x50];
    ef_addr32 namep = ef_guest_address(name);
    int32_t count;
    int32_t i;
    ef_addr32 sec;
    ef_addr32 src = 0x0019e5f0u;
    if ((uint32_t)g_quick_mission_flag != 0u)
        count = buffer_read_word();
    else {
        count = (int16_t)list_directory_names_32de8(path, 0x00187bc4u);
        buffer_write_word((int16_t)count);
    }
    sec = g_active_plane_aux;
    {
        int32_t rec = (int32_t)(int16_t)EF_U16(sec) * 3;
        EF_U16(sec + (uint32_t)(rec * 2) + 4u) = (uint16_t)(EF_U16(sec + (uint32_t)(rec * 2) + 4u) + (uint32_t)count);
    }
    for (i = 0; i < count; i++) {
        uint32_t slot;
        if ((uint32_t)g_quick_mission_flag != 0u)
            copy_string_9d749(namep, pool_take_7a54c());
        else {
            guest_fn_df26f_x(src, 0x00187bccu, namep);
            pool_append_7a51c(namep);
        }
        copy_string_9d749(g_scenery_name_slot * 0x11u + g_buffer_pointer_copy, namep);
        slot = g_scenery_name_slot;
        EF_U16(slot * 0x11u + g_buffer_pointer_copy + 0xfu) = 1u;
        g_scenery_name_slot = slot + 1u;
        src += 0xdu;
    }
}

/* 0x7a738, 265 bytes. Read or write the entry count of the 0x1a2e78 table, then for each entry record its word, format its 0x49-byte name (format 0x187bd4), load the directory list for it and report a missing one through the handler at 0x132a74. Returns 0. */
uint32_t process_name_table_7a738(void)
{
	uint8_t buf[0x50];
	int32_t i;
	int32_t off;
	load_mission_text();
	(void)copy_active_buffer_pointer();
	EF_U16(g_active_plane_aux) = 0u;
	if ((uint32_t)g_quick_mission_flag != 0u)
		EF_U16(g_scenery_name_table) = (uint16_t)buffer_read_word();
	else
		buffer_write_word((int16_t)EF_S16(g_scenery_name_table));
	off = 0;
	for (i = 0; i < (int32_t)EF_S16(g_scenery_name_table); i++) {
		uint32_t base = g_active_plane_aux;
		uint32_t rec = base + (uint32_t)((int32_t)EF_S16(base) * 6);
		EF_U16(rec + 2u) = EF_U16(0x1f8e98u);
		EF_U16(rec + 4u) = 0u;
		record_word_7a5f0((uint32_t)i);
		guest_sprintf_a4342(ef_guest_address(buf), 0x187bd4u, g_scenery_name_table + 2u + (uint32_t)off);
		load_directory_list_7a66c(ef_guest_address(buf));
		base = g_active_plane_aux;
		if (EF_U16(base + (uint32_t)((int32_t)EF_S16(base) * 6) + 4u) == 0u)
			guest_callptr2_x(g_gui_error_hook, 0x187bd8u, (uint32_t)(uintptr_t)buf);
		base = g_active_plane_aux;
		EF_U16(base) = (uint16_t)(EF_U16(base) + 1u);
		off += 0x49;
	}
	flush_pool_7a5bc();
	if (EF_U32(0x12afccu) != 0u)
		guest_callptr1_x(g_gui_error_hook, 0x187be8u);
	(void)free_name_buffer();
	return 0u;
}

/* 0x8b6e0, 262 bytes. Fetch the next token of a word list into OUT (ECX): with MODE (EAX, signed word) 1 the list file is (re)loaded first (default path + 0x18a854, sized with the hook 0x132ab4, read with 0x132ab8 into a fresh arena block kept in 0x20f424, NUL terminated) and the read cursor 0x20f42c is rewound to it. Then OUT = PREFIX (EDX) followed by the next characters up to the next separator (ctype table 0x195af0, bit 2 of entry byte + 1), the following separators are skipped and the cursor stored. Returns 1 when a token was produced; returns 0 with OUT empty at the end of the data (the block is freed) or when nothing is loaded. PATTERN (EBX) is only used by the directory scanner 0x8b684, which takes the same arguments. */
uint32_t next_list_token_8b6e0(uint32_t mode, uint32_t prefix, uint32_t pattern, uint32_t out)
{
    uint32_t cur = g_token_cursor;
    uint32_t size, blk;
    (void)pattern;
    if ((int32_t)(int16_t)mode == 1) {
        build_default_path_9c980(out);
        cur = 0u;
        strcat_9ca57(out, 0x0018a854u);
        g_token_cursor = 0u;
        size = guest_callptr_eax_ret_x(g_resource_size_hook, out);
        cur = g_token_cursor;
        if (size != 0u) {
            blk = arena_alloc_e2a94(size + 1u);
            EF_U32(0x0020f424u) = blk;
            guest_callptr_eaxedx_ret_x(g_resource_load_hook, out, blk);
            cur = EF_U32(0x0020f424u);
            EF_U8(cur + size) = 0u;
        }
    }
    if (cur != 0u) {
        uint8_t c = EF_U8(cur);
        g_token_cursor = cur;
        if (c != 0u) {
            copy_string_9d749(out, prefix);
            out += strlen_ds(out);
            for (;;) {
                cur = g_token_cursor;
                if (EF_U8(0x00195af0u + (uint8_t)(EF_U8(cur) + 1u)) & 2u)
                    break;
                cur++;
                out++;
                EF_U8(out - 1u) = EF_U8(cur - 1u);
                g_token_cursor = cur;
            }
            while (EF_U8(0x00195af0u + (uint8_t)(EF_U8(cur) + 1u)) & 2u)
                cur++;
            EF_U8(out) = 0u;
            g_token_cursor = cur;
            return 1u;
        }
        arena_free_e2af4(EF_U32(0x0020f424u));
        cur = 0u;
    }
    EF_U8(out) = 0u;
    g_token_cursor = cur;
    return 0u;
}

/* 0x8b7e8, 317 bytes. Scan the UI record list file: clear the three counters (words 0x12db50, 0x12db4e, 0x12db4c), build the default path plus 0x18a864 in a local buffer and enumerate the entries with the scanner 0x8b684 (or the token reader 0x8b6e0 when dword 0x12afc8 is set; the choice is kept in 0x20f428). Each entry is validated with 0x8b650 and filed by its kind byte (0, 1, 2) into the pointer tables 0x20f240, 0x20f2e0 and 0x20f380 (at most 40 entries each, counted by the words 0x12db50, 0x12db4e, 0x12db4c respectively). */
void scan_ui_record_files_8b7e8(void)
{
	uint8_t path[0x78];
	uint8_t name[0x78];
	ef_addr32 pathp = ef_guest_address(path);
	ef_addr32 namep = ef_guest_address(name);
	uint32_t fn, p, kind, n;

	EF_U16(0x0012db50u) = 0u;
	EF_U16(0x0012db4eu) = 0u;
	EF_U16(0x0012db4cu) = 0u;
	build_default_path_9c980(pathp);
	strcat_9ca57(pathp, 0x0018a864u);
	fn = 0x0008b684u;
	EF_U32(0x0020f428u) = fn;
	if ((uint32_t)g_quick_mission_flag != 0u) {
		fn = 0x0008b6e0u;
		EF_U32(0x0020f428u) = fn;
	}
	if ((guest_callptr4_ret_x(EF_U32(0x0020f428u), 1u, pathp, 0x0018a860u, namep) & 0xffffu) == 0u)
		return;
	do {
		p = select_validated_ui_record(namep);
		if (p != 0u) {
			kind = EF_U8(p);
			if (kind == 0u) {
				if (EF_S16(0x0012db50u) < 0x28) {
					n = EF_U16(0x0012db50u);
					EF_U32(0x0020f240u + (uint32_t)((int32_t)(int16_t)n * 4)) = p;
					EF_U16(0x0012db50u) = (uint16_t)(n + 1u);
				}
			} else if (kind == 1u) {
				if (EF_S16(0x0012db4eu) < 0x28) {
					n = EF_U16(0x0012db4eu);
					EF_U32(0x0020f2e0u + (uint32_t)((int32_t)(int16_t)n * 4)) = p;
					EF_U16(0x0012db4eu) = (uint16_t)(n + 1u);
				}
			} else if (kind == 2u) {
				if (EF_S16(0x0012db4cu) < 0x28) {
					n = EF_U16(0x0012db4cu);
					EF_U32(0x0020f380u + (uint32_t)((int32_t)(int16_t)n * 4)) = p;
					EF_U16(0x0012db4cu) = (uint16_t)(n + 1u);
				}
			}
		}
	} while ((guest_callptr4_ret_x(EF_U32(0x0020f428u), 0u, pathp, 0x0018a860u, namep) & 0xffffu) != 0u);
}
