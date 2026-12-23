/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The game's data and settings files. */

#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#ifdef EF_DECOMP_NATIVE
#include "ef_native_menu.h"
#endif

/* 0x284ec, 204 bytes. Startup of the data-file check: initialise the subsystems (0xd65e8, 0xc3980, 0xc34cc with 0x18235c, 0xc39ac, 0xc3888, 0xdc250, 0xde580 on 0x425c8c), then ask 0x27d18 about the request record {0x125200, word 2, dword 0}. If it answers 1 run 0x28224(1) and, for a nonnegative result, format it into 0x125208 with 0x1822ec; a negative result r runs 0x283c8 and formats -r - 1; then open the named file (0x287bc). Otherwise run 0x283c8, ask 0x28224(0), format its result likewise and use 0x28744. Finally release 0x425c8c with 0xde648. */
void check_data_files_284ec(void)
{
    uint8_t req[16];
    int16_t answer;
    int16_t r;
    set_black_palette_d65e8();
    draw_to_frame_b();
    start_driver_c34cc(0x0018235cu);
    leave_scroll_mode_c39ac();
    load_buffer_from_frame_b();
    flip_video_page();
    fade_palette_in_de580(0x00425c8cu);
    memset(req, 0, sizeof req);
    {
        uint32_t base = 0x00125200u;
        uint16_t kind = 2u;
        memcpy(req, &base, sizeof base);
        memcpy(req + 8, &kind, sizeof kind);
    }
    answer = (int16_t)guest_fn_27d18_x(ef_guest_address(req));
    if (answer == 1) {
        r = scan_save_slots_28224(1u);
        if (r < 0) {
            check_data_file_283c8();
            r = (int16_t)(-r - 1);
        }
        guest_sprintf_a4342(0x00125208u, 0x001822ecu, (uint32_t)(int32_t)r);
        open_named_file_287bc();
    } else {
        check_data_file_283c8();
        r = scan_save_slots_28224(0u);
        if (r < 0)
            r = (int16_t)(-r - 1);
        guest_sprintf_a4342(0x00125208u, 0x001822ecu, (uint32_t)(int32_t)r);
        open_named_file_28744();
    }
    fade_palette_out_de648(0x00425c8cu);
}

/* 0x286c0, 131 bytes. Sibling of 0x28744: build the file name (two formats chosen by 0x15ee9a), open it with 0xa7948, write the 2-byte value 0x1736 and close the handle. */
void write_marker_file_286c0(void)
{
    uint8_t name[0x98];
    uint32_t value = 0x1736u;
    int32_t handle;
    ef_addr32 buf = (uint32_t)(uintptr_t)name;
    if (g_use_data_directory == 0u)
        guest_sprintf_a4342(buf, 0x00182344u, getenv_9c858(0x001822d8u));
    else
        guest_sprintf_a4342(buf, 0x00182350u);
    handle = open_slot_a7948(buf);
    if (handle != -1) {
        write_handle_a7a1c((uint32_t)handle, 2u, (uint32_t)(uintptr_t)&value);
        close_handle_a7990((uint32_t)handle);
    }
}

/* 0x28744, 119 bytes. Sibling of 0x287bc: build the same file name, open it with 0xa7948, run 0xab324 with mode 2 and close the handle. */
void open_named_file_28744(void)
{
    uint8_t name[0x98];
    int32_t handle;
    ef_addr32 buf = (uint32_t)(uintptr_t)name;
    if (g_use_data_directory == 0u)
        guest_sprintf_a4342(buf, 0x001823c0u, getenv_9c858(0x001822d8u), 0x00125208u);
    else
        guest_sprintf_a4342(buf, 0x001823c8u, 0x00125208u);
    handle = open_slot_a7948(buf);
    if (handle != -1) {
        save_parser_state_ab324((uint32_t)handle, 2u);
        close_handle_a7990((uint32_t)handle);
    }
}

