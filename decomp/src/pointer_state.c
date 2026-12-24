/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The front end's pointer state: which window and icon lie under the
 * pointer, button edges, double clicks, auto-repeat and drags. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"


/* The masks that make an icon take part in drags. */
#define DRAGGABLE (EF_GUI_DRAG | EF_GUI_DRAG_ON | EF_GUI_DRAG_OFF)

/* A fresh press of the left button on TARGET, remembered in CLICKS:
 * start the repeat and drag
 * timers and recognise a double click. */
static uint16_t press_left(ef_gui_pointer *pt, uint32_t now, ef_gui_clicks *clicks, ef_addr32 target, uint16_t events)
{
	clicks->previous = clicks->target;
	clicks->target = target;
	pt->repeat_time = now + 8u;
	pt->drag_time = now + 6u;
	events |= EF_GUI_CLICK;
	if (clicks->previous == clicks->target && pt->double_time > now)
		events |= EF_GUI_DOUBLE;
	pt->double_time = now + 0x14u;
	return events;
}

/* Auto-repeat while the button stays down on the clicked target. */
static uint16_t repeat(ef_gui_pointer *pt, uint32_t now, uint16_t mask, uint16_t bit, ef_addr32 target, ef_gui_clicks *clicks,
                       uint16_t events)
{
	if ((mask & bit) != 0u && target == clicks->target && pt->repeat_time < now) {
		events |= bit;
		pt->repeat_time = now + 8u;
	}
	return events;
}

static uint16_t right_button(ef_gui_pointer *pt, uint16_t events)
{
	if ((pt->buttons & EF_POINTER_RIGHT) != 0u) {
		events |= EF_GUI_RIGHT_PRESSED;
		if ((pt->buttons & EF_POINTER_RIGHT_WAS) == 0u)
			events |= EF_GUI_RIGHT_CLICK;
	} else if ((pt->buttons & EF_POINTER_RIGHT_WAS) != 0u) {
		events |= EF_GUI_RIGHT_RELEASE;
	}
	return events;
}

/* Select, unselect or toggle the icon under the pointer, or the last one. */
static void change_selection(const ef_gui_pointer *pt, int last)
{
	ef_addr32 icon = last ? pt->last_icon : pt->icon;

	if ((EF_ICON(icon)->events & EF_ICON(icon)->select_mask) != 0u)
		select_gui_icon(icon);
	icon = last ? pt->last_icon : pt->icon;
	if ((EF_ICON(icon)->events & EF_ICON(icon)->unselect_mask) != 0u)
		unselect_gui_icon(icon);
	icon = last ? pt->last_icon : pt->icon;
	if ((EF_ICON(icon)->events & EF_ICON(icon)->toggle_mask) != 0u)
		toggle_gui_icon(icon);
}

/* 0xacfb8, 1158 bytes. Update the pointer record (EAX) for this frame:
 * the events of the buttons, of the window under the pointer and of the icon
 * under it, and of the window and icon it left. A second click within 0.2 s
 * is a double click, a held button repeats every 0.08 s and starts to drag
 * after 0.06 s. Icons change their selection as their masks say. The pointer's offset from the drag
 * start goes to 0x41ef04/0x41ef02. */
