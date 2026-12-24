/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Shape bytecode interpreter of the 3D renderer (0xc5551..0xc8c80).
 *
 * The original is threaded code. Every handler ends by fetching the next
 * opcode word at ESI and jumping through the table at 0x15b270. The word is
 * already a byte offset into that table. Opcode 0 (0xc5e65) is a plain RET,
 * so a stream returns to whoever CALLed into it. The call opcodes enter a
 * substream with CALL and continue after their operand once it returns.
 *
 * This file is the C form for the native build: one loop that dispatches on
 * the handler address read from the live table, so patched entries still
 * take effect. A handler that is not recovered yet goes to the guest
 * boundary. The Watcom build keeps the inline-asm entry points in
 * renderer_opcode_entries.c. */

#ifdef EF_DECOMP_NATIVE

#include <setjmp.h>
#include <stdint.h>
#include <string.h>

#include "ef_abi.h"
#include "ef_platform.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define STREAM_DISPATCH   0x0015b270u
#define PARAMETER_TABLE   0x0015914cu
#define RENDER_FLAGS      EF_U16(0x00159130u)

#define OBJECT_IDENTIFIER 0x0014ae58u
#define OBJECT_ANGLE_X    0x0014be58u
#define OBJECT_ANGLE_Y    0x0014ce58u
#define OBJECT_ANGLE_Z    0x0014de58u
#define OBJECT_PAGE       0x0014ee58u
#define OBJECT_FLAGS      0x00149658u
#define OBJECT_X          0x00150e58u
#define OBJECT_Y          0x00152e58u
#define OBJECT_Z          0x00154e58u

void shape_stream_run(ef_addr32 cursor);

static int16_t read_word(ef_addr32 *cursor)
{
    int16_t value = (int16_t)EF_U16(*cursor);
    *cursor += 2u;
    return value;
}

/* 0xc5f08: the word at CURSOR is a displacement from its own address. */
static ef_addr32 relative_target(ef_addr32 cursor)
{
    return cursor + (uint32_t)(int32_t)(int16_t)EF_U16(cursor);
}

/* 0xc5f1c: run the substream at the displacement, then skip it. */
static ef_addr32 call_relative(ef_addr32 cursor)
{
    shape_stream_run(relative_target(cursor));
    return cursor + 2u;
}

/* Taken branches jump (0xc5f08) or call (0xc5f1c) through the displacement
 * after the operand. Untaken ones skip it. */
static ef_addr32 branch(ef_addr32 cursor, int taken, int call)
{
    if (!taken)
        return cursor + 2u;
    return call ? call_relative(cursor) : relative_target(cursor);
}

static ef_addr32 vertex(uint32_t offset)
{
    return g_renderer_vertex_base + offset;
}

/* 0xc5e92, shared by opcodes 0x3a..0x3d. Twice the signed screen area of
 * the triangle, or 30000 if a vertex is not projected or the area is
 * negative or does not fit 32 bits. Only the low word takes part in the
 * comparison. */
static uint16_t projected_triangle_area(ef_addr32 *cursor)
{
    ef_addr32 a = vertex(EF_U16(*cursor));
    uint16_t b_offset = EF_U16(*cursor + 2u);
    ef_addr32 b = vertex(b_offset);
    /* sic: the original reads the third index at [B's offset + 4], an
     * absolute low address, where [ESI+4] was surely meant. */
    ef_addr32 c = vertex(EF_U16((ef_addr32)b_offset + 4u));
    int64_t area;

    *cursor += 6u;
    if ((EF_U8(a + 0x20u) & EF_U8(b + 0x20u) & EF_U8(c + 0x20u) & 1u) == 0u)
        return 30000u;
    {
        int32_t ax = EF_S16(a + 0x1au), ay = EF_S16(a + 0x1eu);
        int32_t bx = EF_S16(b + 0x1au) - ax, by = EF_S16(b + 0x1eu) - ay;
        int32_t cx = EF_S16(c + 0x1au) - ax, cy = EF_S16(c + 0x1eu) - ay;

        area = (int64_t)bx * cy - (int64_t)cx * by;
    }
    if (area < 0 || area > 0x7fffffffLL)
        return 30000u;
    return (uint16_t)area;
}

/* 0xc6220, opcode 0x15. Whether to skip the triangle's commands: by its
 * projected winding if all three vertices are projected, else by the side
 * of its plane the eye is on. */
static int triangle_jump_taken(ef_addr32 *cursor)
{
    ef_addr32 a = vertex(EF_U16(*cursor));
    ef_addr32 b = vertex(EF_U16(*cursor + 2u));
    ef_addr32 c = vertex(EF_U16(*cursor + 4u));
    int32_t e1x, e1y, e1z, e2x, e2y, e2z, nx, ny, nz;
    int64_t dot;

    *cursor += 6u;
    if ((EF_U8(a + 0x20u) & EF_U8(b + 0x20u) & EF_U8(c + 0x20u) & 1u) != 0u) {
        int32_t ax = EF_S16(a + 0x1au), ay = EF_S16(a + 0x1eu);
        int32_t bx = EF_S16(b + 0x1au) - ax, by = EF_S16(b + 0x1eu) - ay;
        int32_t cx = EF_S16(c + 0x1au) - ax, cy = EF_S16(c + 0x1eu) - ay;

        return (int32_t)((uint32_t)bx * (uint32_t)cy - (uint32_t)cx * (uint32_t)by) >= 0;
    }
    e1x = EF_S16(b + 2u) - EF_S16(a + 2u);
    e2x = EF_S16(c + 2u) - EF_S16(a + 2u);
    e1y = EF_S16(b + 6u) - EF_S16(a + 6u);
    e2y = EF_S16(c + 6u) - EF_S16(a + 6u);
    e1z = EF_S16(b + 0x0au) - EF_S16(a + 0x0au);
    e2z = EF_S16(c + 0x0au) - EF_S16(a + 0x0au);
    EF_S32(0x0015b4e8u) = e1x; EF_S32(0x0015b4f4u) = e2x;
    EF_S32(0x0015b4ecu) = e1y; EF_S32(0x0015b4f8u) = e2y;
    EF_S32(0x0015b4f0u) = e1z; EF_S32(0x0015b4fcu) = e2z;
    nx = (int32_t)((uint32_t)e1y * (uint32_t)e2z - (uint32_t)e2y * (uint32_t)e1z);
    ny = (int32_t)((uint32_t)e1z * (uint32_t)e2x - (uint32_t)e2z * (uint32_t)e1x);
    nz = (int32_t)((uint32_t)e1x * (uint32_t)e2y - (uint32_t)e2x * (uint32_t)e1y);
    EF_S32(0x0015b500u) = nx; EF_S32(0x0015b504u) = ny; EF_S32(0x0015b508u) = nz;
    dot = (int64_t)EF_S16(a + 2u) * nx + (int64_t)EF_S16(a + 6u) * ny
        + (int64_t)EF_S16(a + 0x0au) * nz;
    return dot >= 0;
}

/* EDI of the original: the vertex the next write opcode fills. Handlers
 * keep it across opcodes and nested streams. */
static ef_addr32 next_vertex;

/* The overflow exit 0xc454a resets ESP to the frame saved at 0x159064 and
 * returns from the object or detail stream that saved it. */
static jmp_buf *abort_frame;

/* The interpreter scales the object translation to match each mesh. The
 * projected image loses that factor, especially at the camera origin.
 * Keep it alongside the native vertex table (16-bit byte offsets), outside
 * guest RAM. A polygon may use vertices translated before a scale change. */
#define VERTEX_BYTES 0x30u
static float translation_scale = 1.0f;
static float vertex_scales[UINT16_MAX / VERTEX_BYTES + 1u];

float ef_shape_scale(void)
{
    return abort_frame && translation_scale > 0 ? translation_scale : 1.0f;
}

float ef_shape_vertex_scale(ef_addr32 v)
{
    uint32_t offset = v - g_renderer_vertex_base;

    if (abort_frame && offset <= UINT16_MAX && offset % VERTEX_BYTES == 0u) {
        float scale = vertex_scales[offset / VERTEX_BYTES];
        if (scale > 0)
            return scale;
    }
    return ef_shape_scale();
}

/* Displaced substreams, global shapes and moving parts all borrow the
 * position and units of an existing vertex for the duration of a call. */
typedef struct shape_translation {
    uint32_t x, y, z;
    float scale;
} shape_translation;

static shape_translation move_to_vertex(ef_addr32 v)
{
    shape_translation saved = { g_renderer_translate_x_operand, g_renderer_translate_y_operand,
                                g_renderer_detail_operand, translation_scale };

    translation_scale = ef_shape_vertex_scale(v);
    g_renderer_translate_x_operand = EF_U32(v);
    g_renderer_translate_y_operand = EF_U32(v + 4u);
    g_renderer_detail_operand = EF_U32(v + 8u);
    return saved;
}

static void restore_translation(shape_translation saved)
{
    g_renderer_detail_operand = saved.z;
    g_renderer_translate_y_operand = saved.y;
    g_renderer_translate_x_operand = saved.x;
    translation_scale = saved.scale;
}

static void abort_object_stream(void)
{
    longjmp(*abort_frame, 1);
}

static void finish_aborted_stream(void)
{
    set_pointer_e3c60();
    install_graphics_dispatch_c448b();
    g_polygon_span_index = 0xffffffffu;
}

static int32_t add_overflows(int32_t a, int32_t b, int32_t *sum)
{
    int64_t wide = (int64_t)a + b;

    *sum = (int32_t)wide;
    return wide != *sum;
}

/* 0xc8c34: translate COUNT rotated vertices (+0x0c..+0x14) by the patched
 * object position into +0x00..+0x08 and clear their flags. */
