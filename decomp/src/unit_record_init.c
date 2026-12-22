/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Filling in a unit record from its class and start position. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define CLASS_RECORD(k) (0x0012bc64u + (uint32_t)(k) * 0x91u) /* 0x91-byte class records */
#define BUILDING_UNITS 0x0020f194u /* word, set while units are only being placed */

/* 0x87a20, 821 bytes. Fill in the unit record UNIT at position X, Y, Z
 * (24.8 fixed point) with the angle words A0, A1, the speed S, the class
 * KIND, the route ROUTE and the owning object OWNER; A2 is only compared
 * with the current view angles. The class record supplies the page word
 * (+0x28, missing ones are fatal unless units are being placed), the
 * model (+0x0, or 0x12d804 in the replay mode 0x12d7a8) and +0x3f.
 * Without a route the unit flies a straight one at 0x1fccb0 ending
 * S * 1000 * view distance ahead. When not merely placing units, the page
 * text is shown, the object under the selection becomes the focus unit
 * and owners of linked classes are re-linked; the unit then takes its
 * page template (0x80d40) and the selected player unit raises the menu
 * item 0x80314 once. */
void init_unit_record_87a20(ef_addr32 unit, uint32_t x, uint32_t y, uint32_t z,
                            uint32_t a0, uint32_t a1, uint32_t a2, uint32_t s,
                            uint32_t kind, ef_addr32 route, ef_addr32 owner)
{
    uint8_t cls;
    uint16_t page;
    int16_t k = (int16_t)kind;
    uint8_t flags;
    uint8_t link;

    EF_U8(unit + 0x18u) = (uint8_t)kind;
    EF_U32(unit + 0x4bu) = owner;
    cls = EF_U8(unit + 0x18u);
    EF_U8(unit + 0x19u) = 0;
    EF_U8(unit + 0x42u) = 0;
    EF_U8(unit + 0x58u) = 0;
    page = EF_U16(CLASS_RECORD(cls) + 0x28u);
    EF_U16(unit + 0x2eu) = page;
    if (EF_U16(BUILDING_UNITS) == 0u && page == 0u)
        guest_callptr3_x(g_gui_error_hook, 0x0018a428u, cls,
                         (uint32_t)(int32_t)(int16_t)EF_U16(CLASS_RECORD(cls) + 0x28u));
    EF_U16(unit + 0x2au) = 0;
    EF_U32(unit) = x;
    EF_U32(unit + 4u) = y;
    EF_U32(unit + 8u) = z;
    EF_U32(unit + 0x1au) = EF_U32(unit);
    EF_U32(unit + 0x1eu) = EF_U32(unit + 4u);
    EF_U32(unit + 0x22u) = EF_U32(unit + 8u);
    EF_U16(unit + 0xcu) = (uint16_t)a0;
    EF_U16(unit + 0xeu) = (uint16_t)a1;
    EF_U32(unit + 0x26u) = s;
    EF_U16(unit + 0x2cu) = 0x19;
    EF_U16(unit + 0x10u) = 0;
    EF_U32(unit + 0x63u) = 0x7fffffffu;
    EF_U32(unit + 0x5fu) = 0;
    EF_U32(unit + 0x5bu) = 0;
    EF_U16(unit + 0x16u) = 0;
    EF_U32(unit + 0x43u) = EF_U32(CLASS_RECORD(EF_U8(unit + 0x18u)) + 0x3fu);
    EF_U32(unit + 0x12u) = EF_U32(CLASS_RECORD(EF_U8(unit + 0x18u)));
    EF_U8(0x0020f230u) = 0;
    if (EF_U16(0x0012d7a8u) != 0u) {
        EF_U32(unit + 0x12u) = 0x0012d804u;
        EF_U8(0x0020f230u) = 1;
    }
    flags = EF_U8(unit + 0x67u);
    EF_U8(unit + 0x59u) = 0;
    flags &= 0xfcu;
    EF_U8(unit + 0x67u) = flags;
    if (g_world_grid_mode != 0u && k == 1) {
        EF_U8(unit + 0x67u) = flags | 1u;
        if ((uint16_t)g_world_grid_marker != EF_U16(owner + 0x18u) &&
            (g_device_event_mode == 0u || (int16_t)EF_U16(owner + 0x18u) != 0xff))
            EF_U8(unit + 0x67u) |= 2u;
    }
    refresh_record_selection(unit);
    EF_U32(unit + 0x30u) = route;
    EF_U8(unit + 0x5au) = 0;
    if (EF_U32(unit + 0x30u) == 0u) {
        EF_U8(unit + 0x5au) = 1;
        EF_U32(0x001fccb8u) = z;
        EF_U32(0x001fccb0u) = x;
        EF_U32(0x001fccb4u) = y;
        advance_position_cef3c(0x001fccb0u, unit + 0xcu,
                               (uint32_t)g_simulation_tick_step * (EF_U32(unit + 0x26u) * 1000u));
        EF_U32(0x001fccb4u) = 0;
        EF_U32(unit + 0x30u) = 0x001fccb0u;
    }
    if (EF_U16(BUILDING_UNITS) == 0u && g_tactical_action_enabled != 0u) {
        run_page_text_9e508((int16_t)EF_U16(unit + 0x2eu), 0u);
        select_page_9e3f8((uint32_t)(int32_t)(int16_t)EF_U16(unit + 0x2eu));
    }
    if ((uint16_t)a0 == (uint16_t)g_palette_index_x && (uint16_t)a1 == (uint16_t)g_tactical_view_yaw &&
        (uint16_t)a2 == (uint16_t)g_palette_index_y)
        EF_U8(unit + 0x4fu) = EF_U8(g_preview_fallback_owner + 0x1d7u);
    if (EF_U16(BUILDING_UNITS) == 0u) {
        if (lookup_filtered_indexed_object((int16_t)((int32_t)g_grid_secondary_selector >> 16)) == EF_U32(unit + 0x4bu) &&
            k != 0x20 && k != 0x1f && k != 1 && EF_U16(0x0012d7a8u) == 0u)
            EF_U32(0x0020f15cu) = unit;
        link = EF_U8(CLASS_RECORD(k) + 0x30u);
        if (link != 4u && link != 0u && k != 1)
            update_object_remove_link(route, unit);
    }
    update_ui_record_from_template((int16_t)EF_U16(unit + 0x2eu), unit + 0x68u);
    if (EF_U16(BUILDING_UNITS) == 0u &&
        lookup_filtered_indexed_object((int16_t)((int32_t)g_grid_secondary_selector >> 16)) == EF_U32(unit + 0x4bu) &&
        (uint16_t)kind == 1u) {
        if (EF_U8(0x001f9096u) == 0u)
            show_menu_item_80314();
        EF_U8(0x001f9096u) = 1;
    }
}
