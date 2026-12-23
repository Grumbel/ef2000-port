/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"
#ifdef EF_DECOMP_NATIVE
#include "ef_native_menu.h"
#endif

typedef struct {
    uint16_t top, left;
    uint8_t reserved[0x0a];
    uint8_t shadow, progressive;
    uint8_t font, color;
    uint16_t length;
    ef_addr32 text;
} ef_scrolling_text_prefix;

EF_STATIC_ASSERT(scrolling_text_top, offsetof(ef_scrolling_text_prefix, top) == 0);
EF_STATIC_ASSERT(scrolling_text_left, offsetof(ef_scrolling_text_prefix, left) == 2);
EF_STATIC_ASSERT(scrolling_text_shadow, offsetof(ef_scrolling_text_prefix, shadow) == 0x0e);
EF_STATIC_ASSERT(scrolling_text_progressive, offsetof(ef_scrolling_text_prefix, progressive) == 0x0f);
EF_STATIC_ASSERT(scrolling_text_font, offsetof(ef_scrolling_text_prefix, font) == 0x10);
EF_STATIC_ASSERT(scrolling_text_color, offsetof(ef_scrolling_text_prefix, color) == 0x11);
EF_STATIC_ASSERT(scrolling_text_length, offsetof(ef_scrolling_text_prefix, length) == 0x12);
EF_STATIC_ASSERT(scrolling_text_text, offsetof(ef_scrolling_text_prefix, text) == 0x14);

/* 0xa82f0, 607 bytes. EAX=record; all other GPRs preserved. The CS jump
 * table at a82c8 selects the ten original font modes. No EAX result is
 * consumed by the callers at a82af/a8978/a8a6a/a8b1a/a8cb0/a8d99. */
void prepare_scrolling_text_a82f0(ef_addr32 record)
{
    ef_addr32 text = EF_U32(record + 0x14u);
    uint32_t position = 0u;
    uint32_t column = 0u;
    uint32_t line = 0u;

    g_scrolling_text_record = record;
    g_scrolling_text_top = EF_U16(record);
    g_scrolling_text_left = EF_U16(record + 2u);
    while ((int32_t)(int16_t)position <
           (int32_t)EF_U16(g_scrolling_text_record + 0x12u)) {
        ef_addr32 terminator;
        ef_addr32 output;
        uint8_t c;

        for (;;) {
            /* The original reads the byte before checking the length. */
            c = EF_U8(text + (uint32_t)(int32_t)(int16_t)position);
            if (c == '^' || c == '\n' || c == '\r' ||
                (int32_t)(int16_t)position >=
                (int32_t)EF_U16(g_scrolling_text_record + 0x12u))
                break;
            output = 0x004187f8u + (uint32_t)((int32_t)(int16_t)line * 0x50);
            c = (uint8_t)to_upper_ascii(c);
            position++;
            EF_U8(output + (uint32_t)(int32_t)(int16_t)column) = c;
            column++;
        }
        terminator = text + (uint32_t)(int32_t)(int16_t)position;
        if (EF_U8(terminator) == '^') {
#ifdef EF_DECOMP_NATIVE
            native_menu_boundary(0xa81e4u);
#else
            open_named_data_a81e4(terminator + 1u, record);
#endif
            return;
        }
        output = 0x004187f8u + (uint32_t)((int32_t)(int16_t)line * 0x50);
        /* ORIGINAL BUG: no line/column capacity checks before these stores. */
        EF_U8(output + (uint32_t)(int32_t)(int16_t)column) = 0u;
        EF_U16(0x004187a8u + (uint32_t)((int32_t)(int16_t)line * 2)) =
            (uint16_t)expand_placeholders_a80b0(output);
        c = EF_U8(terminator);
        line++;
        /* CR always skips two bytes, without checking for a following LF. */
        if (c == '\r')
            position += 2u;
        else if (c == '\n')
            position++;
        column = 0u;
    }

    g_scrolling_text_line_count = (uint16_t)line;
    g_scrolling_text_total_characters = 0u;
    line = 0u;
    while ((int16_t)line < g_scrolling_text_line_count) {
        uint32_t offset = (uint32_t)((int32_t)(int16_t)line * 2);
        ef_addr32 output = 0x004187f8u + (uint32_t)((int32_t)(int16_t)line * 0x50);
        uint32_t width;
        uint8_t font;

        g_scrolling_text_total_characters = (uint16_t)(g_scrolling_text_total_characters +
                                              EF_U16(0x004187a8u + offset));
        font = EF_U8(g_scrolling_text_record + 0x10u);
        switch (font) {
        case 0: width = text_width_6_dd728(output); break;
        case 1:
        case 2:
            {
                int32_t scale = font == 1u ? 8 : 6;
                int32_t count = EF_S16(0x004187a8u + offset);

                EF_U16(0x004187d0u + offset) = (uint16_t)(160 - (count * scale) / 2);
                EF_U16(0x00418780u + offset) = (uint16_t)(EF_U16(0x004187a8u + offset) * scale);
            }
            line++;
            continue;
        case 3: width = text_width_4_dced0(output); break;
        case 4: width = text_width_6_dd210(output); break;
        case 5: width = text_width_5_dd10c(output); break;
        case 6: width = text_width_dd2f4(output); break;
        case 7: width = text_width_17_dd460(output); break;
        case 8: width = text_width_5_dd55c(output); break;
        case 9: width = text_width_raw_dd650(output); break;
        default:
            line++;
            continue;
        }
        EF_U16(0x00418780u + offset) = (uint16_t)width;
        EF_U16(0x004187d0u + offset) =
            (uint16_t)(160 - EF_S16(0x00418780u + offset) / 2);
        line++;
    }
    remember_clock_a7d34();
    g_scrolling_text_tick_remainder = 0u;
}