static void translate_vertices(ef_addr32 v, uint32_t count)
{
    while (count-- != 0u) {
        int32_t x, y, z;
        uint32_t offset = v - g_renderer_vertex_base;

        if (add_overflows(EF_S32(v + 0x0cu), (int32_t)g_renderer_translate_x_operand, &x)
            || add_overflows(EF_S32(v + 0x10u), (int32_t)g_renderer_translate_y_operand, &y)
            || add_overflows(EF_S32(v + 0x14u), (int32_t)g_renderer_detail_operand, &z))
            abort_object_stream();
        EF_U32(v) = (uint32_t)x;
        EF_U32(v + 4u) = (uint32_t)y;
        EF_U32(v + 8u) = (uint32_t)z;
        EF_U16(v + 0x20u) = 0u;
        if (offset <= UINT16_MAX && offset % VERTEX_BYTES == 0u)
            vertex_scales[offset / VERTEX_BYTES] = translation_scale;
        v += VERTEX_BYTES;
    }
    next_vertex = v;
}

/* Rotate an offset by the object transform at 0x159108 (9 dwords, 9 bits
 * of fraction). AXES says which of the x, y and z words are present. */
static void rotate_offset(ef_addr32 *cursor, unsigned axes, int32_t out[3])
{
    unsigned axis, row;

    out[0] = out[1] = out[2] = 0;
    for (axis = 0; axis < 3u; axis++) {
        int32_t w;

        if ((axes & (1u << axis)) == 0u)
            continue;
        w = read_word(cursor);
        for (row = 0; row < 3u; row++)
            out[row] += (int32_t)(uint32_t)((int64_t)w
                * EF_S32(0x00159108u + (row * 3u + axis) * 4u) >> 9);
    }
}

/* 0xc69d4: rotated offsets with noise. A two-word additive generator at
 * 0x15af84 supplies per-axis noise, cut to the signed widths that 0x52
 * stored as shift counts at 0x15af88..0x15af8a. The offsets are staged at
 * 0x159190, then rotated into COUNT vertices from the named one. */
static void write_noisy_vertices(ef_addr32 *cursor)
{
    uint32_t count = (uint16_t)read_word(cursor);
    ef_addr32 dst = vertex((uint16_t)read_word(cursor));
    uint16_t a = EF_U16(0x0015af84u), b = EF_U16(0x0015af86u);
    ef_addr32 staged = 0x00159190u;
    uint32_t i, axis;

    EF_U32(0x00159078u) = count;
    for (i = 0; i < count; i++) {
        for (axis = 0; axis < 3u; axis++) {
            unsigned shift = EF_U8(0x0015af88u + axis) & 31u;
            uint32_t sum = (uint32_t)a + b;
            uint16_t noise;

            a = (uint16_t)sum;
            b = (uint16_t)(b + a + (sum >> 16));
            noise = shift < 16u ? (uint16_t)((int16_t)(uint16_t)(a << shift) >> shift) : 0u;
            EF_U16(staged) = (uint16_t)(noise + EF_U16(*cursor + axis * 2u));
            staged += 2u;
        }
        *cursor += 6u;
    }
    EF_U16(0x0015af84u) = a;
    EF_U16(0x0015af86u) = b;
    staged = 0x00159190u;
    for (i = 0; i < count; i++) {
        int32_t v[3];

        rotate_offset(&staged, 7u, v);
        EF_S32(dst + 0x0cu) = v[0];
        EF_S32(dst + 0x10u) = v[1];
        EF_S32(dst + 0x14u) = v[2];
        dst += 0x30u;
        EF_U32(0x00159078u) -= 1u;
    }
}

/* 0x62..0x70: write a rotated offset into a vertex, either the next one or
 * one named after the offset (0x62 names it first). The delta forms add
 * the previous vertex. */
static void write_vertex(ef_addr32 *cursor, unsigned axes, int delta, int named)
{
    int32_t v[3];
    ef_addr32 previous = next_vertex - 0x30u;
    unsigned i;

    if (named && !delta) {
        next_vertex = vertex(EF_U16(*cursor));
        *cursor += 2u;
    }
    rotate_offset(cursor, axes, v);
    if (delta)
        for (i = 0; i < 3u; i++)
            v[i] += EF_S32(previous + 0x0cu + i * 4u);
    if (named && delta) {
        next_vertex = vertex(EF_U16(*cursor));
        *cursor += 2u;
    }
    for (i = 0; i < 3u; i++)
        EF_U32(next_vertex + 0x0cu + i * 4u) = (uint32_t)v[i];
    next_vertex += 0x30u;
}

/* 0xc8b33 and 0xc7e38: a list of offsets written from a named vertex, then
 * translated. In the first form a word that is not used follows every
 * offset. */
static void write_vertex_list(ef_addr32 *cursor, uint32_t padding)
{
    uint32_t count, i;
    ef_addr32 first;

    count = EF_U16(*cursor);
    *cursor += 2u;
    first = next_vertex = vertex(EF_U16(*cursor));
    *cursor += 2u;
    for (i = 0; i < count; i++) {
        int32_t v[3];

        rotate_offset(cursor, 7u, v);
        *cursor += padding;
        EF_U32(next_vertex + 0x0cu) = (uint32_t)v[0];
        EF_U32(next_vertex + 0x10u) = (uint32_t)v[1];
        EF_U32(next_vertex + 0x14u) = (uint32_t)v[2];
        next_vertex += 0x30u;
    }
    EF_U32(0x00159078u) = 0u;
    translate_vertices(first, count);
}

/* 0xc64ec: the mean depth word (+0x0a) of COUNT vertices at the cursor.
 * One vertex needs no division. */
static int32_t mean_vertex_depth(ef_addr32 cursor, uint32_t count)
{
    int32_t sum = 0;
    uint32_t i;

    for (i = 0; i < count; i++)
        sum += EF_S16(vertex(EF_U16(cursor + i * 2u)) + 0x0au);
    return count >= 2u ? sum / (int32_t)count : sum;
}

/* 0xc6440: pick the shade page for a depth from the ramp at 0x463f60. */
static void select_depth_shade(int32_t depth)
{
    int32_t level = depth >> 5;

    if (level < 0)
        level = 0;
    if (level > 0xff)
        level = 0xff;
    g_texture_shade_page = g_texture_remap_base
        + ((uint32_t)EF_U8(0x00463f60u + (uint32_t)level) << 8);
}

/* The colour store target of each hook is an immediate that 0xc4412
 * patches (0x15913a during setup, else 0x159138 or 0x15908a). */
static void store_shaded_colour(ef_addr32 target_operand, uint16_t colour)
{
    uint8_t index = (uint8_t)((uint8_t)colour + g_colour_offset);

    EF_U8(EF_U32(target_operand)) = EF_U8(g_texture_shade_page + index);
}

/* The polygon colour hooks at 0x159158 and 0x15915c. They read the colour
 * word and leave the cursor on the COUNT vertex words that follow. */
static void run_colour_hook(ef_addr32 hook, ef_addr32 *cursor, uint32_t count,
                            uint16_t colour)
{
    switch (hook) {
    case 0x000c6428u: /* plain shaded colour, no 0x15913c */
        colour = (uint16_t)read_word(cursor);
        store_shaded_colour(0x000c6438u, colour);
        break;
    case 0x000c6480u: /* colour shaded by the mean depth */
        colour = (uint16_t)read_word(cursor);
        /* fall through */
    case 0x000c6482u:
        select_depth_shade(mean_vertex_depth(*cursor, count));
        g_source_colour = (uint8_t)colour;
        store_shaded_colour(0x000c6497u, colour);
        break;
    case 0x000c649cu: /* unshaded colour, keep the vertex depths */
        colour = (uint16_t)read_word(cursor);
        /* fall through */
    case 0x000c649eu: {
        uint32_t i;

        g_source_colour = (uint8_t)colour;
        g_renderer_colour = (uint8_t)((uint8_t)colour + g_colour_offset);
        for (i = 0; i < count; i++)
            EF_U32(0x0015977cu + i * 4u) =
                EF_U16(vertex(EF_U16(*cursor + i * 2u)) + 0x0au);
        break;
    }
    case 0x000c64d0u: /* shaded colour */
        colour = (uint16_t)read_word(cursor);
        g_source_colour = (uint8_t)colour;
        store_shaded_colour(0x000c64e5u, colour);
        break;
    default:
        guest_callptr0_x(hook);
        break;
    }
}

static uint32_t screen_point(ef_addr32 v)
{
    return EF_U16(v + 0x1au) | ((uint32_t)EF_U16(v + 0x1eu) << 16);
}

/* The polygon hook at 0x159168 (copied from 0x159160 per object). The
 * builders take the vertex words at the cursor and their count, and return
 * the cursor behind them. */
static void run_polygon_hook_at(ef_addr32 hook, ef_addr32 *cursor, uint32_t count)
{
    switch (hook) {
    case 0x000d2500u: *cursor = build_render_list_d2500(*cursor, count); break;
    case 0x000d2584u: *cursor = build_render_object_d2584(*cursor, count); break;
    case 0x000d2634u: *cursor = build_textured_object_d2634(*cursor, count); break;
    case 0x000d2704u: *cursor = build_render_list_d2704(*cursor, count); break;
    case 0x000d27c4u: *cursor = build_textured_polygon_d27c4(*cursor, count); break;
    case 0x000d28e0u: *cursor = build_shaded_textured_polygon_d28e0(*cursor, count); break;
    case 0x000d2e88u: *cursor = build_transparent_textured_polygon_d2e88(*cursor, count); break;
    case 0x000d2fb0u: *cursor = build_masked_textured_polygon_d2fb0(*cursor, count); break;
    case 0x000d321cu: *cursor = build_transparent_masked_polygon_d321c(*cursor, count); break;
    case 0x000d2d7cu: *cursor = build_render_list_d2d7c(*cursor, count); break;
    case 0x000d2c84u: *cursor = build_render_list_d2c84(*cursor, count); break;
    case 0x000d2a7cu: *cursor = build_atlas_textured_object_d2a7c(*cursor, count); break;
    default: guest_callptr0_x(hook); break;
    }
}

