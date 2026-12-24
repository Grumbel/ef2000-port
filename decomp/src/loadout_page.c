/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The weapons page: names, types and widgets of the stores. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x689f0, 56 bytes. Copy the 20 three-byte entries of table 0x1f6eac to 0x1f6ef4. */
void copy_table_689f0(void)
{
    int32_t i;

    for (i = 0; i < 20; i++) {
        EF_U16(0x001f6ef5u + (uint32_t)(i * 3)) = EF_U16(0x001f6eadu + (uint32_t)(i * 3));
        EF_U8(0x001f6ef4u + (uint32_t)(i * 3)) = EF_U8(0x001f6eacu + (uint32_t)(i * 3));
    }
}

/* 0x68a2c, 52 bytes. */
void request_68a2c(void)
{
    EF_U8(0x001f6f0fu) = 0x22;
    EF_U16(0x001f6f10u) = 1;
    guest_fn_e7c50(EF_S16(0x001282dcu), EF_S16(0x0012cfccu), 9);
}

/* 0x68e84, 120 bytes. Assign an object bit test to each of 20 page words; returns the number set. */
uint32_t assign_page_words_68e84(uint32_t object)
{
    uint32_t count = 0;
    int16_t i;

    if ((uint16_t)object == 0)
        return object;
    for (i = 0; i < 0x14; i++) {
        int16_t page = (int16_t)((uint32_t)g_object_pair_root_packed >> 16);
        uint16_t word = get_page_word_e7c90(page, i);

        if ((int16_t)word != -1 && word != EF_U16(0x001f6f42u))
            continue;
        if ((test_indexed_object_bit((int16_t)object, (uint16_t)i) & 0xffu) != 0) {
            count++;
            set_page_word_e7c50(page, (uint16_t)(EF_U32(0x001f6f36u) >> 16), i);
        } else {
            set_page_word_e7c50(page, 0xffffu, i);
        }
    }
    return count;
}

/* 0x68efc, 66 bytes. Resolve the name of every populated weapon entry (from index 2) into its halfword id. */
void resolve_weapon_names_68efc(void)
{
    char name[0x14];
    int16_t i = 2;

    for (;;) {
        ef_addr32 e = (uint32_t)(int32_t)i * 0x91u;

        if (EF_U32(e + 0x0012bc68u) == 0)
            return;
        guest_string_copy((uint32_t)(uintptr_t)name, EF_U32(e + 0x0012bc74u));
        i++;
        EF_U16(e + 0x0012bc8au) = (uint16_t)load_shape_de864((uint32_t)(uintptr_t)name);
    }
}

/* 0x6900c, 115 bytes. Reset the loadout page: no component hit, the start
 * position and zoom, the first weapon and 20 empty stations. */
void reset_loadout_page(void)
{
    int16_t i;

    EF_U8(0x0012b024u) = 0;
    g_hit_component_index = 0xffffffffu;
    EF_U16(0x001f6f3cu) = 0x14f0;
    EF_U16(0x001f6f3eu) = 0x8ed0;
    g_current_weapon = 0;
    EF_U16(0x001f6f4cu) = 0;
    EF_U16(0x001f6f48u) = 0x320;
    for (i = 0; i < 0x14; i++)
        EF_U8(0x001f6ef4u + (uint32_t)((int32_t)i * 3)) = 0;
}

/* 0x699f4, 73 bytes. Index of the 0x91-byte record whose name equals text, or 0. */
uint32_t find_named_record_699f4(ef_addr32 text)
{
    uint32_t index = 2;
    uint32_t offset = 0x122;

    if (EF_U32(0x0012bd8au) == 0)
        return 0;
    for (;;) {
        if ((uint32_t)ascii_stricmp_9d524(EF_U32(0x0012bc68u + offset), text) == 0)
            return index;
        offset += 0x91u;
        index++;
        if (EF_U32(0x0012bcf9u + offset - 0x91u) == 0)
            return 0;
    }
}

