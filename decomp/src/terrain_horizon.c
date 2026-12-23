/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* Terrain projection keeps the setup and draw callbacks in guest slots. */
enum {
    COPY_SHADES = 0xd7c40,
    MIX_SHADES = 0xd7cb8,
    COPY_LAST_SHADES = 0xd8168,
    MIX_LAST_SHADES = 0xd7e94,
    CLIP_COPY_SHADE = 0xd8220,
    CLIP_MIX_SHADE = 0xd7f0c,
    PROJECT_CORNERS = 0xd83b8,
    RESCALE_CORNERS = 0xd849c,
    PROJECT_SWAPPED_CORNERS = 0xd8528,
    RESCALE_SWAPPED_CORNERS = 0xd8610
};

typedef struct {
    int16_t x;
    int16_t y;
} ef_horizon_vertex;

typedef struct {
    uint16_t index;
    uint16_t count;
    ef_horizon_vertex vertices[5];
} ef_horizon_clip_polygon;

EF_STATIC_ASSERT(horizon_vertex_y, offsetof(ef_horizon_vertex, y) == 2);
EF_STATIC_ASSERT(horizon_vertex_size, sizeof(ef_horizon_vertex) == 4);
EF_STATIC_ASSERT(horizon_clip_count, offsetof(ef_horizon_clip_polygon, count) == 2);
EF_STATIC_ASSERT(horizon_clip_vertices, offsetof(ef_horizon_clip_polygon, vertices) == 4);
EF_STATIC_ASSERT(horizon_clip_size, sizeof(ef_horizon_clip_polygon) == 24);

#ifdef EF_DECOMP_NATIVE
#define g_horizon_corners (*(ef_horizon_vertex (*)[4])ef_guest_memory_ptr(0x0015baf2u))
#define g_horizon_clip_polygon (*(ef_horizon_clip_polygon *)ef_guest_memory_ptr(0x0015bb16u))
#else
extern ef_horizon_vertex g_horizon_corners[4];
extern ef_horizon_clip_polygon g_horizon_clip_polygon;
#endif

static int32_t project_horizon_rise(int32_t x)
{
    /* The original IMUL keeps the low 32 bits before signed division. */
    return (int32_t)((uint32_t)x * (uint32_t)g_horizon_slope_sine) /
           g_horizon_slope_cosine;
}

/* 0xd83b8. Build the near and far edges of the horizon polygon. */
int32_t project_horizon_corners(void)
{
    int32_t right = (int32_t)g_view_clip_right;
    int32_t edge = (int32_t)(g_view_clip_right + 1u);
    int32_t bias = (5 * (int32_t)g_horizon_slope_cosine) >> 15;
    int32_t far_x = g_horizon_far_point[0];
    int32_t far_y = g_horizon_far_point[1];
    int32_t near_x = g_horizon_near_point[0];
    int32_t near_y = g_horizon_near_point[1];
    int32_t last_y;

    g_horizon_corners[0].x = 0;
    g_horizon_corners[1].x = (int16_t)right;
    g_horizon_corners[2].x = (int16_t)right;
    g_horizon_corners[3].x = 0;
    g_horizon_corners[0].y = (int16_t)(far_y + project_horizon_rise(far_x) - bias);
    g_horizon_corners[1].y = (int16_t)(far_y -
        project_horizon_rise((int32_t)((uint32_t)edge - far_x)) - bias);
    g_horizon_corners[2].y = (int16_t)(near_y -
        project_horizon_rise((int32_t)((uint32_t)edge - near_x)) - bias);
    last_y = near_y + project_horizon_rise(near_x) - bias;
    g_horizon_corners[3].y = (int16_t)last_y;
    return last_y;
}

