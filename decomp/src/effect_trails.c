/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <string.h>

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Effect trails: the 256 effect records at 0x1f90a0 (56 bytes each, sixteen
 * bands of sixteen) are chained into ring buffers.  The shape-stream part
 * handler 0x8078c latches the current view vertex into the records of its
 * page and draws a speckled ribbon between neighbouring records through the
 * pixel callback stored at 0x420950. */

#define TRAIL_RECORDS 0x001f90a0u
#define TRAIL_RECORD_SIZE 0x38u
#define TRAIL_BANDS 0x001fc8a0u
#define TRAIL_SPECKLE_TABLE 0x001a3150u
#define VIEW_VERTEX 0x00158f34u
#define SCREEN_ROWS 0x00163200u

#ifdef __WATCOMC__
/* The guest needs the signed divide's zero and quotient overflow traps. */
static int32_t divide_signed_product(int32_t a, int32_t b, int32_t divisor);
#pragma aux divide_signed_product = "imul edx" "idiv ebx" \
    parm [eax] [edx] [ebx] value [eax] modify exact [eax edx]
#else
static int32_t divide_signed_product(int32_t a, int32_t b, int32_t divisor)
{
    return (int32_t)(((int64_t)a * (int64_t)b) / (int64_t)divisor);
}
#endif

static int32_t shl16(int32_t value)
{
    return (int32_t)((uint32_t)value << 16);
}

static int32_t speckle(uint16_t index)
{
    return EF_S32(TRAIL_SPECKLE_TABLE + (uint32_t)((int32_t)(int16_t)index * 4));
}

/* Speckle offset scaled by the 16.16 radius, in 16.16 screen units. */
static int32_t speckle_offset(uint16_t index, int32_t radius)
{
    return (int32_t)((uint32_t)speckle(index) * (uint32_t)radius) / 256;
}

/* 0xfedfc, 52 bytes. Plot COLOUR at (X, Y) as a 2x2 block of the doubled
 * low-resolution screen: one colour word in this row and the next. */
void plot_double_pixel_fedfc(uint32_t colour, int32_t y, int32_t x)
{
    ef_addr32 pixel = (ef_addr32)x + EF_U32(SCREEN_ROWS + (uint32_t)y * 4u) + g_raster_framebuffer;
    uint16_t pair = (uint16_t)((colour & 0xffu) * 0x101u);

    EF_U16(pixel) = pair;
    EF_U16(pixel + g_raster_pitch) = pair;
}

/* 0xfee30, 41 bytes. Plot COLOUR at (X, Y) as a single screen byte. */
void plot_pixel_fee30(uint32_t colour, int32_t y, int32_t x)
{
    EF_U8((ef_addr32)x + EF_U32(SCREEN_ROWS + (uint32_t)y * 4u) + g_raster_framebuffer) = (uint8_t)colour;
}

/* 0xc461c, 54 bytes. Copy the vertex patched into the shape-stream
 * transform (immediates at 0xc8c3f, 0xc8c4b and 0xc8c56) to 0x158f34.  The
 * three stack arguments are dropped unread. */
void latch_view_vertex_c461c(uint32_t z, uint32_t y, uint32_t x)
{
    (void)z; (void)y; (void)x;
    EF_U32(VIEW_VERTEX) = g_renderer_translate_x_operand;
    EF_U32(VIEW_VERTEX + 4u) = g_renderer_translate_y_operand;
    EF_U32(VIEW_VERTEX + 8u) = g_renderer_detail_operand;
}

/* 0xcea70, 206 bytes. Clip the segment between the integer points A and B
 * against every enabled view plane, moving the outside end onto the plane.
 * AL is 0 when the segment lies wholly outside one plane; the upper bits of
 * EAX keep the last value the loop left there. */
uint32_t clip_point_pair_cea70(ef_addr32 a, ef_addr32 b)
{
    uint32_t result = 0u;
    uint32_t i;

    g_clip_vertex_cursor = ef_guest_address(g_clip_vertices);
    for (i = 0u; i < 0x28u; i += 8u) {
        ef_addr32 plane;
        uint32_t out_a;
        uint32_t out_b;
        ef_addr32 point;

        result = i;
        if (EF_U32(i + 0x0015b798u) == 0u)
            continue;
        plane = EF_U32(i + 0x0015b79cu);
        out_a = guest_callptr4_ret_x(EF_U32(plane + 0x14u), plane, EF_U32(a), EF_U32(a + 4u), EF_U32(a + 8u)) & 0xffu;
        out_b = guest_callptr4_ret_x(EF_U32(plane + 0x14u), plane, EF_U32(b), EF_U32(b + 4u), EF_U32(b + 8u)) & 0xffu;
        if (out_a != 0u && out_b != 0u)
            return 0u;
        result = out_a ^ out_b;
        if (result == 0u)
            continue;
        point = intersect_clip_edge_ce5f8(plane, a, b);
        if (out_a != 0u) {
            EF_U32(a) = EF_U32(point);
            EF_U32(a + 4u) = EF_U32(point + 4u);
            EF_U32(a + 8u) = EF_U32(point + 8u);
        } else {
            EF_U32(b) = EF_U32(point);
            EF_U32(b + 4u) = EF_U32(point + 4u);
            EF_U32(b + 8u) = EF_U32(point + 8u);
        }
        result = EF_U32(point + 8u);
    }
    return (result & ~0xffu) | 1u;
}

