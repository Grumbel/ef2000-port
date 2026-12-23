/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Formatted messages of the debug and error paths. */

#include <stdarg.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#ifdef EF_DECOMP_NATIVE
#include "ef_native_config.h"
#endif

/* 0xa9aa8, 273 bytes. Report the fatal text EAX. With byte 0x1371ff set only byte 0x137200 is set. Otherwise clear byte 0x1371ee and, unless byte 0x1371f9 is set, clear the screen buffer (0xdc2c0), blacken the palette (0xd65e8), print the upper-cased text with format 0x18d818 at (15, 20) and the hint 0x18d82c at (15, 20, colour 0x12) with 0xdd370, show the page 0x18d698 (0xf2660, 0xdc250), load the palette 0x464060 (0xd663c) and wait for the key code 0x15 or 0x31 in byte 0x41f833; code 0x31 raises the error text 0x18d840 through the error hook. Then, with byte 0x137206 set, run 0xde4b0, format the text with 0x18d7e8 into 0x419160 and set byte 0x1371f8. */
void report_fatal_text_a9aa8(ef_addr32 text)
{
	char buf[0x64];
	uint8_t key;

	if (g_parser_state_1371ff != 0u) {
		g_parser_state_137200 = 1u;
		return;
	}
	g_menu_presentation_disabled = 0u;
	if (g_script_condition_automatic == 0u) {
		clear_buffer_dc2c0();
		set_black_palette_d65e8();
		guest_sprintf_a4342(ef_guest_address(buf), 0x0018d818u, uppercase_string(text));
		draw_text_font6_dd370(0xfu, 0x14u, 0xau, ef_guest_address(buf));
		draw_text_font6_dd370(0xfu, 0x14u, 0x12u, 0x0018d82cu);
		load_page_palette_f2660(0x0018d698u);
		toggle_page_dc250();
		apply_palette_d663c(0x00464060u);
		g_key_scancode = 0u;
		for (;;) {
			key = g_key_scancode;
			if (key == 0x15u || key == 0x31u)
				break;
		}
		set_black_palette_d65e8();
		if (g_key_scancode == 0x31u)
			guest_callptr1_x(g_gui_error_hook, 0x0018d840u);
	}
	if (g_data_on_cd != 0u)
		mouse_request_de4b0();
	guest_sprintf_a4342(0x00419160u, 0x0018d7e8u, text);
	EF_U8(0x001371f8u) = 1u;
}

/* 0xcc6c0, 132 bytes. cdecl, variadic (SIZE, FMT, ...): allocate SIZE bytes (0xc3f70); when that fails report through the pointer at 0x132a74 either the formatted message FMT (with the following arguments) or, when FMT is 0, the default text at 0x18f408; then zero the SIZE bytes at the returned pointer (0xb3fb0) and return it. */
uint32_t alloc_zeroed_cc6c0(uint32_t size, uint32_t fmt, ...)
{
    char msg[0x84];
    uint32_t p, i;
    va_list ap;
    p = tail_jump_c3f70(size);
    if (p == 0u) {
        if (fmt != 0u) {
            uint32_t arg_cursor;
            va_start(ap, fmt);
#ifdef EF_DECOMP_NATIVE
            (void)arg_cursor;
            ef_native_vsprintf(ef_guest_address(msg), fmt, ap);
#else
            arg_cursor = (uint32_t)(uintptr_t)&ap[0];
            format_to_buffer_e3022((uint32_t)(uintptr_t)msg, fmt,
                                   (uint32_t)(uintptr_t)&arg_cursor);
#endif
            va_end(ap);
        } else {
            for (i = 0; i < 17u; i++)
                msg[i] = (char)EF_U8(0x0018f408u + i);
        }
        guest_callptr1_x(g_gui_error_hook, (uint32_t)(uintptr_t)msg);
    }
    fill_bytes_b3fb0(p, 0u, size);
    return p;
}

