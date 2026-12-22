/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stdarg.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Formatted text width. */

static uint32_t formatted_width_common(ef_addr32 fmt, va_list ap, uint32_t shift)
{
    char buf[0x50];
    uint32_t w;
#ifdef EF_DECOMP_NATIVE
    ef_native_vsprintf(ef_guest_address(buf), fmt, ap);
#else
    uint32_t arg_cursor = (uint32_t)(uintptr_t)&ap[0];
    format_to_buffer_e3022((uint32_t)(uintptr_t)buf, fmt,
                           (uint32_t)(uintptr_t)&arg_cursor);
#endif
    if (g_tactical_display_mode == 0u)
        return text_width_159a0(ef_guest_address(buf));
    w = guest_fn_b1b8b(ef_guest_address(buf));
    return w << shift;
}

/* 0x48d5c, 68 bytes. printf-format a string and return its width: the text width for zoom 0, else its length times 4. Variadic; all arguments on the stack. */
uint32_t formatted_width_48d5c(ef_addr32 fmt, ...)
{
    va_list ap;
    uint32_t w;
    va_start(ap, fmt);
    w = formatted_width_common(fmt, ap, 2u);
    va_end(ap);
    return w;
}

/* 0x48da0, 68 bytes. Same with length times 8 for the nonzero zoom. */
uint32_t formatted_width_48da0(ef_addr32 fmt, ...)
{
    va_list ap;
    uint32_t w;
    va_start(ap, fmt);
    w = formatted_width_common(fmt, ap, 3u);
    va_end(ap);
    return w;
}

#ifdef EF_DECOMP_NATIVE
/* Some callers name 0x48da0 with the format as its only argument. */
int32_t guest_fn_48da0(ef_addr32 fmt)
{
    return (int32_t)formatted_width_48da0(fmt);
}
#endif
