/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The front end's pointer state: which window and widget lie under the
 * pointer, button edges, double clicks, auto-repeat and drags. */

#include "ef_abi.h"
#include "ef_mem.h"

#define NOW EF_U32(0x0041eea4u) /* centiseconds */
#define DRAG_START_X EF_U16(0x0041eeb2u)
#define DRAG_START_Y EF_U16(0x0041eec0u)
#define DRAG_DX EF_U16(0x0041ef04u)
#define DRAG_DY EF_U16(0x0041ef02u)

/* Pointer record fields. */
#define PT_IN_WINDOW 0x00u      /* word */
#define PT_WINDOW 0x04u         /* dword */
#define PT_LAST_WINDOW 0x08u
#define PT_ON_WIDGET 0x0cu      /* word */
#define PT_WIDGET 0x10u
#define PT_LAST_WIDGET 0x14u
#define PT_X 0x18u              /* word */
#define PT_Y 0x1au
#define PT_BUTTONS 0x1eu        /* byte */
#define PT_WIDGET_EVENTS 0x1fu  /* word */
#define PT_DRAG_MODE 0x21u      /* word */
#define PT_WINDOW_EVENTS 0x23u  /* word */
#define PT_BUTTON_EVENTS 0x27u  /* word */
#define PT_CLICK_WIDGET 0x29u
#define PT_PREV_CLICK_WIDGET 0x2du
#define PT_CLICK_WINDOW 0x31u
#define PT_PREV_CLICK_WINDOW 0x35u
#define PT_REPEAT_TIME 0x39u
#define PT_DOUBLE_TIME 0x3du
#define PT_DRAG_TIME 0x41u
#define PT_DRAG_WINDOW 0x45u
#define PT_DRAG_WIDGET 0x49u
#define PT_DRAG_IN_WINDOW 0x4du /* word */
#define PT_DRAG_ON_WIDGET 0x4fu /* word */
#define PT_DRAG_WIDGET_DX 0x51u /* words */
#define PT_DRAG_WIDGET_DY 0x53u
#define PT_DRAG_WINDOW_DX 0x55u
#define PT_DRAG_WINDOW_DY 0x57u

#define BTN_LEFT 0x01u
#define BTN_RIGHT 0x02u
#define BTN_LEFT_HELD 0x08u     /* down in the previous frame */
#define BTN_RIGHT_HELD 0x10u

/* Event bits. */
#define EV_HOVER 0x0001u
#define EV_ENTERED 0x0002u
#define EV_LEFT_DOWN 0x0008u
#define EV_LEFT_PRESSED 0x0010u
#define EV_LEFT_RELEASED 0x0020u
#define EV_DRAG 0x0040u
#define EV_DRAG_START 0x0080u
#define EV_DOUBLE_CLICK 0x0200u
#define EV_LEFT_REPEAT 0x0400u
#define EV_RIGHT_DOWN 0x0800u
#define EV_RIGHT_PRESSED 0x1000u
#define EV_RIGHT_RELEASED 0x2000u
#define EV_RIGHT_REPEAT 0x4000u
#define EV_LEFT 0x0004u
#define EV_LEFT_ACTIVE 0x0100u

#define DRAGGABLE 0x01c0u
#define NO_DRAG 0x0040u

/* Window fields. */
#define WIN_X 0x41u
#define WIN_Y 0x43u
#define WIN_EVENTS 0xa7u
#define WIN_MASK 0xa9u
#define WIN_ACTIVE 0xabu

/* Widget fields. */
#define WG_X 0x00u
#define WG_Y 0x02u
#define WG_MASK 0x08u
#define WG_EVENTS 0x0au
#define WG_ACTIVE 0x0cu
#define WG_ENABLE_ON 0x0eu
#define WG_CLEAN_ON 0x10u
#define WG_TOGGLE_ON 0x12u
#define WG_MASK2 0x14u
#define WG_MASK3 0x16u
#define WG_ACTIVE2 0x18u
#define WG_ACTIVE3 0x1au

#define PT(f) EF_U32(pt + (f))
#define PT16(f) EF_U16(pt + (f))
#define BUTTONS EF_U8(pt + PT_BUTTONS)

/* A fresh press of the left button on TARGET, remembered in the click slot
 * CLICK (with its previous value at CLICK + 4): start the repeat and drag
 * timers and recognise a double click. */
static uint16_t press_left(ef_addr32 pt, uint32_t now, uint32_t click, ef_addr32 target, uint16_t events)
{
	PT(click + 4u) = PT(click);
	PT(click) = target;
	PT(PT_REPEAT_TIME) = now + 8u;
	PT(PT_DRAG_TIME) = now + 6u;
	events |= EV_LEFT_PRESSED;
	if (PT(click + 4u) == PT(click) && PT(PT_DOUBLE_TIME) > now)
		events |= EV_DOUBLE_CLICK;
	PT(PT_DOUBLE_TIME) = now + 0x14u;
	return events;
}

