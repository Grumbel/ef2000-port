/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Start, exit and fatal errors of the C library. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x1e9, 57 bytes. EAX=message, EDX=exit code. PUSH EDX/PUSH EAX
 * saves the code below the message; after opening CON, POP EDX recovers
 * the message for the write, and the later POP EAX recovers the exit code. */
void fatal_exit_1e9(ef_addr32 message, uint32_t code)
{
	uint32_t in[7], out[7];
	uint8_t sregs[12];
	uint32_t len = 0u;

	segread_9be0d((uint32_t)(uintptr_t)sregs);
	in[0] = 0x3d01u; in[1] = 0u; in[2] = 0u; in[3] = 0x120d1bu; in[4] = 0u; in[5] = 0u; in[6] = 0u;
	guest_dos_int_x(0x21u, (uint32_t)(uintptr_t)in, (uint32_t)(uintptr_t)out, (uint32_t)(uintptr_t)sregs);
	while (EF_U8(message + len) != 0u)
		len++;
	in[0] = 0x4000u; in[1] = out[0] & 0xffffu; in[2] = len; in[3] = message; in[4] = 0u; in[5] = 0u; in[6] = 0u;
	guest_dos_int_x(0x21u, (uint32_t)(uintptr_t)in, (uint32_t)(uintptr_t)out, (uint32_t)(uintptr_t)sregs);
	run_exit_handlers_9bdbb(0u, 0xffu);
	in[0] = 0x4c00u | (code & 0xffu); in[1] = 0u; in[2] = 0u; in[3] = 0u; in[4] = 0u; in[5] = 0u; in[6] = 0u;
	guest_dos_int_x(0x21u, (uint32_t)(uintptr_t)in, (uint32_t)(uintptr_t)out, (uint32_t)(uintptr_t)sregs);
}

/* 0x222, 9 bytes. Load the data segment register from the word at code-segment offset 0x120cd4. Segments are flat in this port, so there is no observable effect. */
void load_ds_from_120cd4_222(void)
{
}

/* 0xd68, 183 bytes. Report a bad record P (stack, cdecl): when its word at +0x26 is set and the wrapping byte counter 0x120d2c reaches zero after incrementing, dump the record and its linked record at +0x34 (fields at +0x00..+0x18 of each plus the words and dwords at +0x1c..+0x38, with 0xd08 applied to the word at +0x24) through the error hook at 0x132a74 with the format 0x17f268. */
void report_bad_record_d68(ef_addr32 p)
{
    ef_addr32 q;
    if (EF_U16(p + 0x26u) == 0u)
        return;
    EF_U8(0x00120d2cu) = (uint8_t)(EF_U8(0x00120d2cu) + 1u);
    if (EF_U8(0x00120d2cu) != 0u)
        return;
    q = EF_U32(p + 0x34u);
    guest_callptr26_x(g_gui_error_hook, 0x0017f268u, EF_U16(p + 0x24u), guest_fn_d08_x(EF_U16(p + 0x24u)),
                      EF_U32(p + 0x28u), EF_U32(p + 0x30u), EF_U16(p + 0x2cu), EF_U16(p + 0x38u),
                      EF_U16(p + 0x1cu), EF_U16(p + 0x1eu), EF_U16(p + 0x20u), EF_U16(p + 0x22u),
                      EF_U32(p), EF_U32(p + 4u), EF_U32(p + 8u), EF_U32(p + 0xcu), EF_U32(p + 0x10u),
                      EF_U32(p + 0x14u), EF_U32(p + 0x18u), q, EF_U32(q), EF_U32(q + 4u), EF_U32(q + 8u),
                      EF_U32(q + 0xcu), EF_U32(q + 0x10u), EF_U32(q + 0x14u), EF_U32(q + 0x18u));
}

/* 0x9bdbb, 79 bytes. Run the registered exit handlers with priority between MIN (AL) and MAX (DL): the 6-byte records at 0x195ade..0x195af0 hold a state byte (2 = already run), a priority byte and a handler pointer (dword at +2). Repeatedly pick the pending record chosen by the scan (each candidate whose priority is not below the running value replaces the choice), call its handler if the chosen priority is not above MAX and the pointer is non-zero, mark it done, and rescan until nothing is pending. */
void run_exit_handlers_9bdbb(uint32_t eax, uint32_t edx)
{
	uint8_t max = (uint8_t)edx;
	uint8_t min = (uint8_t)eax;

	for (;;) {
		uint32_t esi = 0x195adeu;
		uint32_t edi = 0x195af0u;
		uint32_t ebx = edi;
		uint8_t al = min;

		while (esi < edi) {
			if (EF_U8(esi) != 2u && !(al > EF_U8(esi + 1u))) {
				ebx = esi;
				al = EF_U8(esi + 1u);
			}
			esi += 6u;
		}
		if (ebx == edi)
			return;
		if (!(al > max)) {
			uint32_t fn = EF_U32(ebx + 2u);
			if (fn != 0u)
				guest_callptr0_x(fn);
		}
		EF_U8(ebx) = 2u;
	}
}

