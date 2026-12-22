/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* FS is the guest texture segment, not a flat host pointer. This one-load
 * adapter preserves that original addressing operation. A native port must
 * supply its guest-segment provider instead of using host TLS or DS here. */
#ifdef __WATCOMC__
static uint8_t texture_byte_fs(uint32_t offset);
#pragma aux texture_byte_fs = "mov al,fs:[eax]" parm [eax] value [al] modify [eax]
#else
extern uint8_t texture_byte_fs(uint32_t offset);
#endif

/* Keep IDIV's signed EDX:EAX dividend, quotient overflow and divide-by-zero
 * behavior. A C 64-bit division followed by narrowing would lose the latter. */
#ifdef __WATCOMC__
static uint32_t texture_idiv(uint32_t low, uint32_t high, uint32_t divisor);
#pragma aux texture_idiv = "idiv ebx" parm [eax] [edx] [ebx] value [eax] modify [eax edx]
#else
extern uint32_t texture_idiv(uint32_t low, uint32_t high, uint32_t divisor);
#endif

static uint32_t texture_divide(uint32_t value, uint32_t divisor)
{
    return texture_idiv(value, 0u - (value >> 31), divisor);
}

static uint32_t texture_product_divide(uint32_t a, uint32_t b, uint32_t divisor)
{
    int64_t product = (int64_t)(int32_t)a * (int32_t)b;

    return texture_idiv((uint32_t)product, (uint32_t)((uint64_t)product >> 32), divisor);
}

static uint32_t texture_step(uint32_t difference, int32_t reciprocal)
{
    int64_t product = (int64_t)(int32_t)difference * reciprocal;

    /* IMUL EDX:EAX followed by SHLD EDX,EAX,8: retain bits 24..55. */
    return (uint32_t)((uint64_t)product >> 24);
}

static uint8_t texture_pixel(uint32_t shade_page, uint32_t index)
{
    uint8_t texel = texture_byte_fs(index);

    /* MOV AL replaces the low byte; it does not add it to the page address. */
    return EF_U8((shade_page & 0xffffff00u) | texel);
}

/* 0xd3cb0. Original entry owns 248 bytes; its computed RET continues into
 * the eight unrolled pixel bodies at d3d70..d3def and joins d3df0..d3dff.
 * The width-one endpoint path is d3e00..d3e41. Only EBP is preserved. */
void draw_textured_span_d3cb0(void)
{
    int32_t left = g_texture_left_x;
    int32_t width = (int32_t)g_texture_right_x - left;
    ef_addr32 destination;
    uint32_t shade_page;
    uint32_t start_u;
    uint32_t start_v;
    uint32_t index;
    uint32_t step_u;
    uint32_t step_v;
    uint32_t fraction_v;
    uint32_t packed_step;
    uint32_t fraction_step_u;
    uint32_t fraction_step_v;
    uint32_t count;
    int32_t reciprocal;

    if (width <= 0)
        return;
    destination = g_raster_framebuffer +
        EF_U32(0x00163200u + (uint32_t)(int32_t)g_texture_span_y * 4u) +
        (uint32_t)left;
    shade_page = g_texture_shade_page;
    start_u = g_texture_left_u;
    start_v = g_texture_left_v;
    index = ((start_u >> 16) & 255u) | ((start_v >> 8) & 0xff00u);
    if (width == 1) {
        EF_U8(destination) = texture_pixel(shade_page, index);
        index = ((g_texture_right_u >> 16) & 255u) |
            ((g_texture_right_v >> 8) & 0xff00u);
        EF_U8(destination + 1u) = texture_pixel(shade_page, index);
        return;
    }

    reciprocal = EF_S32(0x00159b7cu + (uint32_t)width * 4u);
    g_texture_span_blocks = (uint32_t)width >> 3;
    step_u = texture_step(g_texture_right_u - start_u, reciprocal);
    step_v = texture_step(g_texture_right_v - start_v, reciprocal);
    fraction_step_u = step_u << 16;
    fraction_step_v = step_v << 16;
    fraction_v = (start_v << 16) | (start_v >> 16);
    packed_step = (start_u << 16) | (step_u >> 16);
    packed_step = (packed_step & 0xffff00ffu) | ((step_v >> 8) & 0xff00u);

    /* The computed RET enters the last remainder+1 bodies first, then the
     * full eight-body loop. Preserve its counter writes and inclusive end. */
    count = ((uint32_t)width & 7u) + 1u;
    do {
        do {
            uint8_t pixel = texture_pixel(shade_page, index);
            uint64_t sum = (uint64_t)fraction_v + fraction_step_v;
            uint32_t high;
            uint32_t low;

            fraction_v = (uint32_t)sum;
            high = ((index >> 8) + ((packed_step >> 8) & 255u) +
                    (uint32_t)(sum >> 32)) & 255u;
            sum = (uint64_t)packed_step + fraction_step_u;
            packed_step = (uint32_t)sum;
            low = (index + (packed_step & 255u) + (uint32_t)(sum >> 32)) & 255u;
            index = (high << 8) | low;
            EF_U8(destination++) = pixel;
        } while (--count != 0u);
        g_texture_span_blocks = (uint32_t)g_texture_span_blocks - 1u;
        count = 8u;
    } while ((int32_t)(uint32_t)g_texture_span_blocks >= 0);
}

