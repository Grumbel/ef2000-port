/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Drawing one UI widget into its window's element rectangle. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define WIDGET_TABLE      0x0041edfcu /* window pointers by widget +0x50 */
#define CLIP_RECT         0x0041ec08u

/* Widget fields. Colours and bitmaps come in pairs: normal, then hot. */
#define W_WIDTH           0x04u /* word */
#define W_HEIGHT          0x06u /* word */
#define W_FLAGS           0x1du /* 0x01 hot, 0x40 hidden */
#define W_STYLES          0x1eu /* bits 0..2 normal style, 3..5 hot style */
#define W_TEXT            0x27u
#define W_BITMAP_X        0x33u /* words: x, y, width, height, stride */
#define W_WINDOW          0x50u /* byte index into WIDGET_TABLE */
#define W_FILL            0x7du /* byte; hot at +0x81 */
#define W_OUTLINE_1       0x7fu /* byte; hot at +0x83 */
#define W_OUTLINE_2       0x80u /* byte; hot at +0x84 */
#define W_OUTLINES        0x85u /* 0x20 first, 0x40 second outline */
#define W_OUTLINE_STYLES  0x86u /* low nibble first, high nibble second */
#define W_KIND            0x8cu /* low five bits; 9 is a window title */
#define W_BITMAP          0x8du /* dword; hot at +0x91 */
#define W_BACKGROUND      0x9au
#define W_BACKGROUND_ARG  0xa2u /* word */
#define HOT_OFFSET        4u

#define FLAG_HOT          0x01u
#define FLAG_HIDDEN       0x40u
#define KIND_TITLE        9u

#define WINDOW_FLAGS_A    0x3au
#define WINDOW_FLAGS_B    0x3bu /* 0x04 visible */

#define SLOT_SAVE         1u
#define SLOT_SKIP         2u

static ef_addr32 widget_window(ef_addr32 widget)
{
    return EF_U32(WIDGET_TABLE + (uint32_t)EF_U8(widget + W_WINDOW) * 4u);
}

static int widget_hot(ef_addr32 widget)
{
    return (EF_U8(widget + W_FLAGS) & FLAG_HOT) != 0u;
}

/* A per-state byte or dword: the normal one, or the one HOT_OFFSET on. */
static uint32_t hot_byte(ef_addr32 widget, uint32_t offset)
{
    return EF_U8(widget + offset + (widget_hot(widget) ? HOT_OFFSET : 0u));
}

static int is_title(ef_addr32 widget)
{
    return (EF_U8(widget + W_KIND) & 0x1fu) == KIND_TITLE;
}

static void draw_background(ef_addr32 widget, ef_addr32 bitmap)
{
    draw_clipped_c92e4((uint32_t)(int32_t)g_element_clip_x, (uint32_t)(int32_t)g_element_clip_y, (uint32_t)(int32_t)g_element_clip_w,
                       (uint32_t)(int32_t)g_element_clip_h, (uint32_t)(int32_t)EF_S16(widget + W_BACKGROUND_ARG),
                       (uint32_t)(int32_t)g_element_clip_x, (uint32_t)(int32_t)g_element_clip_y, bitmap);
}

static void draw_shade(ef_addr32 widget)
{
    set_clip_and_shade_c9238((uint32_t)(int32_t)g_element_clip_x, (uint32_t)(int32_t)g_element_clip_y,
                             (uint32_t)(int32_t)(int16_t)(g_element_clip_x + g_element_clip_w),
                             (uint32_t)(int32_t)(int16_t)(g_element_clip_y + g_element_clip_h), hot_byte(widget, W_FILL));
}

/* 0xa6d00, 1025 bytes. Draw a widget of a visible window unless it is
 * hidden. Direct drawing places it in its window and stops when the clip
 * rectangle is off screen; otherwise the slot refresh may skip it or ask
 * for the screen rectangles to be saved and restored around it. With a
 * clip width, a sized widget gets its style's background (0: the
 * selected title or background bitmap, 2: a filled rectangle, 3: a
 * shade, 4: bitmap and shade), its bitmap, outlines and text. Titles
 * also redraw the window frame when the window asks for it, and the
 * window's children. */