static void run_polygon_hook(ef_addr32 *cursor, uint32_t count)
{
    run_polygon_hook_at(g_object_polygon_hook, cursor, count);
}

/* A polygon of COUNT (or a leading count word) through the hook at SLOT. */
static void draw_hooked_polygon(ef_addr32 *cursor, ef_addr32 slot, uint32_t count)
{
    if (count == 0u)
        count = (uint16_t)read_word(cursor);
    run_polygon_hook_at(EF_U32(slot), cursor, count);
}

/* 0x4c, 0x4e: per-vertex shades from bytes, as byte << 8. */
static void fetch_vertex_shades(ef_addr32 *cursor, uint32_t count)
{
    uint32_t i;

    for (i = 0; i < count; i++)
        EF_U32(0x0015977cu + i * 4u) = (uint32_t)EF_U8(*cursor + i) << 8;
    *cursor += 4u;
}

/* 0xc6ce8: select a texture and copy the polygon's UV pairs, scaled by the
 * texture mode, to 0x15997c with the first pair repeated at the end. */
static void fetch_polygon_uv(ef_addr32 *cursor)
{
    uint32_t source = get_texture_slot_word((int16_t)read_word(cursor))
        + EF_U32(0x00158f10u) + (EF_U32(0x00158f14u) << 8);
    uint32_t count, shift;
    ef_addr32 out = 0x0015997cu;

    g_renderer_texture_source = source;
    update_fc9f8((int32_t)source);
    /* Reload FS so the moved texture window base takes effect (0xc6d0e). */
    platform_select_texture_window(g_texture_window_selector);
    count = (uint16_t)read_word(cursor);
    shift = g_renderer_fixed_texture_mode & 31u;
    do {
        EF_U16(out) = (uint16_t)(EF_U16(*cursor) << shift);
        EF_U16(out + 2u) = (uint16_t)(EF_U16(*cursor + 2u) << shift);
        *cursor += 4u;
        out += 4u;
    } while (--count != 0u);
    EF_U32(out) = EF_U32(0x0015997cu);
}

/* 0x30, 0x36, 0x37: scale the translation by a word. The original exits
 * through 0xc454a on overflow. */
static int32_t scale_or_abort(int32_t value, int32_t factor)
{
    int64_t wide = (int64_t)value * factor;

    if (wide != (int32_t)wide)
        abort_object_stream();
    return (int32_t)wide;
}

/* Polygon opcodes: an optional span override for 0x15918c, an optional
 * colour through the hook at 0x159158 or 0x15915c, then the polygon. */
enum { POLYGON_COLOUR = 1, POLYGON_SPAN = 2, POLYGON_COUNT = 4, POLYGON_RECOLOUR = 8 };

static void draw_polygon(ef_addr32 *cursor, uint32_t count, unsigned form)
{
    uint32_t saved = g_polygon_span_index;

    if (form & POLYGON_COUNT)
        count = (uint16_t)read_word(cursor);
    if (form & POLYGON_SPAN)
        g_polygon_span_index = (uint16_t)read_word(cursor);
    if (form & POLYGON_COLOUR)
        run_colour_hook(g_renderer_vertex_hook, cursor, count, 0u);
    if (form & POLYGON_RECOLOUR)
        run_colour_hook(EF_U32(0x0015915cu), cursor, count, g_source_colour);
    run_polygon_hook(cursor, count);
    if (form & POLYGON_SPAN)
        g_polygon_span_index = saved;
}

/* 0xc6370: a shaded colour and two vertices into the line endpoints at
 * 0x15908c, clipped to the view. Nonzero when something is left to draw. */
static int prepare_line(ef_addr32 *cursor)
{
    uint16_t a, b;
    ef_addr32 va, vb;

    run_colour_hook(0x000c6428u, cursor, 0u, 0u);
    a = EF_U16(*cursor);
    b = EF_U16(*cursor + 2u);
    *cursor += 4u;
    va = vertex(a);
    vb = vertex(b);
    if ((EF_U8(va + 0x20u) & EF_U8(vb + 0x20u) & 1u) != 0u) {
        g_renderer_line_points[0] = screen_point(va);
        g_renderer_line_points[1] = screen_point(vb);
    } else if (clip_segment_points_d299c(a, b, 0x0015908cu) == 0u) {
        return 0;
    }
    return clip_line_to_viewport(0x0015908cu) == 0u;
}

/* Line hooks 0xfc878 (record at 0x15908a: colour, then endpoints) and
 * 0xfc87c (endpoints at 0x15908c). */
static void run_line_hook(ef_addr32 hook)
{
    switch (hook) {
    case 0x000cf788u: draw_line_record(0x0015908au); break;
    case 0x0010d188u: draw_patterned_line_10d188(0x0015908cu); break;
    default: guest_callptr0_x(hook); break;
    }
}

/* 0xc6800: one sphere, a colour then a vertex and radius. */
static void draw_sphere(ef_addr32 *cursor)
{
    uint32_t p;

    run_colour_hook(g_renderer_vertex_hook, cursor, 1u, 0u);
    p = *cursor;
    draw_object_disc_c680b(&p);
    *cursor = p;
}

/* 0xc6b24 and the tail of 0xc6b80: run the substream at the displacement
 * with the translation moved to a vertex, then skip the trailing word. */
static void run_displaced_substream(ef_addr32 *cursor)
{
    ef_addr32 v = vertex(EF_U16(*cursor));
    shape_translation saved;

    saved = move_to_vertex(v);
    shape_stream_run(relative_target(*cursor + 2u));
    restore_translation(saved);
    *cursor += 4u;
}

/* 0xc6b80: as 0xc6b24, with the transform multiplied by the matrix the
 * leading dword points at; 0x12 operand bytes precede the vertex word. */
static void run_transformed_substream(ef_addr32 *cursor)
{
    uint32_t saved[9], i;

    for (i = 0; i < 9u; i++)
        saved[i] = EF_U32(0x00159108u + i * 4u);
    matrix_mul_transposed_fceb4(0x00159108u, EF_U32(*cursor), 0x0015b234u);
    for (i = 0; i < 9u; i++)
        EF_U32(0x00159108u + i * 4u) = EF_U32(0x0015b234u + i * 4u);
    *cursor += 0x12u;
    run_displaced_substream(cursor);
    for (i = 0; i < 9u; i++)
        EF_U32(0x00159108u + i * 4u) = saved[i];
}

/* Project a vertex unless it is already (0xc46f8 with no margin). */
static int vertex_on_screen(ef_addr32 v)
{
    return (EF_U8(v + 0x20u) & 1u) != 0u || project_if_outside_c46f8(0u, v) != 0u;
}

/* 0x33, 0x34 and the plain forms of 0x95, 0x96: a shaded point. */
static void draw_point(ef_addr32 *cursor, ef_addr32 hook_slot)
{
    ef_addr32 v;

    run_colour_hook(0x000c64d0u, cursor, 0u, 0u);
    v = vertex((uint16_t)read_word(cursor));
    if (vertex_on_screen(v))
        guest_callptr_point_x(EF_U32(hook_slot), EF_U16(v + 0x1au),
                              EF_U16(v + 0x1eu), g_renderer_colour);
}

/* 0xc6ffc and 0xc70b0: in effect mode (0x159148 == 1) the point is an
 * effect slot of colour 0xe0 + index, else a plain point. */
static void draw_effect_point(ef_addr32 *cursor, ef_addr32 hook_slot, int queued)
{
    uint8_t index = EF_U8(*cursor);
    uint32_t saved;
    ef_addr32 v;

    *cursor += 2u;
    if (EF_U8(0x00159148u) != 1u) {
        draw_point(cursor, hook_slot);
        return;
    }
    saved = g_span_probe_colour;
    g_span_probe_colour = index;
    g_renderer_colour = (uint8_t)(index + 0xe0u);
    *cursor += 2u;
    v = vertex((uint16_t)read_word(cursor));
    if (vertex_on_screen(v)) {
        ef_addr32 slot = queued ? queue_effect_slot_d35b0(v) : alloc_object_entry_d36c4(v);

        guest_callptr_point_x(EF_U32(hook_slot), EF_U16(slot + 0x1au),
                              EF_U16(slot + 0x1eu), g_renderer_colour);
    }
    g_span_probe_colour = saved;
}

/* 0xc71dc: a disc from four vertices, its edge as four quadratic curves
 * through the edge midpoints, filled by the midpoint polygon. */
static void draw_quad_curves(ef_addr32 *cursor)
{
    ef_addr32 v[4];
    int32_t left, right;
    unsigned i;

    run_colour_hook(g_renderer_vertex_hook, cursor, 4u, 0u);
    for (i = 0; i < 4u; i++) {
        v[i] = vertex(EF_U16(*cursor + i * 2u));
        EF_U32(0x0015b558u + i * 4u) = v[i];
    }
    *cursor += 8u;
    if ((EF_U8(v[0] + 0x20u) & EF_U8(v[1] + 0x20u) & EF_U8(v[2] + 0x20u)
         & EF_U8(v[3] + 0x20u) & 1u) == 0u
        && project_four_vertices_c73b0() == 0u)
        return;
    for (i = 0; i < 4u; i++)
        EF_U32(0x0015b568u + i * 4u) = screen_point(v[i]);
    left = (int32_t)(EF_S16(0x0015b56eu) - EF_S16(0x0015b56au))
         * (int32_t)(EF_S16(0x0015b570u) - EF_S16(0x0015b568u));
    right = (int32_t)(EF_S16(0x0015b572u) - EF_S16(0x0015b56au))
          * (int32_t)(EF_S16(0x0015b56cu) - EF_S16(0x0015b568u));
    if ((int32_t)((uint32_t)right - (uint32_t)left) < 0)
        return;
    for (i = 0; i < 4u; i++)
        project_point_pair_c737c(v[i], v[(i + 1u) & 3u], 0x0015b578u + i * 4u);
    render_vertex_list_c8c78(0x0015b578u, 4u);
    for (i = 0; i < 4u; i++)
        draw_quad_curve_fd164(2u, EF_U32(0x0015b568u + i * 4u),
                              EF_U32(0x0015b578u + i * 4u),
                              EF_U32(0x0015b578u + ((i + 3u) & 3u) * 4u));
}

