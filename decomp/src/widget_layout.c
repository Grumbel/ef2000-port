/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0xa6438, 616 bytes. EAX parent, EDX child; all non-EAX GPRs
 * preserved, plain RET. Sole caller a66bc retains ECX parent/EBX child.
 * The CS override only selects a constant jump table in the original. */
void position_widget_child_a6438(ef_addr32 parent, ef_addr32 child)
{
    uint32_t kind = EF_U8(child + 0x8cu) & 31u;
    uint32_t value, inset, offset;
    ef_addr32 owner;

    switch (kind) {
    case 1:
        EF_U16(child + 4u) = 14;
        EF_U16(child + 6u) = 14;
        /* Fall through: retain the loads before writing child Y. */
    case 2:
    case 3:
        value = EF_U16(parent + 0x45u);
        value -= EF_U16(child + 4u);
        EF_U16(child + 2u) = 3;
        EF_U16(child) = (uint16_t)(value - (kind == 1u ? 3u : kind == 2u ? 17u : 32u));
        break;
    case 4:
    case 5:
    case 6:
    case 13:
    case 14:
    case 15:
        value = EF_U16(parent + 0x71u) + EF_U16(parent + 0x75u) - 15u;
        EF_U16(child) = (uint16_t)value;
        if (kind == 4u) {
            value = EF_U16(parent + 0x73u) + EF_U16(parent + 0x77u) - 15u;
            EF_U16(child + 2u) = (uint16_t)value;
        } else if (kind == 5u) {
            value = EF_U16(parent + 0x73u);
            EF_U16(child + 2u) = (uint16_t)value;
        } else if (kind == 6u) {
            inset = 0;
            if ((EF_U8(parent + 0x3bu) & 1u) != 0u ||
                (EF_U8(parent + 0x3au) & 8u) != 0u)
                inset = 15;
            /* Original dword reads include both coordinates. */
            value = EF_U32(parent + 0x71u) >> 16;
            value += EF_U32(parent + 0x75u) >> 16;
            EF_U16(child + 2u) = (uint16_t)(value - 15u - inset);
        } else {
            offset = (kind - 13u) * 2u;
            value = EF_U16(parent + 0x7fu + offset);
            EF_U16(child + 4u) = 15;
            EF_U16(child + 2u) = (uint16_t)value;
            value = EF_U16(parent + 0x8bu + offset);
            EF_U16(child + 6u) = (uint16_t)value;
        }
        break;
    case 7:
        value = EF_U16(parent + 0x71u);
        EF_U16(child) = (uint16_t)value;
        value = EF_U16(parent + 0x73u) + EF_U16(parent + 0x77u) - 15u;
        EF_U16(child + 2u) = (uint16_t)value;
        break;
    case 8:
        value = EF_U32(parent + 0x6fu) >> 16;
        value += EF_U32(parent + 0x73u) >> 16;
        inset = (EF_U8(parent + 0x3bu) & 1u) != 0u ? 15u : 0u;
        EF_U16(child) = (uint16_t)(value - 15u - inset);
        value = EF_U16(parent + 0x73u) + EF_U16(parent + 0x77u) - 15u;
        EF_U16(child + 2u) = (uint16_t)value;
        break;
    case 9:
        owner = EF_U32(0x0041edfcu + (uint32_t)EF_U8(child + 0x50u) * 4u);
        value = EF_U16(owner + 0x45u);
        EF_U16(owner + 0xc5u) = (uint16_t)value;
        EF_U16(child) = 3;
        EF_U16(child + 2u) = 1;
        EF_U16(child + 6u) = 18;
        break;
    case 10:
    case 11:
    case 12:
        offset = (kind - 10u) * 2u;
        value = EF_U16(parent + 0x79u + offset);
        EF_U16(child) = (uint16_t)value;
        value = EF_U16(parent + 0x73u) + EF_U16(parent + 0x77u) - 15u;
        EF_U16(child + 2u) = (uint16_t)value;
        value = EF_U16(parent + 0x85u + offset);
        EF_U16(child + 6u) = 15;
        EF_U16(child + 4u) = (uint16_t)value;
        break;
    }
}