/* 0x510d0, 175 bytes. Load the language text file: build the path (default directory + 0x18515c + the decimal word from the high half of dword 0x1a5a86 (format 0x18516c) + suffix 0x185170) in a stack buffer, ask the size callback at 0x132ab4 (error 0x185178 when 0), allocate that many bytes into 0x1a58b0 (error 0x18519c when out of memory), read the file with 0xb3c04 and fall back to the load callback at 0x132ab8 when that fails, then reset the text state (0x50c70). */
void load_text_file_510d0(void)
{
    char path[0x64];
    char num[8];
    uint32_t size;
    build_default_path_9c980((uint32_t)(uintptr_t)path);
    strcat_9ca57((uint32_t)(uintptr_t)path, 0x0018515cu);
    guest_sprintf_a4342((uint32_t)(uintptr_t)num, 0x0018516cu, (uint32_t)g_mission_argument_value);
    strcat_9ca57((uint32_t)(uintptr_t)path, (uint32_t)(uintptr_t)num);
    strcat_9ca57((uint32_t)(uintptr_t)path, 0x00185170u);
    size = guest_callptr_eax_ret_x(g_resource_size_hook, (uint32_t)(uintptr_t)path);
    if (size == 0u)
        guest_callptr2_x(g_gui_error_hook, 0x00185178u, (uint32_t)(uintptr_t)path);
    g_mission_file_block = arena_alloc_e2a94(size);
    if (g_mission_file_block == 0u)
        guest_callptr1_x(g_gui_error_hook, 0x0018519cu);
    if ((load_file_unpacked_b3c04((uint32_t)(uintptr_t)path, g_mission_file_block) & 0xffu) == 0u)
        guest_callptr_eaxedx_x(g_resource_load_hook, (uint32_t)(uintptr_t)path, g_mission_file_block);
    reset_text_50c70();
}

/* 0xa2a90, 331 bytes. Formats "<name><sep><value><end>" into a 96-byte host buffer and writes it to the handle at 0x136df8. type: 1 byte hex, 2 word hex, 3 byte enum looked up in table (pairs of name pointer and value; terminated by an empty name), 4 literal string, 5 word hex. */
void write_config_entry_a2a90(ef_addr32 name, ef_addr32 data, ef_addr32 table, uint8_t type)
{
	char buf[96];
	ef_addr32 b = ef_guest_address(buf);
	ef_addr32 found = 0;
	ef_addr32 t;

	copy_string_9d749(b, name);
	strcat_9ca57(b, 0x18cc2cu);
	switch (type) {
	case 1:
		guest_sprintf_a4342(b + strlen_ds(b), 0x18cc30u, (uint32_t)EF_U8(data));
		break;
	case 2:
		guest_sprintf_a4342(b + strlen_ds(b), 0x18cc34u, (uint32_t)EF_U16(data));
		break;
	case 3:
		t = table;
		while (EF_U8(EF_U32(t)) != 0 && found == 0) {
			if ((uint32_t)EF_U8(data) == EF_U32(t + 4)) found = EF_U32(t);
			t += 8;
		}
		if (found == 0) guest_report_parser_enum_error(0x18cc44u, name, data);
		strcat_9ca57(b, found);
		/* All choices as a trailing comment. */
		strcat_9ca57(b, 0x18cc68u);
		for (t = table; EF_U8(EF_U32(t)) != 0; t += 8) {
			strcat_9ca57(b, EF_U32(t));
			strcat_9ca57(b, 0x18cc6cu);
		}
		break;
	case 4:
		strcat_9ca57(b, data);
		break;
	case 5:
		guest_sprintf_a4342(b + strlen_ds(b), 0x18cc3cu, (uint32_t)EF_U16(data));
		break;
	default:
		break;
	}
	strcat_9ca57(b, 0x18cc70u);
	write_handle_a7a1c(EF_U32(0x136df8u), strlen_ds(b), b);
}