/* 0xa86e4. Consume Space only if there are characters left to reveal. */
void clamp_word_425fa6(void)
{
    if (g_key_scancode == 0x39u &&
        g_scrolling_text_visible_characters < (int16_t)g_scrolling_text_total_characters) {
        g_scrolling_text_visible_characters = g_scrolling_text_total_characters;
        g_key_scancode = 0u;
    }
}

static void draw_scrolling_line(ef_addr32 text, uint32_t line, int32_t top)
{
    if (EF_U8(g_scrolling_text_record + 0x0eu) != 0u) {
        draw_mode_dispatch_a8660(text,
            (uint32_t)((int32_t)(int16_t)g_scrolling_text_left + 1),
            (uint32_t)(top + 1), 0u, (uint32_t)(int32_t)(int16_t)line);
    }
    draw_mode_dispatch_a8660(text, (uint32_t)(int32_t)(int16_t)g_scrolling_text_left,
        (uint32_t)top, EF_U8(g_scrolling_text_record + 0x11u),
        (uint32_t)(int32_t)(int16_t)line);
}

/* Original local frame: the partial line occupies the first 80 bytes.
 * Keep the following live slots at their original offsets: unchecked
 * partial-line writes can overwrite them. The high word at +5a is unused. */
typedef struct {
    uint8_t partial[0x50];
    uint32_t line_offset, line_index;
    uint16_t top, unused;
} ef_scrolling_draw_frame;

EF_STATIC_ASSERT(scrolling_draw_line_offset, offsetof(ef_scrolling_draw_frame, line_offset) == 0x50);
EF_STATIC_ASSERT(scrolling_draw_line_index, offsetof(ef_scrolling_draw_frame, line_index) == 0x54);
EF_STATIC_ASSERT(scrolling_draw_top, offsetof(ef_scrolling_draw_frame, top) == 0x58);
EF_STATIC_ASSERT(scrolling_draw_frame_size, sizeof(ef_scrolling_draw_frame) == 0x5c);

/* 0xa8718, 574 bytes. No register inputs: the record is read from 4191d0.
 * All GPRs except EAX are preserved. Render complete lines or reveal a
 * clock-paced prefix; the last prefix is drawn even when it is empty. */