/* 0xd3e50, 1015 bytes. Perspective-correct transparent span. No GPRs are
 * preserved. The sixteen-pixel block runs before testing the remaining count;
 * its caller supplies a sufficiently wide span. Keep this original order. */
void draw_perspective_transparent_span_d3e50(void)
{
    int32_t left = g_texture_left_x;
    ef_addr32 destination = EF_U32(0x00163200u +
        (uint32_t)(int32_t)g_texture_span_y * 4u) +
        g_raster_framebuffer + (uint32_t)left - 1u;
    int32_t width = (int32_t)g_texture_right_x - left;
    uint32_t count;
    uint32_t difference;
    uint32_t u;
    uint32_t v;
    uint32_t shade_page;
    uint32_t pixel;

    if (width <= 0)
        return;
    count = (uint32_t)width + 1u;
    g_texture_current_inverse_depth = texture_idiv(0x7fffffffu, 0u, (uint32_t)g_texture_left_depth);
    g_texture_right_inverse_depth = texture_idiv(0x7fffffffu, 0u, (uint32_t)g_texture_right_depth);
    difference = (uint32_t)g_texture_right_inverse_depth - (uint32_t)g_texture_current_inverse_depth;
    /* CDQ precedes SHL EAX,4: the high word is the unshifted sign. */
    g_texture_inverse_depth_step = texture_idiv(difference << 4, 0u - (difference >> 31), count);
    g_texture_span_pixel_count = count;
    u = g_texture_left_u;
    v = g_texture_left_v;
    do {
        uint32_t depth_delta;
        uint32_t depth_span;
        uint32_t target_u;
        uint32_t target_v;

        g_texture_block_start_v = v;
        g_texture_block_start_u = u;
        g_texture_current_inverse_depth = (uint32_t)g_texture_current_inverse_depth + (uint32_t)g_texture_inverse_depth_step;
        depth_delta = texture_idiv(0x7fffffffu, 0u, (uint32_t)g_texture_current_inverse_depth) - (uint32_t)g_texture_left_depth;
        depth_span = (uint32_t)g_texture_right_depth - (uint32_t)g_texture_left_depth;
        target_u = g_texture_left_u + texture_product_divide(
            g_texture_right_u - g_texture_left_u, depth_delta, depth_span);
        target_v = g_texture_left_v + texture_product_divide(
            g_texture_right_v - g_texture_left_v, depth_delta, depth_span);
        g_texture_block_step_v = (uint32_t)((int32_t)(target_v - v) >> 4);
        g_texture_block_step_u = (uint32_t)((int32_t)(target_u - u) >> 4);
        shade_page = g_texture_shade_page & 0xffffff00u;
        for (pixel = 0u; pixel != 16u; ++pixel) {
            uint8_t texel;

            ++destination;
            texel = texture_byte_fs(((u >> 16) & 255u) | ((v >> 8) & 0xff00u));
            if (texel != 0u)
                EF_U8(destination) = EF_U8(shade_page | texel);
            u += g_texture_block_step_u;
            v += g_texture_block_step_v;
        }
        count -= 16u;
    } while ((count & 0xfff0u) != 0u);
    /* AND CX,15 retains the high half of ECX. */
    count &= 0xffff000fu;
    if ((uint16_t)count == 0u)
        return;
    g_texture_block_start_u = u;
    g_texture_block_step_u = texture_divide(g_texture_right_u - u, count);
    g_texture_block_step_v = texture_divide(g_texture_right_v - v, count);
    shade_page = g_texture_shade_page & 0xffffff00u;
    do {
        uint8_t texel;

        ++destination;
        texel = texture_byte_fs(((u >> 16) & 255u) | ((v >> 8) & 0xff00u));
        if (texel != 0u)
            EF_U8(destination) = EF_U8(shade_page | texel);
        u += g_texture_block_step_u;
        v += g_texture_block_step_v;
        count = (count & 0xffff0000u) | (uint16_t)(count - 1u);
    } while ((uint16_t)count != 0u);
}