/* 0xa2bdc, 621 bytes. Write the multiplayer settings file: open it (0xa7948, text 0x18cc18; handle in dword 0x136df8, failure reported through the error hook with 0x18cc74), write the header/section lines (0x18cc94, 0x18cab0, 0x18ccc4, ...) and the entries with 0xa2a90 (name, pointer, type, extra): text 0x13579b (type 4), byte 0x1357c8 (3, table 0x136f3c), byte 0x13579a (3, table 0x136f0c), 0x1357b6 (1), 0x1357b8 (2), every nonzero dword of the table at 0x13577c (type 5), the byte 0x15f07f incremented around the entry 0x18cb54 and decremented again for 0x15f07d, 0x15f07e (3, table 0x136f3c), 0x15f099 (3, table 0x136f84), 0x15f09a (1), 0x15f4fd (4), 0x15f688 (3, table 0x136f9c), 0x15f53d and 0x15f57d (4). The file is closed (0xa7990). */
void write_settings_file_a2bdc(void)
{
	uint32_t z = 0u;
	uint32_t zp = (uint32_t)(uintptr_t)&z;
	uint32_t h, esi;
	uint8_t v;

	h = (uint32_t)open_slot_a7948(0x0018cc18u);
	EF_U32(0x00136df8u) = h;
	if (h == 0xffffffffu)
		guest_callptr1_x(g_gui_error_hook, 0x0018cc74u);
	write_config_entry_a2a90(0x0018cc94u, zp, 0u, 0u);
	write_config_entry_a2a90(0x0018cab0u, zp, 0u, 0u);
	write_config_entry_a2a90(0x0018ccc4u, zp, 0u, 0u);
	write_config_entry_a2a90(0x0018cb28u, 0x0013579bu, 0u, 4u);
	write_config_entry_a2a90(0x0018cb14u, 0x001357c8u, 0x00136f3cu, 3u);
	write_config_entry_a2a90(0x0018cb00u, 0x0013579au, 0x00136f0cu, 3u);
	write_config_entry_a2a90(0x0018cb44u, 0x001357b6u, 0u, 1u);
	write_config_entry_a2a90(0x0018cab0u, zp, 0u, 0u);
	write_config_entry_a2a90(0x0018ccd4u, zp, 0u, 0u);
	write_config_entry_a2a90(0x0018cb4cu, 0x001357b8u, 0u, 2u);
	for (esi = 0u; esi != 0x10u; esi += 4u) {
		if (EF_U32(0x0013577cu + esi) != 0u)
			write_config_entry_a2a90(0x0018cb38u, 0x0013577cu + esi, 0u, 5u);
	}
	write_config_entry_a2a90(0x0018cab0u, zp, 0u, 0u);
	write_config_entry_a2a90(0x0018cce0u, zp, 0u, 0u);
	v = g_serial_port_index;
	g_serial_port_index = (uint8_t)(v + 1u);
	write_config_entry_a2a90(0x0018cb54u, 0x0015f07fu, 0u, 1u);
	g_serial_port_index = (uint8_t)(g_serial_port_index - 1u);
	write_config_entry_a2a90(0x0018cb5cu, 0x0015f07du, 0u, 1u);
	write_config_entry_a2a90(0x0018cb6cu, 0x0015f07eu, 0x00136f3cu, 3u);
	write_config_entry_a2a90(0x0018ccf0u, zp, 0u, 0u);
	write_config_entry_a2a90(0x0018cb74u, 0x0015f099u, 0x00136f84u, 3u);
	write_config_entry_a2a90(0x0018cb7cu, 0x0015f09au, 0u, 1u);
	write_config_entry_a2a90(0x0018cab0u, zp, 0u, 0u);
	write_config_entry_a2a90(0x0018ccfcu, zp, 0u, 0u);
	write_config_entry_a2a90(0x0018cb88u, 0x0015f4fdu, 0u, 4u);
	write_config_entry_a2a90(0x0018cb94u, 0x0015f688u, 0x00136f9cu, 3u);
	write_config_entry_a2a90(0x0018cba0u, 0x0015f53du, 0u, 4u);
	write_config_entry_a2a90(0x0018cbacu, 0x0015f57du, 0u, 4u);
	close_handle_a7990(EF_U32(0x00136df8u));
}

