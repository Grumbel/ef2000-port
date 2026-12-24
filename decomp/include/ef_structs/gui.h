/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_GUI_H
#define EF_STRUCTS_GUI_H

#include "ef_types.h"

/* The windows of the menus and their icons, as the definition files (*.gui)
 * describe them. Buttons, texts, list rows, title bars and scroll bars are all
 * icons. The fields carry the names of the keywords that set them (table at
 * 0x1621b4). */

/* Events of an icon or a window, and the masks that wait for them. The names
 * are those of the table at 0x1620b4. */
#define EF_GUI_OVER           0x0001u
#define EF_GUI_ENTERING       0x0002u
#define EF_GUI_LEAVING        0x0004u
#define EF_GUI_PRESSED        0x0008u /* the button is down */
#define EF_GUI_CLICK          0x0010u /* it went down in this frame */
#define EF_GUI_RELEASE        0x0020u
#define EF_GUI_DRAG           0x0040u
#define EF_GUI_DRAG_ON        0x0080u /* the drag begins */
#define EF_GUI_DRAG_OFF       0x0100u
#define EF_GUI_DOUBLE         0x0200u
#define EF_GUI_REPEAT         0x0400u
#define EF_GUI_RIGHT_PRESSED  0x0800u /* no keyword */
#define EF_GUI_RIGHT_CLICK    0x1000u
#define EF_GUI_RIGHT_RELEASE  0x2000u
#define EF_GUI_RIGHT_REPEAT   0x4000u

/* ef_gui_icon.kind: 0 is an icon of the definition file, the others belong to
 * the frame of the window. */
#define EF_ICON_KIND_MASK     0x1fu
#define EF_ICON_CLOSE         1u
#define EF_ICON_BACK          2u
#define EF_ICON_FULLSIZE      3u
#define EF_ICON_RESIZE        4u
#define EF_ICON_UP            5u
#define EF_ICON_DOWN          6u
#define EF_ICON_LEFT          7u
#define EF_ICON_RIGHT         8u
#define EF_ICON_TITLE         9u
#define EF_ICON_XBAR_LEFT     10u
#define EF_ICON_XBAR_SLIDER   11u
#define EF_ICON_XBAR_RIGHT    12u
#define EF_ICON_YBAR_ABOVE    13u
#define EF_ICON_YBAR_SLIDER   14u
#define EF_ICON_YBAR_BELOW    15u
#define EF_ICON_KEEP_SELECTED 0x20u   /* "SKey": the key leaves it selected */

/* ef_gui_icon.flags; no keyword sets 4 and 8, 4 alone widens the text by 16. */
#define EF_ICON_SELECTED      0x01u
#define EF_ICON_EDITABLE      0x10u
#define EF_ICON_TEXT_LENGTH   0x20u   /* only in the defaults: "TextLen" */
#define EF_ICON_DISABLED      0x40u   /* neither drawn nor hit */

/* ef_gui_icon.align: 0 centres, 1 is left or top, 2 right or bottom. Text
 * across in bits 0-1 and down in 2-3, sprite across in 4-5 and down in 6-7. */

/* ef_gui_icon.box: group of icons of which one is selected ("esg"), and
 * which boxes are drawn. */
#define EF_ICON_GROUP_MASK    0x1fu
#define EF_ICON_BOX           0x20u
#define EF_ICON_SECOND_BOX    0x40u

