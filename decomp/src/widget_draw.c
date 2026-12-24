/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Drawing the icons of a window. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define CLIP_RECT         0x0041ec08u


#define SLOT_SAVE         1u
#define SLOT_SKIP         2u

static int icon_selected(ef_addr32 icon)
{
    return (EF_ICON(icon)->flags & EF_ICON_SELECTED) != 0u;
}

static uint32_t background_colour(ef_addr32 icon)
{
    return icon_selected(icon) ? EF_ICON(icon)->selected_background_colour : EF_ICON(icon)->background_colour;
}

static void draw_background(ef_addr32 icon, ef_addr32 bitmap)
{
    draw_clipped_c92e4((uint32_t)(int32_t)g_element_clip_x, (uint32_t)(int32_t)g_element_clip_y, (uint32_t)(int32_t)g_element_clip_w,
                       (uint32_t)(int32_t)g_element_clip_h, (uint32_t)(int32_t)(int16_t)EF_ICON(icon)->background_stride,
                       (uint32_t)(int32_t)g_element_clip_x, (uint32_t)(int32_t)g_element_clip_y, bitmap);
}

static void draw_shade(ef_addr32 icon)
{
    set_clip_and_shade_c9238((uint32_t)(int32_t)g_element_clip_x, (uint32_t)(int32_t)g_element_clip_y,
                             (uint32_t)(int32_t)(int16_t)(g_element_clip_x + g_element_clip_w),
                             (uint32_t)(int32_t)(int16_t)(g_element_clip_y + g_element_clip_h), background_colour(icon));
}

/* 0xa6d00, 1025 bytes. Draw an icon of an open window unless it is disabled:
 * the background (0 the bitmap, 2 a colour, 3 a shade over what is there,
 * 4 the bitmap and a shade), the sprite, the boxes and the text. The title
 * bar draws the icons beside it too. Outside of direct drawing only the part
 * that no other window covers is drawn. */
void draw_gui_icon(ef_addr32 icon)
{
    uint8_t slot = 0; /* unset in the original when drawing directly */
    uint32_t style, outlines;
    ef_addr32 window, bitmap;

    if (icon == 0u)
        return;
    window = g_gui_windows[EF_ICON(icon)->window_number];
    if ((EF_WINDOW(window)->state & EF_WINDOW_OPEN) == 0u || (EF_ICON(icon)->flags & EF_ICON_DISABLED) != 0u)
        return;
    if (g_gui_direct_draw == 1u) {
        place_window_icon(window, icon);
        if ((int32_t)g_element_clip_x + g_element_clip_w <= 0 || (int32_t)g_element_clip_y + g_element_clip_h <= 0)
            return;
        if ((int32_t)g_element_clip_x >= (int32_t)g_video_width || (int32_t)g_element_clip_y >= (int32_t)g_video_height)
            return;
        clip_rect_to_screen_e58a8();
    } else {
        slot = clip_icon_to_uncovered(icon);
        if (slot == SLOT_SKIP)
            return;
        if (slot == SLOT_SAVE && g_gui_direct_draw == 0u)
            save_rect_list_e5114();
    }

    if (g_element_clip_w != 0) {
        if (EF_ICON(icon)->width != 0u && EF_ICON(icon)->height != 0u) {
            if (icon_selected(icon))
                style = (EF_ICON(icon)->fill >> 3) & 7u;
            else
                style = EF_ICON(icon)->fill & 7u;
            switch (style) {
            case 0:
                if (EF_ICON_KIND(icon) == EF_ICON_TITLE && icon_selected(icon))
                    draw_background(icon, g_selected_title_bitmap);
                else if (EF_ICON(icon)->background_bitmap != 0u)
                    draw_background(icon, EF_ICON(icon)->background_bitmap);
                break;
            case 2:
                fill_rect_clipped_c91c8(background_colour(icon), (uint16_t)g_element_clip_x, (uint16_t)g_element_clip_y,
                                        (uint16_t)((uint16_t)g_element_clip_x + (uint16_t)g_element_clip_w),
                                        (uint16_t)((uint16_t)g_element_clip_y + (uint16_t)g_element_clip_h));
                break;
            case 4:
                if (EF_ICON(icon)->background_bitmap != 0u)
                    draw_background(icon, EF_ICON(icon)->background_bitmap);
                draw_shade(icon);
                break;
            case 3:
                draw_shade(icon);
                break;
            }

            bitmap = icon_selected(icon) ? EF_ICON(icon)->on_bitmap : EF_ICON(icon)->off_bitmap;
            if (bitmap != 0u)
                blit_bitmap_clipped_ca290(bitmap, CLIP_RECT, 0, 0,
                                          (uint32_t)(int32_t)(int16_t)EF_ICON(icon)->sprite_width,
                                          (uint32_t)(int32_t)(int16_t)EF_ICON(icon)->sprite_height,
                                          (uint32_t)(int32_t)(int16_t)((uint16_t)g_element_rect_x + EF_ICON(icon)->sprite_x),
                                          (uint32_t)(int32_t)(int16_t)((uint16_t)g_element_rect_y + EF_ICON(icon)->sprite_y),
                                          EF_ICON(icon)->sprite_stride);
            outlines = EF_ICON(icon)->box;
            if ((outlines & EF_ICON_BOX) != 0u)
                outline_box_c9360(icon_selected(icon) ? EF_ICON(icon)->selected_box_colour : EF_ICON(icon)->box_colour, EF_ICON(icon)->line_style & 0x0fu);
            if ((EF_ICON(icon)->box & EF_ICON_SECOND_BOX) != 0u)
                outline_box_c9360(icon_selected(icon) ? EF_ICON(icon)->selected_second_box_colour : EF_ICON(icon)->second_box_colour, EF_ICON(icon)->line_style >> 4);
        }
        if (EF_ICON(icon)->text != 0u)
            draw_icon_text(icon);
    }

    if (EF_ICON_KIND(icon) == EF_ICON_TITLE) {
        window = g_gui_windows[EF_ICON(icon)->window_number];
        if ((EF_WINDOW(window)->parts & EF_WINDOW_CLOSE) != 0u || (EF_WINDOW(window)->state & EF_WINDOW_RESIZE) != 0u ||
            (EF_WINDOW(window)->parts & EF_WINDOW_BACK) != 0u)
            draw_title_bar_end(g_gui_windows[EF_ICON(icon)->window_number]);
    }
    if (slot == SLOT_SAVE && g_gui_direct_draw == 0u)
        restore_rect_list_e516c();
    if (EF_ICON_KIND(icon) == EF_ICON_TITLE)
        draw_title_bar_icons(g_gui_windows[EF_ICON(icon)->window_number]);
}

/* 0xa7104, 54 bytes. Draw the icons "Close", "Back" and
 * "FullSize" of a window; they come before its own. */
void draw_title_bar_icons(ef_addr32 window)
{
    ef_addr32 icon;

    for (icon = EF_WINDOW(window)->icons; icon != 0; icon = EF_ICON(icon)->next) {
        uint8_t kind = EF_ICON(icon)->kind & 0x1fu;

        if (kind == 0)
            return;
        if (kind == EF_ICON_CLOSE || kind == EF_ICON_BACK || kind == EF_ICON_FULLSIZE)
            draw_gui_icon(icon);
    }
}

/* 0xa7260, 57 bytes. Draw all icons of a window. */
void draw_window_icons(ef_addr32 window)
{
    ef_addr32 icon;

    for (icon = EF_WINDOW(window)->icons; icon != 0; icon = EF_ICON(icon)->next)
        draw_gui_icon(icon);
}
