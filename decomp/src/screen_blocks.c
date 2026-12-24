/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Saving, restoring and copying blocks of the screen. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xdd870, 80 bytes. Take the mouse pointer off the screen: put the saved
 * area below it back, if any, and mark it as not shown. */
void hide_pointer(void)
{
    if (g_pointer_saved_x != -1)
        put_screen_rows_eb050((uint16_t)g_pointer_saved_x, (uint16_t)g_pointer_saved_y, g_pointer_width, g_pointer_height, g_pointer_saved_pixels);
    g_pointer_saved_x = 0xffffu;
}

/* 0xdd8c0, 14 bytes. Draw the mouse pointer (0xdd8dc) unless it is shown
 * already (word 0x15ee94 not -1). */
void show_pointer(void)
{
    if (g_pointer_saved_x == -1)
        draw_pointer();
}

/* 0xdd8d0, 12 bytes. Take the mouse pointer off the screen, read the mouse
 * and draw the pointer at its new place. The original runs on into 0xdd8dc
 * for the last step. */
void update_mouse_pointer(void)
{
    guest_fn_dd870_s();
    guest_fn_ddae0_s();
    draw_pointer();
}

/* 0xeb050, 94 bytes. Copy a packed buffer of rows to the framebuffer at (x, y). */
void put_screen_rows_eb050(uint32_t x, uint32_t y, uint32_t width, uint32_t rows, ef_addr32 bufArg)
{
    uint32_t dst = g_raster_framebuffer + EF_U32(0x00163200u + (y & 0xffffu) * 4u) + (x & 0xffffu);
    /* The original counts the caller-owned rows slot down in place. */
    ef_addr32 buf = bufArg;
    volatile uint32_t *rowsSlot = &rows;
    if ((uint16_t)*rowsSlot == 0u)
        return;
    do {
        guest_fn_e9a24(width & 0xffffu, buf, dst);
        dst += g_raster_pitch;
        (*rowsSlot)--;
        buf += width & 0xffffu;
    } while ((uint16_t)*rowsSlot > 0u);
}

/* 0xeb0b0, 89 bytes. Copy rows of bytes into the framebuffer at (x, y), advancing the destination by the row stride at 0x1631f4. */
void copy_rows_to_screen_eb0b0(uint32_t x, uint32_t y, uint32_t width, uint32_t rows, uint32_t src_stride, ef_addr32 src)
{
    uint32_t dst = g_raster_framebuffer + EF_U32(0x00163200u + (y & 0xffffu) * 4u) + (x & 0xffffu);
    uint32_t n = rows;
    if ((uint16_t)n == 0u)
        return;
    do {
        n--;
        guest_fn_e9a24(width & 0xffffu, src, dst);
        dst += g_raster_pitch;
        src += src_stride & 0xffffu;
    } while ((uint16_t)n > 0u);
}

/* 0xeb1f0, 94 bytes. Copy rows from the framebuffer at (x, y) into a packed buffer. */
void get_screen_rows_eb1f0(uint32_t x, uint32_t y, uint32_t width, uint32_t rows, ef_addr32 bufArg)
{
    uint32_t dst = g_raster_framebuffer + EF_U32(0x00163200u + (y & 0xffffu) * 4u) + (x & 0xffffu);
    /* The original counts the caller-owned rows slot down in place. */
    ef_addr32 buf = bufArg;
    volatile uint32_t *rowsSlot = &rows;
    if ((uint16_t)*rowsSlot == 0u)
        return;
    do {
        guest_fn_e9a24(width & 0xffffu, dst, buf);
        dst += g_raster_pitch;
        (*rowsSlot)--;
        buf += width & 0xffffu;
    } while ((uint16_t)*rowsSlot > 0u);
}
