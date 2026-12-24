/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Widgets of the menu system: order, size and redraw. */

#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xa46f0, 38 bytes. Find the window NAME and in it the icon KEY, and store both
 * at DST (ESI). Neither may be missing. */
ef_addr32 find_gui_window_and_icon(ef_addr32 dst, ef_addr32 name, ef_addr32 key)
{
    ef_addr32 root = find_gui_window(name);
    ef_addr32 widget = find_gui_icon(root, key);
    EF_U32(dst) = root;
    EF_U32(dst + 4u) = widget;
    return dst;
}

/* 0xa48ac, 237 bytes. Show the window ID just in front of the window AFTER. */
void show_gui_window_above(uint32_t id, uint32_t after)
{
    uint16_t count = g_gui_windows_counted;
    uint16_t i;
    uint16_t j;
    uint8_t found = 0u;
    uint16_t id16 = (uint16_t)id;
    if (id16 == 0u || id16 > count)
        return;
    if ((EF_WINDOW(g_gui_windows[id16])->state & EF_WINDOW_DEFINED) == 0u)
        return;
    for (i = 0; i < count; i++) {
        uint16_t e = g_gui_window_order[i];
        if (id16 == e) {
            EF_WINDOW(g_gui_windows[e])->state |= EF_WINDOW_OPEN;
            return;
        }
    }
    i = 0;
    while (i < count && !found) {
        if ((uint16_t)after == g_gui_window_order[i])
            found = 1u;
        i++;
    }
    if (!found)
        return;
    EF_WINDOW(g_gui_windows[id16])->state |= EF_WINDOW_OPEN;
    j = (uint16_t)(count - 1u);
    while (j > i) {
        g_gui_window_order[j] = g_gui_window_order[j - 1];
        j--;
    }
    g_gui_window_order[i] = id16;
}

/* 0xa499c, 130 bytes. Show the window ID in front of all others,
 * and in front of it the windows that move with it. */
void show_window_family_in_front(uint32_t id)
{
    uint32_t i;
    uint32_t window;
    id &= 0xffffu;
    if (id == 0u || id > g_gui_windows_counted)
        return;
    window = g_gui_windows[id];
    if (window == 0u || (EF_WINDOW(window)->state & EF_WINDOW_DEFINED) == 0u)
        return;
    show_gui_window_in_front((uint16_t)id);
    for (i = 1u; (int32_t)i <= (int32_t)g_gui_windows_counted; i++) {
        if (EF_WINDOW(g_gui_windows[i])->parent == id)
            show_gui_window_above(i & 0xffffu, id);
    }
    if ((EF_WINDOW(window)->state & EF_WINDOW_NO_OVERLAP) == 0u)
        restack_no_overlap_windows();
}

/* 0xa4b80, 259 bytes. Close the window ID with the windows that move with it and run
 * its "OnClose" routine. Closing a menu closes the menus opened after it too. */
void close_gui_window(uint32_t id)
{
    uint32_t w = id & 0xffffu;
    ef_addr32 window;
    int32_t idx;
    int32_t k;
    if (w == 0u || (uint16_t)w > g_gui_windows_counted)
        return;
    window = g_gui_windows[w];
    if ((EF_WINDOW(window)->state & EF_WINDOW_OPEN) == 0u)
        return;
    hide_window_family(w);
    window = g_gui_windows[w];
    if (EF_WINDOW(window)->close_routine != 0u)
        guest_callptr_eaxedx_x(EF_WINDOW(window)->close_routine, window, window);
    if (EF_WINDOW(g_gui_windows[w])->is_menu == 1u) {
        idx = -1;
        for (k = 0; k < (int32_t)g_open_menu_count && idx == -1; k++) {
            if ((uint16_t)w == g_open_menus[k])
                idx = k;
        }
        if (idx >= 0) {
            if (idx < (int32_t)g_open_menu_count - 1) {
                for (k = idx + 1; k < (int32_t)g_open_menu_count; k++)
                    hide_window_family(g_open_menus[k]);
            }
            g_open_menu_count = (uint16_t)idx;
        }
        if (g_open_menu_count == 0u)
            g_gui_menu_open = 0u;
    }
    draw_all_gui_windows();
}

/* 0xa520c, 281 bytes. Resize a window. One that has to stay on the screen is cut off
 * at its edge, or moved when CL is set. */
