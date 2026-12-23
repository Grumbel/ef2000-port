/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Moving, showing and redrawing widgets. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xa4dd0, 65 bytes. Run a widget modally until its flag 4 is cleared. */
ef_addr32 run_widget_a4dd0(ef_addr32 widget)
{
    g_ui_state_byte_41f2de = 1;
    activate_widget_a4cb4(EF_U8(widget + 0x10u));
    guest_fn_ac9a0(widget);
    if (EF_U8(widget + 0x3bu) & 4u) {
        do {
            guest_fn_ac5f8(0);
        } while (EF_U8(widget + 0x3bu) & 4u);
    }
    guest_fn_ac9e8();
    g_ui_state_byte_41f2de = 0;
    return widget;
}

/* 0xa5484, 106 bytes. Move a widget, clamped to the screen unless flag 0x10 is set. */
void move_widget_a5484(ef_addr32 widget, int16_t x, int16_t y)
{
    if ((EF_U8(widget + 0x3au) & 0x10u) == 0) {
        int32_t limit;

        if (x < 0)
            x = 0;
        if (y < 0)
            y = 0;
        limit = (int32_t)g_video_width - (int32_t)(int16_t)EF_U16(widget + 0x45u);
        if ((int32_t)x >= limit)
            x = (int16_t)(EF_U16(0x0015b744u) - EF_U16(widget + 0x45u));
        limit = (int32_t)g_video_height - (int32_t)(int16_t)EF_U16(widget + 0x47u);
        if ((int32_t)y >= limit)
            y = (int16_t)(EF_U16(0x0015b748u) - EF_U16(widget + 0x47u));
    }
    EF_U16(widget + 0x41u) = (uint16_t)x;
    EF_U16(widget + 0x43u) = (uint16_t)y;
    update_widget_child_a51dc(widget);
}

/* 0xa570c, 87 bytes. Toggle the child controls of kinds 5, 6, 0xd, 0xe and 0xf. */
void toggle_children_a570c(ef_addr32 widget, uint8_t state)
{
    ef_addr32 child = EF_U32(widget + 0x91u);

    while (child != 0) {
        uint8_t kind = EF_U8(child + 0x8cu) & 0x1fu;

        if (kind == 5 || kind == 6 || kind == 0xd || kind == 0xe || kind == 0xf)
            guest_fn_a739c(child, (uint8_t)(state ^ 1u));
        child = EF_U32(child + 0x21u);
    }
    guest_fn_a56f8(widget);
}

/* 0xa5b1c, 60 bytes. Store four parameters in a widget and redraw it when visible. */
void set_widget_params_a5b1c(ef_addr32 widget, uint32_t a, uint16_t b, uint16_t c, uint16_t stack_d)
{
    if (widget == 0)
        return;
    EF_U32(widget + 0x95u) = a;
    EF_U16(widget + 0x99u) = b;
    EF_U16(widget + 0x9du) = stack_d;
    EF_U16(widget + 0x9bu) = c;
    if ((EF_U8(widget + 0x3bu) & 4u) && g_title_redraw_pending != 0)
        redraw_entries_a6038();
}

/* 0xa73cc, 57 bytes. Set bit 6 of the located widget's flags and refresh it. */
ef_addr32 set_widget_bit6_a73cc(ef_addr32 root, ef_addr32 name, uint8_t flag)
{
    ef_addr32 widget = guest_fn_a78bc_x(root, name);

    if (widget != 0) {
        uint8_t bit = flag & 1u;

        EF_U8(widget + 0x1du) = (uint8_t)((EF_U8(widget + 0x1du) & 0xbfu) | (bit << 6));
        if (g_ui_state_byte_41f2e5 == 0)
            redraw_item_a5ef8(EF_U8(widget + 0x50u));
    }
    return widget;
}

/* 0xa74bc, 83 bytes. Move a widget (negative coordinates clamp to 0) and relayout it. */
void move_widget_a74bc(ef_addr32 widget, int16_t x, int16_t y)
{
    if (widget == 0)
        return;
    EF_U16(widget + 4u) = (uint16_t)(x >= 0 ? (int32_t)x : 0);
    EF_U16(widget + 6u) = (uint16_t)(y >= 0 ? (int32_t)y : 0);
    clamp_box_to_container_a69d0(EF_U32(widget + 0x51u), widget);
    compute_box_padding_a66cc(widget, 0);
    load_object_geometry_a6808(widget);
    if (g_ui_state_byte_41f2e5 == 0)
        draw_widget_a6d00(widget);
}

/* 0xa7588, 42 bytes. Set a widget's text (EDX, forwarded to 0xa7510) and show it. */
void show_widget_a7588(ef_addr32 widget, ef_addr32 text)
{
    if (widget == 0)
        return;
    set_record_name_a7510(widget, text);
    compute_box_padding_a66cc(widget, 1);
    if (g_ui_state_byte_41f2e5 == 0)
        draw_widget_a6d00(widget);
}