/* 0xc89cc / 0xc89f4: the screen midpoint of V and V -/+ the displacement
 * at 0x15b590, through the scratch point 0x15b59c. */
static void project_displaced_midpoint(ef_addr32 v, int sign, ef_addr32 dst)
{
    unsigned i;

    for (i = 0; i < 3u; i++) {
        uint32_t d = EF_U32(0x0015b590u + i * 4u);

        EF_U32(0x0015b59cu + i * 4u) = sign < 0 ? EF_U32(v + i * 4u) - d : EF_U32(v + i * 4u) + d;
    }
    project_point_pair_c737c(v, 0x0015b59cu, dst);
}

/* 0xc8820: a disc around three of four vertices: the curve controls are
 * the corners, the ends are midpoints displaced by v1 - v3. */
static void draw_offset_quad_curves(ef_addr32 *cursor)
{
    ef_addr32 v[4];
    int32_t left, right;
    unsigned i;

    run_colour_hook(g_renderer_vertex_hook, cursor, 4u, 0u);
    for (i = 0; i < 4u; i++) {
        v[i] = vertex(EF_U16(*cursor + i * 2u));
        EF_U32(0x0015b558u + i * 4u) = v[i];
    }
    *cursor += 8u;
    if ((EF_U8(v[0] + 0x20u) & EF_U8(v[1] + 0x20u) & EF_U8(v[2] + 0x20u)
         & EF_U8(v[3] + 0x20u) & 1u) == 0u
        && project_four_vertices_c73b0() == 0u)
        return;
    for (i = 0; i < 4u; i++)
        EF_U32(0x0015b578u + i * 4u) = screen_point(v[i]);
    left = (int32_t)(EF_S16(0x0015b57eu) - EF_S16(0x0015b57au))
         * (int32_t)(EF_S16(0x0015b580u) - EF_S16(0x0015b578u));
    right = (int32_t)(int16_t)(EF_U16(0x0015b582u) - EF_U16(0x0015b57au))
          * (int32_t)(EF_S16(0x0015b57cu) - EF_S16(0x0015b578u));
    if ((int32_t)((uint32_t)right - (uint32_t)left) < 0)
        return;
    for (i = 0; i < 3u; i++)
        EF_U32(0x0015b590u + i * 4u) = EF_U32(v[1] + i * 4u) - EF_U32(v[3] + i * 4u);
    project_displaced_midpoint(v[0], -1, 0x0015b568u);
    project_displaced_midpoint(v[0], 1, 0x0015b56cu);
    project_displaced_midpoint(v[2], 1, 0x0015b570u);
    project_displaced_midpoint(v[2], -1, 0x0015b574u);
    render_vertex_list_c8c78(0x0015b578u, 4u);
    for (i = 0; i < 4u; i++)
        draw_quad_curve_fd164(2u, EF_U32(0x0015b568u + i * 4u),
                              EF_U32(0x0015b578u + i * 4u),
                              EF_U32(0x0015b578u + ((i + 3u) & 3u) * 4u));
}

/* Run the substream at the displacement with some hook slots replaced,
 * then restore them and skip the displacement. */
static void run_with_hooks(ef_addr32 *cursor, const ef_addr32 *slots, const uint32_t *values,
                           unsigned count, int replace)
{
    uint32_t saved[8];
    unsigned i;

    for (i = 0; i < count; i++)
        saved[i] = EF_U32(slots[i]);
    if (replace)
        for (i = 0; i < count; i++)
            EF_U32(slots[i]) = values[i];
    shape_stream_run(relative_target(*cursor));
    *cursor += 2u;
    for (i = 0; i < count; i++)
        EF_U32(slots[i]) = saved[i];
}

/* The colour store operand still names the default colour byte. */
static int default_colour_target(void)
{
    return EF_U32(0x000c6438u) == 0x0015913au;
}

/* 0xc8304 and 0xc841c: a submesh turned to face the viewer, optionally
 * also against the view roll. */
static void run_facing_submesh(ef_addr32 *cursor, int roll)
{
    uint32_t saved[9], flags;
    int32_t pitch, yaw;
    unsigned i;

    for (i = 0; i < 9u; i++)
        saved[i] = EF_U32(0x00159108u + i * 4u);
    pitch = -(int32_t)EF_S16(0x001590a8u);
    yaw = angle_of_b3b1c(EF_S32(0x001590d8u) >> 9, EF_S32(0x001590e0u) >> 9);
    flags = (uint16_t)read_word(cursor);
    if ((flags & 1u) == 0u)
        pitch = 0;
    if ((flags & 2u) == 0u)
        yaw = 0;
    EF_S32(0x0015b588u) = pitch;
    EF_S32(0x0015b58cu) = yaw;
    build_rotation_matrix_fcd20((uint32_t)pitch, (uint32_t)yaw,
                                roll ? (uint32_t)-(int32_t)EF_S16(0x001590b0u) : 0u);
    matrix_mul_transposed_fceb4(0x001590c0u, 0x001590e4u, 0x00159108u);
    shape_stream_run(relative_target(*cursor));
    *cursor += 2u;
    for (i = 0; i < 9u; i++)
        EF_U32(0x00159108u + i * 4u) = saved[i];
}

/* 0xc75d4: a quadratic curve through three vertices, drawn when all are
 * projected (or can be) and the screen winding is not negative. */
static void draw_curve(ef_addr32 *cursor)
{
    ef_addr32 a, b, c;
    int32_t left, right;

    run_colour_hook(g_renderer_vertex_hook, cursor, 3u, 0u);
    a = vertex(EF_U16(*cursor));
    b = vertex(EF_U16(*cursor + 2u));
    c = vertex(EF_U16(*cursor + 4u));
    *cursor += 6u;
    if ((EF_U8(a + 0x20u) & EF_U8(b + 0x20u) & EF_U8(c + 0x20u) & 1u) == 0u) {
        g_renderer_projection_vertices[0] = a;
        g_renderer_projection_vertices[1] = b;
        g_renderer_projection_vertices[2] = c;
        if (project_three_vertices_c7408() == 0u)
            return;
    }
    left = (int32_t)(EF_S16(b + 0x1eu) - EF_S16(a + 0x1eu))
         * (int32_t)(EF_S16(c + 0x1au) - EF_S16(a + 0x1au));
    right = (int32_t)(int16_t)(EF_U16(c + 0x1eu) - EF_U16(a + 0x1eu))
          * (int32_t)(EF_S16(b + 0x1au) - EF_S16(a + 0x1au));
    if ((int32_t)((uint32_t)right - (uint32_t)left) < 0)
        return;
    draw_quad_curve_fd164(3u, screen_point(b), screen_point(c), screen_point(a));
}

/* 0xc5e02 with the detail levels of 0xc5e45: the detail comes from the
 * top byte of the patched Z translation. */
static void run_global_shape_detail(ef_addr32 cursor)
{
    int16_t detail = (int16_t)((int32_t)g_renderer_detail_operand >> 24);
    uint16_t limit = (uint16_t)read_word(&cursor);
    ef_addr32 next;

    if (detail < (int16_t)limit)
        return;
    do
        limit = (uint16_t)read_word(&cursor);
    while (detail > (int16_t)limit);
    next = EF_U32(0x000c5e45u + EF_U16(cursor + 0x0eu));
    cursor += EF_U16(cursor + 0x1eu) + 0x1eu;
    if (next == 0x000c5e33u)
        shape_stream_run(cursor + 2u);
    else if (next != 0x000c5e44u)
        guest_callptr0_x(next);
}

/* Run a stream with its own overflow exit, as the original saves ESP at
 * 0x159064 before it enters one. */
static void run_object_stream_guarded(ef_addr32 cursor, void (*run)(ef_addr32))
{
    jmp_buf frame;
    jmp_buf *volatile outer = abort_frame;

    if (!outer) {
        translation_scale = 1.0f;
        memset(vertex_scales, 0, sizeof(vertex_scales));
    }
    abort_frame = &frame;
    if (setjmp(frame) == 0)
        run(cursor);
    else
        finish_aborted_stream();
    abort_frame = outer;
}

/* 0xc74bc: render the global shape whose ID is at the operand's byte
 * offset in the table at 0x159134. */
static void render_global_shape(uint16_t operand)
{
    uint16_t id = EF_U16(g_renderer_global_shape_ids + operand);
    uint32_t saved_stack, saved_active;
    ef_addr32 shape;

    if (id == 0xffffu)
        return;
    saved_stack = g_renderer_stream_stack;
    saved_active = g_renderer_global_shape_active;
    g_renderer_global_shape_active = 1u;
    shape = lookup_id_b3f58((int16_t)id);
    if ((EF_U8(shape + 0x20u) & 4u) == 0u) {
        guest_callptr2_x(g_gui_error_hook, 0x00158eb9u,
                         find_table_entry_dead0(id));
        return;
    }
    run_object_stream_guarded(shape, run_global_shape_detail);
    g_renderer_global_shape_active = saved_active;
    g_renderer_stream_stack = saved_stack;
}

/* 0xc7460: render a global shape translated to a vertex. */
static void render_global_shape_at_vertex(ef_addr32 *cursor)
{
    ef_addr32 v = vertex(EF_U16(*cursor));
    shape_translation saved;
    uint16_t operand;

    *cursor += 2u;
    saved = move_to_vertex(v);
    operand = (uint16_t)read_word(cursor);
    render_global_shape(operand);
    restore_translation(saved);
}