void draw_scrolling_text_a8718(void)
{
    uint32_t line = 0u;
    uint32_t top = g_scrolling_text_top;

    if (EF_U8(g_scrolling_text_record + 0x0fu) == 0u) {
        while ((int16_t)line < g_scrolling_text_line_count) {
            draw_scrolling_line(0x004187f8u + (uint32_t)((int32_t)(int16_t)line * 0x50),
                                line, (int32_t)(int16_t)top);
            line++;
            top += mode_code_a7dac();
        }
    } else {
#ifdef EF_DECOMP_NATIVE
        ef_addr32 local = native_menu_frame() + 0xe40u;
#else
        ef_scrolling_draw_frame frame;
        ef_addr32 local = ef_guest_address(&frame);
#endif
        uint32_t remaining;
        uint32_t copied = 0u;
        uint32_t ticks;
        int32_t advance;

        clamp_word_425fa6();
        ticks = (uint32_t)clock_delta_a7d40();
        g_scrolling_text_tick_remainder = (uint16_t)(g_scrolling_text_tick_remainder + ticks);
        advance = (int16_t)g_scrolling_text_tick_remainder / 2;
        g_scrolling_text_visible_characters = (uint16_t)((uint16_t)g_scrolling_text_visible_characters + advance);
        g_scrolling_text_tick_remainder = (uint16_t)(g_scrolling_text_tick_remainder - advance * 2);
        if (g_scrolling_text_visible_characters > (int16_t)g_scrolling_text_total_characters)
            g_scrolling_text_visible_characters = g_scrolling_text_total_characters;
        remaining = (uint16_t)g_scrolling_text_visible_characters;
        EF_U16(local + 0x58u) = g_scrolling_text_top;

        while ((int16_t)remaining > 0 &&
               (int16_t)remaining >= EF_S16(0x004187a8u +
                   (uint32_t)((int32_t)(int16_t)line * 2))) {
            ef_addr32 text;
            uint32_t length;

            EF_U32(local + 0x54u) = (uint32_t)(int32_t)(int16_t)line;
            EF_U32(local + 0x50u) = (uint32_t)((int32_t)(int16_t)line * 0x50);
            text = 0x004187f8u + EF_U32(local + 0x50u);
            draw_scrolling_line(text, line, (int32_t)EF_S16(local + 0x58u));
            line++;
            length = EF_U16(0x004187a8u + EF_U32(local + 0x54u) * 2u);
            top = EF_U16(local + 0x58u);
            top += mode_code_a7dac();
            remaining -= length;
            EF_U16(local + 0x58u) = (uint16_t)top;
        }
        /* ORIGINAL BUG: unsigned comparison against a sign-extended word;
         * no capacity check on the 80-byte partial-line buffer. */
        while (copied < (uint32_t)(int32_t)(int16_t)remaining) {
            uint8_t c = EF_U8(0x004187f8u +
                (uint32_t)((int32_t)(int16_t)line * 0x50) + copied);
            copied++;
            EF_U8(local + copied - 1u) = c;
        }
        EF_U8(local + copied) = 0u;
        draw_scrolling_line(local, line, (int32_t)EF_S16(local + 0x58u));
    }
}

/* 0xa7dac, 70 bytes. Map the mode byte at [[0x4191d0]+0x10] (0..9) to a code through a jump table; out of range gives 0. */
uint32_t mode_code_a7dac(void)
{
    static const uint8_t codes[10] = { 0xd, 9, 6, 0x10, 0xc, 7, 7, 0x12, 9, 7 };
    uint8_t mode = EF_U8(g_scrolling_text_record + 0x10u);
    return mode <= 9u ? codes[mode] : 0u;
}

