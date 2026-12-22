/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Marker, lookup and table helpers, 0x2f740..0x48ae8. */

/* 0x2f740, 160 bytes. Draw every marker of the 16-byte table that is in range. */
void draw_markers_2f740(void)
{
    int16_t i;

    if (EF_U16(0x0019bf74u) == 0)
        return;
    for (i = 0; i < (int16_t)EF_U16(0x0019bf74u); i++) {
        ef_addr32 record = 0x0019bc10u + (uint32_t)((int32_t)i * 16);
        int32_t dx = (int32_t)((uint32_t)g_player_y - EF_U32(record + 8u)) >> 16;
        int32_t dy = (int32_t)((uint32_t)g_player_x - EF_U32(record)) >> 16;

        if ((int32_t)length_2d_decb0(dy, dx) >= 0xc350)
            continue;
        set_record_words((int16_t)EF_U16(record + 0xeu), 0, (int16_t)EF_U16(record + 0xcu), 0);
        guest_fn_9e0c4((int16_t)EF_U16(record + 0xeu), EF_U32(record), EF_U32(record + 4u), EF_U32(record + 8u));
    }
}

/* 0x37b44, 129 bytes. Index of the last 0x45-byte record whose position cell is (x, y), or 0xff. */
uint32_t find_record_at_cell_37b44(int16_t x, int16_t y)
{
    ef_addr32 table = g_external_grid_base;
    uint32_t found = 0xff;
    int16_t i;

    for (i = 0; i < (int16_t)(uint16_t)g_map_row_count; i++) {
        ef_addr32 record = table + (uint32_t)((int32_t)i * 0x45);

        if ((int32_t)EF_U32(record + 7u) / 2048 == (int32_t)x && (int32_t)EF_U32(record + 0xbu) / 2048 == (int32_t)y)
            found = (uint32_t)(int32_t)i;
    }
    return found;
}

/* 0x38750, 144 bytes. Store a scaled set of 18 percentages, or mark the slot unused. */
void set_scaled_table_38750(uint16_t a, uint16_t b, uint16_t scale, uint8_t d, uint8_t stack_e, uint8_t stack_f, uint8_t stack_g)
{
    int16_t i;

    if (get_text_slot_cd7f0((int32_t)(int8_t)stack_f) == 0) {
        EF_U8(0x00125acfu) = 0xff;
        return;
    }
    EF_U16(0x00125ac6u) = a;
    EF_U16(0x00125ac8u) = b;
    EF_U8(0x00125acdu) = d;
    EF_U8(0x00125acfu) = stack_f;
    EF_U16(0x00125acau) = scale;
    EF_U8(0x00125accu) = stack_e;
    EF_U8(0x00125aceu) = stack_g;
    for (i = 0; i < 0x12; i++) {
        int32_t base = (int16_t)EF_U16(0x00125aa2u + (uint32_t)((int32_t)i * 2));

        EF_U16(0x001a1510u + (uint32_t)((int32_t)i * 2)) = (uint16_t)(base * (int32_t)(int16_t)scale / 100);
    }
}

/* 0x39960, 170 bytes. Build the 0x1a17c0/0x1a1810 ellipse tables (radii 10 and 8). */
void build_circle_39960(void)
{
    int16_t i;

    EF_U8(0x00126350u) = 1;
    for (i = 0; i < 0x14; i++) {
        int32_t quotient = (int32_t)i * 0xffff / 0x14;
        uint32_t index = ((uint32_t)quotient & 0xffffu) >> 3;
        int32_t cosine = (int16_t)EF_U16(0x00141e08u + index * 2u);
        int32_t sine = (int16_t)EF_U16(0x00142e08u + index * 2u);
        uint32_t slot = (uint32_t)((int32_t)i * 4);

        EF_U16(0x001a17c0u + slot) = (uint16_t)((cosine * 10) >> 15);
        EF_U16(0x001a1810u + slot) = (uint16_t)((cosine * 8) >> 15);
        EF_U16(0x001a1812u + slot) = (uint16_t)((-(sine * 8)) >> 15);
        EF_U16(0x001a17c2u + slot) = (uint16_t)((-(sine * 10)) >> 15);
    }
}

#define RING_TABLES_READY 0x00126350u /* byte, set by 0x39960 */
#define RING_COLOR        0x00128148u /* byte */
#define RING_SHIFT        0x0012b369u /* byte, left shift applied to ring offsets */
#define RING_OUTER        0x001a17c0u /* 20 (x, y) word offsets, radius 10 */
#define RING_INNER        0x001a1810u /* 20 (x, y) word offsets, radius 8 */
#define RING_SEGMENTS     20