/* 0xd3900, 839 bytes. Opaque perspective span. Unlike d3e50, cache both
 * increments per full block, cache V across the tail, and never skip texel 0.
 * The same CDQ/SHL and low-word remaining-count behavior is retained. */
void draw_perspective_span_d3900(void)
{
    int32_t left = g_texture_left_x;
    ef_addr32 destination = EF_U32(0x00163200u +
        (uint32_t)(int32_t)g_texture_span_y * 4u) +
        g_raster_framebuffer + (uint32_t)left - 1u;
    int32_t width = (int32_t)g_texture_right_x - left;
    uint32_t count;
    uint32_t difference;
    uint32_t u;
    uint32_t v;
    uint32_t shade_page;
    uint32_t pixel;
    uint32_t step_u;
    uint32_t step_v;

    if (width <= 0)
        return;
    count = (uint32_t)width + 1u;
    g_texture_current_inverse_depth = texture_idiv(0x7fffffffu, 0u, (uint32_t)g_texture_left_depth);
    g_texture_right_inverse_depth = texture_idiv(0x7fffffffu, 0u, (uint32_t)g_texture_right_depth);
    difference = (uint32_t)g_texture_right_inverse_depth - (uint32_t)g_texture_current_inverse_depth;
    /* CDQ precedes SHL EAX,4: the high word is the unshifted sign. */
    g_texture_inverse_depth_step = texture_idiv(difference << 4, 0u - (difference >> 31), count);
    g_texture_span_pixel_count = count;
    u = g_texture_left_u;
    v = g_texture_left_v;
    do {
        uint32_t depth_delta;
        uint32_t depth_span;
        uint32_t target_u;
        uint32_t target_v;

        g_texture_block_start_v = v;
        g_texture_block_start_u = u;
        g_texture_current_inverse_depth = (uint32_t)g_texture_current_inverse_depth + (uint32_t)g_texture_inverse_depth_step;
        depth_delta = texture_idiv(0x7fffffffu, 0u, (uint32_t)g_texture_current_inverse_depth) - (uint32_t)g_texture_left_depth;
        depth_span = (uint32_t)g_texture_right_depth - (uint32_t)g_texture_left_depth;
        target_u = g_texture_left_u + texture_product_divide(
            g_texture_right_u - g_texture_left_u, depth_delta, depth_span);
        target_v = g_texture_left_v + texture_product_divide(
            g_texture_right_v - g_texture_left_v, depth_delta, depth_span);
        g_texture_block_step_v = (uint32_t)((int32_t)(target_v - v) >> 4);
        g_texture_block_step_u = (uint32_t)((int32_t)(target_u - u) >> 4);
        shade_page = g_texture_shade_page & 0xffffff00u;
        /* Original ECX/EBP cache these increments for the full block. */
        step_u = g_texture_block_step_u;
        step_v = g_texture_block_step_v;
        for (pixel = 0u; pixel != 16u; ++pixel) {
            uint8_t texel;
            uint8_t color;

            ++destination;
            texel = texture_byte_fs(((u >> 16) & 255u) | ((v >> 8) & 0xff00u));
            u += step_u;
            color = EF_U8(shade_page | texel);
            v += step_v;
            EF_U8(destination) = color;
        }
        count -= 16u;
    } while ((count & 0xfff0u) != 0u);
    /* AND CX,15 retains the high half of ECX. */
    count &= 0xffff000fu;
    if ((uint16_t)count == 0u)
        return;
    g_texture_block_start_u = u;
    g_texture_block_step_u = texture_divide(g_texture_right_u - u, count);
    g_texture_block_step_v = texture_divide(g_texture_right_v - v, count);
    shade_page = g_texture_shade_page & 0xffffff00u;
    /* EBP is loaded once; ECX's U increment is reloaded on every tail pixel. */
    step_v = g_texture_block_step_v;
    do {
        uint8_t texel;
        uint8_t color;

        step_u = g_texture_block_step_u;
        ++destination;
        texel = texture_byte_fs(((u >> 16) & 255u) | ((v >> 8) & 0xff00u));
        u += step_u;
        color = EF_U8(shade_page | texel);
        v += step_v;
        EF_U8(destination) = color;
        count = (count & 0xffff0000u) | (uint16_t)(count - 1u);
    } while ((uint16_t)count != 0u);
}