/* 0xa81e4, 225 bytes. Open a named script/data file: take the first whitespace-delimited token of NAME (EAX), format "<fmt 0x18d668>" from the default path (0xa7b70), the string pointed to by table 0x1371c0[byte 0x1371ef] and the token, copy 0x18 bytes from SRC (EDX) to the record 0x418678, call the size hook at 0x132ab4 (word result to 0x41868a, complaining through 0x132a74 when zero), load the record with the hook at 0x132ab8 into 0x417278, store that buffer at 0x41868c, run the section parser 0xa82f0 on the record and set byte 0x1371fa to 1. */
void open_named_data_a81e4(uint32_t name, uint32_t src)
{
    char tok[0x98];
    int16_t n = 0;
    uint8_t c;
    for (;;) {
        c = EF_U8(name + (uint32_t)(int32_t)n);
        if (c == 0xau || c == 0xdu || c == 0x20u || c == 0x9u || c == 0u)
            break;
        tok[n] = (char)c;
        n++;
    }
    tok[n] = 0;
    {
        char buf[0x98];
        guest_sprintf_a4342((uint32_t)(uintptr_t)buf, 0x0018d668u, default_path_a7b70(),
                            EF_U32(0x001371c0u + (uint32_t)EF_U8(0x001371efu) * 4u), (uint32_t)(uintptr_t)tok);
        memcpy_dc832(0x00418678u, src, 0x18u);
        EF_U16(0x0041868au) = (uint16_t)guest_callptr_eax_ret_x(g_resource_size_hook, (uint32_t)(uintptr_t)buf);
        if (EF_U16(0x0041868au) == 0u)
            guest_callptr2_x(g_gui_error_hook, 0x0018d670u, (uint32_t)(uintptr_t)buf);
        guest_callptr_eaxedx_ret_x(g_resource_load_hook, (uint32_t)(uintptr_t)buf, 0x00417278u);
    }
    EF_U32(0x0041868cu) = 0x00417278u;
    prepare_scrolling_text_a82f0(0x00418678u);
    EF_U8(0x001371fau) = 1u;
}

/* 0xad440, 81 bytes. Open the resource NAME (EAX) from the default directory plus the subdirectory 0x18dc8c: build the path (0x9c980, strcat 0x9ca57), switch the engine state on first (0xe4188, while byte 0x15f930 is clear), activate the file (0x3cd40), store the handle at OUT (EDX) and reset the engine state (0xe4264) when byte 0x15f930 was clear. */
void open_resource_by_name_ad440(ef_addr32 name, ef_addr32 out)
{
    char path[0x50];
    uint32_t p = (uint32_t)(uintptr_t)path;
    uint32_t h;
    build_default_path_9c980(p);
    (void)strcat_9ca57(p, 0x0018dc8cu);
    (void)strcat_9ca57(p, name);
    if (EF_U8(0x0015f930u) == 0u)
        init_pattern_display_e4188();
    h = activate_object_3cb2c(p);
    EF_U32(out) = h;
    if (EF_U8(0x0015f930u) == 0u)
        reset_engine_e4264();
}

/* 0xc8e58, 224 bytes. When a data-set name is present (byte 0x41f5f0), build the two paths prefix+name+suffix (0x18eee0/0x18eeec, loaded into 0x425c8c, and 0x18ef1c/0x18ef24, loaded into 0x433f34) through the loader pointer at 0x132ab8, reporting a failure through the pointer at 0x132a74; on success of the second load set dword 0x433f30 to 1, rebuild the remap table and clear dword 0x160000. Finally call 0xe9a24(0x2d0, 0x425cbc, 0x419600). */
void load_dataset_files_c8e58(void)
{
    char path[0x90];
    uint32_t p = (uint32_t)(uintptr_t)path;
    if (EF_U8(0x0041f5f0u) == 0u)
        return;
    build_path_9c9c0(p, 0x0018eee0u);
    strcat_9ca57(p, 0x0041f5f0u);
    strcat_9ca57(p, 0x0018eeecu);
    if ((guest_callptr_eaxedx_ret_x(g_resource_load_hook, p, 0x00425c8cu) & 0xffu) == 0u)
        guest_callptr2_x(g_gui_error_hook, 0x0018eef4u, p);
    build_path_9c9c0(p, 0x0018ef1cu);
    strcat_9ca57(p, 0x0041f5f0u);
    strcat_9ca57(p, 0x0018ef24u);
    if ((guest_callptr_eaxedx_ret_x(g_resource_load_hook, p, 0x00433f34u) & 0xffu) == 0u) {
        guest_callptr2_x(g_gui_error_hook, 0x0018ef2cu, p);
    } else {
        EF_U32(0x00433f30u) = 1u;
        rebuild_remap_table_e7e30(0u, 0u, 0u);
        g_texture_atlas_page_index = 0u;
    }
    copy_blocks_e9a24(0x2d0u, 0x00425cbcu, 0x00419600u);
}