/* Auto-repeat while the button stays down on the clicked target. */
static uint16_t repeat(ef_addr32 pt, uint32_t now, uint16_t mask, uint16_t bit, ef_addr32 target, uint32_t click,
                       uint16_t events)
{
	if ((mask & bit) != 0u && target == PT(click) && PT(PT_REPEAT_TIME) < now) {
		events |= bit;
		PT(PT_REPEAT_TIME) = now + 8u;
	}
	return events;
}

static uint16_t right_button(ef_addr32 pt, uint16_t events)
{
	if ((BUTTONS & BTN_RIGHT) != 0u) {
		events |= EV_RIGHT_DOWN;
		if ((BUTTONS & BTN_RIGHT_HELD) == 0u)
			events |= EV_RIGHT_PRESSED;
	} else if ((BUTTONS & BTN_RIGHT_HELD) != 0u) {
		events |= EV_RIGHT_RELEASED;
	}
	return events;
}

static void notify_widget(ef_addr32 widget)
{
	if ((EF_U16(widget + WG_EVENTS) & EF_U16(widget + WG_ENABLE_ON)) != 0u)
		enable_widget_a72d8(widget);
}

static void notify_widget_rest(ef_addr32 pt, uint32_t field)
{
	ef_addr32 widget;

	widget = PT(field);
	if ((EF_U16(widget + WG_EVENTS) & EF_U16(widget + WG_CLEAN_ON)) != 0u)
		clear_widget_dirty(widget);
	widget = PT(field);
	if ((EF_U16(widget + WG_EVENTS) & EF_U16(widget + WG_TOGGLE_ON)) != 0u)
		toggle_active_a7328(widget);
}

/* 0xacfb8, 1158 bytes. Update the pointer record PT (EAX) for this frame:
 * the button events, the events of the window under the pointer (hover,
 * entered, presses, releases, double clicks within 0.2 s, auto-repeat every
 * 0.08 s) and the same for the widget under it, which may also start a
 * drag after 0.06 s; the last window and widget are told they were left,
 * and the widgets' event handlers run. The pointer's offset from the drag
 * start goes to 0x41ef04/0x41ef02. */