/* 0xa4 bytes. The colours and sprites come in pairs: normal and selected. */
typedef struct EF_PACKED ef_gui_icon {
    int16_t x, y;                    /* in the contents of the window */
    uint16_t width, height;          /* +0x04 */
    uint16_t call_mask;              /* +0x08, "Call": events that run the routine */
    uint16_t events;                 /* +0x0a, of this frame */
    uint16_t call_events;            /* +0x0c, those in call_mask */
    uint16_t select_mask;            /* +0x0e, "Select" */
    uint16_t unselect_mask;          /* +0x10, "UnSelect" */
    uint16_t toggle_mask;            /* +0x12, "Toggle" */
    uint16_t open_mask;              /* +0x14, "OpenMask" */
    uint16_t close_mask;             /* +0x16, "CloseMask" */
    uint16_t open_events;            /* +0x18, those in open_mask */
    uint16_t close_events;           /* +0x1a, those in close_mask */
    uint8_t align;                   /* +0x1c, "TextPos" and "SpritePos" */
    uint8_t flags;                   /* +0x1d */
    uint8_t fill;                    /* +0x1e, kind of background: normal in bits 0-2, selected in 3-5 */
    uint8_t reserved_1f[2];
    ef_addr32 next;                  /* +0x21 */
    uint16_t number;                 /* +0x25, in the window, from 1 */
    ef_addr32 text;                  /* +0x27 */
    uint16_t text_x, text_y;         /* +0x2b, in the icon */
    uint16_t text_width, text_height; /* +0x2f */
    uint16_t sprite_x, sprite_y;     /* +0x33, in the icon */
    uint16_t sprite_width, sprite_height; /* +0x37 */
    uint16_t sprite_stride;          /* +0x3b */
    uint16_t text_length;            /* +0x3d, characters that text has room for */
    char name[17];                   /* +0x3f */
    uint8_t window_number;           /* +0x50 */
    ef_addr32 window;                /* +0x51 */
    uint16_t off_sprite, on_sprite;  /* +0x55, in g_gui_sprites, 0 for none */
    uint16_t open_windows[5];        /* +0x59, "OpenWindow": numbers of windows */
    uint16_t close_windows[5];       /* +0x63, "CloseWindow" */
    uint32_t return_value;           /* +0x6d, "Return": result of the menu loop */
    ef_addr32 routine;               /* +0x71, "Routine" */
    ef_addr32 set_address;           /* +0x75, "Set": where set_value goes */
    uint32_t set_value;              /* +0x79 */
    uint8_t background_colour;       /* +0x7d, "Bkd" */
    uint8_t text_colour;             /* +0x7e */
    uint8_t box_colour;              /* +0x7f, "Box" */
    uint8_t second_box_colour;       /* +0x80 */
    uint8_t selected_background_colour; /* +0x81, "Bkds" */
    uint8_t selected_text_colour;    /* +0x82 */
    uint8_t selected_box_colour;     /* +0x83, "Boxs" */
    uint8_t selected_second_box_colour; /* +0x84 */
    uint8_t box;                     /* +0x85 */
    uint8_t line_style;              /* +0x86, "Line": of the box in bits 0-3, of the second in 4-7 */
    ef_addr32 data;                  /* +0x87, "Data", "Task" or "Screen": a string */
    uint8_t task_font;               /* +0x8b, 1 for a task in bits 0-3, font in 4-7 */
    uint8_t kind;                    /* +0x8c */
    ef_addr32 off_bitmap, on_bitmap; /* +0x8d, pixels of the sprites */
    ef_addr32 help;                  /* +0x95, "Help" */
    uint8_t key;                     /* +0x99, "Key": scan code */
    ef_addr32 background_bitmap;     /* +0x9a */
    uint16_t background_width;       /* +0x9e */
    uint16_t background_height;      /* +0xa0 */
    uint16_t background_stride;      /* +0xa2 */
} ef_gui_icon;
EF_STATIC_ASSERT(ef_gui_icon_align_off, offsetof(ef_gui_icon, align) == 0x1c);
EF_STATIC_ASSERT(ef_gui_icon_next_off, offsetof(ef_gui_icon, next) == 0x21);
EF_STATIC_ASSERT(ef_gui_icon_text_off, offsetof(ef_gui_icon, text) == 0x27);
EF_STATIC_ASSERT(ef_gui_icon_length_off, offsetof(ef_gui_icon, text_length) == 0x3d);
EF_STATIC_ASSERT(ef_gui_icon_window_off, offsetof(ef_gui_icon, window) == 0x51);
EF_STATIC_ASSERT(ef_gui_icon_return_off, offsetof(ef_gui_icon, return_value) == 0x6d);
EF_STATIC_ASSERT(ef_gui_icon_box_off, offsetof(ef_gui_icon, box) == 0x85);
EF_STATIC_ASSERT(ef_gui_icon_kind_off, offsetof(ef_gui_icon, kind) == 0x8c);
EF_STATIC_ASSERT(ef_gui_icon_key_off, offsetof(ef_gui_icon, key) == 0x99);
EF_STATIC_ASSERT(ef_gui_icon_size, sizeof(ef_gui_icon) == 0xa4);