/* 0x9d834, 258 bytes. Initialise the C-runtime style globals: zero 0x132b08/0x132b0c and byte 0x132ac2, point 0x411080 at 0x18b22c, set -1 into 0x417160/0x132b18/words 0x132ac4, 0x132ad0, 0x132ad2, clear byte 0x132b1c and words 0x40f140/0x40f142, set word 0x132b10 = 1, and store the table pointers 0x9d770..0x9d780 into 0x132ad4..0x132af0. On the first call only (byte 0x132b12 clear) build the default path in 0x41719a, append 0x18b234 to it, run 0x9da80 and mark the byte. */
void init_runtime_globals_9d834(void)
{
    g_quoted_string_table = 0u;
    g_quoted_string_storage = 0u;
    EF_U32(0x00411080u) = 0x0018b22cu;
    g_campaign_ended = 0u;
    g_page_load_remaining = 0xffffffffu;
    g_state_file_handle = 0xffffffffu;
    g_state_file_mode = 0u;
    g_page_point_request_hook = 0x0009d778u;
    g_page_relation_hook = 0x0009d77cu;
    g_page_script_idle_hook = 0x0009d77cu;
    EF_U16(0x0040f140u) = 0u;
    EF_U16(0x0040f142u) = 0u;
    g_next_resource_slot = 1u;
    g_page_script_saved_value = 0xffffu;
    g_page_script_saved_page = 0xffffu;
    g_setup_shape_page = 0xffffu;
    g_positioned_record_hook = 0x0009d770u;
    g_page_point_transform_hook = 0x0009d780u;
    EF_U32(0x00132adcu) = 0x0009d774u;
    g_page_script_points_hook = 0x0009d77cu;
    g_page_script_pair_hook = 0x0009d77cu;
    if (EF_U8(0x00132b12u) == 0u) {
        build_default_path_9c980(0x0041719au);
        strcat_9ca57(0x0041719au, 0x0018b234u);
        load_page_name_table_9da80();
        EF_U8(0x00132b12u) = 1u;
    }
}

/* 0x1111b1, 25 bytes. Compare the dword at 0x17d7c0 with -1 and do nothing either way (an empty check left over in the runtime). */
void AIL_API_set_USE16_ISR(void)
{
    (void)g_ail_timer_divisor;
}

/* 0x1111ca, 23 bytes. Set the dword at 0x17d7c0 to -1 (frame with saved registers, no arguments). */
void AIL_API_restore_USE16_ISR(void)
{
    g_ail_timer_divisor = 0xffffffffu;
}

/* 0x11d258, 29 bytes. Preserve the incoming message/code around the
 * debugger hook, then forward EAX=message and EDX=code to the fatal exit. */
void report_error_11d258(ef_addr32 message, uint32_t code)
{
	if (debugger_hook_1204b6() == 0u)
		fatal_exit_1e9(message, code);
}

/* 0x11d63f, 29 bytes. Return the pending pushed-back character in dword 0x132a50 (clearing it) or, when none is pending, read one character from the console (int 21h, AH = 1). */
uint32_t read_console_char_11d63f(void)
{
    uint32_t c = EF_U32(0x00132a50u);
    EF_U32(0x00132a50u) = 0u;
    if (c == 0u) {
        uint32_t in[7];
        uint32_t out[7];
        uint8_t sregs[12];
        segread_9be0d((uint32_t)(uintptr_t)sregs);
        in[0] = 0x0100u;
        in[1] = 0u;
        in[2] = 0u;
        in[3] = 0u;
        in[4] = 0u;
        in[5] = 0u;
        in[6] = 0u;
        guest_dos_int_x(0x21u, (uint32_t)(uintptr_t)in, (uint32_t)(uintptr_t)out, (uint32_t)(uintptr_t)sregs);
        c = out[0] & 0xffu;
    }
    return c;
}

/* 0x1204b6, 21 bytes. Debugger hook: when the flag byte at 0x17ee30 is set the original executes INT 3 (a debugger-only breakpoint call) and returns its result; otherwise returns 0. Without a debugger attached the result is 0, so this draft always returns 0. */
uint32_t debugger_hook_1204b6(void)
{
	return 0u;
}

/* 0xea470, 42 bytes. Install the exit handler and restart; abort when called with a mode other than 1. */
void install_exit_handler_ea470(uint32_t mode)
{
    if (mode != 1)
        ui_report_missing_record(0x00191538u);
    guest_fn_10dc7f(2, 0x0010dc40u);
    guest_fn_81c();
}

/* 0xeb272, 22 bytes. The C library's _exit: run the vector cleanup and
 * the last exit hook, then end the program with CODE (0x20d). */
void exit_now_eb272(uint32_t code)
{
    guest_callptr0_x(g_break_vector_cleanup);
    guest_callptr0_x(EF_U32(0x00160790u));
    guest_fn_20d(code);
}

/* 0xeb25a, 24 bytes. The C library's exit: run the exit hook at 0x160788
 * and the vector cleanup, then leave through 0xeb272. */
void exit_program_eb25a(uint32_t code)
{
    guest_callptr0_x(EF_U32(0x00160788u));
    guest_callptr0_x(g_break_vector_cleanup);
    exit_now_eb272(code);
}

/* 0xd08, 93 bytes. Select a record address by kind. */
ef_addr32 record_for_kind(int32_t kind)
{
    switch (kind) {
    case 0: return 0x0017f1c8u;
    case 6: return 0x0017f1d4u;
    case 9: return 0x0017f1e4u;
    case 10: return 0x0017f200u;
    case 11: return 0x0017f20cu;
    case 12: return 0x0017f220u;
    case 13: return 0x0017f22cu;
    case 14: return 0x0017f248u;
    default: return 0x0017f254u;
    }
}