void update_pointer(ef_addr32 address)
{
	ef_gui_pointer *pt = EF_POINTER(address);
	uint32_t now = g_gui_clock;
	uint16_t x = pt->x;
	uint16_t y = pt->y;
	uint16_t events;
	ef_addr32 target;

	if ((pt->buttons & EF_POINTER_LEFT) != 0u)
		events = (pt->buttons & EF_POINTER_LEFT_WAS) != 0u ? EF_GUI_OVER | EF_GUI_PRESSED
		                                                : EF_GUI_OVER | EF_GUI_PRESSED | EF_GUI_CLICK;
	else
		events = (pt->buttons & EF_POINTER_LEFT_WAS) != 0u ? EF_GUI_OVER | EF_GUI_RELEASE : EF_GUI_OVER;
	pt->button_events = events;

	if (pt->window_number != 0u) {
		events = pt->window == pt->last_window ? EF_GUI_OVER : EF_GUI_OVER | EF_GUI_ENTERING;
		if ((pt->buttons & EF_POINTER_LEFT) != 0u) {
			events |= EF_GUI_PRESSED;
			if ((pt->buttons & EF_POINTER_LEFT_WAS) == 0u)
				events = press_left(pt, now, &pt->window_clicks, pt->window, events);
			target = pt->window;
			events = repeat(pt, now, EF_WINDOW(target)->call_mask, EF_GUI_REPEAT, target, &pt->window_clicks, events);
		} else if ((pt->buttons & EF_POINTER_LEFT_WAS) != 0u) {
			events |= EF_GUI_RELEASE;
		}
		events = right_button(pt, events);
		EF_WINDOW(pt->window)->events = events;
		target = pt->window;
		EF_WINDOW(target)->call_events = EF_WINDOW(target)->call_mask & events;
		pt->window_events = events;
	} else {
		pt->window_clicks.target = 0;
		pt->double_time = 0;
	}

	target = pt->last_window;
	if (target != 0u && target != pt->window) {
		EF_WINDOW(target)->events = EF_GUI_LEAVING;
		target = pt->last_window;
		EF_WINDOW(target)->call_events = EF_WINDOW(target)->call_mask & EF_GUI_LEAVING;
	}

	if (pt->icon_number != 0u) {
		events = pt->icon == pt->last_icon ? EF_GUI_OVER : EF_GUI_OVER | EF_GUI_ENTERING;
		if ((pt->buttons & EF_POINTER_LEFT) != 0u) {
			events |= EF_GUI_PRESSED;
			if ((pt->buttons & EF_POINTER_LEFT_WAS) == 0u)
				events = press_left(pt, now, &pt->icon_clicks, pt->icon, events);
			target = pt->icon;
			events = repeat(pt, now, EF_ICON(target)->call_mask, EF_GUI_REPEAT, target, &pt->icon_clicks, events);
			target = pt->icon;
			if (pt->icon_clicks.target == target && (EF_ICON(target)->call_mask & DRAGGABLE) != 0u &&
			    pt->drag_time < now) {
				events |= EF_GUI_DRAG;
				if ((pt->last_icon_events & EF_GUI_DRAG) == 0u) {
					pt->drag_window = pt->window;
					pt->drag_icon_number = pt->icon_number;
					pt->drag_window_number = pt->window_number;
					pt->drag_icon = target;
					pt->drag_window_dx = (uint16_t)(EF_WINDOW(pt->window)->x - x);
					pt->drag_window_dy = (uint16_t)(EF_WINDOW(pt->window)->y - y);
					pt->drag_icon_dx = (uint16_t)(EF_ICON(pt->icon)->x - x);
					events |= EF_GUI_DRAG_ON;
					g_gui_drag_start_x = x;
					g_gui_drag_start_y = y;
					pt->drag_icon_dy = (uint16_t)(EF_ICON(pt->icon)->y - y);
				}
			}
		} else if ((pt->buttons & EF_POINTER_LEFT_WAS) != 0u) {
			events |= EF_GUI_RELEASE;
		}
		if ((pt->buttons & EF_POINTER_RIGHT) != 0u) {
			events |= EF_GUI_RIGHT_PRESSED;
			if ((pt->buttons & EF_POINTER_RIGHT_WAS) == 0u) {
				pt->icon_clicks.previous = pt->icon_clicks.target;
				pt->icon_clicks.target = pt->icon;
				events |= EF_GUI_RIGHT_CLICK;
				pt->repeat_time = now + 8u;
			}
			target = pt->icon;
			events = repeat(pt, now, EF_ICON(target)->call_mask, EF_GUI_RIGHT_REPEAT, target, &pt->icon_clicks, events);
		} else if ((pt->buttons & EF_POINTER_RIGHT_WAS) != 0u) {
			events |= EF_GUI_RIGHT_RELEASE;
		}
		target = pt->icon;
		pt->icon_events = events;
		EF_ICON(target)->events = events;
		target = pt->icon;
		EF_ICON(target)->call_events = EF_ICON(target)->call_mask & events;
		target = pt->icon;
		EF_ICON(target)->open_events = EF_ICON(target)->open_mask & events;
		target = pt->icon;
		EF_ICON(target)->close_events = EF_ICON(target)->close_mask & events;
	} else {
		pt->icon_clicks.target = 0;
		pt->double_time = 0;
	}

	target = pt->last_icon;
	if (target != 0u && target != pt->icon) {
		events = (EF_ICON(target)->events & EF_GUI_DRAG) != 0u ? EF_GUI_LEAVING | EF_GUI_DRAG_OFF : EF_GUI_LEAVING;
		EF_ICON(pt->last_icon)->events = events;
		target = pt->last_icon;
		EF_ICON(target)->call_events = events & EF_ICON(target)->call_mask;
		change_selection(pt, 1);
	}
	if (pt->icon_number != 0u) {
		change_selection(pt, 0);
	}

	if ((pt->buttons & EF_POINTER_LEFT) == 0u && (pt->buttons & EF_POINTER_LEFT_WAS) != 0u) {
		pt->drag_window_number = 0;
		pt->drag_window = 0;
		pt->drag_icon_number = 0;
		pt->drag_icon = 0;
	}
	g_gui_drag_dx = (uint16_t)(x - g_gui_drag_start_x);
	g_gui_drag_dy = (uint16_t)(y - (uint16_t)g_gui_drag_start_y);
}