/* ef_gui_window.parts */
#define EF_WINDOW_TITLE       0x01u
#define EF_WINDOW_MOVEABLE    0x02u
#define EF_WINDOW_YSCROLL     0x04u
#define EF_WINDOW_XSCROLL     0x08u
#define EF_WINDOW_OFFSCREEN   0x10u   /* may leave the screen */
#define EF_WINDOW_BACK        0x20u
#define EF_WINDOW_CLOSE       0x40u
#define EF_WINDOW_FULLSIZE    0x80u

/* ef_gui_window.state */
#define EF_WINDOW_RESIZE      0x01u   /* has the icon "Resize" */
#define EF_WINDOW_NO_OVERLAP  0x02u   /* always in front */
#define EF_WINDOW_OPEN        0x04u
#define EF_WINDOW_DEFINED     0x08u
#define EF_WINDOW_HAS_CHILDREN 0x10u
#define EF_WINDOW_HAS_PARTS   0x20u
#define EF_WINDOW_HAS_ICONS   0x40u
#define EF_WINDOW_LAID_OUT    0x80u

/* ef_gui_window.style */
#define EF_WINDOW_3D          0x01u

/* ef_gui_window.fill */
#define EF_WINDOW_FILLED      0x01u   /* with background_colour */
#define EF_WINDOW_STACKING    0x06u   /* 2 comes to the front when clicked, 6 does not */
#define EF_WINDOW_JUMPS       0x02u

/* ef_gui_window.text_font: font in bits 1-4 */
#define EF_WINDOW_HAS_TEXT    0x01u
#define EF_WINDOW_FONT_MASK   0x1eu

/* The slider of a scroll bar, in pixels from the start of the window. */
typedef struct EF_PACKED ef_gui_scroll_ends {
    uint16_t start;                  /* of the bar */
    uint16_t slider_start;
    uint16_t slider_end;
} ef_gui_scroll_ends;

typedef struct EF_PACKED ef_gui_scroll_sizes {
    uint16_t before;                 /* the slider */
    uint16_t slider;
    uint16_t after;
} ef_gui_scroll_sizes;