void update_pointer_acfb8(ef_addr32 pt)
{
	uint32_t now = NOW;
	uint16_t x = PT16(PT_X);
	uint16_t y = PT16(PT_Y);
	uint16_t events;
	ef_addr32 target;

	if ((BUTTONS & BTN_LEFT) != 0u)
		events = (BUTTONS & BTN_LEFT_HELD) != 0u ? 0x09u : 0x19u;
	else
		events = (BUTTONS & BTN_LEFT_HELD) != 0u ? 0x21u : 0x01u;
	PT16(PT_BUTTON_EVENTS) = events;

	if (PT16(PT_IN_WINDOW) != 0u) {
		events = PT(PT_WINDOW) == PT(PT_LAST_WINDOW) ? EV_HOVER : EV_HOVER | EV_ENTERED;
		if ((BUTTONS & BTN_LEFT) != 0u) {
			events |= EV_LEFT_DOWN;
			if ((BUTTONS & BTN_LEFT_HELD) == 0u)
				events = press_left(pt, now, PT_CLICK_WINDOW, PT(PT_WINDOW), events);
			target = PT(PT_WINDOW);
			events = repeat(pt, now, EF_U16(target + WIN_MASK), EV_LEFT_REPEAT, target, PT_CLICK_WINDOW, events);
		} else if ((BUTTONS & BTN_LEFT_HELD) != 0u) {
			events |= EV_LEFT_RELEASED;
		}
		events = right_button(pt, events);
		EF_U16(PT(PT_WINDOW) + WIN_EVENTS) = events;
		target = PT(PT_WINDOW);
		EF_U16(target + WIN_ACTIVE) = EF_U16(target + WIN_MASK) & events;
		PT16(PT_WINDOW_EVENTS) = events;
	} else {
		PT(PT_CLICK_WINDOW) = 0;
		PT(PT_DOUBLE_TIME) = 0;
	}

	target = PT(PT_LAST_WINDOW);
	if (target != 0u && target != PT(PT_WINDOW)) {
		EF_U16(target + WIN_EVENTS) = EV_LEFT;
		target = PT(PT_LAST_WINDOW);
		EF_U16(target + WIN_ACTIVE) = EF_U16(target + WIN_MASK) & EV_LEFT;
	}

	if (PT16(PT_ON_WIDGET) != 0u) {
		events = PT(PT_WIDGET) == PT(PT_LAST_WIDGET) ? EV_HOVER : EV_HOVER | EV_ENTERED;
		if ((BUTTONS & BTN_LEFT) != 0u) {
			events |= EV_LEFT_DOWN;
			if ((BUTTONS & BTN_LEFT_HELD) == 0u)
				events = press_left(pt, now, PT_CLICK_WIDGET, PT(PT_WIDGET), events);
			target = PT(PT_WIDGET);
			events = repeat(pt, now, EF_U16(target + WG_MASK), EV_LEFT_REPEAT, target, PT_CLICK_WIDGET, events);
			target = PT(PT_WIDGET);
			if (PT(PT_CLICK_WIDGET) == target && (EF_U16(target + WG_MASK) & DRAGGABLE) != 0u &&
			    PT(PT_DRAG_TIME) < now) {
				events |= EV_DRAG;
				if ((PT16(PT_DRAG_MODE) & NO_DRAG) == 0u) {
					PT(PT_DRAG_WINDOW) = PT(PT_WINDOW);
					PT16(PT_DRAG_ON_WIDGET) = PT16(PT_ON_WIDGET);
					PT16(PT_DRAG_IN_WINDOW) = PT16(PT_IN_WINDOW);
					PT(PT_DRAG_WIDGET) = target;
					PT16(PT_DRAG_WINDOW_DX) = (uint16_t)(EF_U16(PT(PT_WINDOW) + WIN_X) - x);
					PT16(PT_DRAG_WINDOW_DY) = (uint16_t)(EF_U16(PT(PT_WINDOW) + WIN_Y) - y);
					PT16(PT_DRAG_WIDGET_DX) = (uint16_t)(EF_U16(PT(PT_WIDGET) + WG_X) - x);
					events |= EV_DRAG_START;
					DRAG_START_X = x;
					DRAG_START_Y = y;
					PT16(PT_DRAG_WIDGET_DY) = (uint16_t)(EF_U16(PT(PT_WIDGET) + WG_Y) - y);
				}
			}
		} else if ((BUTTONS & BTN_LEFT_HELD) != 0u) {
			events |= EV_LEFT_RELEASED;
		}
		if ((BUTTONS & BTN_RIGHT) != 0u) {
			events |= EV_RIGHT_DOWN;
			if ((BUTTONS & BTN_RIGHT_HELD) == 0u) {
				PT(PT_PREV_CLICK_WIDGET) = PT(PT_CLICK_WIDGET);
				PT(PT_CLICK_WIDGET) = PT(PT_WIDGET);
				events |= EV_RIGHT_PRESSED;
				PT(PT_REPEAT_TIME) = now + 8u;
			}
			target = PT(PT_WIDGET);
			events = repeat(pt, now, EF_U16(target + WG_MASK), EV_RIGHT_REPEAT, target, PT_CLICK_WIDGET, events);
		} else if ((BUTTONS & BTN_RIGHT_HELD) != 0u) {
			events |= EV_RIGHT_RELEASED;
		}
		target = PT(PT_WIDGET);
		PT16(PT_WIDGET_EVENTS) = events;
		EF_U16(target + WG_EVENTS) = events;
		target = PT(PT_WIDGET);
		EF_U16(target + WG_ACTIVE) = EF_U16(target + WG_MASK) & events;
		target = PT(PT_WIDGET);
		EF_U16(target + WG_ACTIVE2) = EF_U16(target + WG_MASK2) & events;
		target = PT(PT_WIDGET);
		EF_U16(target + WG_ACTIVE3) = EF_U16(target + WG_MASK3) & events;
	} else {
		PT(PT_CLICK_WIDGET) = 0;
		PT(PT_DOUBLE_TIME) = 0;
	}

	target = PT(PT_LAST_WIDGET);
	if (target != 0u && target != PT(PT_WIDGET)) {
		events = (EF_U8(target + WG_EVENTS) & 0x40u) != 0u ? EV_LEFT | EV_LEFT_ACTIVE : EV_LEFT;
		EF_U16(PT(PT_LAST_WIDGET) + WG_EVENTS) = events;
		target = PT(PT_LAST_WIDGET);
		EF_U16(target + WG_ACTIVE) = events & EF_U16(target + WG_MASK);
		notify_widget(PT(PT_LAST_WIDGET));
		notify_widget_rest(pt, PT_LAST_WIDGET);
	}
	if (PT16(PT_ON_WIDGET) != 0u) {
		notify_widget(PT(PT_WIDGET));
		notify_widget_rest(pt, PT_WIDGET);
	}

	if ((BUTTONS & BTN_LEFT) == 0u && (BUTTONS & BTN_LEFT_HELD) != 0u) {
		PT16(PT_DRAG_IN_WINDOW) = 0;
		PT(PT_DRAG_WINDOW) = 0;
		PT16(PT_DRAG_ON_WIDGET) = 0;
		PT(PT_DRAG_WIDGET) = 0;
	}
	DRAG_DX = (uint16_t)(x - DRAG_START_X);
	DRAG_DY = (uint16_t)(y - DRAG_START_Y);
}