/* 0xd849c. Reuse the preceding far edge as the next band's near edge. */
int32_t rescale_horizon_corners(void)
{
    int32_t far_x = g_horizon_far_point[0];
    int32_t far_y = g_horizon_far_point[1];
    int32_t bias = (5 * (int32_t)g_horizon_slope_cosine) >> 15;
    int32_t right_rise;

    g_horizon_corners[3].y = g_horizon_corners[0].y;
    g_horizon_corners[2].y = g_horizon_corners[1].y;
    g_horizon_corners[0].y = (int16_t)(far_y + project_horizon_rise(far_x) - bias);
    right_rise = project_horizon_rise((int32_t)(g_view_clip_right + 1u - far_x));
    g_horizon_corners[1].y = (int16_t)(far_y - right_rise - bias);
    return right_rise;
}

/* 0xd8168. Submit the current horizon polygon. */
void draw_horizon_last_quad(void)
{
    render_terrain_quad(ef_guest_address(&g_terrain_current_quad_index));
}

/* 0xd8220. Submit the band and fill the gap down to the viewport edge. */
void draw_horizon_clipped_quad(void)
{
    ef_horizon_vertex right;
    ef_horizon_vertex left;
    int32_t bottom;
    int32_t top;
    int32_t clip_right;
    int32_t clip_left;

    draw_horizon_last_quad();
    bottom = (int32_t)g_view_clip_bottom;
    right = g_horizon_corners[2];
    left = g_horizon_corners[3];
    if (right.y > bottom && left.y > bottom)
        return;

    top = (int32_t)g_view_clip_top;
    clip_right = (int32_t)g_view_clip_right;
    clip_left = (int32_t)g_view_clip_left;
    g_horizon_clip_polygon.index = g_terrain_current_quad_index;
    g_horizon_clip_polygon.count = 4;
    g_horizon_clip_polygon.vertices[0] = left;
    g_horizon_clip_polygon.vertices[1] = right;
    g_horizon_clip_polygon.vertices[2].x = (int16_t)(right.x < clip_right ?
                                                    right.x : clip_right);
    g_horizon_clip_polygon.vertices[2].y = (int16_t)(right.y > bottom ?
                                                    right.y : bottom);
    g_horizon_clip_polygon.vertices[3].x = (int16_t)(left.x < clip_left ?
                                                    left.x : clip_left);
    g_horizon_clip_polygon.vertices[3].y = (int16_t)(left.y > bottom ?
                                                    left.y : bottom);
    if (left.x > clip_left) {
        g_horizon_clip_polygon.vertices[4].x = (int16_t)clip_left;
        g_horizon_clip_polygon.vertices[4].y = (int16_t)(left.y < top ? left.y : top);
        g_horizon_clip_polygon.count = 5;
    }
    render_terrain_quad(ef_guest_address(&g_horizon_clip_polygon));
}

static int32_t prepare_horizon(uint16_t heading, int quad_shades)
{
    uint16_t index = heading >> 3;
    int swap_axes = (heading >= 0x2000u && heading <= 0x6000u) ||
                    (heading >= 0xa000u && heading <= 0xe000u);

    if ((int16_t)(heading + 0x6000u) < 0) {
        g_horizon_draw_quad = MIX_SHADES;
        g_horizon_draw_last_quad = MIX_LAST_SHADES;
        g_horizon_clip_quad = CLIP_MIX_SHADE;
    } else {
        g_horizon_draw_quad = COPY_SHADES;
        g_horizon_draw_last_quad = COPY_LAST_SHADES;
        g_horizon_clip_quad = CLIP_COPY_SHADE;
    }

    int32_t depth;

    if (quad_shades)
        g_terrain_reverse_quad_shades = heading >= 0x2000u && heading <= 0xa000u;
    init_horizon_texture();
    depth = (int16_t)(0u - (uint16_t)g_horizon_height) >> 2;
    g_terrain_current_quad_index = 0xe0;
    g_horizon_slope_sine = g_sine_table[index];
    g_horizon_slope_cosine = g_tactical_cosine_table[index];
    g_horizon_project_corners = PROJECT_CORNERS;
    g_horizon_rescale_corners = RESCALE_CORNERS;

    if (swap_axes) {
        int16_t sine = g_horizon_slope_sine;

        g_horizon_slope_sine = g_horizon_slope_cosine;
        g_horizon_slope_cosine = sine;
        g_horizon_project_corners = PROJECT_SWAPPED_CORNERS;
        g_horizon_rescale_corners = RESCALE_SWAPPED_CORNERS;
    }
    return depth > 100 ? depth : 100;
}