void draw_widget_a6d00(ef_addr32 widget)
{
    uint8_t slot = 0; /* unset in the original when drawing directly */
    uint32_t style, outlines;
    ef_addr32 window, bitmap;

    if (widget == 0u)
        return;
    window = widget_window(widget);
    if ((EF_U8(window + WINDOW_FLAGS_B) & 0x04u) == 0u || (EF_U8(widget + W_FLAGS) & FLAG_HIDDEN) != 0u)
        return;
    if (g_gui_direct_draw == 1u) {
        place_window_element_e59cc(window, widget);
        if ((int32_t)g_element_clip_x + g_element_clip_w <= 0 || (int32_t)g_element_clip_y + g_element_clip_h <= 0)
            return;
        if ((int32_t)g_element_clip_x >= (int32_t)g_video_width || (int32_t)g_element_clip_y >= (int32_t)g_video_height)
            return;
        clip_rect_to_screen_e58a8();
    } else {
        slot = refresh_slot_e5830(widget);
        if (slot == SLOT_SKIP)
            return;
        if (slot == SLOT_SAVE && g_gui_direct_draw == 0u)
            save_rect_list_e5114();
    }

    if (g_element_clip_w != 0) {
        if (EF_U16(widget + W_WIDTH) != 0u && EF_U16(widget + W_HEIGHT) != 0u) {
            if (widget_hot(widget))
                style = (EF_U8(widget + W_STYLES) >> 3) & 7u;
            else
                style = EF_U8(widget + W_STYLES) & 7u;
            switch (style) {
            case 0:
                if (is_title(widget) && widget_hot(widget))
                    draw_background(widget, g_selected_title_bitmap);
                else if (EF_U32(widget + W_BACKGROUND) != 0u)
                    draw_background(widget, EF_U32(widget + W_BACKGROUND));
                break;
            case 2:
                fill_rect_clipped_c91c8(hot_byte(widget, W_FILL), (uint16_t)g_element_clip_x, (uint16_t)g_element_clip_y,
                                        (uint16_t)((uint16_t)g_element_clip_x + (uint16_t)g_element_clip_w),
                                        (uint16_t)((uint16_t)g_element_clip_y + (uint16_t)g_element_clip_h));
                break;
            case 4:
                if (EF_U32(widget + W_BACKGROUND) != 0u)
                    draw_background(widget, EF_U32(widget + W_BACKGROUND));
                draw_shade(widget);
                break;
            case 3:
                draw_shade(widget);
                break;
            }

            bitmap = EF_U32(widget + W_BITMAP + (widget_hot(widget) ? HOT_OFFSET : 0u));
            if (bitmap != 0u)
                blit_bitmap_clipped_ca290(bitmap, CLIP_RECT, 0, 0,
                                          (uint32_t)(int32_t)EF_S16(widget + W_BITMAP_X + 4u),
                                          (uint32_t)(int32_t)EF_S16(widget + W_BITMAP_X + 6u),
                                          (uint32_t)(int32_t)(int16_t)((uint16_t)g_element_rect_x + EF_U16(widget + W_BITMAP_X)),
                                          (uint32_t)(int32_t)(int16_t)((uint16_t)g_element_rect_y + EF_U16(widget + W_BITMAP_X + 2u)),
                                          EF_U16(widget + W_BITMAP_X + 8u));
            outlines = EF_U8(widget + W_OUTLINES);
            if ((outlines & 0x20u) != 0u)
                outline_box_c9360(hot_byte(widget, W_OUTLINE_1), EF_U8(widget + W_OUTLINE_STYLES) & 0x0fu);
            if ((EF_U8(widget + W_OUTLINES) & 0x40u) != 0u)
                outline_box_c9360(hot_byte(widget, W_OUTLINE_2), EF_U8(widget + W_OUTLINE_STYLES) >> 4);
        }
        if (EF_U32(widget + W_TEXT) != 0u)
            draw_widget_text_a6c20(widget);
    }

    if (is_title(widget)) {
        window = widget_window(widget);
        if ((EF_U8(window + WINDOW_FLAGS_A) & 0x40u) != 0u || (EF_U8(window + WINDOW_FLAGS_B) & 0x01u) != 0u ||
            (EF_U8(window + WINDOW_FLAGS_A) & 0x20u) != 0u)
            draw_widget_frame_a713c(widget_window(widget));
    }
    if (slot == SLOT_SAVE && g_gui_direct_draw == 0u)
        restore_rect_list_e516c();
    if (is_title(widget))
        redraw_children_a7104(widget_window(widget));
}

/* 0xa7104, 54 bytes. Redraw the kind 1..3 children of a widget, stopping at the first kind 0. */
void redraw_children_a7104(ef_addr32 widget)
{
    ef_addr32 child;

    for (child = EF_U32(widget + 0x91u); child != 0; child = EF_U32(child + 0x21u)) {
        uint8_t kind = EF_U8(child + 0x8cu) & 0x1fu;

        if (kind == 0)
            return;
        if (kind == 1 || kind == 2 || kind == 3)
            draw_widget_a6d00(child);
    }
}

/* 0xa7260, 57 bytes. Redraw all children of a widget (both original branches are identical). */
void redraw_all_children_a7260(ef_addr32 widget)
{
    ef_addr32 child;

    for (child = EF_U32(widget + 0x91u); child != 0; child = EF_U32(child + 0x21u))
        draw_widget_a6d00(child);
}