/* 0xacbe4, 980 bytes. Read the pointer device and find the window and the icon
 * under the pointer. During a drag they stay those that are dragged. The
 * windows are searched from the front; the 3 by 3 corner of a window does not
 * count, and while a menu is open only menus do. */
void hit_test_pointer(ef_addr32 result)
{
    int16_t px, py;
    uint8_t in_window = 0u;
    uint8_t in_contents = 0u;
    int16_t i;
    ef_addr32 obj = 0u;
    ef_addr32 child;
    int32_t slot;

    poll_pointer_device_ac854();
    px = g_ui_cursor_x;
    py = g_ui_cursor_y;
    EF_POINTER(result)->x = (uint16_t)px;
    EF_POINTER(result)->y = (uint16_t)py;
    EF_POINTER(result)->reserved_1c = EF_U8(0x0041f2f1u);
    EF_POINTER(result)->buttons = (uint8_t)((EF_POINTER(result)->buttons & 0xfeu) | (EF_U8(0x0041f2f2u) != 0u));
    EF_POINTER(result)->buttons = (uint8_t)((EF_POINTER(result)->buttons & 0xfdu) |
                                      ((EF_U8(0x0041f2f0u) != 0u) << 1));
    EF_POINTER(result)->buttons = (uint8_t)((EF_POINTER(result)->buttons & 0xfbu) |
                                      ((EF_U8(0x0041f2f3u) != 0u) << 2));
    if (EF_POINTER(result)->drag_icon != 0u && (EF_POINTER(result)->buttons & EF_POINTER_LEFT) != 0u) {
        EF_POINTER(result)->window_number = EF_POINTER(result)->drag_window_number;
        EF_POINTER(result)->window = EF_POINTER(result)->drag_window;
        EF_POINTER(result)->icon_number = EF_POINTER(result)->drag_icon_number;
        EF_POINTER(result)->icon = EF_POINTER(result)->drag_icon;
        goto done;
    }
    for (i = (int16_t)(g_gui_windows_counted - 1u); i >= 0 && in_window == 0u; i--) {
        uint16_t id = g_gui_window_order[i];
        int32_t x, y, w, h;

        if (id == 0u)
            continue;
        obj = g_gui_windows[id];
        if ((EF_WINDOW(obj)->state & EF_WINDOW_OPEN) == 0u)
            continue;
        if (EF_WINDOW(obj)->is_menu < g_gui_menu_open)
            continue;
        x = EF_WINDOW(obj)->x;
        y = EF_WINDOW(obj)->y;
        w = EF_WINDOW(obj)->width;
        h = EF_WINDOW(obj)->height;
        if (px < x || x + w <= px || py < y || y + h <= py)
            continue;
        if (!(px >= x + 3 || py >= y + 3))
            continue;
        in_window = 1u;
        EF_POINTER(result)->window = obj;
        EF_POINTER(result)->window_number = id;
        {
            int32_t e = EF_WINDOW(obj)->view_x, g = EF_WINDOW(obj)->view_y;
            int32_t f = EF_WINDOW(obj)->view_width, hh = EF_WINDOW(obj)->view_height;

            if (px < x + e || px >= x + e + f)
                continue;
            if (py < y + g || py >= y + g + hh)
                continue;
            in_contents = 1u;
        }
    }
    if (in_window == 0u) {
        EF_POINTER(result)->window_number = 0u;
        EF_POINTER(result)->window = 0u;
        EF_POINTER(result)->icon_number = 0u;
        EF_POINTER(result)->icon = 0u;
        goto done;
    }
    EF_POINTER(result)->icon_number = 0u;
    EF_POINTER(result)->icon = 0u;
    slot = 1;
    child = EF_WINDOW(obj)->icons;
    while (child != 0u) {
        int32_t cx = EF_ICON(child)->x;
        int32_t cy = EF_ICON(child)->y;
        int32_t cw = EF_ICON(child)->width;
        int32_t ch = EF_ICON(child)->height;
        int32_t ox = EF_WINDOW(obj)->x;
        int32_t oy = EF_WINDOW(obj)->y;
        int32_t lo, top;

        if ((EF_ICON(child)->flags & EF_ICON_DISABLED) == 0u) {
            if (EF_ICON_KIND(child) != 0u) {
                lo = ox + cx;
                top = oy + cy;
                if (px >= lo && px < lo + cw && py >= top && py < top + ch) {
                    EF_POINTER(result)->icon = child;
                    EF_POINTER(result)->icon_number = (uint16_t)slot;
                    break;
                }
            } else if (in_contents != 0u) {
                lo = EF_WINDOW(obj)->view_x + ox - EF_WINDOW(obj)->scroll_x + cx;
                top = EF_WINDOW(obj)->view_y + oy - EF_WINDOW(obj)->scroll_y + cy;
                if (lo <= px && lo + cw > px && top <= py && top + ch > py) {
                    EF_POINTER(result)->icon = child;
                    EF_POINTER(result)->icon_number = (uint16_t)slot;
                    break;
                }
            }
        }
        child = EF_ICON(child)->next;
        slot++;
    }
done:
    g_pointer_x = (uint16_t)px;
    g_pointer_y = (uint16_t)py;
}

/* 0xacb68, 124 bytes. Keep the state of this frame as
 * that of the last one. */
void latch_previous_pointer(ef_addr32 record)
{
    uint8_t flags;
    EF_POINTER(record)->last_window = EF_POINTER(record)->window;
    EF_POINTER(record)->last_window_number = EF_POINTER(record)->window_number;
    EF_POINTER(record)->last_icon = EF_POINTER(record)->icon;
    EF_POINTER(record)->last_icon_number = EF_POINTER(record)->icon_number;
    EF_POINTER(record)->last_reserved_1c = EF_POINTER(record)->reserved_1c;
    flags = EF_POINTER(record)->buttons;
    flags = (uint8_t)((flags & 0xf7u) | ((flags & 1u) << 3));
    flags = (uint8_t)((flags & 0xefu) | (((flags >> 1) & 1u) << 4));
    flags = (uint8_t)((flags & 0xdfu) | (((flags >> 2) & 1u) << 5));
    EF_POINTER(record)->buttons = flags;
    EF_POINTER(record)->last_icon_events = EF_POINTER(record)->icon_events;
    EF_POINTER(record)->last_window_events = EF_POINTER(record)->window_events;
}