/* 0xa75cc, 46 bytes. Copy a name of at most 16 characters into an object. */
void set_object_name_a75cc(ef_addr32 object, ef_addr32 name)
{
    if (object != 0) {
        if (guest_string_length(name) > 0x10)
            guest_report_parser_enum_error(0x0018d290u, name, 0x10u);
        copy_string_9d749(object + 0x3fu, name);
    }
}

/* 0xac9a0, 58 bytes. Redraw the rectangle of a widget and remember it as the active one. */
void redraw_widget_ac9a0(ef_addr32 widget)
{
    uint16_t left = EF_U16(widget + 0x41u);
    uint16_t top = EF_U16(widget + 0x43u);
    int16_t right = (int16_t)(left + EF_U16(widget + 0x45u));
    int16_t bottom = (int16_t)(top + EF_U16(widget + 0x47u));

    guest_fn_ac980((int16_t)left, (int16_t)top, right, bottom);
    EF_U32(0x0041ec18u) = widget;
}

/* 0xca1c8, 53 bytes. Store position words and optionally the two link pointers in a record. */
void set_record_links_ca1c8(ef_addr32 record, uint32_t link, uint16_t word_a, uint16_t word_b,
                            uint32_t stack_word_c, uint8_t stack_set_first, uint8_t stack_set_second)
{
    if (record == 0)
        return;
    if (stack_set_first != 0)
        EF_U32(record + 0x8du) = link;
    if (stack_set_second != 0)
        EF_U32(record + 0x91u) = link;
    EF_U16(record + 0x37u) = word_a;
    EF_U16(record + 0x39u) = word_b;
    EF_U16(record + 0x3bu) = (uint16_t)stack_word_c;
}

/* 0xf1850, 81 bytes. Copy an entry's name when its kind is 1 and publish the kind. */
void select_entry_kind_f1850(ef_addr32 entry)
{
    if ((EF_U8(entry + 0x8bu) & 0xfu) == 1) {
        if (guest_string_length(EF_U32(entry + 0x87u)) > 0x20)
            ui_report_missing_record(0x00191888u);
        copy_string_9d749(0x0041f262u, EF_U32(entry + 0x87u));
    }
    g_status_text_pending = (uint16_t)(EF_U8(entry + 0x8bu) & 0xfu);
}

/* 0xa4d90, 29 bytes. */
ef_addr32 apply_a4cb4_a4d90(ef_addr32 key)
{
    ef_addr32 object = find_named_or_abort_a46cc(key);

    if (object != 0)
        activate_widget_a4cb4(EF_U8(object + 0x10u));
    return object;
}

/* 0xa4db0, 29 bytes. */
ef_addr32 apply_a4b80_a4db0(ef_addr32 key)
{
    ef_addr32 object = find_named_or_abort_a46cc(key);

    if (object != 0)
        close_widget_a4b80(EF_U8(object + 0x10u));
    return object;
}

/* 0xa5abc, 95 bytes. Run and clear the pending callbacks of every registered widget. */
void run_pending_callbacks_a5abc(void)
{
    uint32_t i;

    for (i = 1; i <= g_gui_windows_counted; i++) {
        ef_addr32 widget = EF_U32(0x0041edfcu + i * 4u);

        if (EF_U8(widget + 0x3bu) & 0x80) {
            if ((EF_U8(widget + 0x3bu) & 4) && EF_U32(widget + 0xb9u) != 0)
                guest_callptr_eax_x(EF_U32(widget + 0xb9u), widget);
            widget = EF_U32(0x0041edfcu + i * 4u);
            EF_U8(widget + 0x3bu) = (uint8_t)(EF_U8(widget + 0x3bu) & 0x7f);
        }
    }
}

/* 0xa6018, 29 bytes. */
ef_addr32 apply_a5ef8_a6018(ef_addr32 key)
{
    ef_addr32 object = find_named_or_abort_a46cc(key);

    if (object != 0)
        redraw_item_a5ef8(EF_U8(object + 0x10u));
    return object;
}

/* 0xa7318, 15 bytes. Find the widget NAME of ROOT and enable it. */
ef_addr32 enable_found_widget_a7318(ef_addr32 root, ef_addr32 name)
{
    ef_addr32 widget = find_widget_checked_a78bc(root, name);

    enable_widget_a72d8(widget);
    return widget;
}

/* 0xa75b4, 23 bytes. Look up a widget and, when found, apply a value to it. */
ef_addr32 apply_to_widget_a75b4(ef_addr32 root, ef_addr32 name, uint32_t value)
{
    ef_addr32 widget = find_widget_checked_a78bc(root, name);

    if (widget != 0)
        guest_fn_a7588_v(widget, value);
    return widget;
}

/* 0xf13ac, 27 bytes. */
void refresh_object_f13ac(ef_addr32 object)
{
    layout_window_scrollbars_a5764(object);
    walk_children_a66a0(object);
    redraw_item_a5ef8(EF_U8(object + 0x10u));
}