/* 0xc5d8f for native callers: render global shape INDEX of the table
 * at 0x159134. */
void guest_fn_c5d8f(uint32_t index)
{
    render_global_shape((uint16_t)(index * 2u));
}

/* 0xc7f0c: draw a moving part at a vertex through the object handler
 * table at 0x158f4c, keeping the matrix and translation around it. */
static void draw_part_at_vertex(ef_addr32 *cursor)
{
    uint32_t matrix[9];
    ef_addr32 v = vertex(EF_U16(*cursor));
    shape_translation saved;
    int16_t page = (int16_t)g_renderer_page_selector;
    ef_addr32 handler;
    int i;

    for (i = 0; i < 9; i++)
        matrix[i] = EF_U32(0x00159108u + 4u * (uint32_t)i);
    *cursor += 2u;
    saved = move_to_vertex(v);
    handler = EF_U32(0x00158f4cu + EF_U16(*cursor));
    *cursor += 2u;
    switch (handler) {
    case 0x0008e0f0u: draw_part_8e0f0(page); break;
    case 0x0008e1acu: draw_part_8e1ac(page); break;
    case 0x0008e1fcu: draw_part_8e1fc(page); break;
    case 0x0008e2b8u: draw_part_8e2b8(page); break;
    case 0x0008e374u: draw_part_8e374(page); break;
    case 0x0008e430u: draw_part_8e430(page); break;
    case 0x0008e494u: tilt_page_matrix_8e494(page); break;
    case 0x0008e518u: draw_part_8e518(page); break;
    case 0x0008e584u: draw_part_8e584(page); break;
    case 0x0009199cu: shift_view_back_9199c(); break;
    case 0x000919b8u: shift_view_forward_919b8(); break;
    case 0x0008078cu: draw_effect_trails_8078c(page); break;
    default: guest_callptr0_x(handler); break;
    }
    restore_translation(saved);
    for (i = 0; i < 9; i++)
        EF_U32(0x00159108u + 4u * (uint32_t)i) = matrix[i];
}