void resize_gui_window(ef_addr32 window, uint32_t dx, uint32_t bx, uint32_t cl)
{
	int16_t w = (int16_t)dx;
	int16_t h = (int16_t)bx;
	int32_t ox, oy, ow, oh;

	EF_WINDOW(window)->width = (uint16_t)(w > 0 ? (int32_t)w : 0);
	EF_WINDOW(window)->height = (uint16_t)(h > 0 ? (int32_t)h : 0);
	limit_window_size(window);
	limit_window_scroll(window);
	if ((EF_WINDOW(window)->parts & EF_WINDOW_OFFSCREEN) == 0u) {
		if ((uint8_t)cl == 0u) {
			ox = EF_WINDOW(window)->x;
			ow = EF_WINDOW(window)->width;
			if (ox + ow >= (int32_t)g_video_width)
				EF_WINDOW(window)->width = (uint16_t)((uint16_t)g_video_width - (uint16_t)EF_WINDOW(window)->x);
			oy = EF_WINDOW(window)->y;
			oh = EF_WINDOW(window)->height;
			if (oy + oh >= (int32_t)g_video_height)
				EF_WINDOW(window)->height = (uint16_t)((uint16_t)g_video_height - (uint16_t)EF_WINDOW(window)->y);
		} else {
			ox = EF_WINDOW(window)->x;
			ow = EF_WINDOW(window)->width;
			if (ox + ow >= (int32_t)g_video_width)
				move_gui_window(window, (int16_t)((uint16_t)g_video_width - (uint16_t)EF_WINDOW(window)->width), EF_WINDOW(window)->y);
			oy = EF_WINDOW(window)->y;
			oh = EF_WINDOW(window)->height;
			if (oy + oh >= (int32_t)g_video_height)
				move_gui_window(window, EF_WINDOW(window)->x, (int16_t)((uint16_t)g_video_height - (uint16_t)EF_WINDOW(window)->height));
		}
	}
	fit_window_title(window);
	lay_out_window_components(window);
	place_system_icons(window);
	draw_all_gui_windows();
}

/* 0xa558c, 292 bytes. Keep the scroll position between 0 and the end of the
 * zoomed contents. */
void limit_window_scroll(ef_addr32 window)
{
	int32_t n, w;
	double p, scale;

	memcpy(&scale, ef_guest_memory_ptr(window + 0x9fu), 8);
	n = (int32_t)EF_WINDOW(window)->width + EF_WINDOW(window)->scroll_x - (int32_t)EF_WINDOW(window)->margin_left -
	    (int32_t)EF_WINDOW(window)->margin_right;
	w = (int32_t)EF_WINDOW(window)->work_width;
	p = (double)w * scale;
	if ((double)n > p) {
		p = p - (double)(int32_t)EF_WINDOW(window)->width + (double)(int32_t)EF_WINDOW(window)->margin_right +
		    (double)(int32_t)EF_WINDOW(window)->margin_left;
		EF_WINDOW(window)->scroll_x = (uint16_t)(int32_t)truncate_9d72c(p);
	}
	if (EF_WINDOW(window)->scroll_x < 0)
		EF_WINDOW(window)->scroll_x = 0u;
	n = EF_WINDOW(window)->height + EF_WINDOW(window)->scroll_y - (int32_t)EF_WINDOW(window)->margin_top -
	    (int32_t)EF_WINDOW(window)->margin_bottom;
	w = (int32_t)EF_WINDOW(window)->work_height;
	p = (double)w * scale;
	if ((double)n > p) {
		p = p - (double)(int32_t)EF_WINDOW(window)->height + (double)(int32_t)EF_WINDOW(window)->margin_top +
		    (double)(int32_t)EF_WINDOW(window)->margin_bottom;
		EF_WINDOW(window)->scroll_y = (uint16_t)(int32_t)truncate_9d72c(p);
	}
	if (EF_WINDOW(window)->scroll_y < 0)
		EF_WINDOW(window)->scroll_y = 0u;
}

/* 0xa5b70, 306 bytes. Draw the contents of a window that lies on the screen: the
 * background colour, the background bitmap, the text and what its "Redraw"
 * routine draws. The icons come later. */