/* 0xa66cc, 316 bytes. Recompute the left/right and top/bottom padding of a layout box. */
void compute_box_padding_a66cc(ef_addr32 box, uint8_t grow)
{
    uint16_t x;
    uint16_t y;
    uint16_t maxx;
    uint16_t maxy;
    uint8_t mode;

    if (box == 0 || EF_U32(box + 0x27u) == 0)
        return;
    guest_fn_a63c0_x(box);
    if ((EF_U8(box + 0x1du) & 4u) != 0 && (EF_U8(box + 0x1du) & 8u) == 0)
        EF_U16(box + 0x2fu) = (uint16_t)(EF_U16(box + 0x2fu) + 0x10);
    if (grow != 0 && (EF_U8(box + 0x8cu) & 0x1fu) == 0) {
        if (EF_U16(box + 0x2fu) > EF_U16(box + 4u))
            EF_U16(box + 4u) = EF_U16(box + 0x2fu);
        if (EF_U16(box + 0x31u) > EF_U16(box + 6u))
            EF_U16(box + 6u) = EF_U16(box + 0x31u);
    }
    x = EF_U16(box + 0x2fu);
    maxx = EF_U16(box + 4u);
    if (x > maxx) {
        if ((int32_t)x - 8 < (int32_t)maxx)
            EF_U16(box + 0x2bu) = (uint16_t)(maxx - x + 8);
        else
            EF_U16(box + 0x2bu) = 0;
    } else {
        mode = (uint8_t)(EF_U8(box + 0x1cu) & 3u);
        if (mode == 0)
            EF_U16(box + 0x2bu) = (uint16_t)((int32_t)(maxx - x) >> 1);
        else if (mode == 1)
            EF_U16(box + 0x2bu) = 0;
        else if (mode == 2)
            EF_U16(box + 0x2bu) = (uint16_t)(maxx - x);
    }
    y = EF_U16(box + 0x31u);
    maxy = EF_U16(box + 6u);
    if (y > maxy) {
        EF_U16(box + 0x2du) = 0;
        return;
    }
    mode = (uint8_t)((EF_U8(box + 0x1cu) >> 2) & 3u);
    if (mode == 0)
        EF_U16(box + 0x2du) = (uint16_t)(((int32_t)(maxy - y) >> 1) + ((EF_U8(box + 0x8cu) & 0x1fu) == 9 ? 1 : 0) + 1);
    else if (mode == 1)
        EF_U16(box + 0x2du) = 0;
    else if (mode == 2)
        EF_U16(box + 0x2du) = (uint16_t)(maxy - y);
}

/* 0xa69d0, 145 bytes. Clamp a layout box's origin and size inside the limits of its container. */
void clamp_box_to_container_a69d0(ef_addr32 container, ef_addr32 box)
{
    uint32_t limit_x;
    uint32_t limit_y;

    if ((EF_U8(box + 0x8cu) & 0x1fu) != 0)
        return;
    if (EF_S16(box) < 0)
        EF_U16(box) = 0;
    if (EF_S16(box + 2u) < 0)
        EF_U16(box + 2u) = 0;
    if (EF_U16(box + 4u) > EF_U16(container + 0x65u))
        EF_U16(box + 4u) = EF_U16(container + 0x65u);
    if (EF_U16(box + 6u) > EF_U16(container + 0x67u))
        EF_U16(box + 6u) = EF_U16(container + 0x67u);
    limit_x = EF_U16(container + 0x65u);
    if ((int32_t)EF_S16(box) + (int32_t)EF_U16(box + 4u) >= (int32_t)limit_x)
        EF_U16(box) = (uint16_t)(limit_x - EF_U16(box + 4u));
    limit_y = EF_U16(container + 0x67u);
    if ((EF_S32(box) >> 16) + (int32_t)EF_U16(box + 6u) >= (int32_t)limit_y)
        EF_U16(box + 2u) = (uint16_t)(limit_y - EF_U16(box + 6u));
}