/* The shared d42b1 affine body, including the nonzero-texel tail d4350.
 * Preserve packed ADD/ADC byte carries and the first OR AL,FS:[BX]. */
static void draw_transparent_affine_span(uint32_t mask_coordinates)
{
    int32_t left = g_texture_left_x;
    int32_t width = (int32_t)g_texture_right_x - left;
    ef_addr32 destination;
    uint32_t step_u;
    uint32_t step_v;
    uint32_t packed_u;
    uint32_t packed_v;
    uint32_t shade_page;
    uint32_t accumulator;
    uint32_t count;

    if (width <= 0)
        return;
    destination = g_raster_framebuffer +
        EF_U32(0x00163200u + (uint32_t)(int32_t)g_texture_span_y * 4u) + (uint32_t)left;
    step_u = texture_divide(g_texture_right_u - g_texture_left_u, (uint32_t)width);
    step_v = texture_divide(g_texture_right_v - g_texture_left_v, (uint32_t)width);
    packed_u = (g_texture_left_u << 16) | (g_texture_left_u >> 16);
    packed_u = (packed_u & 0xffff00ffu) | ((g_texture_left_v >> 8) & 0xff00u);
    packed_v = (g_texture_left_v << 16) | ((step_u >> 16) & 255u) | ((step_v >> 8) & 0xff00u);
    step_u <<= 16;
    step_v <<= 16;
    shade_page = g_texture_shade_page;
    accumulator = shade_page & 255u;
    shade_page &= 0xffffff00u;
    count = (uint32_t)width + 1u;
    do {
        uint64_t sum;

        /* d4370 masks the full packed U word, including fractional bits. */
        if (mask_coordinates != 0u)
            packed_u &= g_texture_coordinate_mask;
        accumulator |= texture_byte_fs(packed_u & 0xffffu);
        if (accumulator != 0u) {
            EF_U8(destination) = EF_U8(shade_page | accumulator);
            accumulator = 0u;
        }
        ++destination;
        sum = (uint64_t)packed_u + step_u;
        packed_u = (uint32_t)sum;
        packed_u = (packed_u & 0xffffff00u) |
            ((packed_u + (packed_v & 255u) + (uint32_t)(sum >> 32)) & 255u);
        sum = (uint64_t)packed_v + step_v;
        packed_v = (uint32_t)sum;
        packed_u = (packed_u & 0xffff00ffu) |
            ((((packed_u >> 8) + ((packed_v >> 8) & 255u) + (uint32_t)(sum >> 32)) & 255u) << 8);
    } while (--count != 0u);
}

/* 0xd4250, 250 owned bytes. Wide/deep spans call d3e50; other paths jump
 * into d42b1 using this entry's saved EBP, not an early return. */
void draw_transparent_span_d4250(void)
{
    int32_t a;
    int32_t b;
    uint32_t difference;
    uint32_t magnitude;

    if ((int16_t)((uint16_t)g_texture_right_x - (uint16_t)g_texture_left_x) < 16)
        goto affine;
    a = g_texture_left_depth_fixed >> 8;
    b = g_texture_right_depth_fixed >> 8;
    g_texture_left_depth = a;
    g_texture_right_depth = b;
    if (a >= 0x20000 || b >= 0x20000)
        goto affine;
    difference = (uint32_t)a - (uint32_t)b;
    magnitude = (difference ^ (0u - (difference >> 31))) + (difference >> 31);
    if ((int32_t)magnitude > 0x800) {
        draw_perspective_transparent_span_d3e50();
        return;
    }
affine:
    draw_transparent_affine_span(0u);
}

