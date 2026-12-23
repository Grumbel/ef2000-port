/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Widgets of the menu system: order, size and redraw. */

#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xa46f0, 38 bytes. Implicit-register fragment (ESI = destination pair, EAX = name, EDX = widget key; params in that order): look up NAME (aborting if missing), look up the widget KEY inside it, store both pointers at DST[0], DST[1] and return DST. */
ef_addr32 lookup_named_widget_pair_a46f0(ef_addr32 dst, ef_addr32 name, ef_addr32 key)
{
    ef_addr32 root = find_named_or_abort_a46cc(name);
    ef_addr32 widget = find_widget_checked_a78bc(root, key);
    EF_U32(dst) = root;
    EF_U32(dst + 4u) = widget;
    return dst;
}

/* 0xa48ac, 237 bytes. Mark the item ID (1..count in 0x41eed8, flag 8 set in byte +0x3b of its record in the table 0x41edfc) as ordered with flag 4. When ID is already in the id list 0x41eda8 only the flag is set; otherwise, if the list contains AFTER, ID is inserted behind it and the tail is shifted right by one word (the last entry drops out). */
void insert_ordered_id_a48ac(uint32_t id, uint32_t after)
{
    uint16_t count = g_gui_windows_counted;
    uint16_t i;
    uint16_t j;
    uint8_t found = 0u;
    uint16_t id16 = (uint16_t)id;
    if (id16 == 0u || id16 > count)
        return;
    if ((EF_U8(EF_U32(0x0041edfcu + (uint32_t)id16 * 4u) + 0x3bu) & 8u) == 0u)
        return;
    for (i = 0; i < count; i++) {
        uint16_t e = EF_U16(0x0041eda8u + (uint32_t)i * 2u);
        if (id16 == e) {
            EF_U8(EF_U32(0x0041edfcu + (uint32_t)e * 4u) + 0x3bu) |= 4u;
            return;
        }
    }
    i = 0;
    while (i < count && !found) {
        if ((uint16_t)after == EF_U16(0x0041eda8u + (uint32_t)i * 2u))
            found = 1u;
        i++;
    }
    if (!found)
        return;
    EF_U8(EF_U32(0x0041edfcu + (uint32_t)id16 * 4u) + 0x3bu) |= 4u;
    j = (uint16_t)(count - 1u);
    while (j > i) {
        EF_U16(0x0041eda8u + (uint32_t)j * 2u) = EF_U16(0x0041eda6u + (uint32_t)j * 2u);
        j--;
    }
    EF_U16(0x0041eda8u + (uint32_t)i * 2u) = id16;
}

/* 0xa499c, 130 bytes. Variant of 0xa4a94 that appends the entry (0xa479c) and rewrites every entry owned by id via 0xa48ac, then refreshes the entities unless flag 2 is set. */
void append_entry_and_children_a499c(uint32_t id)
{
    uint32_t i;
    uint32_t rec;
    id &= 0xffffu;
    if (id == 0u || id > g_gui_windows_counted)
        return;
    rec = EF_U32(0x0041edfcu + id * 4u);
    if (rec == 0u || (EF_U8(rec + 0x3bu) & 8u) == 0u)
        return;
    append_id_a479c((uint16_t)id);
    for (i = 1u; (int32_t)i <= (int32_t)g_gui_windows_counted; i++) {
        if (EF_U8(EF_U32(0x0041edfcu + i * 4u) + 0x11u) == id)
            insert_ordered_id_a48ac(i & 0xffffu, id);
    }
    if ((EF_U8(rec + 0x3bu) & 2u) == 0u)
        update_entities_a5a68();
}