/* 0x80410, 344 bytes. Clip the view positions (+0x18) of records A and B,
 * project both ends to screen coordinates (+0x30, +0x34) and return 1 when
 * the segment is not wholly off one side of the screen. */
uint32_t project_trail_pair_80410(ef_addr32 a, ef_addr32 b)
{
    int32_t half_width = (int32_t)g_video_width / 2;
    int32_t half_height = (int32_t)g_video_height / 2;
    /* Whole clip vertices: the clipper also reads their flag word. */
    int32_t pa[12] = { 0 };
    int32_t pb[12] = { 0 };

    pa[0] = EF_S32(a + 0x18u);
    pb[0] = EF_S32(b + 0x18u);
    pa[1] = EF_S32(a + 0x1cu);
    pb[1] = EF_S32(b + 0x1cu);
    pa[2] = EF_S32(a + 0x20u);
    pb[2] = EF_S32(b + 0x20u);
    if ((uint8_t)clip_point_pair_cea70(ef_guest_address(pa), ef_guest_address(pb)) == 0u)
        return 0u;
    EF_S32(a + 0x30u) = divide_signed_product(pa[0], g_view_scale_x, pa[2]);
    EF_S32(a + 0x34u) = divide_signed_product(pa[1], g_view_scale_y, pa[2]);
    EF_S32(b + 0x30u) = divide_signed_product(pb[0], g_view_scale_x, pb[2]);
    EF_S32(b + 0x34u) = divide_signed_product(pb[1], g_view_scale_y, pb[2]);
    if (half_width < EF_S32(a + 0x30u) && half_width < EF_S32(b + 0x30u))
        return 0u;
    if (-half_width > EF_S32(a + 0x30u) && -half_width > EF_S32(b + 0x30u))
        return 0u;
    if (half_height < EF_S32(a + 0x34u) && half_height < EF_S32(b + 0x34u))
        return 0u;
    if (-half_height > EF_S32(a + 0x34u) && -half_height > EF_S32(b + 0x34u))
        return 0u;
    EF_S32(a + 0x30u) += (int32_t)g_view_origin_x;
    EF_S32(a + 0x34u) += (int32_t)g_view_origin_y;
    EF_S32(b + 0x30u) += (int32_t)g_view_origin_x;
    EF_S32(b + 0x34u) += (int32_t)g_view_origin_y;
    return 1u;
}

/* 0x80568, 545 bytes. Draw the ribbon from record A to record B: step along
 * the projected line in increments of A's width (+4), interpolating the
 * width, position and shade (SHADE minus the depth byte +8), and scatter
 * twice the width of speckles per step, offset by the speckle table. */
void draw_trail_segment_80568(ef_addr32 a, ef_addr32 b, int16_t shade)
{
    uint16_t index;
    int32_t length;
    int32_t steps;
    int32_t x, y, tone, radius;
    int32_t step_x, step_y, step_tone, step_radius;
    int16_t step;

    length = (int32_t)length_2d_decb0(EF_S32(a + 0x30u) - EF_S32(b + 0x30u),
                                      EF_S32(a + 0x34u) - EF_S32(b + 0x34u));
    if (length <= 0)
        return;
    tone = shl16((int32_t)shade - EF_S32(a + 8u));
    x = shl16(EF_S32(a + 0x30u));
    y = shl16(EF_S32(a + 0x34u));
    steps = length / EF_S32(a + 4u) + 1;
    step_x = (int32_t)((uint32_t)shl16(EF_S32(b + 0x30u)) - (uint32_t)x) / steps;
    step_y = (int32_t)((uint32_t)shl16(EF_S32(b + 0x34u)) - (uint32_t)y) / steps;
    step_tone = (int32_t)((uint32_t)shl16((int32_t)shade - EF_S32(b + 8u)) - (uint32_t)tone) / steps;
    radius = shl16(EF_S32(a + 4u));
    step_radius = (int32_t)((uint32_t)shl16(EF_S32(b + 4u)) - (uint32_t)radius) / steps;
    index = g_trail_speckle_index;
    for (step = 0;; step++) {
        int16_t count;
        int16_t colour;
        int16_t i;

        g_trail_speckle_index = index;
        if ((int32_t)step >= steps)
            break;
        count = (int16_t)(radius >> 15);
        colour = (int16_t)(tone >> 16);
        for (i = 0; i < count; i++) {
            int16_t px;
            int16_t py;

            px = (int16_t)((int32_t)((uint32_t)speckle_offset(index, radius) + (uint32_t)x) >> 16);
            index++;
            py = (int16_t)((int32_t)((uint32_t)speckle_offset(index, radius) + (uint32_t)y) >> 16);
            index++;
            if ((int32_t)px < (int32_t)g_video_width && px > -1 &&
                (int32_t)py < (int32_t)g_video_height && py > -1) {
                uint32_t pixel_colour = (uint32_t)(speckle(index) & 3) + (uint32_t)(int32_t)colour;

                index++;
                g_trail_speckle_index = index;
                guest_callptr3s_x(g_video_callback, pixel_colour, (uint32_t)(int32_t)py, (uint32_t)(int32_t)px);
                index = g_trail_speckle_index;
            }
            index &= 0xffu;
        }
        radius += step_radius;
        x += step_x;
        y += step_y;
        tone += step_tone;
    }
}