/* 0xdc bytes, by number in g_gui_windows. */
typedef struct EF_PACKED ef_gui_window {
    char name[16];
    uint8_t number;                  /* +0x10, from 1 */
    uint8_t parent;                  /* +0x11, "InFrontOf": number of the window it moves with */
    char title[40];                  /* +0x12 */
    uint8_t parts;                   /* +0x3a */
    uint8_t state;                   /* +0x3b */
    uint8_t style;                   /* +0x3c, "Style" in bits 1-2 */
    uint16_t parent_dx, parent_dy;   /* +0x3d, from the corner of the parent */
    int16_t x, y;                    /* +0x41, on the screen */
    int16_t width, height;           /* +0x45 */
    uint16_t minimum_width, minimum_height; /* +0x49 */
    double xscroll_scale, yscroll_scale; /* +0x4d, pixels of the bar for one of the contents */
    uint16_t margin_top, margin_bottom; /* +0x5d */
    uint16_t margin_left, margin_right; /* +0x61 */
    uint16_t work_width, work_height; /* +0x65, "WorkXsize": size of the contents */
    int16_t scroll_x, scroll_y;      /* +0x69 */
    int16_t scroll_step_x, scroll_step_y; /* +0x6d, for a click on an arrow */
    int16_t view_x, view_y;          /* +0x71, the visible contents, in the window */
    int16_t view_width, view_height; /* +0x75 */
    ef_gui_scroll_ends xscroll_ends, yscroll_ends; /* +0x79 */
    ef_gui_scroll_sizes xscroll_sizes, yscroll_sizes; /* +0x85 */
    ef_addr32 icons;                 /* +0x91 */
    ef_addr32 background_bitmap;     /* +0x95 */
    uint16_t background_width;       /* +0x99 */
    uint16_t background_height;      /* +0x9b */
    uint16_t background_stride;      /* +0x9d */
    double scale;                    /* +0x9f, zoom of the contents */
    uint16_t events;                 /* +0xa7, of this frame */
    uint16_t call_mask;              /* +0xa9, "Call" */
    uint16_t call_events;            /* +0xab, those in call_mask */
    ef_addr32 routine;               /* +0xad, "Routine" */
    ef_addr32 redraw_routine;        /* +0xb1, "Redraw" */
    ef_addr32 update_routine;        /* +0xb5, "Update" */
    ef_addr32 open_routine;          /* +0xb9, "OnOpen" */
    ef_addr32 close_routine;         /* +0xbd, "OnClose" */
    uint8_t is_menu;                 /* +0xc1, "Menu": keeps the windows below from the pointer */
    uint8_t background_colour;       /* +0xc2, "Bkd" */
    uint8_t reserved_c3;
    uint8_t fill;                    /* +0xc4 */
    uint16_t title_width;            /* +0xc5, 0 without a title bar */
    ef_addr32 text_lines;            /* +0xc7, ef_gui_text_line */
    uint8_t text_font;               /* +0xcb */
    ef_addr32 help;                  /* +0xcc, "Help" */
    uint16_t text_margin_right;      /* +0xd0 */
    uint16_t text_margin_left;       /* +0xd2 */
    uint16_t text_margin_top;        /* +0xd4 */
    int16_t text_indent;             /* +0xd6, of the lines that a word wrap begins */
    int16_t text_first_tab;          /* +0xd8 */
    uint16_t background_redrawn;     /* +0xda, 1: the update routine painted over the sliders */
} ef_gui_window;
EF_STATIC_ASSERT(ef_gui_window_number_off, offsetof(ef_gui_window, number) == 0x10);
EF_STATIC_ASSERT(ef_gui_window_parts_off, offsetof(ef_gui_window, parts) == 0x3a);
EF_STATIC_ASSERT(ef_gui_window_x_off, offsetof(ef_gui_window, x) == 0x41);
EF_STATIC_ASSERT(ef_gui_window_scales_off, offsetof(ef_gui_window, xscroll_scale) == 0x4d);
EF_STATIC_ASSERT(ef_gui_window_work_off, offsetof(ef_gui_window, work_width) == 0x65);
EF_STATIC_ASSERT(ef_gui_window_view_off, offsetof(ef_gui_window, view_x) == 0x71);
EF_STATIC_ASSERT(ef_gui_window_sizes_off, offsetof(ef_gui_window, xscroll_sizes) == 0x85);
EF_STATIC_ASSERT(ef_gui_window_icons_off, offsetof(ef_gui_window, icons) == 0x91);
EF_STATIC_ASSERT(ef_gui_window_scale_off, offsetof(ef_gui_window, scale) == 0x9f);
EF_STATIC_ASSERT(ef_gui_window_routine_off, offsetof(ef_gui_window, routine) == 0xad);
EF_STATIC_ASSERT(ef_gui_window_menu_off, offsetof(ef_gui_window, is_menu) == 0xc1);
EF_STATIC_ASSERT(ef_gui_window_text_off, offsetof(ef_gui_window, text_lines) == 0xc7);
EF_STATIC_ASSERT(ef_gui_window_help_off, offsetof(ef_gui_window, help) == 0xcc);
EF_STATIC_ASSERT(ef_gui_window_size, sizeof(ef_gui_window) == 0xdc);