/* 0xe8784, 105 bytes. Variadic cdecl diagnostic: when byte 0x1600a6 is set, format FMT with its arguments into a 0x140-byte stack buffer and pass the format string 0x190cc0, dword 0x464390, word 0x16007c and the buffer to the error callback at 0x132a74. Returns 0. */
uint32_t report_formatted_e8784(ef_addr32 fmt, ...)
{
    if (EF_U8(0x001600a6u) != 0u) {
        char buf[0x140];
        va_list ap;
        uint32_t arg_cursor;
        va_start(ap, fmt);
#ifdef EF_DECOMP_NATIVE
        (void)arg_cursor;
        ef_native_vsprintf(ef_guest_address(buf), fmt, ap);
#else
        arg_cursor = (uint32_t)(uintptr_t)&ap[0];
        format_to_buffer_e3022((uint32_t)(uintptr_t)buf, fmt,
                               (uint32_t)(uintptr_t)&arg_cursor);
#endif
        va_end(ap);
        guest_callptr4c_x(g_gui_error_hook, 0x00190cc0u, g_cfg_file_name, g_cfg_line_number, (uint32_t)(uintptr_t)buf);
    }
    return 0u;
}

/* 0xea50c, 234 bytes. cdecl, variadic (FMT, ...): increment the nesting counter byte 0x160638; only when it becomes 1 format the message; when it is not empty and the log handle (dword 0x132a78) is open, rewrite the template (0xea4c0), build message + 0x19154c + 0x1329ec + 0x19154c and write it to the log (0xb3d00 with the handle, the text and its length). The formatted message is then handed to 0xeb448. */
void log_message_ea50c(uint32_t fmt, ...)
{
    char msg[0x280];
    char line[0x280];
    va_list ap;
    uint32_t arg_cursor;
    uint32_t m = (uint32_t)(uintptr_t)msg, l = (uint32_t)(uintptr_t)line;
    EF_U8(0x00160638u) = (uint8_t)(EF_U8(0x00160638u) + 1u);
    if ((int8_t)EF_U8(0x00160638u) != 1)
        return;
    va_start(ap, fmt);
    arg_cursor = (uint32_t)(uintptr_t)&ap[0];
    format_to_buffer_e3022(m, fmt, (uint32_t)(uintptr_t)&arg_cursor);
    va_end(ap);
    if (msg[0] != 0 && g_tactcom_error_path != 0u) {
        rewrite_template_ea4c0();
        copy_string_9d749(l, m);
        strcat_9ca57(l, 0x0019154cu);
        strcat_9ca57(l, 0x001329ecu);
        strcat_9ca57(l, 0x0019154cu);
        (void)write_whole_file_b3d00(g_tactcom_error_path, l, strlen_ds(l));
    }
    enter_handler_eb448(m);
}

/* 0xeb2c0, 99 bytes. Printf-style message (cdecl, FORMAT and varargs on the stack) formatted into a 0x280-byte buffer, then, if the counter byte 0x160794 became 1 after being incremented, 0x1915e0 is appended and the buffer is handed to 0xeb448. */
void format_and_enter_eb2c0(ef_addr32 fmt, ...)
{
    char buf[0x284];
    va_list ap;
    uint32_t arg_cursor;
    EF_U8(0x00160794u)++;
    if (EF_U8(0x00160794u) == 1u) {
        va_start(ap, fmt);
#ifdef EF_DECOMP_NATIVE
        (void)arg_cursor;
        ef_native_vsprintf(ef_guest_address(buf), fmt, ap);
#else
        arg_cursor = (uint32_t)(uintptr_t)&ap[0];
        format_to_buffer_e3022((uint32_t)(uintptr_t)buf, fmt,
                               (uint32_t)(uintptr_t)&arg_cursor);
#endif
        va_end(ap);
        strcat_9ca57((uint32_t)(uintptr_t)buf, 0x001915e0u);
        enter_handler_eb448((uint32_t)(uintptr_t)buf);
    }
}

/* 0xac7c8, 30 bytes. Print a diagnostic and abort with the given argument. */
void report_fatal_ac7c8(uint32_t value)
{
    fade_palette_out_de648(0x004195d0u);
    guest_fatal_arg(0x0018dc60u, value);
}