/* 0xc8f38, 163 bytes. Load the two fixed data files: the path 0x18ef60 is loaded with the hook at 0x132ab8 into 0x425c8c (failure reported through 0x132a74 with 0x18ef70), 0xe9a24(0x300, 0x425c8c, 0x4195d0) is run, then the path 0x18efa0 is loaded into 0x433f34; on success set dword 0x433f30 to 1, rebuild the remap table and clear dword 0x160000, otherwise report 0x18efac. */
void load_fixed_files_c8f38(void)
{
    char path[0x90];
    uint32_t p = (uint32_t)(uintptr_t)path;
    build_path_9c9c0(p, 0x0018ef60u);
    if ((guest_callptr_eaxedx_ret_x(g_resource_load_hook, p, 0x00425c8cu) & 0xffu) == 0u)
        guest_callptr2_x(g_gui_error_hook, 0x0018ef70u, p);
    copy_blocks_e9a24(0x300u, 0x00425c8cu, 0x004195d0u);
    build_path_9c9c0(p, 0x0018efa0u);
    if ((guest_callptr_eaxedx_ret_x(g_resource_load_hook, p, 0x00433f34u) & 0xffu) == 0u) {
        guest_callptr2_x(g_gui_error_hook, 0x0018efacu, p);
    } else {
        EF_U32(0x00433f30u) = 1u;
        rebuild_remap_table_e7e30(0u, 0u, 0u);
        g_texture_atlas_page_index = 0u;
    }
}

/* 0xca200, 142 bytes. Load the record file NAME: build the default path with NAME appended and the suffix 0x18f058, open it through the indirect 0x132ab4 (error 0x18f05c on failure), read it into an arena block (0x41eea8, error 0x18f084 when empty) and validate it through 0x132ab8 (error 0x18f0c0 unless it returns 1). */
void load_record_file_ca200(uint32_t name)
{
    char buf[0x90];
    uint32_t b = (uint32_t)(uintptr_t)buf;
    uint32_t h;
    build_default_path_abaf0(b);
    strcat_9ca57(b, name);
    strcat_9ca57(b, 0x0018f058u);
    h = guest_callptr_eax_ret_x(g_resource_size_hook, b);
    if (h == 0u)
        guest_callptr2_x(g_gui_error_hook, 0x0018f05cu, b);
    g_ui_style_bitmap_source = arena_take_e29e8(h);
    if (g_ui_style_bitmap_source == 0u)
        guest_callptr1_x(g_gui_error_hook, 0x0018f084u);
    if ((guest_callptr_eaxedx_ret_x(g_resource_load_hook, b, g_ui_style_bitmap_source) & 0xffu) != 1u)
        guest_callptr1_x(g_gui_error_hook, 0x0018f0c0u);
}

