/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"

/* 0x11d695, 15 bytes. Run-time stack overflow path, reached by the
 * stack probe 0x11d677 (when SS still equals the segment saved at 0x17e604)
 * and by the text write path 0x10f26a when less than 0xb0 bytes of stack
 * remain. Reports "Stack Overflow!" with exit code 1.
 *
 * The original has no return after the call: 12 zero bytes of padding and
 * the byte-dispatch table of 0x11dab0 (0x11d6b0..0x11dab0) follow. The call
 * returns only when the debugger flag byte at 0x17ee30 is set, which no game
 * code writes, and a debugger resumed the INT3 in 0x1204b6; the original
 * then executes padding and table data. That path has no defined behavior,
 * so the C terminates through the fatal exit instead. */
void stack_overflow_11d695(void)
{
	report_error_11d258((ef_addr32)(uintptr_t)g_stack_overflow_message, 1u);
	fatal_exit_1e9((ef_addr32)(uintptr_t)g_stack_overflow_message, 1u);
}