/* A line of the wrapped text of a window, 0x12 bytes. */
typedef struct EF_PACKED ef_gui_text_line {
    int16_t x, y;                    /* in the contents of the window */
    uint16_t length;                 /* 0 ends the text */
    ef_addr32 text;                  /* +0x06 */
    ef_addr32 next;                  /* +0x0a */
    ef_addr32 previous;              /* +0x0e */
} ef_gui_text_line;
EF_STATIC_ASSERT(ef_gui_text_line_size, sizeof(ef_gui_text_line) == 0x12);

/* ef_gui_pointer.buttons; the state of the frame before is three bits up. */
#define EF_POINTER_LEFT       0x01u
#define EF_POINTER_RIGHT      0x02u
#define EF_POINTER_LEFT_WAS   0x08u
#define EF_POINTER_RIGHT_WAS  0x10u

/* The icon or window of the last click, and of the one before. */
typedef struct EF_PACKED ef_gui_clicks {
    ef_addr32 target;
    ef_addr32 previous;
} ef_gui_clicks;

/* What lies under the pointer and what its buttons do, 0x59 bytes at
 * g_gui_pointer. Times are in hundredths of a second. */
typedef struct EF_PACKED ef_gui_pointer {
    uint16_t window_number;          /* 0 for none */
    uint16_t last_window_number;
    ef_addr32 window;                /* +0x04 */
    ef_addr32 last_window;           /* +0x08 */
    uint16_t icon_number;            /* +0x0c, 0 for none */
    uint16_t last_icon_number;       /* +0x0e */
    ef_addr32 icon;                  /* +0x10 */
    ef_addr32 last_icon;             /* +0x14 */
    int16_t x, y;                    /* +0x18 */
    uint8_t reserved_1c, last_reserved_1c;
    uint8_t buttons;                 /* +0x1e */
    uint16_t icon_events;            /* +0x1f */
    uint16_t last_icon_events;       /* +0x21 */
    uint16_t window_events;          /* +0x23 */
    uint16_t last_window_events;     /* +0x25 */
    uint16_t button_events;          /* +0x27, wherever the pointer is */
    ef_gui_clicks icon_clicks;       /* +0x29 */
    ef_gui_clicks window_clicks;     /* +0x31 */
    uint32_t repeat_time;            /* +0x39 */
    uint32_t double_time;            /* +0x3d, a click before it is a double click */
    uint32_t drag_time;              /* +0x41 */
    ef_addr32 drag_window;           /* +0x45 */
    ef_addr32 drag_icon;             /* +0x49 */
    uint16_t drag_window_number;     /* +0x4d */
    uint16_t drag_icon_number;       /* +0x4f */
    int16_t drag_icon_dx, drag_icon_dy; /* +0x51, corner minus pointer */
    int16_t drag_window_dx, drag_window_dy; /* +0x55 */
} ef_gui_pointer;
EF_STATIC_ASSERT(ef_gui_pointer_buttons_off, offsetof(ef_gui_pointer, buttons) == 0x1e);
EF_STATIC_ASSERT(ef_gui_pointer_clicked_off, offsetof(ef_gui_pointer, icon_clicks) == 0x29);
EF_STATIC_ASSERT(ef_gui_pointer_drag_off, offsetof(ef_gui_pointer, drag_window) == 0x45);
EF_STATIC_ASSERT(ef_gui_pointer_size, sizeof(ef_gui_pointer) == 0x59);

#define EF_WINDOW(address) ((ef_gui_window *)ef_guest_memory_ptr(address))
#define EF_ICON(address) ((ef_gui_icon *)ef_guest_memory_ptr(address))
#define EF_TEXT_LINE(address) ((ef_gui_text_line *)ef_guest_memory_ptr(address))
#define EF_POINTER(address) ((ef_gui_pointer *)ef_guest_memory_ptr(address))
#define EF_ICON_NAME(address) ((address) + (ef_addr32)offsetof(ef_gui_icon, name))
#define EF_ICON_KIND(address) (EF_ICON(address)->kind & EF_ICON_KIND_MASK)

#endif