static void draw_horizon_quad(int32_t x, int32_t y)
{
    pair_word_dc5a9(x, y, ef_guest_address(g_horizon_far_point));
    guest_callptr0_x(g_horizon_rescale_corners);
    guest_callptr0_x(g_horizon_draw_quad);
}

static void draw_horizon_bands(int32_t pitch, int32_t depth)
{
    int32_t next_depth;

    if (pitch < -0x6000) {
        pair_word_dc5a9(16, depth, ef_guest_address(g_horizon_near_point));
        guest_callptr0_x(g_horizon_project_corners);
        return;
    }

    g_horizon_band_flag = 0;
    pair_word_dc5a9(16, depth, ef_guest_address(g_horizon_near_point));
    pair_word_dc5a9(5000 - g_horizon_clip_distance, depth,
                    ef_guest_address(g_horizon_far_point));
    guest_callptr0_x(g_horizon_project_corners);

    g_terrain_current_quad_index = 0xf0;
    pair_word_dc5a9(5000, (int16_t)(depth - 50) - 114,
                    ef_guest_address(g_horizon_far_point));
    g_terrain_previous_quad_index = g_terrain_current_quad_index;
    if (pitch < -10000) {
        guest_callptr0_x(g_horizon_rescale_corners);
        guest_callptr0_x(g_horizon_draw_last_quad);
        return;
    }

    next_depth = (int16_t)(depth + 350);
    g_terrain_current_quad_index = 0xf2;
    draw_horizon_quad(0x25c2, next_depth - 0x9c4);

    g_terrain_current_quad_index = 0xfb;
    pair_word_dc5a9(0x3562, next_depth - 0x1d76,
                    ef_guest_address(g_horizon_far_point));
    ++g_terrain_current_quad_index;
    guest_callptr0_x(g_horizon_rescale_corners);
    guest_callptr0_x(g_horizon_draw_quad);

    if (next_depth < -10000)
        return;

    ++g_terrain_current_quad_index;
    draw_horizon_quad(0x30dd, next_depth - 0x271d);
    if (next_depth < -13000)
        return;

    pair_word_dc5a9(0x29b3, next_depth - 0x332a,
                    ef_guest_address(g_horizon_far_point));
    ++g_terrain_current_quad_index;
    guest_callptr0_x(g_horizon_rescale_corners);
    guest_callptr0_x(g_horizon_draw_quad);

    if (next_depth < -16000)
        return;

    draw_horizon_quad(0x20, next_depth - 15000);
    if (pitch > 0x2680)
        draw_horizon_quad(-8000, next_depth - 15000);
}

static void fill_horizon(uint32_t colour)
{
    fill_rect_ceccc(colour, g_view_clip_left, g_view_clip_top,
                    g_view_clip_right, g_view_clip_bottom);
    if (g_horizon_overlay)
        guest_callptr0_x(g_horizon_overlay);
}

/* 0xd8fd8, 1243 bytes. Fill the horizon solid when it is off-screen,
 * otherwise draw the shaded bands with their quadrant-specific callbacks. */