/* 0xd4370, 173 owned bytes, including the nonzero tail d4410..d4423.
 * Masked transparent affine variant. Preserve EBP and dynamic mask reads. */
void draw_masked_transparent_span_d4370(void)
{
    draw_transparent_affine_span(1u);
}


static uint16_t texture_atlas_index(uint32_t u, uint32_t v)
{
    return (uint16_t)(((u >> 16) & 255u) | ((v >> 8) & 0xff00u));
}

static void blend_atlas_pixel(ef_addr32 destination, uint32_t color)
{
    uint32_t index = ((color >> 16) & 0xff00u) | EF_U8(destination);

    EF_U8(destination) = EF_U8(g_texture_atlas_page + index);
}

/* 0xd53ff, 1676 bytes. Rasterize each run within a single atlas cell
 * using the bilinear polynomial's first and second finite differences.
 * The computed jumps in the original unroll the cell search and draw
 * loops. Widths zero and one copy raw endpoint texels. */
void draw_atlas_texture_span_d53ff(void)
{
    int32_t left = g_texture_left_x;
    int32_t y = g_texture_span_y;
    int32_t width = (int32_t)g_texture_right_x - left;
    ef_addr32 destination;

    g_atlas_span_parity = (((uint32_t)left ^ (uint32_t)y) & 1u) << 23;
    if (width < 0)
        return;

    destination = g_raster_framebuffer + (uint32_t)g_raster_row_offsets[y] +
        (uint32_t)left;
    if (width <= 1) {
        EF_U8(destination) = texture_byte_fs(
            texture_atlas_index(g_texture_left_u, g_texture_left_v));
        if (width == 1)
            EF_U8(destination + 1u) = texture_byte_fs(
                texture_atlas_index(g_texture_right_u, g_texture_right_v));
        return;
    }

    g_texture_block_step_u = texture_divide(g_texture_right_u - g_texture_left_u,
        (uint32_t)width + 1u);
    g_texture_block_step_v = texture_divide(g_texture_right_v - g_texture_left_v,
        (uint32_t)width + 1u);
    g_atlas_span_destination = destination - 1u;
    g_atlas_span_count = (uint16_t)(width + 1);
    g_atlas_span_u = g_texture_left_u;
    g_atlas_span_v = g_texture_left_v;
    g_atlas_span_remaining = g_atlas_span_count;

    do {
        uint16_t index = texture_atlas_index(g_atlas_span_u, g_atlas_span_v);
        uint32_t origin = texture_byte_fs(index);
        uint32_t below = texture_byte_fs((uint16_t)(index + 0x100u));
        uint32_t du = (uint32_t)texture_byte_fs((uint16_t)(index + 1u)) - origin;
        uint32_t duv = (uint32_t)texture_byte_fs((uint16_t)(index + 0x101u)) - du - below;
        uint32_t dv = below - origin;
        uint32_t u = (uint16_t)g_atlas_span_u;
        uint32_t v = (uint16_t)g_atlas_span_v;
        uint32_t color = (origin << 24) + ((du * u + dv * v +
            duv * ((u * v) >> 16)) << 8);
        uint32_t remaining;
        uint32_t run;
        uint32_t step_u = g_texture_block_step_u;
        uint32_t step_v = g_texture_block_step_v;

        g_atlas_span_du = du;
        g_atlas_span_dv = dv;
        g_atlas_span_duv = duv;
        g_atlas_span_color = color;
        destination = g_atlas_span_destination + 1u;
        blend_atlas_pixel(destination, color);
        g_atlas_span_destination = destination;

        remaining = g_atlas_span_remaining - 1u;
        if (remaining == 0u)
            return;
        g_atlas_span_remaining = remaining;

        /* Search in fractional coordinates so either sign of integer
         * overflow marks the first pixel of the next cell. */
        run = 0u;
        while (run < remaining) {
            u += step_u;
            v += step_v;
            if (((u | v) & 0xffff0000u) != 0u)
                break;
            ++run;
        }
        g_atlas_span_next_u = (g_atlas_span_u & 0xffff0000u) + u;
        g_atlas_span_next_v = (g_atlas_span_v & 0xffff0000u) + v;
        if (run == remaining) {
            g_atlas_span_next_u += step_u;
            g_atlas_span_next_v += step_v;
        }
        g_atlas_span_remaining = remaining - run;

        if (run != 0u) {
            uint64_t step_product = (uint64_t)((int64_t)(int32_t)step_u * (int32_t)step_v);
            /* The original keeps the low dword after halving the product,
             * then sign-extends that dword for the mixed derivative. */
            int32_t half_product = (int32_t)(step_product >> 1);
            uint64_t curvature = (uint64_t)((int64_t)half_product * (int32_t)duv) << 1;
            uint64_t slope_u = (uint64_t)((int64_t)(int32_t)(duv *
                (uint16_t)g_atlas_span_v + (du << 16)) * (int32_t)step_u);
            uint64_t slope_v = (uint64_t)((int64_t)(int32_t)(duv *
                (uint16_t)g_atlas_span_u + (dv << 16)) * (int32_t)step_v);
            uint32_t first_delta = (uint32_t)((slope_u + slope_v + curvature) >> 8);
            uint32_t second_delta = (uint32_t)(curvature >> 7);

            do {
                color += first_delta;
                first_delta += second_delta;
                blend_atlas_pixel(++destination, color);
            } while (--run != 0u);
            g_atlas_span_destination = destination;
        }

        g_atlas_span_u = g_atlas_span_next_u;
        g_atlas_span_v = g_atlas_span_next_v;
    } while ((int32_t)g_atlas_span_remaining > 0);
}

