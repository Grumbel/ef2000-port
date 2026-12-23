/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Formatted text in the view and its width. */

#include <stdarg.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x3d308, 97 bytes. Draw a formatted string at character cell (col, row) with a one-pixel shadow: col * 8, row * 9 pixels (cdecl, variadic). */
void draw_formatted_text_3d308(int32_t col, int32_t row, ef_addr32 fmt, ...)
{
    char buf[0x50];
    va_list ap;
    uint32_t arg_cursor;
    int32_t x;
    int32_t y;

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
    x = (int16_t)(col << 3);
    y = (int16_t)(row * 9);
    draw_text_e30e0(0, (uint32_t)(x + 1), (uint32_t)(y + 1), ef_guest_address(buf));
    draw_text_e30e0(1, (uint32_t)x, (uint32_t)y, ef_guest_address(buf));
}

/* 0x48bb0, 131 bytes. Draw a formatted string at (x, y) with the renderer chosen by mode (1: 0x15a14, 2: 0xe5db4, otherwise 0xe605c); the first argument is a colour byte (cdecl, variadic). */
void draw_formatted_text_mode_48bb0(uint32_t color, uint32_t mode, int32_t x, int32_t y, ef_addr32 fmt, ...)
{
    char buf[0x50];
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
    if ((uint8_t)mode == 1)
        guest_fn_15a14_x(color & 0xffu, (int16_t)x, (int16_t)y, ef_guest_address(buf));
    else if ((uint8_t)mode == 2)
        guest_fn_e5db4_x(color & 0xffu, (int16_t)x, (int16_t)y, ef_guest_address(buf));
    else
        guest_fn_e605c_x(color & 0xffu, (int16_t)x, (int16_t)y, ef_guest_address(buf));
}

/* 0x48c34, 91 bytes. Width of a formatted string: mode 1 uses the proportional font width, mode 2 six pixels per character, anything else eight (cdecl, variadic). */
int32_t formatted_text_width_48c34(uint32_t mode, ef_addr32 fmt, ...)
{
    char buf[0x50];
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
    if ((uint8_t)mode == 1)
        return (int32_t)text_width_159a0(ef_guest_address(buf));
    if ((uint8_t)mode == 2)
        return (int32_t)strlen_ds(ef_guest_address(buf)) * 6;
    return (int32_t)(strlen_ds(ef_guest_address(buf)) << 3);
}

#ifndef EF_DECOMP_NATIVE /* the native runtime formats with host vsprintf */
/* 0xa4342, 48 bytes. sprintf: format into buf (callback 0xa432f) and terminate it (cdecl, variadic). */
int32_t guest_sprintf_a4342(ef_addr32 buf, ef_addr32 fmt, ...)
{
    va_list ap;
    uint32_t arg_cursor;
    uint32_t length;

    va_start(ap, fmt);
    arg_cursor = (uint32_t)(uintptr_t)&ap[0];
    length = guest_fn_ed133_f(buf, fmt, (uint32_t)(uintptr_t)&arg_cursor, 0x000a432fu);
    va_end(ap);
    EF_U8(buf + length) = 0;
    return (int32_t)length;
}
#endif

#ifdef EF_DECOMP_NATIVE
/* Callers name 0x48bb0 and 0x48c34 with fixed arguments; the format
 * pointer is the last one and takes no further arguments. */
void draw_tactical_coordinate_marker(uint8_t mark, uint32_t mode, int32_t x, int32_t y, uint32_t aux)
{
    draw_formatted_text_mode_48bb0(mark, mode, x, y, aux);
}

int32_t draw_tactical_mode_item(uint32_t mode, ef_addr32 item)
{
    return formatted_text_width_48c34(mode, item);
}

void guest_fn_48bb0(uint32_t color, uint32_t mode, int32_t x, int32_t y, ef_addr32 fmt)
{
    draw_formatted_text_mode_48bb0(color, mode, x, y, fmt);
}

void guest_fn_48c90(uint32_t color, uint32_t x, uint32_t y, ef_addr32 text)
{
    draw_shadowed_text_48c90(color, (int32_t)x, (int32_t)y, text);
}

uint32_t guest_fn_48d5c_x(ef_addr32 text)
{
    return formatted_width_48d5c(text);
}
#endif

/* 0xe3022, 21 bytes. Format into a buffer through 0xed133 and terminate the result. */
uint32_t format_to_buffer_e3022(ef_addr32 buffer, ef_addr32 format, ef_addr32 args)
{
    uint32_t length = guest_fn_ed133_f(buffer, format, args, 0x000e300fu);

    EF_U8(buffer + length) = 0;
    return length;
}