/* 0xa4b80, 259 bytes. Close the widget ID (AX; valid 1..word 0x41eed8 in the pointer table 0x41edfc, only when flag 4 of its byte +0x3b is set): remove it with its children (0xa4a94), run its close hook (dword +0xbd, called with the widget in EAX and EDX), and for widgets whose byte +0xc1 is 1 find it in the open-stack words at 0x41ed84 (count word 0x41eed6), close every later entry and truncate the stack to it; an empty stack clears byte 0x41f2e0. Finally redraw (0xa6038). */
void close_widget_a4b80(uint32_t id)
{
    uint32_t w = id & 0xffffu;
    ef_addr32 obj;
    int32_t idx;
    int32_t k;
    if (w == 0u || (uint16_t)w > g_gui_windows_counted)
        return;
    obj = EF_U32(0x0041edfcu + w * 4u);
    if ((EF_U8(obj + 0x3bu) & 4u) == 0u)
        return;
    remove_entry_and_children_a4a94(w);
    obj = EF_U32(0x0041edfcu + w * 4u);
    if (EF_U32(obj + 0xbdu) != 0u)
        guest_callptr_eaxedx_x(EF_U32(obj + 0xbdu), obj, obj);
    if (EF_U8(EF_U32(0x0041edfcu + w * 4u) + 0xc1u) == 1u) {
        idx = -1;
        for (k = 0; k < (int32_t)g_open_widget_count && idx == -1; k++) {
            if ((uint16_t)w == EF_U16(0x0041ed84u + (uint32_t)k * 2u))
                idx = k;
        }
        if (idx >= 0) {
            if (idx < (int32_t)g_open_widget_count - 1) {
                for (k = idx + 1; k < (int32_t)g_open_widget_count; k++)
                    remove_entry_and_children_a4a94(EF_U16(0x0041ed84u + (uint32_t)k * 2u));
            }
            g_open_widget_count = (uint16_t)idx;
        }
        if (g_open_widget_count == 0u)
            EF_U8(0x0041f2e0u) = 0u;
    }
    redraw_entries_a6038();
}

/* 0xa520c, 281 bytes. Resize widget OBJ (EAX) to the given width DX and height BX (16-bit, negative values become 0; stored at +0x45 / +0x47), refresh it (0xa5070, 0xa558c) and, unless flag bit 0x10 of byte +0x3a is set, clamp it to the screen limits (words 0x15b744 / 0x15b748; origin words +0x41 / +0x43): without CL the size is shortened to fit, with CL non-zero the widget is moved instead (0xa5484). Finally update children and redraw (0xa51dc, 0xa5764, 0xa66a0, 0xa6038). */
void resize_widget_a520c(ef_addr32 obj, uint32_t dx, uint32_t bx, uint32_t cl)
{
	int16_t w = (int16_t)dx;
	int16_t h = (int16_t)bx;
	int32_t ox, oy, ow, oh;

	EF_U16(obj + 0x45u) = (uint16_t)(w > 0 ? (int32_t)w : 0);
	EF_U16(obj + 0x47u) = (uint16_t)(h > 0 ? (int32_t)h : 0);
	limit_widget_size_a5070(obj);
	update_widget_extent_a558c(obj);
	if ((EF_U8(obj + 0x3au) & 0x10u) == 0u) {
		if ((uint8_t)cl == 0u) {
			ox = (int16_t)EF_U16(obj + 0x41u);
			ow = (int16_t)EF_U16(obj + 0x45u);
			if (ox + ow >= (int32_t)g_video_width)
				EF_U16(obj + 0x45u) = (uint16_t)((uint16_t)g_video_width - EF_U16(obj + 0x41u));
			oy = (int16_t)EF_U16(obj + 0x43u);
			oh = (int16_t)EF_U16(obj + 0x47u);
			if (oy + oh >= (int32_t)g_video_height)
				EF_U16(obj + 0x47u) = (uint16_t)((uint16_t)g_video_height - EF_U16(obj + 0x43u));
		} else {
			ox = (int16_t)EF_U16(obj + 0x41u);
			ow = (int16_t)EF_U16(obj + 0x45u);
			if (ox + ow >= (int32_t)g_video_width)
				move_widget_a5484(obj, (int16_t)((uint16_t)g_video_width - EF_U16(obj + 0x45u)), (int16_t)EF_U16(obj + 0x43u));
			oy = (int16_t)EF_U16(obj + 0x43u);
			oh = (int16_t)EF_U16(obj + 0x47u);
			if (oy + oh >= (int32_t)g_video_height)
				move_widget_a5484(obj, (int16_t)EF_U16(obj + 0x41u), (int16_t)((uint16_t)g_video_height - EF_U16(obj + 0x47u)));
		}
	}
	update_widget_child_a51dc(obj);
	layout_window_scrollbars_a5764(obj);
	walk_children_a66a0(obj);
	redraw_entries_a6038();
}