/* 0xa8578, 229 bytes. Draw the text at ECX with the font selected by the byte at [[0x4191d0] + 0x10] (0..9: 0xdd788, 0xf23ac, 0xf261c, 0xdccd8, 0xdd26c, 0xdd1b0, 0xdd370, 0xdd4c4, 0xdd5bc, 0xdd6a0) at (X, Y) in the colour byte COLOUR; fonts above 9 draw nothing. X and Y are sign extended from 16 bits. */
void draw_text_by_font_a8578(int32_t x, int32_t y, uint32_t colour, uint32_t text)
{
    int32_t sx = (int16_t)x;
    int32_t sy = (int16_t)y;
    uint32_t col = colour & 0xffu;
    switch (EF_U8(g_scrolling_text_record + 0x10u)) {
    case 0: draw_text_font0_dd788(col, (uint32_t)sx, (uint32_t)sy, text); break;
    case 1: draw_text_f23ac((uint8_t)col, sx, sy, text); break;
    case 2: draw_text_f261c(col, (uint32_t)sx, (uint32_t)sy, text); break;
    case 3: draw_text_4_dccd8((uint8_t)col, sx, (uint16_t)sy, text); break;
    case 4: draw_text_upper_dd26c(col, (uint32_t)sx, (uint32_t)sy, text); break;
    case 5: draw_text_5_dd1b0((uint8_t)col, sx, (uint16_t)sy, text); break;
    case 6: draw_text_font6_dd370(col, (uint32_t)sx, (uint32_t)sy, text); break;
    case 7: draw_text_large_dd4c4(col, (uint32_t)sx, (uint32_t)sy, text); break;
    case 8: draw_text_medium_dd5bc(col, (uint32_t)sx, (uint32_t)sy, text); break;
    case 9: draw_text_small_dd6a0(col, (uint32_t)sx, (uint32_t)sy, text); break;
    default: break;
    }
}

/* 0xa8660, 129 bytes. (ret 4) Dispatch on the mode byte at [[0x4191d0]+4]: 0 passes the arguments straight on to 0xa8578, 1 mirrors x against 0x13f using a table at 0x418780, 2 offsets x from a table at 0x4187d0. */
void draw_mode_dispatch_a8660(uint32_t eax, uint32_t edx, uint32_t ebx, uint32_t ecx, uint32_t index)
{
    uint8_t mode = EF_U8(g_scrolling_text_record + 4u);
    uint32_t col = ecx & 0xffu;
    if (mode == 0u) {
        draw_text_by_font_a8578((uint32_t)(int32_t)(int16_t)edx, (uint32_t)(int32_t)(int16_t)ebx, col, eax);
    } else if (mode == 1u) {
        uint32_t entry = (index & 0xffff0000u) | EF_U16(0x00418780u + (uint32_t)(int32_t)(int16_t)index * 2u);
        uint32_t x = edx + (0x13fu - entry);
        draw_text_by_font_a8578((uint32_t)(int32_t)(int16_t)x, (uint32_t)(int32_t)(int16_t)ebx, col, eax);
    } else if (mode == 2u) {
        uint16_t x = (uint16_t)(edx + EF_U16(0x004187d0u + (uint32_t)(int32_t)(int16_t)index * 2u));
        draw_text_by_font_a8578((uint32_t)(int32_t)(int16_t)x, (uint32_t)(int32_t)(int16_t)ebx, col, eax);
    }
}

/* 0x1f8c4, 75 bytes. Pop the head of the queue at 0x19b0d0. */
uint32_t queue_pop_1f8c4(void)
{
    int16_t count = (int16_t)g_scroll_text_queue_count;
    uint32_t head = 0;
    int16_t i;

    if (count == 0) {
        g_scroll_text_queue_count = 0;
        return 0;
    }
    head = EF_U32(0x0019b0d0u);
    g_scroll_last_text = head;
    for (i = 0; i < count; i++)
        EF_U32(0x0019b0d0u + (uint32_t)((int32_t)i * 4)) = EF_U32(0x0019b0d4u + (uint32_t)((int32_t)i * 4));
    g_scroll_text_queue_count = (uint16_t)(count - 1);
    return head;
}

/* 0xd7bf0, 77 bytes. Shift four window words by ten. */
void shift_window_d7bf0(void)
{
    EF_U16(0x00420e84u) = (uint16_t)(EF_U16(0x00420e84u) + 0x0au);
    EF_U16(0x00420e88u) = (uint16_t)(EF_U16(0x00420e88u) + 0x0au);
    EF_U16(0x00420e8cu) = (uint16_t)(EF_U16(0x00420e8cu) + 0x0au);
    EF_U16(0x00420e90u) = (uint16_t)(EF_U16(0x00420e90u) + 0x0au);
}