static uint8_t texture_blended_pixel(ef_addr32 destination, uint32_t index)
{
    uint32_t texel = texture_byte_fs(index);
    uint32_t background = EF_U8(destination);
    ef_addr32 table = g_texture_blend_table;

    return EF_U8(table + (texel << 8) + background);
}

/* 0xd5a90, 271 owned bytes. The computed RET enters 26-byte pixel bodies
 * d5b60..d5c2f and joins the shared tail through d5c83. Preserve EBP. */
void draw_blended_texture_span_d5a90(void)
{
    int32_t left;
    int32_t width;
    ef_addr32 destination;
    uint32_t start_u;
    uint32_t start_v;
    uint32_t index;
    uint32_t step_u;
    uint32_t step_v;
    uint32_t fraction_v;
    uint32_t packed_step;
    uint32_t fraction_step_u;
    uint32_t fraction_step_v;
    uint32_t count;
    int32_t reciprocal;

    g_texture_blend_table = 0x00433f34u + g_texture_atlas_page_index * 0x4004u;
    left = g_texture_left_x;
    width = (int32_t)g_texture_right_x - left;
    if (width <= 0)
        return;
    destination = g_raster_framebuffer +
        EF_U32(0x00163200u + (uint32_t)(int32_t)g_texture_span_y * 4u) +
        (uint32_t)left;
    start_u = g_texture_left_u;
    start_v = g_texture_left_v;
    index = ((start_u >> 16) & 255u) | ((start_v >> 8) & 0xff00u);
    if (width == 1) {
        uint8_t color = texture_blended_pixel(destination, index);

        EF_U8(destination) = color;
        /* ORIGINAL BUG: d5c6c loads endpoint coordinates but d5c80 writes
         * the same AL without another texture/framebuffer/table lookup. */
        EF_U8(destination + 1u) = color;
        return;
    }

    reciprocal = EF_S32(0x00159b7cu + (uint32_t)width * 4u);
    g_texture_span_blocks = (uint32_t)width >> 3;
    step_u = texture_step(g_texture_right_u - start_u, reciprocal);
    step_v = texture_step(g_texture_right_v - start_v, reciprocal);
    fraction_step_u = step_u << 16;
    fraction_step_v = step_v << 16;
    fraction_v = (start_v << 16) | (start_v >> 16);
    packed_step = (start_u << 16) | (step_u >> 16);
    packed_step = (packed_step & 0xffff00ffu) | ((step_v >> 8) & 0xff00u);

    /* The computed RET enters the last remainder+1 bodies first, then the
     * full eight-body loop. Preserve its counter writes and inclusive end. */
    count = ((uint32_t)width & 7u) + 1u;
    do {
        do {
            uint8_t pixel = texture_blended_pixel(destination, index);
            uint64_t sum = (uint64_t)fraction_v + fraction_step_v;
            uint32_t high;
            uint32_t low;

            fraction_v = (uint32_t)sum;
            high = ((index >> 8) + ((packed_step >> 8) & 255u) +
                    (uint32_t)(sum >> 32)) & 255u;
            sum = (uint64_t)packed_step + fraction_step_u;
            packed_step = (uint32_t)sum;
            low = (index + (packed_step & 255u) + (uint32_t)(sum >> 32)) & 255u;
            index = (high << 8) | low;
            EF_U8(destination++) = pixel;
        } while (--count != 0u);
        g_texture_span_blocks = (uint32_t)g_texture_span_blocks - 1u;
        count = 8u;
    } while ((int32_t)(uint32_t)g_texture_span_blocks >= 0);
}