/* 0xa558c, 292 bytes. Recompute the scroll extent words of widget OBJ (EAX) along both axes. Horizontally N = word +0x45 + word +0x69 - word +0x61 - word +0x63 is compared with the visible size word +0x65 scaled by the double +0x9f; when N exceeds it the word +0x69 becomes trunc(size * scale - word +0x45 + word +0x63 + word +0x61) (0x9d72c). Vertically the same is done with words +0x47, +0x6b, +0x5d, +0x5f and +0x67 for word +0x6b. Both result words are clamped to non-negative values. */
void update_widget_extent_a558c(ef_addr32 obj)
{
	int32_t n, w;
	double p, scale;

	memcpy(&scale, ef_guest_memory_ptr(obj + 0x9fu), 8);
	n = (int32_t)(int16_t)EF_U16(obj + 0x45u) + ((int32_t)EF_U32(obj + 0x67u) >> 16) - (int32_t)EF_U16(obj + 0x61u) -
	    (int32_t)EF_U16(obj + 0x63u);
	w = (int32_t)EF_U16(obj + 0x65u);
	p = (double)w * scale;
	if ((double)n > p) {
		p = p - (double)(int32_t)(int16_t)EF_U16(obj + 0x45u) + (double)(int32_t)EF_U16(obj + 0x63u) +
		    (double)(int32_t)EF_U16(obj + 0x61u);
		EF_U16(obj + 0x69u) = (uint16_t)(int32_t)truncate_9d72c(p);
	}
	if ((int16_t)EF_U16(obj + 0x69u) < 0)
		EF_U16(obj + 0x69u) = 0u;
	n = ((int32_t)EF_U32(obj + 0x45u) >> 16) + ((int32_t)EF_U32(obj + 0x69u) >> 16) - (int32_t)EF_U16(obj + 0x5du) -
	    (int32_t)EF_U16(obj + 0x5fu);
	w = (int32_t)EF_U16(obj + 0x67u);
	p = (double)w * scale;
	if ((double)n > p) {
		p = p - (double)(int32_t)(int16_t)EF_U16(obj + 0x47u) + (double)(int32_t)EF_U16(obj + 0x5du) +
		    (double)(int32_t)EF_U16(obj + 0x5fu);
		EF_U16(obj + 0x6bu) = (uint16_t)(int32_t)truncate_9d72c(p);
	}
	if ((int16_t)EF_U16(obj + 0x6bu) < 0)
		EF_U16(obj + 0x6bu) = 0u;
}

