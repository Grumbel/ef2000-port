/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Tables of points on circles, and the percentage ring. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Fill 20 (cos, sin) pairs of an ellipse with radii r1, r2 over the step multiplier. */
static void fill_circle(int32_t step, int32_t r1, int32_t r2, uint32_t first_base, uint32_t second_base)
{
    int16_t i;

    for (i = 0; i < 0x14; i++) {
        int32_t quotient = (int32_t)i * step / 0x14;
        uint32_t index = ((uint32_t)quotient & 0xffffu) >> 3;
        int32_t cosine = (int16_t)EF_U16(0x00141e08u + index * 2u);
        int32_t sine = (int16_t)EF_U16(0x00142e08u + index * 2u);
        uint32_t slot = (uint32_t)((int32_t)i * 4);

        EF_U16(first_base + slot) = (uint16_t)((r1 * cosine) >> 15);
        EF_U16(second_base + slot) = (uint16_t)((r2 * cosine) >> 15);
        EF_U16(first_base + 2u + slot) = (uint16_t)((-(r1 * sine)) >> 15);
        EF_U16(second_base + 2u + slot) = (uint16_t)((-(r2 * sine)) >> 15);
    }
}

/* 0x1fd88, 195 bytes. Build the 0x19b030/0x19b080 circle tables (full turn is 0xc000 steps). */
void build_circle_1fd88(void)
{
    g_engine_dial_built = 1;
    fill_circle(0xc000, (int16_t)EF_U16(0x001237fau), (int16_t)EF_U16(0x001237fcu), 0x0019b030u, 0x0019b080u);
}

/* 0x1fe4c, 192 bytes. Build the 0x19afe0/0x19af90 circle tables from the two radius bytes. */
void build_circle_1fe4c(void)
{
    EF_U8(0x001237feu) = 1;
    fill_circle(0xffff, EF_U8(0x001237ffu), EF_U8(0x00123800u), 0x0019afe0u, 0x0019af90u);
}