void draw_window_contents(ef_addr32 window)
{
    int32_t x;
    int32_t y;
    if (EF_WINDOW(window)->view_width <= 0 || EF_WINDOW(window)->view_height <= 0)
        return;
    x = EF_WINDOW(window)->x + EF_WINDOW(window)->view_x;
    if (x >= (int32_t)g_video_width)
        return;
    x += EF_WINDOW(window)->view_width;
    if (x <= 0)
        return;
    y = EF_WINDOW(window)->y + EF_WINDOW(window)->view_y;
    if (y >= (int32_t)g_video_height)
        return;
    y += EF_WINDOW(window)->view_height;
    if (y <= 0)
        return;
    if ((EF_WINDOW(window)->fill & EF_WINDOW_FILLED) != 0u) {
        uint16_t x1 = (uint16_t)((uint16_t)g_element_clip_x + (uint16_t)g_element_clip_w);
        uint16_t y1 = (uint16_t)((uint16_t)g_element_clip_y + (uint16_t)g_element_clip_h);
        fill_rect_clipped_c91c8(EF_WINDOW(window)->background_colour, (uint16_t)g_element_clip_x, (uint16_t)g_element_clip_y, x1, y1);
    }
    if (EF_WINDOW(window)->background_bitmap != 0u)
        guest_fn_e4c9c_w(window);
    if ((EF_WINDOW(window)->text_font & 1u) != 0u && EF_WINDOW(window)->text_lines != 0u)
        draw_window_text(window);
    if (EF_WINDOW(window)->redraw_routine != 0u) {
        set_active_window_area(window);
        set_view_rect_c9f28(window);
        g_gui_in_window_routine = 1u;
        g_gui_window = window;
        guest_callptr_eax_x(EF_WINDOW(window)->redraw_routine, window);
        g_gui_in_window_routine = 0u;
        g_gui_window = 0u;
        set_whole_screen_clip();
    }
}

/* 0xa5ef8, 285 bytes. Draw the window ID if it is open: contents, icons, then the
 * frame. If other windows cover a part of it, only the rest is drawn. */
void draw_gui_window(uint32_t id)
{
    uint32_t window;
    uint8_t bl = 0u;
    uint8_t outer;
    if ((uint16_t)id == 0u || (uint16_t)id > g_gui_windows_counted)
        return;
    if (g_gui_in_window_routine == 1u)
        guest_callptr3_x(g_gui_error_hook, 0x0018d03cu, g_gui_windows[(uint16_t)id], g_gui_window);
    window = g_gui_windows[(uint16_t)id];
    if ((EF_WINDOW(window)->state & EF_WINDOW_OPEN) == 0u)
        return;
    outer = g_gui_direct_draw;
    if (outer == 0u) {
        g_gui_direct_draw = 2u;
        bl = (uint8_t)guest_fn_e5870_x(window);
        if (bl == 1u) {
            save_rect_list_e5114();
        } else if (bl == 2u) {
            g_gui_direct_draw = outer;
            return;
        }
    }
    set_clip_to_window_view(window);
    clip_rect_to_screen_e58a8();
    draw_window_contents(window);
    if (EF_U8(0x00137268u) != 0u || g_ui_state_byte_13725d != 0u)
        gui_present_frame(0u);
    draw_window_icons(window);
    set_clip_to_window(window);
    clip_rect_to_screen_e58a8();
    guest_fn_a5ca4_x(window);
    if (EF_U8(0x00137268u) != 0u || g_ui_state_byte_13725d != 0u)
        gui_present_frame(0u);
    if (g_gui_direct_draw == 2u) {
        if (bl == 1u)
            restore_rect_list_e516c();
        g_gui_direct_draw = 0u;
    }
}

/* 0xa6038, 111 bytes. Draw the background picture, or clear the
 * screen, and draw all open windows from back to front. */
void draw_all_gui_windows(void)
{
    uint16_t i;
    uint16_t count;
    if (g_gui_background_bitmap != 0u && EF_U8(0x0041ef06u) != 0u)
        put_screen_rows_eb050(0u, 0u, (uint16_t)g_video_width, (uint16_t)g_video_height, g_gui_background_bitmap);
    else
        gui_clear_screen();
    count = g_gui_windows_counted;
    if (count != 0u) {
        i = 0u;
        do {
            draw_gui_window((uint32_t)g_gui_window_order[i]);
            i++;
        } while (i < g_gui_windows_counted);
    }
}

/* 0xa60a8, 262 bytes. Run the "Update" routine of a window, over a fresh background
 * if it is a 3D one, and draw its sliders again. */