typedef struct {
    int32_t width;
    ef_addr32 destination;
    uint32_t u;
    uint32_t v;
    float left_inverse_depth;
    float right_inverse_depth;
} ef_masked_span;

static void start_masked_span(ef_masked_span *span)
{
    int32_t left = (int32_t)g_polygon_left_x >> 16;
    int32_t row = g_polygon_left_y >> 16;
    volatile float left_inverse = 65536.0 / g_texture_left_depth_fixed;
    volatile float right_inverse = 65536.0 / g_texture_right_depth_fixed;

    g_masked_left_inverse_depth = span->left_inverse_depth = left_inverse;
    g_masked_right_inverse_depth = span->right_inverse_depth = right_inverse;
    g_masked_left_depth = g_texture_left_depth_fixed;
    g_masked_right_depth = g_texture_right_depth_fixed;

    span->width = ((int32_t)g_polygon_right_x >> 16) - left;
    if (span->width > 0)
        span->destination = g_raster_framebuffer + g_raster_row_offsets[row] + left;
    span->u = g_texture_left_u;
    span->v = g_texture_left_v;
}

static int use_masked_perspective(const ef_masked_span *span)
{
    double difference;
    volatile float delta;

    if (!(span->left_inverse_depth > 0.002 && span->right_inverse_depth > 0.002))
        return 0;
    difference = 1.0 / span->right_inverse_depth - 1.0 / span->left_inverse_depth;
    delta = difference < 0.0 ? -difference : difference;
    return delta > 8.0f && span->width > 16;
}

/* The transparent callback uses the low word of a biased double to obtain
 * a rounded integer. Its sign-adjusted SAR divides that value by sixteen. */
static int32_t step_transparent_span(double difference)
{
    union {
        double value;
        uint32_t word[2];
    } rounded;

    rounded.value = difference + 4503603922337792.0;
    return (int32_t)rounded.word[0] / 16;
}

static void draw_masked_perspective(ef_masked_span *span, int transparent)
{
    double left_depth = 1.0 / span->left_inverse_depth;
    double slope_scale = 1.0 / (1.0 / span->right_inverse_depth - left_depth);
    volatile float inverse_step = ((double)span->right_inverse_depth -
                                  span->left_inverse_depth) * 16.0 / span->width;
    volatile float u_slope = (int32_t)(g_texture_right_u - span->u) * slope_scale;
    volatile float v_slope = (int32_t)(g_texture_right_v - span->v) * slope_scale;
    volatile float u_base = (int32_t)span->u - left_depth * u_slope;
    volatile float v_base = (int32_t)span->v - left_depth * v_slope;
    volatile float inverse_depth = span->left_inverse_depth;
    uint32_t v_mask = (g_masked_texture_v_mask >> 8) & 0xff00u;
    int32_t u_step = 0;
    int32_t v_step = 0;
    int32_t pixel;

    for (pixel = 0; pixel <= span->width; ++pixel) {
        uint32_t u_index = (uint32_t)((int32_t)(span->u & g_masked_texture_u_mask) >> 16);
        uint32_t v_index = (span->v >> 8) & v_mask;
        uint8_t texel = texture_byte_fs(u_index + v_index);

        if (texel || !transparent)
            EF_U8(span->destination) = EF_U8(g_texture_shade_page + texel);

        if ((pixel & 15) == 0) {
            double depth;
            double u_difference;
            double v_difference;

            inverse_depth += inverse_step;
            depth = 1.0 / inverse_depth;
            u_difference = (u_slope * depth + u_base) - (int32_t)span->u;
            v_difference = (v_slope * depth + v_base) - (int32_t)span->v;
            if (transparent) {
                u_step = step_transparent_span(u_difference);
                v_step = step_transparent_span(v_difference);
            } else {
                u_step = (int32_t)(u_difference * 0.0625);
                v_step = (int32_t)(v_difference * 0.0625);
            }
        }
        ++span->destination;
        span->u += (uint32_t)u_step;
        span->v += (uint32_t)v_step;
    }
}