/* 0xa5b70, 306 bytes. Draw the widget W (EAX) when it is visible: its size words +0x75/+0x77 must be positive and its rectangle (position high halves +0x3f/+0x41 plus offsets +0x6f/+0x71, extents +0x73/+0x75) must lie inside the screen (dwords 0x15b744, 0x15b748). With flag 1 of byte +0xc4 it first fills the rectangle 0x41ec08.. (colour byte +0xc2, 0xc91c8); then runs the unit hook +0x95 (0xe4c9c), the overlap visit (0xe2564, flag 1 of +0xcb and pointer +0xc7) and the draw callback +0xb1: set up the view (0xabb00, 0xc9f28), raise byte 0x41f2e5 and the current widget 0x41eea0 around the call, then restore the view corners (0xc9ecc). */
void draw_widget_a5b70(ef_addr32 w)
{
    int32_t x;
    int32_t y;
    if ((int16_t)EF_U16(w + 0x75u) <= 0 || (int16_t)EF_U16(w + 0x77u) <= 0)
        return;
    x = ((int32_t)EF_U32(w + 0x3fu) >> 16) + ((int32_t)EF_U32(w + 0x6fu) >> 16);
    if (x >= (int32_t)g_video_width)
        return;
    x += (int32_t)EF_U32(w + 0x73u) >> 16;
    if (x <= 0)
        return;
    y = ((int32_t)EF_U32(w + 0x41u) >> 16) + ((int32_t)EF_U32(w + 0x71u) >> 16);
    if (y >= (int32_t)g_video_height)
        return;
    y += (int32_t)EF_U32(w + 0x75u) >> 16;
    if (y <= 0)
        return;
    if ((EF_U8(w + 0xc4u) & 1u) != 0u) {
        uint16_t x1 = (uint16_t)((uint16_t)g_element_clip_x + (uint16_t)g_element_clip_w);
        uint16_t y1 = (uint16_t)((uint16_t)g_element_clip_y + (uint16_t)g_element_clip_h);
        fill_rect_clipped_c91c8(EF_U8(w + 0xc2u), (uint16_t)g_element_clip_x, (uint16_t)g_element_clip_y, x1, y1);
    }
    if (EF_U32(w + 0x95u) != 0u)
        guest_fn_e4c9c_w(w);
    if ((EF_U8(w + 0xcbu) & 1u) != 0u && EF_U32(w + 0xc7u) != 0u)
        visit_overlapping_nodes_e2564(w);
    if (EF_U32(w + 0xb1u) != 0u) {
        compute_view_window_abb00(w);
        set_view_rect_c9f28(w);
        g_ui_state_byte_41f2e5 = 1u;
        g_gui_window = w;
        guest_callptr_eax_x(EF_U32(w + 0xb1u), w);
        g_ui_state_byte_41f2e5 = 0u;
        g_gui_window = 0u;
        init_view_corners_c9ecc();
    }
}

/* 0xa5ef8, 285 bytes. Redraw the item ID (1..count, flag 4 set in byte +0x3b of its record): outside a draw (byte 0x13725c clear) the state is set to 2 and 0xe5870 decides (1: save the rect list, 2: abort and clear the state again, 0: proceed); then the record is rendered through 0xe5960, 0xe58a8, 0xa5b70, 0xa7260, 0xe599c, 0xe58a8 and 0xa5ca4, flushing with 0xab954 after the two passes when 0x137268 or 0x13725d is set. A started draw restores the rect list (0xe516c, when 0xe5870 returned 1) and clears the state. Reports error 0x18d03c when called while 0x41f2e5 is 1. */
void redraw_item_a5ef8(uint32_t id)
{
    uint32_t rec;
    uint8_t bl = 0u;
    uint8_t outer;
    if ((uint16_t)id == 0u || (uint16_t)id > g_gui_windows_counted)
        return;
    if (g_ui_state_byte_41f2e5 == 1u)
        guest_callptr3_x(g_gui_error_hook, 0x0018d03cu, EF_U32(0x0041edfcu + (uint32_t)(uint16_t)id * 4u), g_gui_window);
    rec = EF_U32(0x0041edfcu + (uint32_t)(uint16_t)id * 4u);
    if ((EF_U8(rec + 0x3bu) & 4u) == 0u)
        return;
    outer = g_gui_direct_draw;
    if (outer == 0u) {
        g_gui_direct_draw = 2u;
        bl = (uint8_t)guest_fn_e5870_x(rec);
        if (bl == 1u) {
            save_rect_list_e5114();
        } else if (bl == 2u) {
            g_gui_direct_draw = outer;
            return;
        }
    }
    compute_rect_e5960(rec);
    clip_rect_to_screen_e58a8();
    draw_widget_a5b70(rec);
    if (EF_U8(0x00137268u) != 0u || g_ui_state_byte_13725d != 0u)
        gui_present_frame(0u);
    redraw_all_children_a7260(rec);
    copy_record_words_e599c(rec);
    clip_rect_to_screen_e58a8();
    guest_fn_a5ca4_x(rec);
    if (EF_U8(0x00137268u) != 0u || g_ui_state_byte_13725d != 0u)
        gui_present_frame(0u);
    if (g_gui_direct_draw == 2u) {
        if (bl == 1u)
            restore_rect_list_e516c();
        g_gui_direct_draw = 0u;
    }
}