void update_gui_window(uint32_t window)
{
    uint8_t mode, saved;
    if (EF_WINDOW(window)->state & EF_WINDOW_NO_OVERLAP)
        mode = 0u;
    else
        mode = (uint8_t)(guest_fn_e588c_ret_x(window) & 0xffu);
    if (mode == 2u)
        return;
    if (mode == 1u)
        save_rect_list_e5114();
    set_active_window_area(window);
    set_view_rect_c9f28(window);
    if (EF_WINDOW(window)->style & EF_WINDOW_3D) {
        if (EF_WINDOW(window)->background_bitmap != 0u) {
            guest_fn_e4c9c_w(window);
        } else if (EF_WINDOW(window)->fill & EF_WINDOW_FILLED) {
            uint32_t x0 = (uint16_t)g_window_area_x, y0 = (uint16_t)g_window_area_y;
            uint32_t x1 = (uint16_t)((uint16_t)g_window_area_x + (uint16_t)g_window_area_width);
            uint32_t y1 = (uint16_t)((uint16_t)g_window_area_y + (uint16_t)g_window_area_height);
            fill_rect_clipped_c91c8(EF_WINDOW(window)->background_colour, x0, y0, x1, y1);
        }
    }
    g_gui_window = window;
    g_gui_in_window_routine = 1u;
    guest_callptr_eax_ret_x(EF_WINDOW(window)->update_routine, window);
    g_gui_window = 0u;
    g_gui_in_window_routine = 0u;
    set_whole_screen_clip();
    saved = g_gui_direct_draw;
    g_gui_direct_draw = 1u;
    redraw_updated_window_icons(window);
    g_gui_direct_draw = saved;
    if (mode == 1u)
        restore_rect_list_e516c();
}

/* 0xa6808, 309 bytes. Look up the two sprites of an icon and align them in it (bits
 * 4-7 of align). */
void align_icon_sprites(uint32_t icon)
{
    uint32_t ia = EF_ICON(icon)->off_sprite;
    uint32_t ib = EF_ICON(icon)->on_sprite;
    uint32_t a, b, base, m;
    int32_t d;
    if (ia == 0u && ib == 0u)
        return;
    a = 0x0013727eu + ia * 25u;
    b = 0x0013727eu + ib * 25u;
    EF_ICON(icon)->sprite_width = EF_U16(a + 0x15u);
    EF_ICON(icon)->sprite_height = EF_U16(a + 0x17u);
    base = g_ui_style_bitmap_source;
    EF_ICON(icon)->off_bitmap = base + EF_U16(a + 0x11u) + (EF_U16(a + 0x13u) << 8);
    EF_ICON(icon)->on_bitmap = base + EF_U16(b + 0x11u) + (EF_U16(b + 0x13u) << 8);
    EF_ICON(icon)->sprite_stride = 0x100u;
    m = (EF_ICON(icon)->align >> 4) & 3u;
    if (m == 0u) {
        d = (int32_t)EF_ICON(icon)->width - (int32_t)EF_ICON(icon)->sprite_width;
        d -= (d >> 31);
        EF_ICON(icon)->sprite_x = (uint16_t)(d >> 1);
    } else if (m == 1u) {
        EF_ICON(icon)->sprite_x = 0u;
    } else if (m == 2u) {
        EF_ICON(icon)->sprite_x = (uint16_t)(EF_ICON(icon)->width - EF_ICON(icon)->sprite_width);
    }
    m = EF_ICON(icon)->align >> 6;
    if (m == 0u) {
        d = (int32_t)EF_ICON(icon)->height - (int32_t)EF_ICON(icon)->sprite_height;
        d -= (d >> 31);
        EF_ICON(icon)->sprite_y = (uint16_t)(d >> 1);
    } else if (m == 1u) {
        EF_ICON(icon)->sprite_y = 0u;
    } else if (m == 2u) {
        EF_ICON(icon)->sprite_y = (uint16_t)(EF_ICON(icon)->height - EF_ICON(icon)->sprite_height);
    }
}

/* 0xa4a20, 116 bytes. Show the window ID behind all others,
 * with the windows that move with it. */
void show_window_family_at_back(uint32_t id)
{
    uint16_t i;
    id &= 0xffffu;
    if (id == 0u || id > g_gui_windows_counted)
        return;
    {
        uint32_t window = g_gui_windows[id];
        if (window == 0u || (EF_WINDOW(window)->state & EF_WINDOW_DEFINED) == 0u)
            return;
    }
    show_gui_window_at_back((uint16_t)id);
    for (i = 1; i <= g_gui_windows_counted; i++) {
        if (EF_WINDOW(g_gui_windows[i])->parent == id)
            show_gui_window_above(i, id);
    }
}

