/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Polygon span drawers for effects: translucent remapping, smooth shade
 * ramps and the procedural ripple texture. They draw the current span
 * set up by the polygon edge steppers (left and right x as 16.16, the
 * row in g_polygon_left_y). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define SHADOW_REMAP       0x00164670u /* 256 bytes: colour seen in shadow */
#define TRANSLUCENT_REMAP  0x00164770u /* 256 bytes: colour seen through the surface */
#define SPAN_PIXEL_COUNT   0x00420a54u /* dword, pixels drawn or matched by the probe spans */
#define SPAN_PROBE_COLOUR  0x00159144u /* byte, probe colour index (offset by 0xe0) */
#define SPAN_LOGIC_COLOUR  0x00159138u /* byte, operand of the logical spans */
#define PROBE_COLOUR_BASE  0xe0
#define SPAN_SHADE_LEFT    0x00485ff8u /* dword, 16.16 shade at the left end */
#define SPAN_SHADE_RIGHT   0x00485fe0u /* dword, 16.16 shade at the right end */
#define RIPPLE_U_WAVE      0x00141e08u /* words, indexed by u >> 11 */
#define RIPPLE_V_WAVE      0x00142e08u /* words, indexed by v >> 11 */
#define RIPPLE_NOISE       0x00486014u /* words, indexed by (x ^ y) & 0xff and x */
#define RIPPLE_BASE_COLOUR 0x60

static int32_t span_left(void)
{
    return (int32_t)g_polygon_left_x >> 16;
}

static int32_t span_right(void)
{
    return (int32_t)g_polygon_right_x >> 16;
}

static ef_addr32 span_row(int32_t x)
{
    int32_t y = g_polygon_left_y >> 16;

    return g_raster_framebuffer + (uint32_t)g_raster_row_offsets[y] + (uint32_t)x;
}

/* The common span setup: the pixel count minus one, and 0 when the
 * span is empty. */
static int32_t span_extent(int32_t *x0)
{
    *x0 = span_left();
    return span_right() - *x0;
}

static uint8_t probe_colour(void)
{
    return (uint8_t)(EF_U8(SPAN_PROBE_COLOUR) + PROBE_COLOUR_BASE);
}

/* 0xfef9c, 87 bytes. Probe fill: fill the span with the probe colour and
 * add its pixel count to the counter at 0x420a54. */
void draw_probe_span_fef9c(void)
{
    int32_t x0;
    int32_t count = span_extent(&x0);
    ef_addr32 dst;
    uint8_t colour;

    if (count <= 0)
        return;
    dst = span_row(x0);
    colour = probe_colour();
    EF_U32(SPAN_PIXEL_COUNT) += (uint32_t)count + 1u;
    do {
        EF_U8(dst++) = colour;
    } while (--count >= 0);
}

/* 0xfeff4, 96 bytes. Probe test: count the span pixels that still show
 * the probe colour, i.e. those not covered since the probe fill. */
void count_probe_span_feff4(void)
{
    uint32_t matched = EF_U32(SPAN_PIXEL_COUNT);
    int32_t x0;
    int32_t count = span_extent(&x0);

    if (count > 0) {
        ef_addr32 src = span_row(x0);
        uint8_t colour = probe_colour();

        do {
            matched += EF_U8(src++) == colour;
        } while (--count >= 0);
    }
    EF_U32(SPAN_PIXEL_COUNT) = matched;
}

/* 0xff054, 88 bytes. Stippled span: every other pixel, offset by the row
 * parity, in the shade page colour of the logic colour. */
void draw_stipple_span_ff054(void)
{
    int32_t y = g_polygon_left_y >> 16;
    int32_t x0;
    int32_t count = span_extent(&x0);
    ef_addr32 dst;
    uint8_t colour;

    if (count <= 0)
        return;
    dst = span_row(x0);
    colour = EF_U8(g_texture_shade_page + EF_U8(SPAN_LOGIC_COLOUR));
    if (y & 1) {
        ++dst;
        --count;
    }
    for (; count >= 0; count -= 2, dst += 2)
        EF_U8(dst) = colour;
}

enum span_logic_op { SPAN_XOR, SPAN_AND, SPAN_OR };