/* 0xa6038, 111 bytes. Redraw: when a backdrop (0x41eeac) is active draw it over the screen rectangle, otherwise run 0xc9ec4; then re-apply each entry of the word list at 0x41eda8 (count 0x41eed8) through 0xa5ef8. */
void redraw_entries_a6038(void)
{
    uint16_t i;
    uint16_t count;
    if (g_ui_reset_state != 0u && EF_U8(0x0041ef06u) != 0u)
        put_screen_rows_eb050(0u, 0u, (uint16_t)g_video_width, (uint16_t)g_video_height, g_ui_reset_state);
    else
        gui_clear_screen();
    count = g_gui_windows_counted;
    if (count != 0u) {
        i = 0u;
        do {
            redraw_item_a5ef8((uint32_t)EF_U16(0x0041eda8u + (uint32_t)i * 2u));
            i++;
        } while (i < g_gui_windows_counted);
    }
}

/* 0xa60a8, 262 bytes. Redraw the widget OBJ (EAX): the mode byte comes from 0xe588c (0 when flag 2 of byte +0x3b is set); mode 1 saves the rectangle list first and mode 2 does nothing at all. Refresh the object (0xabb00, view rect 0xc9f28), draw its background (0xe4c9c when dword +0x95 is set, else a filled rectangle from the rectangle words 0x41eef6/0x41eef8/0x41eefa/0x41ef00 in colour byte +0xc2 when flag 1 of byte +0xc4 is set; both only if flag 1 of byte +0x3c), then call its draw hook (dword +0xb5) with the draw-in-progress markers 0x41eea0 / 0x41f2e5 set, rebuild the view corners (0xc9ecc), tidy the chain (0xa7204) with byte 0x13725c forced to 1 and, for mode 1, restore the rectangle list. */
void redraw_widget_a60a8(uint32_t obj)
{
    uint8_t mode, saved;
    if (EF_U8(obj + 0x3bu) & 2u)
        mode = 0u;
    else
        mode = (uint8_t)(guest_fn_e588c_ret_x(obj) & 0xffu);
    if (mode == 2u)
        return;
    if (mode == 1u)
        save_rect_list_e5114();
    compute_view_window_abb00(obj);
    set_view_rect_c9f28(obj);
    if (EF_U8(obj + 0x3cu) & 1u) {
        if (EF_U32(obj + 0x95u) != 0u) {
            guest_fn_e4c9c_w(obj);
        } else if (EF_U8(obj + 0xc4u) & 1u) {
            uint32_t x0 = (uint16_t)g_active_area_x, y0 = (uint16_t)g_active_area_y;
            uint32_t x1 = (uint16_t)((uint16_t)g_active_area_x + (uint16_t)g_active_area_width);
            uint32_t y1 = (uint16_t)((uint16_t)g_active_area_y + (uint16_t)g_active_area_height);
            fill_rect_clipped_c91c8(EF_U8(obj + 0xc2u), x0, y0, x1, y1);
        }
    }
    g_gui_window = obj;
    g_ui_state_byte_41f2e5 = 1u;
    guest_callptr_eax_ret_x(EF_U32(obj + 0xb5u), obj);
    g_gui_window = 0u;
    g_ui_state_byte_41f2e5 = 0u;
    init_view_corners_c9ecc();
    saved = g_gui_direct_draw;
    g_gui_direct_draw = 1u;
    tidy_chain_a7204(obj);
    g_gui_direct_draw = saved;
    if (mode == 1u)
        restore_rect_list_e516c();
}