static uint32_t nonnegative_coordinate(uint32_t coordinate)
{
    return (int32_t)coordinate > 0 ? coordinate : 0;
}

/* The affine path clamps both endpoint coordinates to zero and combines
 * the high bytes of the running U and V in the masked texture index. */
static void draw_masked_opaque_affine(ef_masked_span *span)
{
    uint32_t right_u = nonnegative_coordinate(g_texture_right_u);
    uint32_t right_v = nonnegative_coordinate(g_texture_right_v);
    uint32_t index = right_v;
    uint32_t u;
    uint32_t v;
    uint32_t u_step;
    uint32_t v_step;

    g_affine_texture_u = nonnegative_coordinate(span->u);
    g_affine_texture_v = nonnegative_coordinate(span->v);
    g_affine_texture_u_step = texture_divide(right_u - g_affine_texture_u, span->width);
    g_affine_texture_v_step = texture_divide(right_v - g_affine_texture_v, span->width);
    g_affine_texture_end = span->destination + span->width;
    u = g_affine_texture_u << 8;
    v = g_affine_texture_v << 8;
    u_step = g_affine_texture_u_step << 8;
    v_step = g_affine_texture_v_step << 8;

    do {
        index = ((index << 16) | ((v >> 24) << 8) | (u >> 24)) &
                g_affine_texture_index_mask;
        EF_U8(span->destination++) = texture_pixel(g_texture_shade_page, index);
        u += u_step;
        v += v_step;
    } while ((int32_t)span->destination <= (int32_t)g_affine_texture_end);
}

/* 0xff498, 900 bytes. Opaque masked span with affine or perspective
 * interpolation. The last pixel is included in either path. */
void draw_masked_perspective_span_ff498(void)
{
    ef_masked_span span;

    start_masked_span(&span);
    if (span.width <= 0)
        return;

    if (use_masked_perspective(&span))
        draw_masked_perspective(&span, 0);
    else
        draw_masked_opaque_affine(&span);
}

/* 0xff81c, 686 bytes. Transparent masked span. The perspective path
 * skips texel zero and uses the original biased rounding rule. */
void draw_masked_perspective_span_ff81c(void)
{
    ef_masked_span span;

    start_masked_span(&span);
    if (span.width <= 0)
        return;

    if (use_masked_perspective(&span))
        draw_masked_perspective(&span, 1);
    else
        draw_masked_transparent_span_d4370();
}

/* 0xffdb0, 198 bytes. Span drawer for 512-texel-wide sources (the
 * moving map): step U and V linearly across the inclusive span from the
 * left to the right edge, read the texel at row (V >> 16) & 0x1ff,
 * column U >> 16, and write it through the shade page. */
void draw_wide_texture_span_ffdb0(void)
{
    int32_t left = (int32_t)g_polygon_left_x >> 16;
    int32_t width = ((int32_t)g_polygon_right_x >> 16) - left;
    int32_t u = (int32_t)g_texture_left_u, v = (int32_t)g_texture_left_v;
    int32_t step_u, step_v, i;
    ef_addr32 destination;

    if (width <= 0)
        return;
    destination = g_raster_framebuffer +
        EF_U32(0x00163200u + (uint32_t)(g_polygon_left_y >> 16) * 4u) + (uint32_t)left;
    step_u = (int32_t)(g_texture_right_u - (uint32_t)u) / width;
    step_v = (int32_t)(g_texture_right_v - (uint32_t)v) / width;
    for (i = 0; i <= width; ++i) {
        uint8_t texel = EF_U8(g_renderer_texture_source +
                              (((uint32_t)(v >> 7) & 0x3fe00u) + (uint32_t)(u >> 16)));

        EF_U8(destination++) = EF_U8(g_texture_shade_page + texel);
        u = (int32_t)((uint32_t)u + (uint32_t)step_u);
        v = (int32_t)((uint32_t)v + (uint32_t)step_v);
    }
}
