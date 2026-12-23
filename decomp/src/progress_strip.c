/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The strip of the loading screen. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x98ac0, 166 bytes. Restore the screen strip saved at 0x40cd72/0x40cd74: when a saved position exists, put the 0x23x0x1e strip at 0x12dda4 back there; otherwise capture two strips (AL selects the left or right panel position) from the screen into 0x40c124 and redraw them from 0x408590. Marks the position as unset afterwards. */
void restore_strip_98ac0(uint32_t a)
{
    if (g_progress_strip_x != 0xffffu) {
        put_screen_rows_eb050(g_progress_strip_x, g_progress_strip_y, 0x23u, 0x1eu, EF_U32(0x0012dda4u));
    } else if ((a & 0xffu) == 0u) {
        get_screen_rows_eb1f0(0xfu, 0xa0u, 0x23u, 0x1eu, 0x0040c124u);
        get_screen_rows_eb1f0(0xfu, 0xa0u, 0xfdu, 0x1eu, 0x00408590u);
    } else {
        get_screen_rows_eb1f0(0x41u, 0x168u, 0x23u, 0x1eu, 0x0040c124u);
        get_screen_rows_eb1f0(0x41u, 0x168u, 0x1fcu, 0x1eu, 0x00408590u);
    }
    g_progress_strip_x = 0xffffu;
}

/* 0x98b68, 104 bytes. Save the 0x23x0x1e screen strip at (X, Y) (negative values clamp to 0) into 0x12dda4, remember the position at 0x40cd74/0x40cd72 and draw the 0x40c958 sprite over it. */
void save_and_draw_strip_98b68(uint32_t x, uint32_t y)
{
    if ((int16_t)x < 0)
        x = 0u;
    if ((int16_t)y < 0)
        y = 0u;
    get_screen_rows_eb1f0((uint16_t)x, (uint16_t)y, 0x23u, 0x1eu, EF_U32(0x0012dda4u));
    g_progress_strip_x = (uint16_t)x;
    g_progress_strip_y = (uint16_t)y;
    blit_transparent_cd957(0u, 0x1eu, 0x23u, (uint16_t)y, (uint16_t)x, 0x0040c958u);
}

/* Original 0x98658 (1126 bytes). Draw the loading/progress panel: AL selects the
 * low-resolution (0) or high-resolution (nonzero) layout.  Restores the strip
 * saved by 0x98ac0, prints the message at 0x12dda0, draws a rectangular
 * frame through the record at 0x4208e4..0x4208ec, fills the percentage bar
 * from 0x40c11c, prints the percentage and saves the strips; at 100% the
 * strip rows are copied back and the saved positions invalidated. */