void draw_terrain_horizon_d8fd8(uint32_t pitch_bits, uint32_t heading_bits)
{
    int16_t pitch = (int16_t)pitch_bits;
    uint16_t heading = (uint16_t)heading_bits;
    int32_t depth;

    if (pitch <= -0x4000 || pitch >= 0x4000) {
        pitch = (int16_t)(0x8000u - (uint16_t)pitch);
        heading ^= 0x8000u;
    }

    patch_rotation_immediates_dc519(heading, (uint16_t)pitch);
    if (pitch > 0x3000 || pitch < -0x3000) {
        fill_horizon(pitch > 0 ? 0xfd : 0xe1);
        return;
    }

    depth = prepare_horizon(heading, 1);

    draw_horizon_bands(pitch, depth);
    if (g_horizon_overlay)
        guest_callptr0_x(g_horizon_overlay);
    if (pitch > 0x1aa0)
        return;

    pair_word_dc5a9(16, depth, ef_guest_address(g_horizon_near_point));
    g_terrain_current_quad_index = 0xe2;
    g_terrain_previous_quad_index = 0xe0;
    pair_word_dc5a9(4000 - depth / 4, depth,
                    ef_guest_address(g_horizon_far_point));
    guest_callptr0_x(g_horizon_project_corners);
    guest_callptr0_x(g_horizon_clip_quad);

    g_terrain_current_quad_index = 0xef;
    pair_word_dc5a9(6000, depth, ef_guest_address(g_horizon_far_point));
    guest_callptr0_x(g_horizon_rescale_corners);
    guest_callptr0_x(g_horizon_draw_last_quad);
}


typedef struct {
    int16_t x;
    int16_t depth_offset;
} ef_horizon_band;

static const ef_horizon_band distant_bands[] = {
    {0x55db, 0x3ac}, {0x55cb, 0x4f6}, {0x55ad, 0x6b2},
    {0x5576, 0x90b}, {0x5512, 0xc2f}, {0x545b, 0x1066},
    {0x5311, 0x1606}, {0x50ba, 0x1d76}
};

static void draw_distant_bands(int32_t pitch, int32_t depth)
{
    int32_t next_depth;
    unsigned i;

    pair_word_dc5a9(16, depth, ef_guest_address(g_horizon_near_point));
    pair_word_dc5a9(0x4b32 - g_horizon_clip_distance, depth,
                    ef_guest_address(g_horizon_far_point));
    guest_callptr0_x(g_horizon_project_corners);

    g_terrain_current_quad_index = 0xef;
    pair_word_dc5a9(21999, (int16_t)(depth - 50) - 114,
                    ef_guest_address(g_horizon_far_point));
    g_terrain_current_quad_index = 0xf0;
    guest_callptr0_x(g_horizon_rescale_corners);
    guest_callptr0_x(g_horizon_draw_last_quad);
    if (pitch < -10000)
        return;

    next_depth = (int16_t)(depth + 350);
    pair_word_dc5a9(0x55ee, next_depth - 0x2ba,
                    ef_guest_address(g_horizon_far_point));
    ++g_terrain_current_quad_index;
    guest_callptr0_x(g_horizon_rescale_corners);
    guest_callptr0_x(g_horizon_draw_last_quad);

    for (i = 0; i < sizeof(distant_bands) / sizeof(distant_bands[0]); ++i) {
        const ef_horizon_band *band = &distant_bands[i];

        ++g_terrain_current_quad_index;
        draw_horizon_quad(band->x, next_depth - band->depth_offset);
    }

    if (next_depth < -10000)
        return;
    ++g_terrain_current_quad_index;
    draw_horizon_quad(0x4c35, next_depth - 0x271d);

    if (next_depth < -13000)
        return;
    ++g_terrain_current_quad_index;
    draw_horizon_quad(0x450b, next_depth - 0x332a);

    if (next_depth < -16000)
        return;
    draw_horizon_quad(0x3801, next_depth - 0x412e);
    draw_horizon_quad(0x2224, next_depth - 0x4edd);
    draw_horizon_quad(0x20, next_depth - 22000);
    if (pitch > 0x2680)
        draw_horizon_quad(-8000, next_depth - 22000);
}