void shape_stream_run(ef_addr32 cursor)
{
    for (;;) {
        int16_t op = read_word(&cursor);
        ef_addr32 handler = EF_U32(STREAM_DISPATCH + (uint32_t)(int32_t)op);
        uint16_t operand;

        switch (handler) {
        case 0x000c5e65u: /* 0x00 return */
            return;
        case 0x000c5f08u: /* 0x07 jump */
            cursor = relative_target(cursor);
            break;
        case 0x000c5f1cu: /* 0x08 call */
            cursor = call_relative(cursor);
            break;

        /* Active parameter (0x15913e) tests: low operand byte, unsigned. */
        case 0x000c5f50u: case 0x000c5fc8u: /* 0x17, 0x18: any bit set */
            operand = (uint16_t)read_word(&cursor);
            cursor = branch(cursor, ((uint8_t)operand & g_shape_object_flags) != 0u,
                            handler == 0x000c5fc8u);
            break;
        case 0x000c5f6cu: case 0x000c5fe8u: /* 0x20, 0x23: parameter below */
            operand = (uint16_t)read_word(&cursor);
            cursor = branch(cursor, (uint8_t)operand > g_shape_object_flags,
                            handler == 0x000c5fe8u);
            break;
        case 0x000c5f88u: case 0x000c6008u: /* 0x21, 0x24: equal */
            operand = (uint16_t)read_word(&cursor);
            cursor = branch(cursor, (uint8_t)operand == g_shape_object_flags,
                            handler == 0x000c6008u);
            break;
        case 0x000c5fa8u: case 0x000c6028u: /* 0x22, 0x25: parameter above */
            operand = (uint16_t)read_word(&cursor);
            cursor = branch(cursor, (uint8_t)operand < g_shape_object_flags,
                            handler == 0x000c6028u);
            break;

        /* Render flag word (0x159130) tests, signed. */
        case 0x000c6048u: case 0x000c60c8u: /* 0x3f, 0x40: any bit set */
            operand = (uint16_t)read_word(&cursor);
            cursor = branch(cursor, (operand & RENDER_FLAGS) != 0u,
                            handler == 0x000c60c8u);
            break;
        case 0x000c6068u: case 0x000c60e8u: /* 0x41, 0x44 */
            operand = (uint16_t)read_word(&cursor);
            cursor = branch(cursor, (int16_t)operand > (int16_t)RENDER_FLAGS,
                            handler == 0x000c60e8u);
            break;
        case 0x000c6088u: case 0x000c6108u: /* 0x42, 0x45 */
            operand = (uint16_t)read_word(&cursor);
            cursor = branch(cursor, operand == RENDER_FLAGS, handler == 0x000c6108u);
            break;
        case 0x000c60a8u: case 0x000c6128u: /* 0x43, 0x46 */
            operand = (uint16_t)read_word(&cursor);
            cursor = branch(cursor, (int16_t)operand < (int16_t)RENDER_FLAGS,
                            handler == 0x000c6128u);
            break;

        /* Detail distance (0x15912c) tests, signed. */
        case 0x000c6148u: case 0x000c6188u: /* 0x26, 0x28 */
            operand = (uint16_t)read_word(&cursor);
            cursor = branch(cursor, (int16_t)operand > g_shape_detail_distance,
                            handler == 0x000c6188u);
            break;
        case 0x000c6168u: case 0x000c61a8u: /* 0x27, 0x29 */
            operand = (uint16_t)read_word(&cursor);
            cursor = branch(cursor, (int16_t)operand < g_shape_detail_distance,
                            handler == 0x000c61a8u);
            break;

        case 0x000c5f34u: /* 0x48 select the active parameter */
            operand = (uint16_t)read_word(&cursor);
            g_shape_object_flags = EF_U8(PARAMETER_TABLE + (uint8_t)operand);
            break;
        case 0x000c61c8u: { /* 0x4a detail distance from a vertex depth */
            ef_addr32 v = vertex(EF_U16(cursor));

            cursor += 2u;
            g_shape_detail_distance = (int16_t)(EF_S32(v + 8u) >> (g_view_scale_shift & 31u));
            break;
        }
        case 0x000c61f4u: { /* 0x11 jump if vertex A is nearer than B */
            ef_addr32 a = vertex(EF_U16(cursor));
            ef_addr32 b = vertex(EF_U16(cursor + 2u));

            cursor += 4u;
            cursor = branch(cursor, EF_S32(a + 8u) < EF_S32(b + 8u), 0);
            break;
        }
        case 0x000c6220u: /* 0x15 jump if the triangle is hidden */
            cursor = branch(cursor, triangle_jump_taken(&cursor), 0);
            break;

        /* 0x3a..0x3d: compare the operand with the projected area. */
        case 0x000c5e66u: case 0x000c5e71u: case 0x000c5e7cu: case 0x000c5e87u: {
            int16_t area = (int16_t)projected_triangle_area(&cursor);
            int16_t limit = read_word(&cursor);
            int at_least = handler == 0x000c5e66u || handler == 0x000c5e71u;
            int call = handler == 0x000c5e71u || handler == 0x000c5e87u;

            cursor = branch(cursor, at_least ? limit >= area : limit <= area, call);
            break;
        }

        case 0x000c7448u: /* 0x50: three unused words */
            cursor += 6u;
            break;
        case 0x000c7f0cu: draw_part_at_vertex(&cursor); break; /* 0x86 */
        case 0x000c7460u: /* 0x51 global shape at a vertex */
            render_global_shape_at_vertex(&cursor);
            break;
        case 0x000c751bu: /* 0x54 reset the shade page */
            g_texture_shade_page = g_texture_remap_base;
            break;
        case 0x000c7534u: /* 0x56 fixed colour from a parameter */
            operand = (uint16_t)read_word(&cursor);
            setup_renderer_tables_c4412((operand & 0xff00u)
                | EF_U8(PARAMETER_TABLE + (uint8_t)operand));
            break;
        case 0x000c7550u: /* 0x57 curve colour from a parameter */
            operand = (uint16_t)read_word(&cursor);
            g_polygon_span_index = EF_U8(PARAMETER_TABLE + (uint8_t)operand);
            break;
        case 0x000c756cu: /* 0x58 restore the polygon hooks */
            install_graphics_dispatch_c448b();
            break;
        case 0x000c7580u: /* 0x59 */
            g_polygon_span_index = 0xffffffffu;
            break;
        case 0x000c7598u: { /* 0x5b curve with its own colour */
            uint32_t saved = g_polygon_span_index;

            g_polygon_span_index = (uint16_t)read_word(&cursor);
            draw_curve(&cursor);
            g_polygon_span_index = saved;
            break;
        }
        case 0x000c75c0u: /* 0x5a curve */
            draw_curve(&cursor);
            break;

        case 0x000c7670u: { /* 0x61 translate COUNT vertices */
            uint32_t count = EF_U16(cursor);

            next_vertex = vertex(EF_U16(cursor + 2u));
            cursor += 4u;
            translate_vertices(next_vertex, count);
            break;
        }
        case 0x000c7694u: /* 0x75 translate one vertex */
            next_vertex = vertex(EF_U16(cursor));
            cursor += 2u;
            translate_vertices(next_vertex, 1u);
            break;
        case 0x000c76b8u: write_vertex(&cursor, 7u, 0, 1); break; /* 0x62 */
        case 0x000c776cu: write_vertex(&cursor, 7u, 1, 0); break; /* 0x63 */
        case 0x000c78e0u: write_vertex(&cursor, 1u, 1, 0); break; /* 0x64 */
        case 0x000c7994u: write_vertex(&cursor, 2u, 1, 0); break; /* 0x65 */
        case 0x000c7a48u: write_vertex(&cursor, 4u, 1, 0); break; /* 0x66 */
        case 0x000c7afcu: write_vertex(&cursor, 3u, 1, 0); break; /* 0x67 */
        case 0x000c7c10u: write_vertex(&cursor, 5u, 1, 0); break; /* 0x68 */
        case 0x000c7d24u: write_vertex(&cursor, 6u, 1, 0); break; /* 0x69 */
        case 0x000c7820u: write_vertex(&cursor, 7u, 1, 1); break; /* 0x6a */
        case 0x000c7934u: write_vertex(&cursor, 1u, 1, 1); break; /* 0x6b */
        case 0x000c79e8u: write_vertex(&cursor, 2u, 1, 1); break; /* 0x6c */
        case 0x000c7a9cu: write_vertex(&cursor, 4u, 1, 1); break; /* 0x6d */
        case 0x000c7b80u: write_vertex(&cursor, 3u, 1, 1); break; /* 0x6e */
        case 0x000c7c94u: write_vertex(&cursor, 5u, 1, 1); break; /* 0x6f */
        case 0x000c7da8u: write_vertex(&cursor, 6u, 1, 1); break; /* 0x70 */
        case 0x000c8b30u: /* 0x7f, an unused word first */
            cursor += 2u;
            write_vertex_list(&cursor, 2u);
            break;
        case 0x000c8b33u: write_vertex_list(&cursor, 2u); break;   /* 0x2c */
        case 0x000c7e38u: write_vertex_list(&cursor, 0u); break;   /* 0x1d */

        case 0x000c65b9u: draw_polygon(&cursor, 3u, POLYGON_SPAN | POLYGON_COLOUR); break; /* 0x1a */
        case 0x000c65ecu: draw_polygon(&cursor, 3u, POLYGON_COLOUR); break;              /* 0x02 */
        case 0x000c660cu: draw_polygon(&cursor, 3u, 0u); break;                          /* 0x71 */
        case 0x000c6624u: draw_polygon(&cursor, 3u, POLYGON_RECOLOUR); break;
        case 0x000c6648u: draw_polygon(&cursor, 4u, POLYGON_SPAN | POLYGON_COLOUR); break; /* 0x1b */
        case 0x000c667cu: draw_polygon(&cursor, 4u, POLYGON_COLOUR); break;              /* 0x03 */
        case 0x000c669cu: draw_polygon(&cursor, 4u, 0u); break;                          /* 0x72 */
        case 0x000c66b4u: draw_polygon(&cursor, 4u, POLYGON_RECOLOUR); break;
        case 0x000c66d8u: /* 0x1c */
            draw_polygon(&cursor, 0u, POLYGON_COUNT | POLYGON_SPAN | POLYGON_COLOUR);
            break;
        case 0x000c670cu: draw_polygon(&cursor, 0u, POLYGON_COUNT | POLYGON_COLOUR); break; /* 0x04 */
        case 0x000c672cu: draw_polygon(&cursor, 0u, POLYGON_COUNT); break;                /* 0x73 */
        case 0x000c6744u: draw_polygon(&cursor, 0u, POLYGON_COUNT | POLYGON_RECOLOUR); break;
        case 0x000c6944u: { /* 0x2b as 0x2a, with a span */
            uint32_t saved = g_polygon_span_index;

            g_polygon_span_index = (uint16_t)read_word(&cursor);
            cursor += 6u;
            draw_polygon(&cursor, 0u, POLYGON_COUNT);
            g_polygon_span_index = saved;
            break;
        }
        case 0x000c6984u: /* 0x2a three words for an empty hook, then a polygon */
            cursor += 6u;
            draw_polygon(&cursor, 0u, POLYGON_COUNT);
            break;

        case 0x000c6408u: /* 0x01 line */
            if (prepare_line(&cursor))
                run_line_hook(EF_U32(0x000fc878u));
            break;
        case 0x000c63ccu: /* 0x19 clip a line, draw nothing */
            prepare_line(&cursor);
            break;
        case 0x000c63e4u: /* 0x39 patterned line */
            EF_U16(0x00159088u) = (uint16_t)read_word(&cursor);
            if (prepare_line(&cursor))
                run_line_hook(EF_U32(0x000fc87cu));
            break;

        case 0x000c67ecu: draw_sphere(&cursor); break; /* 0x5c */
        case 0x000c67c8u: { /* 0x5f spheres */
            EF_U32(0x00159074u) = (uint16_t)read_word(&cursor);
            do
                draw_sphere(&cursor);
            while (--EF_U32(0x00159074u) != 0u);
            break;
        }
        case 0x000c67a0u: { /* 0x5d sphere with a span */
            uint32_t saved = g_polygon_span_index;

            g_polygon_span_index = (uint16_t)read_word(&cursor);
            draw_sphere(&cursor);
            g_polygon_span_index = saved;
            break;
        }
        case 0x000c6768u: { /* 0x60 spheres, each with a span */
            uint32_t saved = g_polygon_span_index;

            EF_U32(0x00159074u) = (uint16_t)read_word(&cursor);
            do {
                g_polygon_span_index = (uint16_t)read_word(&cursor);
                draw_sphere(&cursor);
            } while (--EF_U32(0x00159074u) != 0u);
            g_polygon_span_index = saved;
            break;
        }
        case 0x000c6847u: { /* 0x5e disc in the parameter colours */
            uint32_t saved = g_polygon_span_index;
            uint32_t p = cursor;

            g_renderer_colour = EF_U8(PARAMETER_TABLE);
            g_polygon_span_index = EF_U8(PARAMETER_TABLE + 1u);
            draw_object_disc_c680b(&p);
            cursor = p;
            g_polygon_span_index = saved;
            break;
        }
        case 0x000c687cu: cursor += 14u; break; /* 0x1e */
        case 0x000c687eu: cursor += 12u; break; /* 0x06 */
        case 0x000c6b24u: run_displaced_substream(&cursor); break;  /* 0x2d */
        case 0x000c6b80u: run_transformed_substream(&cursor); break; /* 0x49 */

        case 0x000c6e68u: { /* 0x30 translation = object position * unit */
            int32_t unit = read_word(&cursor);

            if ((g_renderer_global_shape_active & 1u) == 0u) {
                int32_t x = scale_or_abort(EF_S32(0x000c6e78u), unit);
                int32_t y = scale_or_abort(EF_S32(0x000c6e7du), unit);
                int32_t z = scale_or_abort(EF_S32(0x000c6e82u), unit);

                translation_scale = (float)unit;
                g_renderer_translate_x_operand = (uint32_t)x;
                g_renderer_translate_y_operand = (uint32_t)y;
                g_renderer_detail_operand = (uint32_t)z;
            }
            break;
        }
        case 0x000c6ec0u: { /* 0x36 translation *= word */
            int32_t unit = read_word(&cursor);
            int32_t x = scale_or_abort((int32_t)g_renderer_translate_x_operand, unit);
            int32_t y = scale_or_abort((int32_t)g_renderer_translate_y_operand, unit);
            int32_t z = scale_or_abort((int32_t)g_renderer_detail_operand, unit);

            translation_scale *= (float)unit;
            g_renderer_translate_x_operand = (uint32_t)x;
            g_renderer_translate_y_operand = (uint32_t)y;
            g_renderer_detail_operand = (uint32_t)z;
            break;
        }
        case 0x000c6f10u: { /* 0x37 translation = object position / word */
            int32_t unit = read_word(&cursor);

            translation_scale = 1.0f / (float)unit;
            g_renderer_translate_x_operand = (uint32_t)(EF_S32(0x000c6f16u) / unit);
            g_renderer_translate_y_operand = (uint32_t)(EF_S32(0x000c6f23u) / unit);
            g_renderer_detail_operand = (uint32_t)(EF_S32(0x000c6f30u) / unit);
            break;
        }
        case 0x000c6f48u: fetch_vertex_shades(&cursor, 3u); break; /* 0x4c */
        case 0x000c6f6cu: fetch_vertex_shades(&cursor, 4u); break; /* 0x4e */
        case 0x000c6f94u: { /* 0x31 per-vertex colours */
            uint32_t count = (uint16_t)read_word(&cursor), i;

            for (i = 0; i < count; i++)
                EF_U32(0x0015977cu + i * 4u) = (uint16_t)read_word(&cursor);
            break;
        }
        case 0x000c6fb4u: draw_hooked_polygon(&cursor, 0x00159174u, 3u); break; /* 0x4d */
        case 0x000c6fccu: draw_hooked_polygon(&cursor, 0x00159174u, 4u); break; /* 0x4f */
        case 0x000c6fe4u: draw_hooked_polygon(&cursor, 0x00159174u, 0u); break; /* 0x32 */
        case 0x000c6ce8u: fetch_polygon_uv(&cursor); break;                       /* 0x2e, 0x47 */
        case 0x000c6d48u: {
            uint32_t count = (uint16_t)read_word(&cursor);

            select_depth_shade(mean_vertex_depth(cursor, count));
            run_polygon_hook_at(EF_U32(0x00159180u), &cursor, count);
            break;
        }
        case 0x000c6d64u: draw_hooked_polygon(&cursor, 0x00159180u, 0u); break; /* 0x2f */
        case 0x000c6d7cu: draw_hooked_polygon(&cursor, 0x00159184u, 0u); break; /* 0x88 */
        case 0x000c6d94u: draw_hooked_polygon(&cursor, 0x00159188u, 0u); break; /* 0x8e */
        case 0x000c6db7u: /* 0x8b */
            g_texture_shade_page = g_texture_remap_base;
            break;
        case 0x000c6de0u: /* 0x8c */
            g_texture_shade_page = g_texture_remap_base + 0x8000u;
            break;
        case 0x000c6dfcu: { /* 0x8d afterburner polygon */
            uint32_t count = (uint16_t)read_word(&cursor);

            run_polygon_hook_at(0x000d2c84u, &cursor, count);
            break;
        }
        case 0x000c6e14u: copy_four_dwords_15b87c(); break;     /* 0x8f */
        case 0x000c6e28u: set_resource_addresses_d1f88(); break; /* 0x90 */
        case 0x000c6e3cu: /* 0x89 textured polygon on a shade page */
            g_texture_shade_page = ((uint32_t)(uint16_t)read_word(&cursor) << 8)
                + g_texture_remap_base;
            draw_hooked_polygon(&cursor, 0x00159180u, 0u);
            break;

        case 0x000c8a1cu: case 0x000c8a23u: case 0x000c8a2au: { /* 0x80..0x82 */
            uint32_t count = handler == 0x000c8a1cu ? 3u : handler == 0x000c8a23u ? 4u : 0u;

            g_renderer_shade_mode += 4u;
            draw_hooked_polygon(&cursor, 0x00159174u, count);
            g_renderer_shade_mode -= 4u;
            break;
        }
        case 0x000c8a50u: { /* 0x83 use a portion of the texture page */
            uint32_t u_mask, v_mask, index_mask;

            EF_U32(0x00158f10u) = (uint32_t)(int32_t)read_word(&cursor);
            EF_U32(0x00158f14u) = (uint32_t)(int32_t)read_word(&cursor);
            u_mask = (((uint32_t)(int32_t)read_word(&cursor) - 1u) << 16) | 0xffffu;
            v_mask = (((uint32_t)(int32_t)read_word(&cursor) - 1u) << 16) | 0xffffu;
            g_masked_texture_u_mask = u_mask;
            g_masked_texture_v_mask = v_mask;
            index_mask = ((v_mask >> 8) & 0xffffff00u) | ((u_mask >> 16) & 0xffu);
            g_affine_texture_index_mask = index_mask;
            g_texture_coordinate_mask = index_mask | 0xffff0000u;
            g_renderer_fixed_texture_mode = 0u;
            break;
        }
        case 0x000c8ac0u: /* 0x84 use the whole texture page */
            g_renderer_fixed_texture_mode = 7u;
            EF_U32(0x00158f10u) = 0u;
            EF_U32(0x00158f14u) = 0u;
            g_masked_texture_u_mask = 0x00ffffffu;
            g_masked_texture_v_mask = 0x00ffffffu;
            g_affine_texture_index_mask = 0x0000ffffu;
            g_texture_coordinate_mask = 0xffffffffu;
            break;
        case 0x000c8b14u: /* 0x85 colour offset from a parameter */
            operand = (uint16_t)read_word(&cursor);
            g_colour_offset = EF_U8(PARAMETER_TABLE + (uint8_t)operand);
            break;

        case 0x000c706cu: draw_point(&cursor, 0x000fc894u); break;            /* 0x33 */
        case 0x000c7120u: draw_point(&cursor, 0x000fc898u); break;            /* 0x34 */
        case 0x000c6ffcu: draw_effect_point(&cursor, 0x000fc894u, 1); break;  /* 0x95 */
        case 0x000c70b0u: draw_effect_point(&cursor, 0x000fc898u, 0); break;  /* 0x96 */
        case 0x000c7164u: { /* 0x35 skip the next word if the origin is outside */
            uint16_t margin = (uint16_t)read_word(&cursor);

            if (point_in_view_volume_ceb40(margin,
                                           (int32_t)g_renderer_detail_operand, (int32_t)g_renderer_translate_y_operand,
                                           (int32_t)g_renderer_translate_x_operand) & 1u)
                cursor += 2u;
            break;
        }
        case 0x000c71c8u: draw_quad_curves(&cursor); break; /* 0x38 */
        case 0x000c71a0u: { /* 0x3e disc with a span */
            uint32_t saved = g_polygon_span_index;

            g_polygon_span_index = (uint16_t)read_word(&cursor);
            draw_quad_curves(&cursor);
            g_polygon_span_index = saved;
            break;
        }

        case 0x000c8304u: run_facing_submesh(&cursor, 0); break; /* 0x4b */
        case 0x000c841cu: run_facing_submesh(&cursor, 1); break; /* 0x91 */
        case 0x000c853cu: { /* 0x79 substream into the free-slot polygon list */
            uint32_t saved = g_object_polygon_hook;

            EF_U16(0x00159142u) = (uint16_t)read_word(&cursor);
            g_object_polygon_hook = 0x000fd2b4u;
            set_pointer_fd371();
            shape_stream_run(relative_target(cursor));
            fill_free_slots_fd3ce();
            g_object_polygon_hook = saved;
            cursor += 2u;
            break;
        }
        case 0x000c857cu: case 0x000c85ecu: { /* 0x7a / 0x7b, 0x93 */
            static const ef_addr32 slots[4] = { 0x0015917cu, 0x00159178u, 0x00159180u, 0x00159188u };
            uint32_t values[4];
            uint32_t textured = handler == 0x000c857cu ? 0x000d27c4u : 0x000d2fb0u;

            values[0] = values[1] = values[2] = textured;
            values[3] = handler == 0x000c857cu ? 0x000d2e88u : 0x000d321cu;
            run_with_hooks(&cursor, slots, values, 4u, !default_colour_target());
            break;
        }
        case 0x000c865cu: /* 0x94 effect substream */
            if (EF_U8(0x00159148u) == 1u) {
                static const ef_addr32 slots[5] = { 0x00159174u, 0x00159180u, 0x00159184u,
                                                    0x00159188u, 0x00159168u };
                static const uint32_t values[5] = { 0x000d33c0u, 0x000d33c0u, 0x000d33c0u,
                                                    0x000d33c0u, 0x000d33c0u };
                int replace = !default_colour_target();

                g_span_probe_colour = (uint16_t)read_word(&cursor);
                run_with_hooks(&cursor, slots, values, 5u, replace);
            } else {
                cursor += 2u;
                shape_stream_run(relative_target(cursor));
                cursor += 2u;
            }
            break;
        case 0x000c8720u: { /* 0x8a substream with a view shift */
            int32_t a = EF_S16(cursor), b = EF_S16(cursor + 2u);

            set_view_shift_dc334((uint32_t)b, (uint32_t)a);
            shape_stream_run(relative_target(cursor + 4u));
            set_view_shift_dc334((uint32_t)-b, (uint32_t)-a);
            cursor += 6u;
            break;
        }
        case 0x000c875cu: { /* 0x7c substream through the object list */
            static const ef_addr32 slots[6] = { 0x0015917cu, 0x00159178u, 0x00159180u,
                                                0x00159170u, 0x0015916cu, 0x00159174u };
            static const uint32_t values[6] = { 0x000d28e0u, 0x000d28e0u, 0x000d28e0u,
                                                0x000d2584u, 0x000d2584u, 0x000d2584u };

            run_with_hooks(&cursor, slots, values, 6u, 1);
            break;
        }
        case 0x000c880cu: draw_offset_quad_curves(&cursor); break; /* 0x7d */
        case 0x000c87e4u: { /* 0x7e */
            uint32_t saved = g_polygon_span_index;

            g_polygon_span_index = (uint16_t)read_word(&cursor);
            draw_offset_quad_curves(&cursor);
            g_polygon_span_index = saved;
            break;
        }
        case 0x000c8c0cu: /* 0x87 substream on the renderer's page */
            select_page_e3c6c(g_renderer_page_selector);
            shape_stream_run(relative_target(cursor));
            cursor += 2u;
            set_pointer_e3c60();
            break;

        case 0x000c800cu: { /* 0x76 substream recoloured by depth */
            static const ef_addr32 slots[6] = { 0x00159158u, 0x0015915cu, 0x0015b434u,
                                                0x0015b438u, 0x0015b43cu, 0x0015b32cu };
            static const uint32_t values[6] = { 0x000c6480u, 0x000c6482u, 0x000c6624u,
                                                0x000c66b4u, 0x000c6744u, 0x000c6d48u };

            run_with_hooks(&cursor, slots, values, 6u, 1);
            break;
        }
        case 0x000c80a8u: { /* substream gouraud shaded by vertex depth */
            static const ef_addr32 slots[10] = { 0x00159158u, 0x0015915cu, 0x0015b434u,
                                                 0x0015b438u, 0x0015b43cu, 0x0015b32cu,
                                                 0x00159168u, 0x0015907cu, 0x00159160u,
                                                 0x00159164u };
            uint32_t values[10];

            values[0] = 0x000c649cu;
            values[1] = 0x000c649eu;
            values[2] = 0x000c6624u;
            values[3] = 0x000c66b4u;
            values[4] = 0x000c6744u;
            values[5] = 0x000c6d48u;
            values[6] = g_object_polygon_hook == g_polygon_hook
                      ? EF_U32(0x0015916cu) : EF_U32(0x00159170u);
            values[7] = g_renderer_shade_mode + 8u;
            values[8] = EF_U32(0x0015916cu);
            values[9] = EF_U32(0x00159170u);
            run_with_hooks(&cursor, slots, values, 10u, 1);
            break;
        }
        case 0x000c81b0u: { /* load the transform from a pointer */
            ef_addr32 matrix = EF_U32(cursor);
            unsigned i;

            for (i = 0; i < 9u; i++)
                EF_U32(0x00159108u + i * 4u) = EF_U32(matrix + i * 4u);
            cursor += 0x12u;
            break;
        }
        case 0x000c8208u: { /* substream with a transform from a pointer */
            ef_addr32 matrix = EF_U32(cursor);
            uint32_t saved[9];
            unsigned i;

            for (i = 0; i < 9u; i++) {
                saved[i] = EF_U32(0x00159108u + i * 4u);
                EF_U32(0x00159108u + i * 4u) = EF_U32(matrix + i * 4u);
            }
            cursor += 0x12u;
            shape_stream_run(relative_target(cursor));
            cursor += 2u;
            for (i = 0; i < 9u; i++)
                EF_U32(0x00159108u + i * 4u) = saved[i];
            break;
        }

        case 0x000c69b0u: /* 0x52 noise widths */
            EF_U8(0x0015af88u) = (uint8_t)read_word(&cursor);
            EF_U8(0x0015af89u) = (uint8_t)read_word(&cursor);
            EF_U8(0x0015af8au) = (uint8_t)read_word(&cursor);
            break;
        case 0x000c69d4u: write_noisy_vertices(&cursor); break; /* 0x53 */

        default:
            guest_callptr0_x(handler);
            return;
        }
    }
}