void draw_progress_panel_98658(uint8_t highRes)
{
    char buf[0x50];
    ef_addr32 text = ef_guest_address(buf);
    int32_t percent;
    int32_t length;
    int32_t filled;
    uint32_t textX, textY;

    restore_strip_98ac0(highRes);
    guest_sprintf_a4342(text, 0x0018ad88u, EF_U32(0x0012dda0u));
    length = (int32_t)guest_string_length(EF_U32(0x0012dda0u));
    if (highRes == 0u) {
        draw_glyph_string_eb008(0xfu, (uint32_t)(0x140 - (length * 4 + length)) >> 1, 0xa5u, text);
        filled = (int32_t)((uint32_t)g_progress_percent * 0xdau) / 100;
        put_screen_rows_eb050(0xfu, 0xa0u, 0x23u, 0x1eu, 0x0040c124u);
        g_line_request.x0 = 0xfu;
        g_line_request.color = 7u;
        g_line_request.y0 = 0xa0u;
        g_line_request.x1 = 0x32u;
        g_line_request.y1 = 0xa0u;
        draw_current_line();
        g_line_request.x0 = 0x32u;
        g_line_request.x1 = 0x32u;
        g_line_request.color = 7u;
        g_line_request.y0 = 0xa0u;
        g_line_request.y1 = 0xbeu;
        draw_current_line();
        g_line_request.x0 = 0x32u;
        g_line_request.color = 7u;
        g_line_request.y0 = 0xbeu;
        g_line_request.x1 = 0xfu;
        g_line_request.y1 = 0xbeu;
        draw_current_line();
        g_line_request.x0 = 0xfu;
        g_line_request.x1 = 0xfu;
        g_line_request.color = 7u;
        g_line_request.y0 = 0xbeu;
        g_line_request.y1 = 0xa0u;
        draw_current_line();
        fill_rect_ceccc(7u, 0x32, 0xae, filled + 0x32, 0xaf);
        filled += 0x32;
        save_and_draw_strip_98b68((uint32_t)(int32_t)(int16_t)filled, 0xa0u);
        textY = 0xadu;
        textX = 0u;
    } else {
        draw_glyph_string_eb008(0xfu, (uint32_t)(0x280 - (length * 4 + length)) >> 1, 0x16du, text);
        filled = (int32_t)((uint32_t)g_progress_percent * 0x1b6u) / 100;
        put_screen_rows_eb050(0x41u, 0x168u, 0x23u, 0x1eu, 0x0040c124u);
        g_line_request.x1 = 0x64u;
        g_line_request.color = 7u;
        g_line_request.x0 = 0x41u;
        g_line_request.y0 = 0x168u;
        g_line_request.y1 = 0x168u;
        draw_current_line();
        g_line_request.x0 = 0x64u;
        g_line_request.x1 = 0x64u;
        g_line_request.color = 7u;
        g_line_request.y0 = 0x168u;
        g_line_request.y1 = 0x186u;
        draw_current_line();
        g_line_request.x1 = 0x64u;
        g_line_request.color = 7u;
        g_line_request.x0 = 0x41u;
        g_line_request.y0 = 0x186u;
        g_line_request.y1 = 0x186u;
        draw_current_line();
        g_line_request.color = 7u;
        g_line_request.x0 = 0x41u;
        g_line_request.y0 = 0x168u;
        g_line_request.x1 = 0x41u;
        g_line_request.y1 = 0x186u;
        draw_current_line();
        fill_rect_ceccc(7u, 0x64, 0x176, filled + 0x64, 0x177);
        filled += 0x64;
        save_and_draw_strip_98b68((uint32_t)(int32_t)(int16_t)filled, 0x168u);
        textY = 0x175u;
        textX = 1u;
    }
    guest_sprintf_a4342(text, 0x0018ad8cu, (uint32_t)g_progress_percent);
    percent = g_progress_percent;
    if (percent < 10)
        draw_glyph_string_eb008(0xfu, textX ? 0x4du : 0x1bu, textY, text);
    else if (percent < 100)
        draw_glyph_string_eb008(0xfu, textX ? 0x4au : 0x18u, textY, text);
    else
        draw_glyph_string_eb008(0xfu, textX ? 0x47u : 0x15u, textY, text);
    flip_video_page();
    if (g_progress_percent == 100) {
        if (textX)
            put_screen_rows_eb050(0x41u, 0x168u, 0x1fcu, 0x1eu, 0x00408590u);
        else
            put_screen_rows_eb050(0xfu, 0xa0u, 0xfdu, 0x1eu, 0x00408590u);
        g_progress_strip_y = 0xffffu;
        g_progress_strip_x = 0xffffu;
    }
}

/* 0x391d0, 52 bytes. Forget the strip's position and draw its picture
 * "eficon2.lbm" into the buffer 0x40c958. */
void init_progress_strip(void)
{
    g_progress_strip_y = 0xffffu;
    g_progress_strip_x = 0xffffu;
    draw_iff_to_buffer_c36b4(0x001834f8u, 0, 0, 0x23, 0x1e, 0x0040c958u);
}

/* 0x985b0, 66 bytes. Start the progress display for the values from START to
 * END; a negative range is fatal. */
void start_progress(uint8_t mode, uint32_t target, uint32_t start, uint32_t end)
{
    int32_t length = (int32_t)(end - start);

    EF_U32(0x0012dda0u) = target;
    EF_U32(0x0040c120u) = start;
    EF_U32(0x0040c118u) = (uint32_t)length;
    if (length < 0)
        ui_report_missing_record(0x0018ad5cu);
    g_progress_percent = 0;
    draw_progress_panel_98658(mode);
}

/* 0x3918c, 22 bytes. Dword 0x1a1780 = 0x53ecc, byte 0x1a363a = 0. */
void install_callback_53ecc(void)
{
    EF_U32(0x001a1780u) = 0x00053eccu;
    g_flight_frozen = 0;
}

/* 0x985f4, 97 bytes. Show VALUE, measured from dword 0x40c120, as a
 * percentage of dword 0x40c118 when the percentage has changed. */
void show_progress(uint8_t channel, int32_t value)
{
    int32_t total = EF_S32(0x0040c118u);
    int32_t percent;
    if (total == 0)
        return;
    percent = ((value - EF_S32(0x0040c120u)) * 100) / total;
    if (percent <= 0)
        percent = 0;
    else if (percent >= 100)
        percent = 100;
    if (percent == g_progress_percent)
        return;
    g_progress_percent = percent;
    draw_progress_panel_98658(channel);
}