static void draw_logic_span(enum span_logic_op op)
{
    int32_t x0;
    int32_t count = span_extent(&x0);
    ef_addr32 dst;
    uint8_t operand;

    if (count <= 0)
        return;
    dst = span_row(x0);
    operand = EF_U8(SPAN_LOGIC_COLOUR);
    do {
        uint8_t pixel = EF_U8(dst);

        switch (op) {
        case SPAN_XOR: pixel ^= operand; break;
        case SPAN_AND: pixel &= operand; break;
        case SPAN_OR:  pixel |= operand; break;
        }
        EF_U8(dst++) = pixel;
    } while (--count >= 0);
}

/* 0xff0ac, 71 bytes. XOR the span pixels with the logic colour. */
void draw_xor_span_ff0ac(void)
{
    draw_logic_span(SPAN_XOR);
}

/* 0xff0f4, 71 bytes. AND the span pixels with the logic colour. */
void draw_and_span_ff0f4(void)
{
    draw_logic_span(SPAN_AND);
}

/* 0xff13c, 71 bytes. OR the span pixels with the logic colour. */
void draw_or_span_ff13c(void)
{
    draw_logic_span(SPAN_OR);
}

static void remap_span(ef_addr32 table)
{
    int32_t x0;
    int32_t count = span_extent(&x0);
    ef_addr32 dst;

    if (count <= 0)
        return;
    dst = span_row(x0);
    do {
        EF_U8(dst) = EF_U8(table + EF_U8(dst));
        ++dst;
    } while (--count >= 0);
}

/* 0xff184, 71 bytes. Shadow span: remap the pixels already on screen
 * through the 256-byte table at 0x164670. */
void draw_shadow_span_ff184(void)
{
    remap_span(SHADOW_REMAP);
}

/* 0xff1cc, 71 bytes. Translucent span: remap the pixels already on
 * screen through the 256-byte table at 0x164770. */
void draw_translucent_span_ff1cc(void)
{
    remap_span(TRANSLUCENT_REMAP);
}

/* 0xff214, 120 bytes. Shade ramp span: interpolate the 16.16 shade from
 * the left to the right end and look each step up in the shade page. */
void draw_shade_ramp_span_ff214(void)
{
    ef_addr32 page = g_texture_shade_page;
    int32_t x0 = span_left();
    int32_t width = span_right() - x0;

    if (width > 0) {
        int32_t shade = EF_S32(SPAN_SHADE_LEFT);
        int32_t step = (EF_S32(SPAN_SHADE_RIGHT) - shade) / width;
        ef_addr32 dst = span_row(x0);
        ef_addr32 end = dst + (uint32_t)width;

        do {
            EF_U8(dst) = EF_U8(page + (uint32_t)(shade >> 16));
            shade += step;
            ++dst;
        } while (dst <= end);
    }
    g_texture_shade_page = page;
}

/* 0xff28c, 303 bytes. Ripple span: the colour is 0x60 plus a sum of two
 * wave tables (indexed by the texture u and v, wrapped to 24 bits) and a
 * noise table seeded by the pixel position. */
void draw_ripple_span_ff28c(void)
{
    int32_t y = g_polygon_left_y >> 16;
    int32_t x = span_left();
    int32_t x1 = span_right();
    int32_t u = (int32_t)g_texture_left_u;
    int32_t v = (int32_t)g_texture_left_v;
    int32_t du = 0, dv = 0;
    uint32_t noise = (uint32_t)((x ^ y) & 0xff);
    ef_addr32 dst;

    if (x1 != x) {
        du = ((int32_t)g_texture_right_u - u) / (x1 - x);
        dv = ((int32_t)g_texture_right_v - v) / (x1 - x);
    }
    dst = span_row(x);
    for (; x <= x1; ++x) {
        int32_t wave_u = EF_S16(RIPPLE_U_WAVE + 2u * (uint32_t)(u >> 11));
        int32_t wave_v = EF_S16(RIPPLE_V_WAVE + 2u * (uint32_t)(v >> 11));
        int32_t sum = (wave_u >> 4) + (wave_u >> 5) + (wave_v >> 5) +
                      (EF_U16(RIPPLE_NOISE + 2u * noise) >> 10);

        EF_U8(dst) = (uint8_t)((sum >> 8) + RIPPLE_BASE_COLOUR);
        ++dst;
        ++noise;
        u = (u + du) & 0xffffff;
        v = (v + dv) & 0xffffff;
    }
}
