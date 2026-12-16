/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stdarg.h>
#include "ef_abi.h"
#include "ef_guest_memory.h"
#include "ef_globals.h"

/* Formatted write to a handle. */

/* 0xb1bb0, 70 bytes. printf to a handle (100..105): format into a 0x7c-byte buffer and write it (cdecl, variadic; all arguments on the stack). */
void print_to_handle_b1bb0(uint32_t handle, ef_addr32 fmt, ...)
{
    char buf[0x7c];
    va_list ap;
    uint32_t arg_cursor;
    uint32_t len;

    va_start(ap, fmt);
#ifdef EF_DECOMP_NATIVE
    (void)arg_cursor;
    ef_native_vsprintf(ef_guest_address(buf), fmt, ap);
#else
    arg_cursor = ef_guest_address(&ap[0]);
    format_to_buffer_e3022(ef_guest_address(buf), fmt,
                           ef_guest_address(&arg_cursor));
#endif
    len = guest_fn_b1b8b(ef_guest_address(buf));
    write_handle_a7a1c(0, 0, 0, 0, handle, len, ef_guest_address(buf));
    va_end(ap);
}