/* 0x69a40, 301 bytes. Test whether any of the low 13 flag bits of a weapon table entry is set. */
uint8_t weapon_flags_any_69a40(int16_t index)
{
    return (EF_U16((uint32_t)(int32_t)index * 0x91u + 0x0012bc95u) & 0x1fffu) != 0;
}

/* 0x69b70, 106 bytes. Walk the widget chain starting at the named widget at 0x186320 under the object at 0x186314; for each entry whose weapon flags test true, show it and set its name from the 0x91-byte table at 0x12bc68+0x122. */
void refresh_weapon_widgets_69b70(void)
{
    int16_t index = 2;
    uint32_t offset = 0x122u;
    ef_addr32 icon = find_gui_icon(find_gui_window(0x00186314u), 0x00186320u);

    if (icon == 0)
        return;
    while (EF_U32(offset + 0x0012bc68u) != 0) {
        if (weapon_flags_any_69a40(index) != 0) {
            guest_fn_a7588_v(icon, EF_U32(offset + 0x0012bc68u));
            set_icon_name(icon, EF_U32(offset + 0x0012bc68u));
            icon = EF_ICON(icon)->next;
        }
        offset += 0x91u;
        index++;
        if (icon == 0)
            break;
    }
}

/* 0x85c90, 104 bytes. Address of row `index` (6 bytes) in the selected unit's page table, or the default table. */
uint32_t page_row_85c90(int16_t index)
{
    ef_addr32 unit = lookup_filtered_indexed_object(g_watched_unit);
    uint32_t base = 0;
    uint32_t page;

    if (unit == 0)
        return 0x0012d794u;
    page = guest_fn_a1a40_key(0x0018a3b0u);
    if (page == 0)
        return 0x0012d794u;
    if (EF_U16(unit + 0x20u) != 0 && EF_U16(unit + 0x20u) != 0xffffu)
        base = find_page_pair_a1a90((int16_t)EF_U16(unit + 0x20u), (int32_t)page);
    return (uint32_t)((int32_t)index * 6) + base;
}

/* 0xa4eec, 274 bytes. Work out the smallest size of a window from its scroll
 * bar and title flags (+0x3a, +0x3b), 15 for each bar, and raise the minimum
 * sizes at +0x4b and +0x49 to it. */
void update_window_minimum_size(ef_addr32 window)
{
    uint8_t f = EF_WINDOW(window)->parts;
    uint8_t g = EF_WINDOW(window)->state;
    uint32_t a = ((f & 0x20u) || (f & 0x40u) || (f & 0x80u) || (f & 4u)) ? 1u : 0u;
    uint32_t b = ((f & 8u) || (g & 1u)) ? 1u : 0u;
    uint32_t c = (f & 4u) ? 1u : 0u;
    uint32_t t = a + b + c;
    uint16_t cur = (uint16_t)(EF_WINDOW(window)->margin_bottom + EF_WINDOW(window)->margin_top + t * 15u);
    uint16_t peak;

    if (f & 1u) {
        peak = (uint16_t)(EF_WINDOW(window)->margin_left + 0x61u);
    } else {
        uint32_t count = ((f & 0x20u) ? 1u : 0u) + ((f & 0x40u) ? 1u : 0u) + ((f & 0x80u) ? 1u : 0u) + ((f & 4u) ? 1u : 0u);
        uint32_t d = ((f & 8u) ? 2u : 0u) + (((g & 1u) || (f & 4u)) ? 1u : 0u);
        uint32_t m = (count & 0xffffu) >= (d & 0xffffu) ? (count & 0xffffu) : (d & 0xffffu);

        peak = (uint16_t)(m * 15u + EF_WINDOW(window)->margin_left + EF_WINDOW(window)->margin_right);
    }
    if (cur > EF_WINDOW(window)->minimum_height)
        EF_WINDOW(window)->minimum_height = cur;
    if (peak > EF_WINDOW(window)->minimum_width)
        EF_WINDOW(window)->minimum_width = peak;
}