/* 0xa7204, 90 bytes. Walk a chain of children and tidy each one that is not a basic kind. */
void tidy_chain_a7204(ef_addr32 object)
{
    ef_addr32 node = EF_U32(object + 0x91u);

    while (node != 0) {
        uint8_t kind = (uint8_t)(EF_U8(node + 0x8cu) & 0x1fu);
        int skip = kind == 9 || kind == 1 || kind == 2 || kind == 3;

        if (!skip && (kind == 0x0b || kind == 0x0e) &&
            EF_U16(EF_U32(node + 0x51u) + 0xdau) == 0)
            skip = 1;
        if (!skip)
            draw_widget_a6d00(node);
        if (EF_U32(node + 0x21u) == 0)
            EF_U16(EF_U32(node + 0x51u) + 0xdau) = 0;
        node = EF_U32(node + 0x21u);
    }
}

/* 0xa63c0, 60 bytes. Set the title's size: its text width plus 8, and the
 * height the font table gives for its font. */
void set_title_size(ef_addr32 widget)
{
    uint8_t nibble = (uint8_t)(EF_U8(widget + 0x8bu) >> 4);

    EF_U16(widget + 0x2fu) = (uint16_t)(text_width_e284c(EF_U32(widget + 0x27u), nibble) + 8u);
    EF_U16(widget + 0x31u) = (uint16_t)read_table_e192c((uint8_t)(EF_U8(widget + 0x8bu) >> 4));
}

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* 0xa5508, 132 bytes. Set a record's offsets from two scaled values and refresh it. */
void set_record_offsets_a5508(ef_addr32 record, int16_t a, int16_t b)
{
    int32_t half;
    double v;

    half = (EF_S32(record + 0x73u) >> 16) / 2;
    v = (double)a * EF_F64(record + 0x9fu) - (double)half;
    EF_U16(record + 0x69u) = (uint16_t)(int32_t)v;
    half = (EF_S32(record + 0x75u) >> 16) / 2;
    v = (double)b * EF_F64(record + 0x9fu) - (double)half;
    EF_U16(record + 0x6bu) = (uint16_t)(int32_t)v;
    guest_fn_a558c(record);
    redraw_item_a5ef8(EF_U8(record + 0x10u));
}

/* 0xa56b0, 69 bytes. Store a positive scale factor in a record and redraw it. */
void set_record_scale_a56b0(ef_addr32 record, double scale)
{
    if (scale > 0.1) {
        EF_F64(record + 0x9fu) = scale;
        guest_fn_a520c(record, EF_S32(record + 0x43u) >> 16, EF_S32(record + 0x45u) >> 16, 0);
    }
}

/* 0xa5000, 111 bytes. Clamp two word fields so that they fit inside the extents at +0x43 / +0x45. */
void clamp_extents_a5000(ef_addr32 object)
{
    int32_t room = (EF_S32(object + 0x43u) >> 16) - (int32_t)(EF_U16(object + 0x61u) + EF_U16(object + 0x63u));
    if ((int32_t)EF_U16(object + 0x65u) < room)
        EF_U16(object + 0x65u) = (uint16_t)(EF_U16(object + 0x45u) - (EF_U16(object + 0x61u) + EF_U16(object + 0x63u)));
    room = (EF_S32(object + 0x45u) >> 16) - (int32_t)(EF_U16(object + 0x5du) + EF_U16(object + 0x5fu));
    if ((int32_t)EF_U16(object + 0x67u) < room)
        EF_U16(object + 0x67u) = (uint16_t)(EF_U16(object + 0x47u) - (EF_U16(object + 0x5du) + EF_U16(object + 0x5fu)));
}

/* 0xa54f0, 22 bytes. Place a widget at its own position again (0xa5484). */
void refresh_widget_position(ef_addr32 widget)
{
    move_widget_a5484(widget, EF_S32(widget + 0x3fu) >> 16, EF_S32(widget + 0x41u) >> 16);
}

/* 0xa56f8, 17 bytes. Clear words +0x69 and +0x6b, tail-call 0xf13ac. */
void clear_widget_words_a56f8(ef_addr32 widget)
{
    EF_U16(widget + 0x69u) = 0;
    EF_U16(widget + 0x6bu) = 0;
    guest_fn_f13ac(widget);
}