/* The jump at the end of 0xc4565: run a stream that belongs to no object. */
void run_placed_stream(ef_addr32 cursor)
{
    run_object_stream_guarded(cursor, shape_stream_run);
}

/* 0xc4824: store the object position into the immediates of the handlers
 * that translate by it (0xc8c3c, 0xc6e74 and 0xc6f14). */
void patch_object_position_c4824(uint32_t index)
{
    uint32_t x = EF_U32(OBJECT_X + index * 4u);
    uint32_t y = EF_U32(OBJECT_Y + index * 4u);
    uint32_t z = EF_U32(OBJECT_Z + index * 4u);

    g_renderer_translate_x_operand = x; EF_U32(0x000c6e78u) = x; EF_U32(0x000c6f16u) = x;
    g_renderer_translate_y_operand = y; EF_U32(0x000c6e7du) = y; EF_U32(0x000c6f23u) = y;
    g_renderer_detail_operand = z; EF_U32(0x000c6e82u) = z; EF_U32(0x000c6f30u) = z;
}

static void begin_object_stream(uint32_t index)
{
    g_shape_object_flags = EF_U8(OBJECT_FLAGS + index);
    /* The original loads only AX. Its upper half is zero on every path
     * except after 0xfceb4 in rotated objects; readers use the low word. */
    g_renderer_page_selector = EF_U16(OBJECT_PAGE + index * 2u);
    select_shade_table_c47e0(index);
    patch_object_position_c4824(index);
    g_object_polygon_hook = g_polygon_hook;
    EF_U32(0x00159174u) = EF_U32(0x0015916cu);
    EF_U32(0x00159180u) = EF_U32(0x00159178u);
}