/* 0xa6808, 309 bytes. Load the per-object geometry for REC from two 25-byte table entries at 0x13727e indexed by words +0x55 and +0x57 (nothing if both are 0): copy A's words +0x15/+0x17 to REC +0x37/+0x39, compute the two data pointers REC +0x8d/+0x91 (base 0x41eea8 + word +0x11 + (word +0x13 << 8)), set word +0x3b = 0x100, and derive the deltas +0x33 (x) and +0x35 (y) from the mode bits of byte +0x1c: 0 half the difference, 1 zero, 2 the full difference, 3 unchanged. X uses bits 4..5, Y bits 6..7. */
void load_object_geometry_a6808(uint32_t rec)
{
    uint32_t ia = EF_U16(rec + 0x55u);
    uint32_t ib = EF_U16(rec + 0x57u);
    uint32_t a, b, base, m;
    int32_t d;
    if (ia == 0u && ib == 0u)
        return;
    a = 0x0013727eu + ia * 25u;
    b = 0x0013727eu + ib * 25u;
    EF_U16(rec + 0x37u) = EF_U16(a + 0x15u);
    EF_U16(rec + 0x39u) = EF_U16(a + 0x17u);
    base = g_ui_style_bitmap_source;
    EF_U32(rec + 0x8du) = base + EF_U16(a + 0x11u) + (EF_U16(a + 0x13u) << 8);
    EF_U32(rec + 0x91u) = base + EF_U16(b + 0x11u) + (EF_U16(b + 0x13u) << 8);
    EF_U16(rec + 0x3bu) = 0x100u;
    m = (EF_U8(rec + 0x1cu) >> 4) & 3u;
    if (m == 0u) {
        d = (int32_t)EF_U16(rec + 4u) - (int32_t)EF_U16(rec + 0x37u);
        d -= (d >> 31);
        EF_U16(rec + 0x33u) = (uint16_t)(d >> 1);
    } else if (m == 1u) {
        EF_U16(rec + 0x33u) = 0u;
    } else if (m == 2u) {
        EF_U16(rec + 0x33u) = (uint16_t)(EF_U16(rec + 4u) - EF_U16(rec + 0x37u));
    }
    m = EF_U8(rec + 0x1cu) >> 6;
    if (m == 0u) {
        d = (int32_t)EF_U16(rec + 6u) - (int32_t)EF_U16(rec + 0x39u);
        d -= (d >> 31);
        EF_U16(rec + 0x35u) = (uint16_t)(d >> 1);
    } else if (m == 1u) {
        EF_U16(rec + 0x35u) = 0u;
    } else if (m == 2u) {
        EF_U16(rec + 0x35u) = (uint16_t)(EF_U16(rec + 6u) - EF_U16(rec + 0x39u));
    }
}

/* 0xa4a20, 116 bytes. Variant of 0xa4a94: if entry id has flag 8, push it to the front and rewrite every entry whose owner byte is id via 0xa48ac. */
void promote_entry_and_children_a4a20(uint32_t id)
{
    uint16_t i;
    id &= 0xffffu;
    if (id == 0u || id > g_gui_windows_counted)
        return;
    {
        uint32_t rec = EF_U32(0x0041edfcu + id * 4u);
        if (rec == 0u || (EF_U8(rec + 0x3bu) & 8u) == 0u)
            return;
    }
    push_front_id_a4820((uint16_t)id);
    for (i = 1; i <= g_gui_windows_counted; i++) {
        if (EF_U8(EF_U32(0x0041edfcu + (uint32_t)i * 4u) + 0x11u) == id)
            insert_ordered_id_a48ac(i, id);
    }
}

/* 0xa4a94, 114 bytes. If entry id has flag 8 set, remove it and every entry whose owner byte (+0x11) is id. */
void remove_entry_and_children_a4a94(uint32_t id)
{
    uint16_t i;
    id &= 0xffffu;
    if (id == 0u || id > g_gui_windows_counted)
        return;
    {
        uint32_t rec = EF_U32(0x0041edfcu + id * 4u);
        if (rec == 0u || (EF_U8(rec + 0x3bu) & 8u) == 0u)
            return;
    }
    remove_id_a4718((uint16_t)id);
    for (i = 1; i <= g_gui_windows_counted; i++) {
        if (EF_U8(EF_U32(0x0041edfcu + (uint32_t)i * 4u) + 0x11u) == id)
            remove_id_a4718(i);
    }
}