/* 0xe3f00, 188 bytes. Parse one "KEY=path" setting (TEXT in EAX): copy the identifier KEY, skip the '=' and build PATH with a leading and a trailing separator (0x190aac) unless it already starts or ends with a backslash. KEY is upper-cased and compared (0xa4380) with 0x190ab0, which stores PATH at 0x15f910, or else with 0x190ab4, which stores it at 0x15f920. The 16 byte KEY and PATH buffers live back to back with the cursor in one frame, so a long value overruns into it (original behaviour). */
void parse_path_setting_e3f00(ef_addr32 text)
{
    uint32_t frame[9];
    uint8_t *f = (uint8_t *)frame;
    ef_addr32 key = ef_guest_address(f);
    ef_addr32 buf = ef_guest_address(f + 0x10);
    ef_addr32 cursor = ef_guest_address(f + 0x20);
    memcpy(f + 0x20, &text, sizeof text);
    copy_identifier_10934c(key, cursor);
    expect_byte_109328(cursor, 0x3du);
    f[0x10] = 0u;
    memcpy(&text, f + 0x20, sizeof text);
    if (EF_U8(text) != 0x5cu)
        strcat_9ca57(buf, 0x00190aacu);
    memcpy(&text, f + 0x20, sizeof text);
    strcat_9ca57(buf, text);
    if (f[0x10 + strlen_ds(buf) - 1u] != 0x5cu)
        strcat_9ca57(buf, 0x00190aacu);
    uppercase_string(key);
    if (guest_strcmp(key, 0x00190ab0u) == 0u) {
        copy_string_9d749(0x0015f910u, buf);
    } else if (guest_strcmp(key, 0x00190ab4u) == 0u) {
        copy_string_9d749(0x0015f920u, buf);
    }
}

/* 0x285b8, 132 bytes. Write the save file header block for the current game file. */
void write_save_header_285b8(void)
{
    uint8_t name[0x98];
    uint32_t handle;

    if (g_use_data_directory == 0)
        format_ui_status_pair(ef_guest_address(name), 0x0018236cu, guest_fn_9c858(0x001822d8u), 0x00125208u);
    else
        format_ui_status_value(ef_guest_address(name), 0x00182374u, 0x00125208u);
    handle = (uint32_t)open_slot_a7948(ef_guest_address(name));
    if (handle == 0xffffffffu)
        ui_report_missing_record(0x00182378u);
    save_parser_state_ab324(handle, 0);
    close_handle_a7990(handle);
}

/* 0x2863c, 130 bytes. Read the save file header block of the current game file. */
void read_save_header_2863c(void)
{
    uint8_t name[0x98];
    uint32_t handle;

    if (g_use_data_directory == 0)
        format_ui_status_pair(ef_guest_address(name), 0x0018236cu, guest_fn_9c858(0x001822d8u), 0x00125208u);
    else
        format_ui_status_value(ef_guest_address(name), 0x00182374u, 0x00125208u);
    handle = (uint32_t)open_slot_a7900(ef_guest_address(name));
    if (handle == 0xffffffffu)
        ui_report_missing_record(0x0018239cu);
    restore_parser_state_ab47c(handle);
    close_handle_a7990(handle);
}

/* 0x287bc, 114 bytes. Build a file name from a format (one of two, chosen by 0x15ee9a), open it, and if that succeeds run 0xab47c and close the handle. */
void open_named_file_287bc(void)
{
    uint8_t name[0x98];
    int32_t handle;
    ef_addr32 buf = (uint32_t)(uintptr_t)name;
    if (g_use_data_directory == 0u)
        guest_sprintf_a4342(buf, 0x001823c0u, guest_fn_9c858(0x001822d8u), 0x00125208u);
    else
        guest_sprintf_a4342(buf, 0x001823c8u, 0x00125208u);
    handle = open_slot_a7900(buf);
    if (handle != -1) {
        restore_parser_state_ab47c((uint32_t)handle);
        close_handle_a7990((uint32_t)handle);
    }
}

/* 0x9cbc4, 98 bytes. Try the two optional handlers (0x40d1f0 gated by bit 0 and 0x40d1f4 gated by bit 1 of 0x132ab0); return 1 if one accepts, else fall back to 0xb3c04. */
uint32_t try_handlers_9cbc4(uint32_t a, uint32_t b)
{
    uint32_t h = g_archive_first;
    if (h != 0u && (g_archive_enable_bits & 1u) && (uint8_t)guest_fn_eba64_x(a, b, h))
        return 1u;
    h = g_archive_second;
    if (h != 0u && (g_archive_enable_bits & 2u) && (uint8_t)guest_fn_eba64_x(a, b, h))
        return 1u;
    return guest_fn_b3c04_x(a, b);
}
