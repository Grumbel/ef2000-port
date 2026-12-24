/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Word wrap of a text. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Original 0xe1e6c (1257 bytes). Word-wrap the NUL-terminated text TEXT for
 * font FONT into the line-node chain hanging off the window (ef_gui_text_line), handling
 * spaces, newlines (0xd) and tabs (9), then flag the object and redraw it. */
#define E1E6C_NEXT_NODE(node, obj)                                         \
    do {                                                                   \
        ef_addr32 next_ = EF_U32((node) + 0xau);                           \
        if (next_ != 0u) {                                                 \
            (node) = next_;                                                \
        } else {                                                           \
            next_ = alloc_zeroed_ab840(0x12u);                             \
            if (next_ == 0u)                                               \
                fatal_with_arg_e1948(obj);                                 \
            EF_U32((node) + 0xau) = next_;                                 \
            (node) = next_;                                                \
        }                                                                  \
    } while (0)

void set_window_text(ef_addr32 window, ef_addr32 text, uint8_t font)
{
    ef_addr32 node, old;
    uint16_t cdx, x0, xs, y, n, cnt9, savedX, savedN;
    int16_t maxX;
    ef_addr32 savedT;
    uint32_t t10, c;
    int32_t xv;

    if (window == 0u || font >= 10u || EF_U8(0x00419adau + ((uint32_t)font << 11)) == 0u)
        return;
    t10 = (uint32_t)font * 10u;
    EF_WINDOW(window)->text_font = (uint8_t)((EF_WINDOW(window)->text_font & 0xe1u) | (uint8_t)(((uint32_t)font & 0xfu) * 2u));
    if (text == 0u) {
        EF_WINDOW(window)->text_font = (uint8_t)(EF_WINDOW(window)->text_font & 0xfeu);
        if (g_gui_in_window_routine != 0u)
            return;
        draw_gui_window(EF_WINDOW(window)->number);
        return;
    }
    node = EF_WINDOW(window)->text_lines;
    if (node == 0u) {
        node = alloc_zeroed_ab840(0x12u);
        if (node == 0u)
            fatal_with_arg_e1948(window);
        EF_WINDOW(window)->text_lines = node;
    }
    maxX = (int16_t)(EF_WINDOW(window)->work_width - EF_WINDOW(window)->text_margin_right);
    x0 = EF_WINDOW(window)->text_margin_left;
    cdx = x0;
    xs = x0;
    y = EF_WINDOW(window)->text_margin_top;
    EF_TEXT_LINE(node)->text = text;
    EF_TEXT_LINE(node)->x = cdx;
    EF_TEXT_LINE(node)->y = y;
    n = 0u;
    cnt9 = 0u;
    savedT = 0u;
    savedX = 0u;
    savedN = 0u;
    if (EF_U8(text) == 0u)
        goto post;
main_loop:
    c = EF_U8(text);
    if (c == 0x20u) {
        cdx = (uint16_t)(cdx + EF_U8(0x001378d9u + t10));
        if ((int16_t)cdx < maxX) {
            text++;
            if (n == 0u) {
                EF_TEXT_LINE(node)->x = cdx;
                EF_TEXT_LINE(node)->text = text;
                goto check;
            }
            n++;
            goto check;
        }
        text++;
        goto check;
    }
    if (c == 0xdu) {
        if (n != 0u) {
            old = node;
            E1E6C_NEXT_NODE(node, window);
            EF_TEXT_LINE(old)->length = n;
        }
        text++;
        n = 0u;
        cnt9 = 0u;
        EF_TEXT_LINE(node)->x = x0;
        y = (uint16_t)(y + EF_U8(0x001378dbu + t10));
        EF_TEXT_LINE(node)->text = text;
        xs = x0;
        cdx = x0;
        EF_TEXT_LINE(node)->y = y;
        goto check;
    }
    if (c == 9u) {
        if (cnt9 == 0u) {
            int32_t lim = (int32_t)EF_WINDOW(window)->text_first_tab + (int32_t)(int16_t)x0;

            if (lim > (int32_t)(int16_t)cdx)
                cdx = (uint16_t)(x0 + (uint16_t)EF_WINDOW(window)->text_first_tab);
        } else {
            int32_t tw = (int32_t)EF_U8(0x001378dcu + t10);
            int32_t q = ((int32_t)(int16_t)cdx - (int32_t)(int16_t)x0) / tw;

            cdx = (uint16_t)((q + 1) * tw + (int32_t)(int16_t)x0);
        }
        cnt9++;
        if ((int16_t)cdx >= maxX) {
            text++;
            goto check;
        }
        if (n == 0u) {
            text++;
            EF_TEXT_LINE(node)->x = cdx;
            EF_TEXT_LINE(node)->text = text;
            goto check;
        }
        old = node;
        EF_TEXT_LINE(node)->length = n;
        E1E6C_NEXT_NODE(node, window);
        EF_TEXT_LINE(node)->x = cdx;
        text++;
        EF_TEXT_LINE(node)->y = y;
        n = 0u;
        EF_TEXT_LINE(node)->text = text;
        goto check;
    }
    if (EF_U8(0x004198d2u + ((uint32_t)font << 11) + c * 8u) == 0u) {
        if (EF_U8(text) != 0u) {
            text++;
            n++;
        }
        goto check;
    }
    savedX = cdx;
    savedT = text;
    savedN = n;
    if (EF_U8(text) == 0u)
        goto check;
inner:
    c = EF_U8(text);
    if (EF_U8(0x004198d2u + ((uint32_t)font << 11) + c * 8u) == 0u)
        goto check;
    cdx = (uint16_t)(cdx + EF_U8(0x004198d2u + ((uint32_t)font << 11) + c * 8u) +
                     EF_U8(0x001378dau + t10));
    if ((int16_t)cdx < maxX) {
        text++;
        n++;
        goto inner_tail;
    }
    if ((int32_t)(int16_t)savedX == (int32_t)xs) {
        EF_TEXT_LINE(node)->length = n;
        E1E6C_NEXT_NODE(node, window);
        xv = (int32_t)(int16_t)x0;
        if ((int32_t)EF_WINDOW(window)->text_indent + xv < (int32_t)maxX - 0xc)
            xv += (int32_t)EF_WINDOW(window)->text_indent;
        cdx = (uint16_t)xv;
        xs = (uint16_t)xv;
        y = (uint16_t)(y + EF_U8(0x001378dbu + t10));
        savedX = cdx;
        savedT = text;
        EF_TEXT_LINE(node)->x = cdx;
        EF_TEXT_LINE(node)->y = y;
        n = 0u;
        EF_TEXT_LINE(node)->text = text;
        savedN = 0u;
        if (EF_U8(text) != 0u)
            goto inner;
        goto check;
    }
    if (savedN != 0u) {
        old = node;
        EF_TEXT_LINE(node)->length = savedN;
        E1E6C_NEXT_NODE(node, window);
        (void)old;
    }
    xv = (int32_t)(int16_t)x0;
    if ((int32_t)EF_WINDOW(window)->text_indent + xv < (int32_t)maxX - 0xc)
        xv += (int32_t)EF_WINDOW(window)->text_indent;
    cdx = (uint16_t)xv;
    xs = (uint16_t)xv;
    y = (uint16_t)(y + EF_U8(0x001378dbu + t10));
    savedX = cdx;
    text = savedT;
    n = 0u;
    EF_TEXT_LINE(node)->y = y;
    EF_TEXT_LINE(node)->x = cdx;
    EF_TEXT_LINE(node)->text = text;
    savedN = 0u;
inner_tail:
    if (EF_U8(text) != 0u)
        goto inner;
check:
    if (EF_U8(text) != 0u)
        goto main_loop;
post:
    if (n != 0u) {
        old = node;
        EF_TEXT_LINE(node)->length = n;
        E1E6C_NEXT_NODE(node, window);
        (void)old;
    }
    EF_TEXT_LINE(node)->x = 0u;
    EF_TEXT_LINE(node)->y = 0u;
    EF_TEXT_LINE(node)->length = 0u;
    EF_WINDOW(window)->text_font = (uint8_t)(EF_WINDOW(window)->text_font | 1u);
    old = EF_WINDOW(window)->text_lines;
    node = EF_TEXT_LINE(old)->next;
    EF_TEXT_LINE(old)->previous = 0u;
    while (node != 0u) {
        EF_TEXT_LINE(node)->previous = old;
        old = node;
        node = EF_TEXT_LINE(node)->next;
    }
    if (g_gui_in_window_routine != 0u)
        return;
    draw_gui_window(EF_WINDOW(window)->number);
}