/* 0xa51dc, 48 bytes. For widgets with flag 1, look up the child with 0xa78bc
 * (name 0x18cff8) and set its word +4 to word +0x45 (minus 0x44 with flag 0x40). */
void update_widget_child_a51dc(ef_addr32 widget)
{
    if (EF_U8(widget + 0x3au) & 1u) {
        ef_addr32 child = guest_select_dialog_widget(widget, 0x0018cff8u);
        uint16_t value = EF_U16(widget + 0x45u);
        if (EF_U8(widget + 0x3au) & 0x40u)
            value = (uint16_t)(value - 0x44u);
        EF_U16(child + 4u) = value;
    }
}

/* 0xa59ac, 41 bytes. Without flag 2 on byte +0x3a, find the child via 0xa788c
 * (name 0x18cff8) and clear its words +0xe, +0x10 and +0x12. */
void clear_child_words_a59ac(ef_addr32 widget)
{
    if ((EF_U8(widget + 0x3au) & 2u) == 0) {
        ef_addr32 child = find_child_by_name_a788c(widget, 0x0018cff8u);
        if (child != 0) {
            EF_U16(child + 0xeu) = 0;
            EF_U16(child + 0x10u) = 0;
            EF_U16(child + 0x12u) = 0;
        }
    }
}

/* 0xa66a0, 44 bytes. Walk the child list (head +0x91, next +0x21); for
 * children with any of the low five bits of byte +0x8c call 0xa6438(parent, child). */
void walk_children_a66a0(ef_addr32 parent)
{
    ef_addr32 child = EF_U32(parent + 0x91u);
    while (child != 0) {
        if (EF_U8(child + 0x8cu) & 0x1fu)
            position_widget_child_a6438(parent, child);
        child = EF_U32(child + 0x21u);
    }
}

/* 0xa6940, 86 bytes. Walk the child list at +0x91 (next at +0x21) and default the timers at +0x14 / +0x16. */
void init_timers_a6940(ef_addr32 object)
{
    ef_addr32 child = EF_U32(object + 0x91u);
    while (child != 0) {
        if (EF_U16(child + 0x59u) != 0 && EF_U16(child + 0x14u) == 0) {
            EF_U16(child + 0x14u) = EF_U16(child + 8u);
            if (EF_U16(child + 0x14u) == 0)
                EF_U16(child + 0x14u) = 0x10;
        }
        if (EF_U16(child + 0x63u) != 0 && EF_U16(child + 0x16u) == 0) {
            EF_U16(child + 0x16u) = EF_U16(child + 8u);
            if (EF_U16(child + 0x16u) == 0)
                EF_U16(child + 0x16u) = 0x10;
        }
        child = EF_U32(child + 0x21u);
    }
}

/* 0xa6998, 53 bytes. Refresh every child of a widget that is not of kind 9. */
void refresh_children_a6998(ef_addr32 widget)
{
    ef_addr32 child;

    for (child = EF_U32(widget + 0x91u); child != 0; child = EF_U32(child + 0x21u)) {
        if ((EF_U8(child + 0x8cu) & 0x1fu) != 9u)
            compute_box_padding_a66cc(child, 1);
        load_object_geometry_a6808(child);
    }
}

/* 0xa6a64, 44 bytes. As 0xa66a0 for children without those bits, via 0xa69d0. */
void walk_children_a6a64(ef_addr32 parent)
{
    ef_addr32 child = EF_U32(parent + 0x91u);
    while (child != 0) {
        if ((EF_U8(child + 0x8cu) & 0x1fu) == 0)
            clamp_box_to_container_a69d0(parent, child);
        child = EF_U32(child + 0x21u);
    }
}