static void draw_near_bands(int32_t depth)
{
    int band;

    pair_word_dc5a9(16, depth, ef_guest_address(g_horizon_near_point));
    g_terrain_current_quad_index = 0xe0;
    pair_word_dc5a9(1375 - g_horizon_clip_distance, depth,
                    ef_guest_address(g_horizon_far_point));
    guest_callptr0_x(g_horizon_project_corners);
    guest_callptr0_x(g_horizon_clip_quad);

    for (band = 2; band <= 16; ++band) {
        if (band == 15)
            g_terrain_current_quad_index = 0xed;
        else
            ++g_terrain_current_quad_index;
        pair_word_dc5a9(1375 * band - g_horizon_clip_distance, depth,
                        ef_guest_address(g_horizon_far_point));
        guest_callptr0_x(g_horizon_rescale_corners);
        guest_callptr0_x(g_horizon_draw_last_quad);
    }

    pair_word_dc5a9(22000, depth - 50,
                    ef_guest_address(g_horizon_far_point));
    ++g_terrain_current_quad_index;
    guest_callptr0_x(g_horizon_rescale_corners);
    guest_callptr0_x(g_horizon_draw_last_quad);
}

/* 0xd86e0, 2296 bytes. Select the terrain shading path, then project
 * the distant and near colour bands. Only the upper pitch limit fills
 * the viewport in the plain-colour path. */
void draw_horizon_d86e0(uint32_t pitch_bits, uint32_t heading_bits)
{
    int16_t pitch = (int16_t)pitch_bits;
    uint16_t heading = (uint16_t)heading_bits;
    int32_t depth;

    if (g_terrain_use_quad_shades) {
        draw_terrain_horizon_d8fd8(pitch_bits, heading_bits);
        return;
    }
    if (pitch <= -0x4000 || pitch >= 0x4000) {
        pitch = (int16_t)(0x8000u - (uint16_t)pitch);
        heading ^= 0x8000u;
    }

    patch_rotation_immediates_dc519(heading, (uint16_t)pitch);
    if (pitch > 0x3000) {
        fill_horizon(0xfd);
        return;
    }

    depth = prepare_horizon(heading, 0);
    draw_distant_bands(pitch, depth);
    if (g_horizon_overlay)
        guest_callptr0_x(g_horizon_overlay);
    if (pitch <= 0x1aa0)
        draw_near_bands(depth);
}

/* 0xd7b6c, 129 bytes. Set up the quads of the horizon for the texture in
 * slot 0x15bb3e, or use the untextured ones when there is none. */
void init_horizon_texture(void)
{
    if (EF_U16(0x0015bb3eu) == 0xffff) {
        g_horizon_draw_quad = g_horizon_draw_last_quad;
        return;
    }
    g_renderer_texture_source = get_texture_slot(EF_S16(0x0015bb3eu));
    EF_U16(0x00420e80u) = 4;
    EF_U16(0x00420e8eu) = 0;
    EF_U16(0x00420e90u) = 0;
    EF_U16(0x00420e8au) = 0xff;
    EF_U16(0x00420e8cu) = 0;
    EF_U16(0x00420e86u) = 0xff;
    EF_U16(0x00420e82u) = 0;
    EF_U16(0x00420e88u) = 9;
    EF_U16(0x00420e84u) = 9;
}

/* 0xd8358, 96 bytes. Advance the wrapping position at word 0x15bb3c by delta/4. */
void advance_position_d8358(int16_t delta)
{
    int16_t limit = EF_U16(0x0015bb40u) == 0 ? 0x55f : 0xabe;
    int16_t position = (int16_t)(g_horizon_clip_distance + ((int32_t)delta >> 2));
    if (position > limit)
        position = (int16_t)(position - limit);
    if (position < 0)
        position = (int16_t)(position + limit);
    g_horizon_clip_distance = (uint16_t)position;
}