/* 0xc559d: an unrotated object uses the view matrix as its transform. */
static void run_object_stream_unrotated(uint32_t index, ef_addr32 cursor)
{
    uint32_t i;

    begin_object_stream(index);
    for (i = 0; i < 9u; i++)
        EF_U32(0x00159108u + i * 4u) = EF_U32(0x001590c0u + i * 4u);
    run_object_stream_guarded(cursor + 2u, shape_stream_run);
}

/* 0xc56cb: an object with angles gets view * rotation. */
static void run_object_stream_rotated(uint32_t index, ef_addr32 cursor)
{
    uint32_t x = EF_U16(OBJECT_ANGLE_X + index * 2u);
    uint32_t y = EF_U16(OBJECT_ANGLE_Y + index * 2u);
    uint32_t z = EF_U16(OBJECT_ANGLE_Z + index * 2u);

    if ((x | y | z) == 0u) {
        run_object_stream_unrotated(index, cursor);
        return;
    }
    build_rotation_matrix_fcd20(x, y, z);
    matrix_mul_transposed_fceb4(0x001590c0u, 0x001590e4u, 0x00159108u);
    begin_object_stream(index);
    run_object_stream_guarded(cursor + 2u, shape_stream_run);
}

/* The 0x15b268 hook (stdcall X, Z) sets the axis vector at 0x15b258:
 * 0xc58cc resets it to the vertical, 0xe7f60 takes the terrain normal. */
static void call_axis_hook(uint32_t x, uint32_t z)
{
    ef_addr32 hook = EF_U32(0x0015b268u);

    switch (hook) {
    case 0x000c58ccu: set_vertical_axis(z, x); break;
    case 0x000e7f60u: project_position_e7f60(z, x); break;
    default: guest_callptr0_x(hook); break;
    }
}

/* 0xc58f2: the Q15 matrix I - v v^T of the axis vector v at 0x15b258,
 * stored row by row at 0x15b210. */
static void build_axis_matrix(void)
{
    int32_t v[3];
    uint32_t row, column;

    v[0] = EF_S32(0x0015b258u);
    v[1] = EF_S32(0x0015b25cu);
    v[2] = EF_S32(0x0015b260u);
    for (row = 0; row < 3u; row++)
        for (column = 0; column < 3u; column++) {
            int32_t product = (int32_t)((uint32_t)v[row] * (uint32_t)v[column]) >> 15;
            int32_t value = -product + (row == column ? 0x7fff : 0);

            EF_S32(0x0015b210u + (row * 3u + column) * 4u) = value;
        }
}

static void run_axis_object_detail(ef_addr32 cursor)
{
    shape_stream_run(cursor);
    install_graphics_dispatch_c448b();
    g_polygon_span_index = 0xffffffffu;
}

/* 0xc57e7: an object aligned to the axis vector gets
 * view * (rotation * axis << 9), with the renderer tables of the screen
 * pair at 0x15b264 while its stream runs. */
static void run_object_stream_axis(uint32_t index, ef_addr32 cursor)
{
    uint32_t i;

    build_rotation_matrix_fcd20(EF_U16(OBJECT_ANGLE_X + index * 2u),
                                EF_U16(OBJECT_ANGLE_Y + index * 2u),
                                EF_U16(OBJECT_ANGLE_Z + index * 2u));
    call_axis_hook(EF_U32(OBJECT_X + index * 4u), EF_U32(OBJECT_Z + index * 4u));
    build_axis_matrix();
    for (i = 0; i < 9u; i++)
        EF_U32(0x0015b210u + i * 4u) <<= 9;
    matrix_mul_fcffb(0x001590e4u, 0x0015b210u, 0x0015b234u);
    matrix_mul_transposed_fceb4(0x001590c0u, 0x0015b234u, 0x00159108u);
    g_shape_object_flags = EF_U8(OBJECT_FLAGS + index);
    g_renderer_page_selector = EF_U16(OBJECT_PAGE + index * 2u);
    select_shade_table_c47e0(index);
    patch_object_position_c4824(index);
    g_polygon_span_index = EF_S16(0x0015b264u);
    setup_renderer_tables_c4412(EF_U16(0x0015b266u));
    g_object_polygon_hook = g_polygon_hook;
    EF_U32(0x00159174u) = EF_U32(0x0015916cu);
    EF_U32(0x00159180u) = EF_U32(0x00159178u);
    run_object_stream_guarded(cursor + 2u, run_axis_object_detail);
}

/* 0xc59da and 0xc5a54: a distant object is a single dot in its first
 * colour, drawn through the point hooks 0xfc898 and 0xfc894. The second
 * form accepts points on the right and bottom clip edges. The video mode
 * patches the shift counts of both forms (0xdc34e). */
static void draw_object_dot(uint32_t index, ef_addr32 cursor, int inclusive)
{
    uint32_t shift_x = EF_U8(inclusive ? 0x000c5a77u : 0x000c59fdu) & 31u;
    uint32_t shift_y = EF_U8(inclusive ? 0x000c5aa3u : 0x000c5a29u) & 31u;
    uint8_t colour;
    int16_t depth, x, y;

    select_shade_table_c47e0(index);
    colour = EF_U8(g_texture_shade_page + EF_U8(cursor));
    depth = EF_S16(OBJECT_Z + index * 4u + 2u);
    if (depth <= 0x10)
        return;
    x = (int16_t)((int16_t)((EF_S32(OBJECT_X + index * 4u) >> shift_x) / depth)
        + EF_S16(0x0015bdb8u));
    if (inclusive ? x > EF_S16(0x0015bdc4u) : x >= EF_S16(0x0015bdc4u))
        return;
    if (x < EF_S16(0x0015bdc0u))
        return;
    y = (int16_t)((int16_t)((EF_S32(OBJECT_Y + index * 4u) >> shift_y) / depth)
        + EF_S16(0x0015bdbcu));
    if (inclusive ? y > EF_S16(0x0015bdccu) : y >= EF_S16(0x0015bdccu))
        return;
    if (y < EF_S16(0x0015bdc8u))
        return;
    guest_callptr_point_x(EF_U32(inclusive ? 0x000fc894u : 0x000fc898u),
                          (uint16_t)x, (uint16_t)y, colour);
}

/* 0xc5551 and 0xc5681. Look up the object's shape, pick the detail level
 * for its distance and continue through the type's table (0xc558b or
 * 0xc56bb) by the level's continuation offset. */
static void render_object_stream(uint32_t index, ef_addr32 continuations)
{
    ef_addr32 cursor = lookup_id_b3f58((int16_t)EF_U16(OBJECT_IDENTIFIER + index * 2u));
    int16_t detail = (int16_t)fetch_scaled_value_c54ef(index);
    uint16_t limit = (uint16_t)read_word(&cursor);
    ef_addr32 next;

    if (detail < (int16_t)limit)
        return;
    do
        limit = (uint16_t)read_word(&cursor);
    while (detail > (int16_t)limit);
    next = EF_U32(continuations + EF_U16(cursor + 0x0eu));
    cursor += EF_U16(cursor + 0x1eu) + 0x1eu;
    switch (next) {
    case 0x000c559du: run_object_stream_unrotated(index, cursor); break;
    case 0x000c56cbu: run_object_stream_rotated(index, cursor); break;
    case 0x000c57e7u: run_object_stream_axis(index, cursor); break;
    case 0x000c59dau: draw_object_dot(index, cursor, 0); break;
    case 0x000c5a54u: draw_object_dot(index, cursor, 1); break;
    default: guest_callptr0_x(next); break;
    }
}

void render_object_stream_a_c5551(uint32_t index)
{
    render_object_stream(index, 0x000c558bu);
}

void render_object_stream_b_c5681(uint32_t index)
{
    render_object_stream(index, 0x000c56bbu);
}

/* 0xc579d, the drawing half of 0xc5764 (continuations at 0xc57d7). */
void render_object_stream_c_c579d(uint32_t index)
{
    render_object_stream(index, 0x000c57d7u);
}

#endif