/* 0x8078c, 557 bytes. Shape-stream part handler for PAGE (EAX): for each
 * effect record of the page, store the current view vertex and a width
 * shrinking with depth, then draw the ribbons to the previous and next
 * records of its band, skipping the band's oldest record.  Stop at the first
 * segment that leaves the screen. */
void draw_effect_trails_8078c(ef_addr32 page)
{
    int16_t i;

    for (i = 0; (int32_t)i < 0x100; i++) {
        ef_addr32 record = TRAIL_RECORDS + (uint32_t)((int32_t)i * (int32_t)TRAIL_RECORD_SIZE);
        ef_addr32 band;
        int16_t group;
        int16_t oldest;
        int16_t previous;
        int16_t next;
        int32_t width;
        float value;
        int32_t x, y, z;

        if (EF_U16(record + 2u) != (uint16_t)page)
            continue;
        group = (int16_t)(i / 16);
        memcpy(&value, ef_guest_memory_ptr(record + 0x24u), sizeof value);
        x = (int32_t)truncate_9d72c(value);
        memcpy(&value, ef_guest_memory_ptr(record + 0x28u), sizeof value);
        y = (int32_t)truncate_9d72c(value);
        memcpy(&value, ef_guest_memory_ptr(record + 0x2cu), sizeof value);
        z = (int32_t)truncate_9d72c(value);
        latch_view_vertex_c461c((uint32_t)z << 8, (uint32_t)y << 8, (uint32_t)x << 8);
        EF_U32(record + 0x18u) = EF_U32(VIEW_VERTEX);
        EF_U32(record + 0x1cu) = EF_U32(VIEW_VERTEX + 4u);
        EF_U32(record + 0x20u) = EF_U32(VIEW_VERTEX + 8u);
        EF_U8(record + 1u) = 1u;
        width = (0x4000 - (EF_S32(VIEW_VERTEX + 8u) >> 8)) >> 10;
        if (width < 1)
            width = 1;
        width = (int32_t)((uint32_t)EF_S32(record + 8u) * (uint32_t)width) / 16;
        if (width < 1)
            width = 1;
        EF_S32(record + 4u) = width;

        band = TRAIL_BANDS + (uint32_t)((int32_t)group * 12);
        oldest = (int16_t)(EF_U16(band + 6u) - 1u);
        if (oldest < 0)
            oldest = 15;
        oldest = (int16_t)(oldest + EF_U16(band + 4u));
        previous = (int16_t)((int32_t)i % 16 - 1);
        if (previous < 0)
            previous = 15;
        previous = (int16_t)(previous + group * 16);
        next = (int16_t)(group * 16 + ((int32_t)i + 1) % 16);

        if (EF_U8(TRAIL_RECORDS + 1u + (uint32_t)((int32_t)previous * (int32_t)TRAIL_RECORD_SIZE)) != 0u &&
            previous != oldest) {
            ef_addr32 other = TRAIL_RECORDS + (uint32_t)((int32_t)previous * (int32_t)TRAIL_RECORD_SIZE);

            if ((uint16_t)project_trail_pair_80410(record, other) == 0u)
                return;
            draw_trail_segment_80568(record, other, 0xdc);
        }
        if (EF_U8(TRAIL_RECORDS + 1u + (uint32_t)((int32_t)next * (int32_t)TRAIL_RECORD_SIZE)) != 0u &&
            i != oldest) {
            ef_addr32 other = TRAIL_RECORDS + (uint32_t)((int32_t)next * (int32_t)TRAIL_RECORD_SIZE);

            if ((uint16_t)project_trail_pair_80410(other, record) == 0u)
                return;
            draw_trail_segment_80568(other, record, 0xdc);
        }
    }
}

static void write_word(uint32_t address, uint16_t value)
{
    uint8_t *p = (uint8_t *)ef_guest_memory_ptr(address);
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
}

/* 0x809bc, 0x59 bytes. C remainder is truncated toward zero, matching IDIV
 * for negative AX. Clears the sixteen records of the band. The fixed addresses
 * may be indexed below their nominal start when the remainder is negative. */
int32_t clear_panel_strip(int16_t slot)
{
    int32_t band = (int32_t)slot % 16;
    int32_t i;
    for (i = 0; i < 16; ++i) {
        int32_t index = band * 16 + i;
        uint32_t address = (uint32_t)(0x001f90a0 + index * 0x38);
        *(uint8_t *)ef_guest_memory_ptr(address) = 0;
    }
    write_word((uint32_t)(0x001fc8a6 + band * 12), 0);
    write_word((uint32_t)(0x001fc8a2 + band * 12), 0xffffu);
    return band * 3;
}