/* 0xa4a94, 114 bytes. Take the window ID and those that move with it out of
 * the order. */
void hide_window_family(uint32_t id)
{
    uint16_t i;
    id &= 0xffffu;
    if (id == 0u || id > g_gui_windows_counted)
        return;
    {
        uint32_t window = g_gui_windows[id];
        if (window == 0u || (EF_WINDOW(window)->state & EF_WINDOW_DEFINED) == 0u)
            return;
    }
    hide_gui_window((uint16_t)id);
    for (i = 1; i <= g_gui_windows_counted; i++) {
        if (EF_WINDOW(g_gui_windows[i])->parent == id)
            hide_gui_window(i);
    }
}

/* 0xa51dc, 48 bytes. Fit the title bar to the width of the window. */
void fit_window_title(ef_addr32 window)
{
    if (EF_WINDOW(window)->parts & EF_WINDOW_TITLE) {
        ef_addr32 icon = guest_select_dialog_widget(window, 0x0018cff8u);
        uint16_t value = (uint16_t)EF_WINDOW(window)->width;
        if (EF_WINDOW(window)->parts & EF_WINDOW_CLOSE)
            value = (uint16_t)(value - 0x44u);
        EF_ICON(icon)->width = value;
    }
}

/* 0xa59ac, 41 bytes. The title bar of a window that cannot be moved does not
 * get selected. */
void disable_fixed_window_title(ef_addr32 window)
{
    if ((EF_WINDOW(window)->parts & EF_WINDOW_MOVEABLE) == 0) {
        ef_addr32 icon = lookup_gui_icon(window, 0x0018cff8u);
        if (icon != 0) {
            EF_ICON(icon)->select_mask = 0;
            EF_ICON(icon)->unselect_mask = 0;
            EF_ICON(icon)->toggle_mask = 0;
        }
    }
}

/* 0xa66a0, 44 bytes. Place the icons of the frame. */
void place_system_icons(ef_addr32 window)
{
    ef_addr32 icon = EF_WINDOW(window)->icons;
    while (icon != 0) {
        if (EF_ICON_KIND(icon))
            place_system_icon(window, icon);
        icon = EF_ICON(icon)->next;
    }
}

/* 0xa6940, 86 bytes. An icon that opens or closes windows does so on the events that
 * run its routine, or on a click, unless the definition says otherwise. */
void default_icon_window_masks(ef_addr32 window)
{
    ef_addr32 icon = EF_WINDOW(window)->icons;
    while (icon != 0) {
        if (EF_ICON(icon)->open_windows[0] != 0 && EF_ICON(icon)->open_mask == 0) {
            EF_ICON(icon)->open_mask = EF_ICON(icon)->call_mask;
            if (EF_ICON(icon)->open_mask == 0)
                EF_ICON(icon)->open_mask = EF_GUI_CLICK;
        }
        if (EF_ICON(icon)->close_windows[0] != 0 && EF_ICON(icon)->close_mask == 0) {
            EF_ICON(icon)->close_mask = EF_ICON(icon)->call_mask;
            if (EF_ICON(icon)->close_mask == 0)
                EF_ICON(icon)->close_mask = EF_GUI_CLICK;
        }
        icon = EF_ICON(icon)->next;
    }
}

/* 0xa6998, 53 bytes. Align the texts and sprites of all icons; the title bar
 * keeps its text. */
void align_window_icons(ef_addr32 window)
{
    ef_addr32 icon;

    for (icon = EF_WINDOW(window)->icons; icon != 0; icon = EF_ICON(icon)->next) {
        if (EF_ICON_KIND(icon) != EF_ICON_TITLE)
            align_icon_text(icon, 1);
        align_icon_sprites(icon);
    }
}

/* 0xa6a64, 44 bytes. Move the icons of the definition file into the contents
 * of the window. */
void clamp_window_icons(ef_addr32 window)
{
    ef_addr32 icon = EF_WINDOW(window)->icons;
    while (icon != 0) {
        if (EF_ICON_KIND(icon) == 0)
            clamp_icon_to_window(window, icon);
        icon = EF_ICON(icon)->next;
    }
}