/* Screen coordinate of ring point index on one axis (0 x, 1 y), scaled and moved to origin. */
static int32_t ring_coordinate(ef_addr32 table, int32_t index, uint32_t axis, int32_t origin)
{
    int32_t offset = (int16_t)EF_U16(table + (uint32_t)(index * 4) + axis * 2u);

    return (int32_t)((uint32_t)offset << (EF_U8(RING_SHIFT) & 31u)) + origin;
}

static void ring_line(ef_addr32 table_a, int32_t a, ef_addr32 table_b, int32_t b, int32_t x, int32_t y)
{
    uint32_t color = EF_U8(RING_COLOR);

    guest_fn_c8ccc_x((uint32_t)ring_coordinate(table_b, b, 1, y), (uint32_t)ring_coordinate(table_b, b, 0, x),
                     (uint32_t)ring_coordinate(table_a, a, 1, y), (uint32_t)ring_coordinate(table_a, a, 0, x), color);
}

/* 0x39a0c, 677 bytes. Draw a percentage ring around the (x, y) word pair at point: a center
 * dot, a spoke at segment 0, the inner arc up to percent of 20 segments, dots on every other
 * unlit segment, the closing segment at 100%, and a spoke at the last lit segment. */
void draw_percent_ring_39a0c(ef_addr32 point, int16_t percent)
{
    int16_t x, y, i, lit, last = 0;

    if (EF_U8(RING_TABLES_READY) == 0)
        build_circle_39960();
    y = (int16_t)EF_U16(point + 2u);
    x = (int16_t)EF_U16(point);
    lit = (int16_t)((int32_t)percent * RING_SEGMENTS / 100);
    plot_byte_clipped(EF_U8(RING_COLOR), x, y);
    for (i = 0; i < RING_SEGMENTS; i++) {
        if (i == 0) {
            ring_line(RING_OUTER, 0, RING_INNER, 0, x, y);
        } else if (i <= lit) {
            ring_line(RING_INNER, i - 1, RING_INNER, i, x, y);
            last = i;
        } else if ((i & 1) == 0) {
            plot_byte_clipped(EF_U8(RING_COLOR), ring_coordinate(RING_INNER, i - 1, 0, x),
                              ring_coordinate(RING_INNER, i - 1, 1, y));
        }
    }
    if (RING_SEGMENTS <= lit)
        ring_line(RING_INNER, RING_SEGMENTS - 1, RING_INNER, 0, x, y);
    if (last != 0)
        ring_line(RING_OUTER, last, RING_INNER, last, x, y);
}

/* 0x40428, 145 bytes. Clear the 320x200 view and refresh the unit selected by the current key. */
void refresh_selected_unit_40428(void)
{
    ef_addr32 unit;

    latch_values_ce328(0, 0x13f, 0, 0xc7);
    store_four_dwords_17cf9c(0, 0x13f, 0, 0xc7);
    unit = lookup_filtered_indexed_object((int32_t)g_grid_secondary_selector >> 16);
    if (g_scene_control_code == 0x3e)
        unit = lookup_filtered_indexed_object((int16_t)(uint16_t)g_view_target_unit);
    if (g_scene_control_code == 0x2d)
        unit = lookup_filtered_indexed_object((int16_t)(uint16_t)g_scene_alternate_target);
    if (g_scene_control_code == 0x2b && unit != 0)
        unit = lookup_filtered_indexed_object((int16_t)EF_U16(unit + 0x43u));
    if (unit != 0)
        draw_flight_diagnostics_401ac((int16_t)EF_U16(unit + 0x28u), 0, 0);
}

/* 0x48ae8, 140 bytes. Classify an entry: 0/1 for ordinary, 2 for kind 2, logs unknown kinds. */
uint32_t classify_entry_48ae8(int16_t unit_id, int16_t entry)
{
    uint8_t kind = EF_U8(0x00126a62u + (uint32_t)((int32_t)entry * 7));
    ef_addr32 unit;
    ef_addr32 record;

    if (kind == 2)
        return 2;
    if (kind != 0) {
        guest_fn_cd12e(0x00184730u, kind, (uint32_t)(int32_t)entry);
        return 0;
    }
    unit = lookup_filtered_indexed_object((int32_t)unit_id);
    if (unit == 0)
        return 0;
    record = g_world_grid_base + (uint32_t)((int32_t)(int16_t)EF_U16(unit + 0x28u) * 0xca);
    if (EF_U16(record + 0x50u) == (uint32_t)(int32_t)unit_id)
        return 0;
    return 1;
}