/* 0x39960, 170 bytes. Build the 0x1a17c0/0x1a1810 ellipse tables (radii 10 and 8). */
void build_circle_39960(void)
{
    int16_t i;

    g_ring_tables_ready = 1;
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

#define RING_OUTER        0x001a17c0u /* 20 (x, y) word offsets, radius 10 */
#define RING_INNER        0x001a1810u /* 20 (x, y) word offsets, radius 8 */
#define RING_SEGMENTS     20

/* Screen coordinate of ring point index on one axis (0 x, 1 y), scaled and moved to origin. */
static int32_t ring_coordinate(ef_addr32 table, int32_t index, uint32_t axis, int32_t origin)
{
    int32_t offset = (int16_t)EF_U16(table + (uint32_t)(index * 4) + axis * 2u);

    return (int32_t)((uint32_t)offset << (g_tactical_display_mode & 31u)) + origin;
}

static void ring_line(ef_addr32 table_a, int32_t a, ef_addr32 table_b, int32_t b, int32_t x, int32_t y)
{
    uint32_t color = g_hud_colour;

    guest_fn_c8ccc_x((uint32_t)ring_coordinate(table_b, b, 1, y), (uint32_t)ring_coordinate(table_b, b, 0, x),
                     (uint32_t)ring_coordinate(table_a, a, 1, y), (uint32_t)ring_coordinate(table_a, a, 0, x), color);
}

/* 0x39a0c, 677 bytes. Draw a percentage ring around the (x, y) word pair at point: a center
 * dot, a spoke at segment 0, the inner arc up to percent of 20 segments, dots on every other
 * unlit segment, the closing segment at 100%, and a spoke at the last lit segment. */
void draw_percent_ring_39a0c(ef_addr32 point, int16_t percent)
{
    int16_t x, y, i, lit, last = 0;

    if (g_ring_tables_ready == 0)
        build_circle_39960();
    y = (int16_t)EF_U16(point + 2u);
    x = (int16_t)EF_U16(point);
    lit = (int16_t)((int32_t)percent * RING_SEGMENTS / 100);
    plot_byte_clipped(g_hud_colour, x, y);
    for (i = 0; i < RING_SEGMENTS; i++) {
        if (i == 0) {
            ring_line(RING_OUTER, 0, RING_INNER, 0, x, y);
        } else if (i <= lit) {
            ring_line(RING_INNER, i - 1, RING_INNER, i, x, y);
            last = i;
        } else if ((i & 1) == 0) {
            plot_byte_clipped(g_hud_colour, ring_coordinate(RING_INNER, i - 1, 0, x),
                              ring_coordinate(RING_INNER, i - 1, 1, y));
        }
    }
    if (RING_SEGMENTS <= lit)
        ring_line(RING_INNER, RING_SEGMENTS - 1, RING_INNER, 0, x, y);
    if (last != 0)
        ring_line(RING_OUTER, last, RING_INNER, last, x, y);
}

/* 0x3a2d0, 117 bytes. Build a 36-entry table of scaled sine/cosine pairs (radius 60). */
void build_ring_table_3a2d0(void)
{
    int16_t i;

    g_contact_range_ring_ready = 1;
    for (i = 0; i < 0x24; i++) {
        uint32_t angle = (uint32_t)(((int32_t)i * 0xffff) / 0x24) & 0xffffu;
        uint32_t index = angle >> 3;
        int32_t sine = (int16_t)EF_U16(0x00141e08u + index * 2u);
        int32_t cosine = (int16_t)EF_U16(0x00142e08u + index * 2u);

        EF_U16(0x001a1870u + (uint32_t)i * 4u) = (uint16_t)((sine * 0x3c) >> 15);
        EF_U16(0x001a1872u + (uint32_t)i * 4u) = (uint16_t)((-(cosine * 0x3c)) >> 15);
    }
}

/* 0x5b9a8, 103 bytes. Build a 10-entry table of scaled sine/cosine pairs (radius 12). */
void build_ring_table_5b9a8(void)
{
    int16_t i;

    for (i = 0; i < 10; i++) {
        uint32_t angle = (uint32_t)(((int32_t)i * 0xffff) / 10) & 0xffffu;
        uint32_t index = angle >> 3;
        int32_t sine = (int16_t)EF_U16(0x00141e08u + index * 2u);
        int32_t cosine = (int16_t)EF_U16(0x00142e08u + index * 2u);

        g_tactical_altitude_ring[i].x = (int16_t)((sine * 0xc) >> 15);
        g_tactical_altitude_ring[i].y = (int16_t)((cosine * 0xc) >> 15);
    }
    g_tactical_altitude_ring_ready = 1;
}

/* 0x64498, 140 bytes. Build a 36-entry table of scaled sine/cosine pairs (radius 50, truncating). */
void build_ring_table_64498(void)
{
    int16_t i;

    g_radar_ring_ready = 1;
    for (i = 0; i < 0x24; i++) {
        uint32_t angle = (uint32_t)(((int32_t)i * 0xffff) / 0x24) & 0xffffu;
        uint32_t index = angle >> 3;
        int32_t sine = (int16_t)EF_U16(0x00141e08u + index * 2u);
        int32_t cosine = (int16_t)EF_U16(0x00142e08u + index * 2u);

        EF_U16(0x001a7850u + (uint32_t)i * 4u) = (uint16_t)((sine * 0x32) / 0x8000);
        EF_U16(0x001a7852u + (uint32_t)i * 4u) = (uint16_t)((-(cosine * 0x32)) / 0x8000);
    }
    g_radar_altitude_filter = 0;
}

/* 0x5f944, 88 bytes. Fill a 90-entry scaled sine table. */
void fill_sine_table_5f944(void)
{
    int16_t i;

    for (i = 0; i < 0x5a; i++) {
        double angle = (double)i * 3.1415927 * 0.005555555555555555;
        EF_U16(0x001a7c5cu + (uint32_t)(int32_t)i * 2u) = (uint16_t)(int32_t)(tan_b45fa(angle) * 564.0);
    }
}
