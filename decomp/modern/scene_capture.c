/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Take the 3D scene out of the recovered renderer for the OpenGL port.
 *
 * modern/link_hooks.txt lists the functions this file replaces. The build
 * makes the recovered ones weak and keeps them callable as ef_original_*,
 * so decomp/src stays untouched and shares nothing with this file.
 *
 * Every polygon passes process_render_object_d23d8 with its vertices in
 * camera space, after the depth sort and before clipping; the 2D streams of
 * the horizon use a fixed depth of 256 there. During the world
 * pass of the mission loop the polygons are recorded there, and the
 * original runs on with its rasterizer switched off, so that the vertex
 * flags its shape streams test later stay the same. Everything else (HUD,
 * cockpit, displays) still draws into the game's frame
 * buffer, which was filled with EF_SCENE_KEY to tell it apart. */

#include "scene_capture.h"

#include <math.h>
#include <string.h>

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Render object fields. */
#define OBJECT_SPAN(o)     EF_U32((o) + 0x24u)
#define OBJECT_VERTICES(o) EF_U32((o) + 0x4cu) /* count, then pointers */

/* Vertex fields; positions are 16.16. */
#define VERTEX_X(v)     EF_S32(v)
#define VERTEX_Y(v)     EF_S32((v) + 4u)
#define VERTEX_Z(v)     EF_S32((v) + 8u)
#define VERTEX_U(v)     EF_S32((v) + 0x24u)
#define VERTEX_V(v)     EF_S32((v) + 0x28u)
#define VERTEX_SHADE(v) EF_S32((v) + 0x2cu)

#define TEXTURE_BASE    EF_U32(0x00485fa0u)
#define TEXTURE_OFFSET  EF_U32(0x00485fa4u)
#define LOGIC_COLOUR    EF_U8(0x00159138u)
#define SHADOW_REMAP    0x00164670u
#define SEE_THROUGH     0x00164770u
#define BLEND_TABLES    0x00433f34u
#define BLEND_TABLE     EF_U32(0x00160000u)
#define ROW_OFFSET(y)   EF_U32(0x00163200u + (uint32_t)(y) * 4u)
#define CENTRE_X        EF_S32(0x00164658u)
#define CENTRE_Y        EF_S32(0x0016465cu)
#define VERTEX_BYTES    0x30u
#define VERTEX_SCAN     1024u       /* vertices to search for a screen point */
#define OBJECT_PLACE_X  EF_S32(0x000c6e78u) /* the object in camera space, 16.16 */
#define OBJECT_PLACE_Y  EF_S32(0x000c6e7du)
#define OBJECT_PLACE_Z  EF_S32(0x000c6e82u)
#define STREAM_X        EF_S32(0x000c8c3fu) /* the same as its shape stream has it */
#define STREAM_Y        EF_S32(0x000c8c4bu)
#define STREAM_Z        EF_S32(0x000c8c56u)
#define SHAPE_ID        EF_U16(0x00158f48u)
#define SHAPES          4096u
#define SCALES          8u
#define LINE_ENDS       0x0015908cu /* two screen points: x, y words */
#define LINE_COLOUR     EF_U8(0x0015908au)
#define TRAIL_WIDTH(r)  EF_S32((r) + 4u)
#define TRAIL_FADE(r)   EF_S32((r) + 8u)
#define TRAIL_X(r)      EF_S32((r) + 0x18u) /* camera space, 16.16 */
#define TRAIL_Y(r)      EF_S32((r) + 0x1cu)
#define TRAIL_Z(r)      EF_S32((r) + 0x20u)
#define TRAIL_SPECKLES  0x001a3150u /* dwords */
#define TRAIL_SPECKLE_INDEX 0x0012b0feu
#define FAR_DEPTH       20000.0f    /* for a point without a vertex */
#define NEAR_DEPTH      16.0f
#define FOCAL_SHIFT_X   EF_U8(0x00164660u)
#define FOCAL_SHIFT_Y   EF_U8(0x00164664u)

void ef_original_process_render_object_d23d8(uint32_t object);
void ef_original_draw_polygon_spans_1016e0(ef_addr32 job);
void ef_original_setup_viewport_window_76620(void);
void ef_original_renderer_finish_queue_c4167(void);
void ef_original_visit_all_scene_nodes(void);
void ef_original_cycle_page_dc280(void);
void ef_original_mission_loop_3dd30(void);
uint8_t ef_original_clip_segment_points_d299c(uint32_t a, uint32_t b, ef_addr32 out);
uint8_t ef_original_clip_line_to_viewport(ef_addr32 endpoints);
void ef_original_forward_record_cf788(ef_addr32 record);
void ef_original_draw_patterned_line_10d188(ef_addr32 ends);
void ef_original_put_pixel_fedcc(uint32_t row, uint32_t x, uint32_t colour_ch);
void ef_original_put_block2_feddc(uint32_t row, uint32_t x, uint32_t colour_ch);
void ef_original_draw_disc_fdf60(uint32_t r, uint32_t y, uint32_t x);
void ef_original_rebuild_clip_planes_ce354(void);
void ef_original_set_scene_angles(int16_t x, int16_t y, int16_t z);
void ef_original_request_scene_pair(int32_t left, int32_t right);
void ef_original_fill_rect_ceccc(uint32_t colour, int32_t x0, int32_t y0, int32_t x1, int32_t y1);
void ef_original_plot_byte_clipped(uint8_t value, int32_t x, int32_t y);
uint32_t ef_original_project_trail_pair_80410(ef_addr32 a, ef_addr32 b);
void ef_original_draw_trail_segment_80568(ef_addr32 a, ef_addr32 b, int16_t shade);
void ef_original_plot_double_pixel_fedfc(uint32_t colour, int32_t y, int32_t x);
void ef_original_plot_pixel_fee30(uint32_t colour, int32_t y, int32_t x);

typedef struct point3 { float x, y, z; } point3;
/* The factors a shape multiplies its position by, see origin_scale. */
typedef struct shape_scales { unsigned count; float scales[SCALES]; } shape_scales;
typedef struct window { int32_t left, right, top, bottom; } window;

static struct {
    int disabled;
    int in_pass;      /* between the viewport setup and the last queue's end */
    int last_queue;   /* the scene nodes are queued; only they are left */
    int recorded;     /* the frame being built has a world */
    int skip_raster;
    int visible;      /* front holds what is on screen */
    int clipped_line; /* line[] comes from the near clipper */
    point3 line[2];   /* the line whose screen end points are at LINE_ENDS */
    float trail_depth;
    ef_scene_view next_view, view; /* view: of the frame being built */
    window game_window, wide_window;
    int widened;      /* the clip window is wide_window */
    shape_scales shapes[SHAPES];
    int sky;          /* inside request_scene_pair */
    int turned;       /* the camera follows the head */
    int dome;         /* level camera for the sky, make rings */
    float dome_axes[9];
    int dome_found;
    float dome_end[2]; /* the highest and the lowest edge so far */
    ef_scene_vertex dome_edge[2];
    uint64_t serial;
    ef_scene_frame *back, *front;
    ef_scene_frame frames[2];
} capture = { .back = &capture.frames[0], .front = &capture.frames[1] };

void ef_scene_enable(int enabled)
{
    capture.disabled = !enabled;
}

const ef_scene_frame *ef_scene_current(uint64_t *serial)
{
    *serial = capture.serial;
    return capture.visible ? capture.front : NULL;
}

static void copy_screen(uint8_t *out, const ef_scene_frame *frame)
{
    unsigned y;

    for (y = 0; y < frame->height; ++y)
        memcpy(out + y * frame->width,
               ef_guest_memory_ptr(g_raster_framebuffer + ROW_OFFSET(y)), frame->width);
}

static void fill_screen(uint8_t colour, const ef_scene_frame *frame)
{
    unsigned y;

    for (y = 0; y < frame->height; ++y)
        memset(ef_guest_memory_ptr(g_raster_framebuffer + ROW_OFFSET(y)), colour, frame->width);
}

/* The game has drawn sky and horizon; the rest of this frame goes on top
 * of the world. */
static void begin_world(void)
{
    ef_scene_frame *frame = capture.back;

    if (capture.recorded)
        return;
    capture.recorded = 1;
    frame->focal_x = (float)(1u << (FOCAL_SHIFT_X & 31u));
    frame->focal_y = (float)(1u << (FOCAL_SHIFT_Y & 31u));
    frame->centre_x = (float)CENTRE_X / 65536.0f;
    frame->centre_y = (float)CENTRE_Y / 65536.0f;
    copy_screen(frame->background, frame);
    fill_screen(EF_SCENE_KEY, frame);
}

static int add_lookup(ef_scene_frame *frame, const uint8_t *table)
{
    unsigned i;

    /* Neighbouring polygons mostly share their table. */
    for (i = frame->lookup_count; i-- > 0u;)
        if (memcmp(frame->lookups[i], table, 256u) == 0)
            return (int)i;
    if (frame->lookup_count == EF_SCENE_MAX_LOOKUPS)
        return -1;
    memcpy(frame->lookups[frame->lookup_count], table, 256u);
    return (int)frame->lookup_count++;
}

static int add_guest_lookup(ef_scene_frame *frame, ef_addr32 table)
{
    return add_lookup(frame, ef_guest_memory_ptr(table));
}

enum logic_op { LOGIC_AND, LOGIC_OR, LOGIC_XOR };

/* The logical spans combine palette indices, which is a remap too. */
static int add_logic_lookup(ef_scene_frame *frame, enum logic_op op)
{
    uint8_t table[256];
    unsigned i;

    for (i = 0; i < 256u; ++i)
        table[i] = (uint8_t)(op == LOGIC_AND ? i & LOGIC_COLOUR :
                             op == LOGIC_OR ? i | LOGIC_COLOUR : i ^ LOGIC_COLOUR);
    return add_lookup(frame, table);
}

static int add_page(ef_scene_frame *frame)
{
    uint32_t address = TEXTURE_BASE + TEXTURE_OFFSET;
    unsigned i;

    for (i = frame->page_count; i-- > 0u;)
        if (frame->page_address[i] == address)
            return (int)i;
    if (frame->page_count == EF_SCENE_MAX_PAGES)
        return -1;
    frame->page_address[frame->page_count] = address;
    memcpy(frame->pages[frame->page_count], ef_guest_memory_ptr(address), EF_SCENE_PAGE_BYTES);
    return (int)frame->page_count++;
}

/* The span routine of a polygon says how it is filled. Returns 0 for one
 * that cannot be drawn. */
static int describe_span(ef_scene_frame *frame, uint32_t span, ef_scene_vertex *vertex)
{
    int lookup = 0, page = 0;

    switch (span) {
    case 0x000d4510u: /* solid */
        vertex->kind = EF_SCENE_SOLID;
        vertex->value = LOGIC_COLOUR;
        break;
    case 0x000d4430u: /* shaded, dithered */
    case 0x000d44b0u: /* shaded */
    case 0x000ff214u:
        vertex->kind = EF_SCENE_SHADED;
        lookup = add_guest_lookup(frame, g_texture_shade_page);
        break;
    case 0x000d3cb0u:
    case 0x000d3900u:
    case 0x000ff3bcu:
    case 0x000ff498u:
        vertex->kind = EF_SCENE_TEXTURED;
        lookup = add_guest_lookup(frame, g_texture_shade_page);
        page = add_page(frame);
        break;
    case 0x000d4250u:
    case 0x000d42b0u:
    case 0x000d4370u:
    case 0x000d3e50u:
    case 0x000ff81cu:
        vertex->kind = EF_SCENE_MASKED;
        lookup = add_guest_lookup(frame, g_texture_shade_page);
        page = add_page(frame);
        break;
    case 0x000d5a90u: /* blended with the screen, by texel */
    case 0x000d53ffu:
        vertex->kind = EF_SCENE_BLEND_TEXTURED;
        memcpy(frame->blend_table,
               ef_guest_memory_ptr(BLEND_TABLES + BLEND_TABLE * 0x4004u),
               sizeof(frame->blend_table));
        page = add_page(frame);
        break;
    case 0x000ff184u:
        vertex->kind = EF_SCENE_REMAP;
        lookup = add_guest_lookup(frame, SHADOW_REMAP);
        break;
    case 0x000ff1ccu:
        vertex->kind = EF_SCENE_REMAP;
        lookup = add_guest_lookup(frame, SEE_THROUGH);
        break;
    case 0x000ff0f4u:
        vertex->kind = EF_SCENE_REMAP;
        lookup = add_logic_lookup(frame, LOGIC_AND);
        break;
    case 0x000ff13cu:
        vertex->kind = EF_SCENE_REMAP;
        lookup = add_logic_lookup(frame, LOGIC_OR);
        break;
    case 0x000ff0acu:
        vertex->kind = EF_SCENE_REMAP;
        lookup = add_logic_lookup(frame, LOGIC_XOR);
        break;
    case 0x000ff054u:
        vertex->kind = EF_SCENE_STIPPLE;
        vertex->value = EF_U8(g_texture_shade_page + LOGIC_COLOUR);
        break;
    default:
        return 0;
    }
    vertex->lookup = (float)lookup;
    vertex->page = (float)page;
    return lookup >= 0 && page >= 0;
}

/* To gain precision, shape streams multiply the object's position by a whole
 * number and use as much larger vertices (0x30, 0x36, 0x37). That looks the
 * same to one eye only, so find the factor. Parts of a shape can have an
 * offset too; for them take the likeliest factor that their shape has ever
 * used. */
static float origin_scale(const double origin[3])
{
    double place[3] = { OBJECT_PLACE_X, OBJECT_PLACE_Y, OBJECT_PLACE_Z };
    double square = 0, product = 0, off = 0, scale, best;
    shape_scales *shape = &capture.shapes[SHAPE_ID % SHAPES];
    unsigned i;

    for (i = 0; i < 3u; ++i) {
        square += place[i] * place[i];
        product += place[i] * origin[i];
    }
    if (capture.sky || square <= 0 || product <= 0)
        return 1.0f;
    scale = product / square;
    for (i = 0; i < 3u; ++i)
        off = fmax(off, fabs(origin[i] - scale * place[i]));
    if (off < 2.0 && scale > 0.9) {
        scale = round(scale);
        for (i = 0; i < shape->count; ++i)
            if (shape->scales[i] == (float)scale)
                return (float)scale;
        if (shape->count < SCALES)
            shape->scales[shape->count++] = (float)scale;
        return (float)scale;
    }
    best = 1.0;
    for (i = 0; i < shape->count; ++i)
        if (fabs(log(scale / shape->scales[i])) < fabs(log(scale / best)))
            best = shape->scales[i];
    return (float)best;
}

/* The stream may have changed the factor since it made this vertex, but the
 * vertex keeps its offset from the origin it was made with. */
static float vertex_scale(ef_addr32 v)
{
    double origin[3] = { (double)VERTEX_X(v) - EF_S32(v + 0x0cu),
                         (double)VERTEX_Y(v) - EF_S32(v + 0x10u),
                         (double)VERTEX_Z(v) - EF_S32(v + 0x14u) };
    return origin_scale(origin);
}

static float current_scale(void)
{
    double origin[3] = { STREAM_X, STREAM_Y, STREAM_Z };
    return origin_scale(origin);
}

static void read_vertex(ef_scene_vertex *out, ef_addr32 v)
{
    out->x = (float)VERTEX_X(v) / 65536.0f;
    out->y = (float)VERTEX_Y(v) / 65536.0f;
    out->z = (float)VERTEX_Z(v) / 65536.0f;
    out->w = capture.sky ? 0.0f : 1.0f;
    /* The rasterizer rounds texels and shades to the nearest. */
    out->u = (float)VERTEX_U(v) / 65536.0f + 0.5f;
    out->v = (float)VERTEX_V(v) / 65536.0f + 0.5f;
    if (out->kind == EF_SCENE_SHADED)
        out->value = (float)VERTEX_SHADE(v) / 65536.0f;
}

static void to_world_scale(ef_scene_vertex *vertices, unsigned count, float scale)
{
    for (; count > 0u && scale != 1.0f; ++vertices, --count) {
        vertices->x /= scale;
        vertices->y /= scale;
        vertices->z /= scale;
    }
}

static void record_polygon(uint32_t object)
{
    ef_scene_frame *frame = capture.back;
    ef_addr32 list = OBJECT_VERTICES(object);
    int32_t count = EF_S32(list), i;
    ef_scene_vertex corner[3], *out;

    if (count < 3)
        return;
    memset(corner, 0, sizeof(corner));
    if (frame->vertex_count + 3u * (uint32_t)(count - 2) > EF_SCENE_MAX_VERTICES ||
        !describe_span(frame, OBJECT_SPAN(object), &corner[0])) {
        ++frame->dropped;
        return;
    }
    corner[1] = corner[2] = corner[0];
    read_vertex(&corner[0], EF_U32(list + 4u));
    read_vertex(&corner[2], EF_U32(list + 8u));
    out = &frame->vertices[frame->vertex_count];
    for (i = 2; i < count; ++i) {
        corner[1] = corner[2];
        read_vertex(&corner[2], EF_U32(list + 4u + 4u * (uint32_t)i));
        memcpy(out, corner, sizeof(corner));
        out += 3;
    }
    to_world_scale(&frame->vertices[frame->vertex_count], 3u * (unsigned)(count - 2),
                   vertex_scale(EF_U32(list + 4u)));
    frame->vertex_count = (unsigned)(out - frame->vertices);
}

static window clip_window(void)
{
    window w = { (int32_t)g_view_clip_left, (int32_t)g_view_clip_right,
                 (int32_t)g_view_clip_top, (int32_t)g_view_clip_bottom };
    return w;
}

static void set_clip_window(window w)
{
    g_view_clip_left = (uint32_t)w.left;
    g_view_clip_right = (uint32_t)w.right;
    g_view_clip_top = (uint32_t)w.top;
    g_view_clip_bottom = (uint32_t)w.bottom;
}

/* Whether the clip window is the one made by rebuild_clip_planes_ce354. */
static int is_widened(void)
{
    window w = clip_window();
    return capture.widened && memcmp(&w, &capture.wide_window, sizeof(w)) == 0;
}

/* The world fills the screen. Polygons in a smaller window belong to a
 * display drawn on top. */
static int is_world_polygon(void)
{
    if (capture.dome)
        return 1;
    return (g_view_clip_left == 0u && g_view_clip_right == g_video_width - 1u) || is_widened();
}

/* Whether a drawing call now belongs to the world. */
static int recording(void)
{
    if (!capture.in_pass || !is_world_polygon())
        return 0;
    begin_world();
    return 1;
}

/* The game's sky only covers its own view, but its colours depend on the
 * height alone. So let the game draw it for a level camera, look at each
 * polygon straight ahead and turn that into a ring around the viewer. */
#define DOME_SEGMENTS 48u
#define DOME_TAN      8.0f  /* how far up and down the level camera sees */
#define DOME_AHEAD    0.01f /* off the middle, where polygons may meet */
#define DOME_TIE      0.03f
#define QUARTER_TURN  1.5707963f

/* From the angle UPPER to LOWER; up is negative. */
static void record_ring(const ef_scene_vertex *upper_style, float upper,
                        const ef_scene_vertex *lower_style, float lower)
{
    static const uint8_t corners[6][2] = { {0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1} };
    ef_scene_frame *frame = capture.back;
    const float *axes = capture.dome_axes;
    unsigned i, k;

    if (frame->vertex_count + 6u * DOME_SEGMENTS > EF_SCENE_MAX_VERTICES) {
        ++frame->dropped;
        return;
    }
    for (i = 0; i < DOME_SEGMENTS; ++i)
        for (k = 0; k < 6u; ++k) {
            ef_scene_vertex *v = &frame->vertices[frame->vertex_count++];
            float turn = (float)(i + corners[k][0]) * (4 * QUARTER_TURN / DOME_SEGMENTS);
            float height = corners[k][1] ? lower : upper;
            float x = sinf(turn) * cosf(height) * 256.0f;
            float y = sinf(height) * 256.0f;
            float z = cosf(turn) * cosf(height) * 256.0f;

            *v = corners[k][1] ? *lower_style : *upper_style;
            v->x = axes[0] * x + axes[1] * y + axes[2] * z;
            v->y = axes[3] * x + axes[4] * y + axes[5] * z;
            v->z = axes[6] * x + axes[7] * y + axes[8] * z;
            v->w = 0.0f;
        }
}

static void record_band(uint32_t object)
{
    ef_addr32 list = OBJECT_VERTICES(object);
    int32_t count = EF_S32(list), i;
    ef_scene_vertex previous, corner, edge[2];
    float height[2] = { 0, 0 };
    int found = 0;

    memset(&corner, 0, sizeof(corner));
    if (count < 3 || !describe_span(capture.back, OBJECT_SPAN(object), &corner)) {
        ++capture.back->dropped;
        return;
    }
    read_vertex(&corner, EF_U32(list + 4u * (uint32_t)count));
    for (i = 1; i <= count; ++i) {
        float side[2], t, h;
        ef_scene_vertex cut;

        previous = corner;
        read_vertex(&corner, EF_U32(list + 4u * (uint32_t)i));
        side[0] = previous.x - DOME_AHEAD * previous.z;
        side[1] = corner.x - DOME_AHEAD * corner.z;
        if ((side[0] < 0.0f) == (side[1] < 0.0f))
            continue;
        t = side[0] / (side[0] - side[1]);
        cut = previous;
        cut.y += t * (corner.y - previous.y);
        cut.z += t * (corner.z - previous.z);
        cut.u += t * (corner.u - previous.u);
        cut.v += t * (corner.v - previous.v);
        cut.value += t * (corner.value - previous.value);
        h = cut.z > 0.0f ? atanf(cut.y / cut.z) : cut.y < 0.0f ? -QUARTER_TURN : QUARTER_TURN;
        if (!found || h < height[0]) {
            height[0] = h;
            edge[0] = cut;
        }
        if (!found || h > height[1]) {
            height[1] = h;
            edge[1] = cut;
        }
        found = 1;
    }
    if (!found || height[1] - height[0] < 1e-5f)
        return;
    record_ring(&edge[0], height[0], &edge[1], height[1]);
    for (i = 0; i < 2; ++i)
        /* Of polygons that end at the same height, the last one is seen. */
        if (!capture.dome_found || (i ? height[1] > capture.dome_end[1] - DOME_TIE :
                                        height[0] < capture.dome_end[0] + DOME_TIE)) {
            capture.dome_end[i] = height[i];
            capture.dome_edge[i] = edge[i];
        }
    capture.dome_found = 1;
}

void process_render_object_d23d8(uint32_t object)
{
    if (!recording()) {
        ef_original_process_render_object_d23d8(object);
        return;
    }
    if (capture.dome)
        record_band(object);
    else
        record_polygon(object);
    capture.skip_raster = 1;
    ef_original_process_render_object_d23d8(object);
    capture.skip_raster = 0;
}

void draw_polygon_spans_1016e0(ef_addr32 job)
{
    if (!capture.skip_raster)
        ef_original_draw_polygon_spans_1016e0(job);
}

/* Lines, points and discs are drawn as pixels. Record them as polygons that
 * face the viewer, with the size of the game's pixels. */

static point3 vertex_position(ef_addr32 v)
{
    point3 p = { (float)VERTEX_X(v) / 65536.0f, (float)VERTEX_Y(v) / 65536.0f,
                 (float)VERTEX_Z(v) / 65536.0f };
    return p;
}

/* Where the screen point (X, Y) in game pixels lies at a depth. */
static point3 at_screen(float x, float y, float depth)
{
    const ef_scene_frame *frame = capture.back;
    point3 p = { (x - frame->centre_x) * depth / frame->focal_x,
                 (y - frame->centre_y) * depth / frame->focal_y, depth };
    return p;
}

/* The drawing calls only get screen coordinates: find the projected vertex
 * they came from. */
static point3 find_point(int16_t x, int16_t y)
{
    unsigned i;

    for (i = 0; i < VERTEX_SCAN; ++i) {
        ef_addr32 v = g_renderer_vertex_base + i * VERTEX_BYTES;
        if ((EF_U8(v + 0x20u) & 1u) != 0u && EF_S16(v + 0x1au) == x &&
            EF_S16(v + 0x1eu) == y && VERTEX_Z(v) > 0)
            return vertex_position(v);
    }
    return at_screen(x, y, FAR_DEPTH);
}

/* A convex polygon, clockwise on screen. */
static void record_solid(const point3 *points, unsigned count, uint8_t colour, float scale)
{
    ef_scene_frame *frame = capture.back;
    unsigned i, k;

    if (frame->vertex_count + 3u * (count - 2u) > EF_SCENE_MAX_VERTICES) {
        ++frame->dropped;
        return;
    }
    for (i = 2; i < count; ++i) {
        const point3 *corner[3] = { &points[0], &points[i - 1], &points[i] };
        for (k = 0; k < 3u; ++k) {
            ef_scene_vertex *v = &frame->vertices[frame->vertex_count++];
            memset(v, 0, sizeof(*v));
            v->x = corner[k]->x;
            v->y = corner[k]->y;
            v->z = corner[k]->z;
            v->w = capture.sky ? 0.0f : 1.0f;
            v->kind = EF_SCENE_SOLID;
            v->value = colour;
            to_world_scale(v, 1u, scale);
        }
    }
}

static void record_square(point3 p, float pixels, uint8_t colour, float scale)
{
    float w = pixels * p.z / capture.back->focal_x, h = pixels * p.z / capture.back->focal_y;
    point3 corner[4] = { p, p, p, p };

    corner[1].x += w;
    corner[2].x += w;
    corner[2].y += h;
    corner[3].y += h;
    record_solid(corner, 4u, colour, scale);
}

static void record_line(point3 a, point3 b, uint8_t colour)
{
    const ef_scene_frame *frame = capture.back;
    float dx, dy, length;
    point3 corner[4];

    if (a.z < NEAR_DEPTH && b.z < NEAR_DEPTH)
        return;
    if (a.z < NEAR_DEPTH || b.z < NEAR_DEPTH) {
        point3 *behind = a.z < b.z ? &a : &b, front = a.z < b.z ? b : a;
        float t = (NEAR_DEPTH - behind->z) / (front.z - behind->z);
        behind->x += t * (front.x - behind->x);
        behind->y += t * (front.y - behind->y);
        behind->z = NEAR_DEPTH;
    }
    dx = (b.x / b.z - a.x / a.z) * frame->focal_x;
    dy = (b.y / b.z - a.y / a.z) * frame->focal_y;
    length = sqrtf(dx * dx + dy * dy);
    if (length < 1.0f) {
        record_square(a, 1.0f, colour, current_scale());
        return;
    }
    dx *= 0.5f / length;
    dy *= 0.5f / length;
    corner[0] = corner[3] = a;
    corner[1] = corner[2] = b;
    corner[0].x += dy * a.z / frame->focal_x;
    corner[0].y -= dx * a.z / frame->focal_y;
    corner[1].x += dy * b.z / frame->focal_x;
    corner[1].y -= dx * b.z / frame->focal_y;
    corner[2].x -= dy * b.z / frame->focal_x;
    corner[2].y += dx * b.z / frame->focal_y;
    corner[3].x -= dy * a.z / frame->focal_x;
    corner[3].y += dx * a.z / frame->focal_y;
    record_solid(corner, 4u, colour, current_scale());
}

/* A shape's line with an end outside the view goes through here first... */
uint8_t clip_segment_points_d299c(uint32_t a, uint32_t b, ef_addr32 out)
{
    if (capture.in_pass && out == LINE_ENDS) {
        capture.line[0] = vertex_position(g_renderer_vertex_base + (a & 0xffffu));
        capture.line[1] = vertex_position(g_renderer_vertex_base + (b & 0xffffu));
        capture.clipped_line = 1;
    }
    return ef_original_clip_segment_points_d299c(a, b, out);
}

/* ... and every line through here, still with its true end points. */
uint8_t clip_line_to_viewport(ef_addr32 ends)
{
    uint8_t rejected;

    if (capture.in_pass && ends == LINE_ENDS) {
        if (!capture.clipped_line && recording()) {
            capture.line[0] = find_point(EF_S16(ends), EF_S16(ends + 2u));
            capture.line[1] = find_point(EF_S16(ends + 4u), EF_S16(ends + 6u));
        }
        capture.clipped_line = 0;
        return is_widened() ? 0u : ef_original_clip_line_to_viewport(ends);
    }
    if (!is_widened())
        return ef_original_clip_line_to_viewport(ends);
    set_clip_window(capture.game_window);
    rejected = ef_original_clip_line_to_viewport(ends);
    set_clip_window(capture.wide_window);
    return rejected;
}

void forward_record_cf788(ef_addr32 record)
{
    if (record == LINE_ENDS - 2u && recording())
        record_line(capture.line[0], capture.line[1], EF_U8(record));
    else
        ef_original_forward_record_cf788(record);
}

/* The dash pattern is one pixel in two or finer; draw it solid. */
void draw_patterned_line_10d188(ef_addr32 ends)
{
    if (ends == LINE_ENDS && recording())
        record_line(capture.line[0], capture.line[1], LINE_COLOUR);
    else
        ef_original_draw_patterned_line_10d188(ends);
}

void put_pixel_fedcc(uint32_t row, uint32_t x, uint32_t colour_ch)
{
    if (recording())
        record_square(find_point((int16_t)x, (int16_t)row), 1.0f, (uint8_t)(colour_ch >> 8),
                      current_scale());
    else
        ef_original_put_pixel_fedcc(row, x, colour_ch);
}

void put_block2_feddc(uint32_t row, uint32_t x, uint32_t colour_ch)
{
    if (recording())
        record_square(find_point((int16_t)x, (int16_t)row), 2.0f, (uint8_t)(colour_ch >> 8),
                      current_scale());
    else
        ef_original_put_block2_feddc(row, x, colour_ch);
}

void draw_disc_fdf60(uint32_t r, uint32_t y, uint32_t x)
{
    enum { CORNERS = 24 };
    float radius = (float)(int16_t)r - 0.5f;
    point3 centre, corner[CORNERS];
    unsigned i;

    if (!recording()) {
        ef_original_draw_disc_fdf60(r, y, x);
        return;
    }
    if (radius <= 0.0f)
        return;
    centre = find_point((int16_t)x, (int16_t)y);
    for (i = 0; i < CORNERS; ++i) {
        float angle = (float)i * (6.2831853f / CORNERS);
        corner[i] = centre;
        corner[i].x += cosf(angle) * radius * centre.z / capture.back->focal_x;
        corner[i].y += sinf(angle) * radius * centre.z / capture.back->focal_y;
    }
    record_solid(corner, CORNERS, LOGIC_COLOUR, current_scale());
}

/* Smoke trails scatter pixels around the line between two records. The
 * original only takes lines and pixels inside the game's screen. */
uint32_t project_trail_pair_80410(ef_addr32 a, ef_addr32 b)
{
    if (!is_widened() || !recording())
        return ef_original_project_trail_pair_80410(a, b);
    return TRAIL_Z(a) >= (int32_t)(NEAR_DEPTH * 65536.0f) &&
           TRAIL_Z(b) >= (int32_t)(NEAR_DEPTH * 65536.0f);
}

static float speckle(uint16_t *index)
{
    int32_t offset = EF_S32(TRAIL_SPECKLES + (uint32_t)((int32_t)(int16_t)*index * 4));
    ++*index;
    return (float)offset / 256.0f;
}

static void draw_wide_trail(ef_addr32 a, ef_addr32 b, int16_t shade)
{
    const ef_scene_frame *frame = capture.back;
    float az = (float)TRAIL_Z(a) / 65536.0f, bz = (float)TRAIL_Z(b) / 65536.0f;
    float ax = (float)TRAIL_X(a) / 65536.0f / az * frame->focal_x + frame->centre_x;
    float ay = (float)TRAIL_Y(a) / 65536.0f / az * frame->focal_y + frame->centre_y;
    float bx = (float)TRAIL_X(b) / 65536.0f / bz * frame->focal_x + frame->centre_x;
    float by = (float)TRAIL_Y(b) / 65536.0f / bz * frame->focal_y + frame->centre_y;
    float width_a = (float)TRAIL_WIDTH(a), width_b = (float)TRAIL_WIDTH(b);
    int steps = (int)(hypotf(bx - ax, by - ay) / width_a) + 1, i, k;
    uint16_t index = EF_U16(TRAIL_SPECKLE_INDEX);

    for (i = 0; i < steps && i < 4096; ++i) {
        float t = (float)i / (float)steps, width = width_a + t * (width_b - width_a);
        float depth = 1.0f / (1.0f / az + t * (1.0f / bz - 1.0f / az));
        int tone = shade - (int)((float)TRAIL_FADE(a) + t * (float)(TRAIL_FADE(b) - TRAIL_FADE(a)));
        int count = (int)(2.0f * width);

        for (k = 0; k < count; ++k) {
            float x = ax + t * (bx - ax) + speckle(&index) * width;
            float y = ay + t * (by - ay) + speckle(&index) * width;
            uint8_t colour = (uint8_t)(tone + ((int)(speckle(&index) * 256.0f) & 3));

            record_square(at_screen(x, y, depth), 1.0f, colour, 1.0f);
            index &= 0xffu;
        }
    }
    EF_U16(TRAIL_SPECKLE_INDEX) = index;
}

void draw_trail_segment_80568(ef_addr32 a, ef_addr32 b, int16_t shade)
{
    if (is_widened() && recording()) {
        draw_wide_trail(a, b, shade);
        return;
    }
    capture.trail_depth = ((float)TRAIL_Z(a) + (float)TRAIL_Z(b)) / 131072.0f;
    ef_original_draw_trail_segment_80568(a, b, shade);
}

static int record_trail_pixel(int32_t x, int32_t y, float pixels, uint32_t colour)
{
    if (!recording())
        return 0;
    record_square(at_screen((float)x, (float)y, fmaxf(capture.trail_depth, NEAR_DEPTH)),
                  pixels, (uint8_t)colour, 1.0f);
    return 1;
}

void plot_double_pixel_fedfc(uint32_t colour, int32_t y, int32_t x)
{
    if (!record_trail_pixel(x, y, 2.0f, colour))
        ef_original_plot_double_pixel_fedfc(colour, y, x);
}

void plot_pixel_fee30(uint32_t colour, int32_t y, int32_t x)
{
    if (!record_trail_pixel(x, y, 1.0f, colour))
        ef_original_plot_pixel_fee30(colour, y, x);
}

/* A wide view turns the game's camera with the head and opens its clip
 * window, so that the game culls, sorts and transforms what is needed. */

void ef_scene_set_view(const ef_scene_view *view)
{
    capture.next_view = *view;
}

/* The renderer's rotation matrix (0xe7a7c) for the angles it takes. */
static void camera_axes(int16_t pitch, int16_t yaw, int16_t roll, float m[9])
{
    const float step = 6.2831853f / 8192.0f; /* the sine table's */
    float p = (float)((uint16_t)pitch >> 3) * step, y = (float)((uint16_t)yaw >> 3) * step;
    float r = (float)((uint16_t)roll >> 3) * step;
    float sp = sinf(p), cp = cosf(p), sy = sinf(y), cy = cosf(y), sr = sinf(r), cr = cosf(r);

    m[0] = cy * cr - sp * sy * sr;
    m[1] = cp * sr;
    m[2] = sp * cy * sr + sy * cr;
    m[3] = -sp * sy * cr - cy * sr;
    m[4] = cp * cr;
    m[5] = sp * cy * cr - sy * sr;
    m[6] = -cp * sy;
    m[7] = -sp;
    m[8] = cp * cy;
}

static int16_t to_angle(float radians)
{
    return (int16_t)(uint16_t)((uint32_t)lroundf(radians * (8192.0f / 6.2831853f)) << 3);
}

static void turn_by_head(int16_t *pitch, int16_t *yaw, int16_t *roll)
{
    const float *head = capture.view.head;
    float m[9], n[9];
    unsigned i, k;

    camera_axes(*pitch, *yaw, *roll, m);
    for (i = 0; i < 3u; ++i)
        for (k = 0; k < 3u; ++k)
            n[3u * i + k] = head[3u * i] * m[k] + head[3u * i + 1u] * m[3u + k] +
                            head[3u * i + 2u] * m[6u + k];
    *pitch = to_angle(-asinf(fminf(fmaxf(n[7], -1.0f), 1.0f)));
    *yaw = to_angle(atan2f(-n[6], n[8]));
    *roll = to_angle(atan2f(n[1], n[4]));
}

/* Every view sets its camera here. The angles that the HUD reads back stay
 * the game's. */
void set_scene_angles(int16_t pitch, int16_t yaw, int16_t roll)
{
    int16_t p = pitch, y = yaw, r = roll;
    float game[9], turned[9];
    unsigned i, k;

    if (!capture.in_pass || !capture.view.wide || capture.sky) {
        ef_original_set_scene_angles(pitch, yaw, roll);
        return;
    }
    turn_by_head(&p, &y, &r);
    ef_original_set_scene_angles(p, y, r);
    g_scene_last_angles[0] = pitch;
    g_scene_last_angles[1] = yaw;
    g_scene_last_angles[2] = roll;
    capture.turned = 1;
    /* What the rounded angles made of the head's rotation. */
    camera_axes(pitch, yaw, roll, game);
    camera_axes(p, y, r, turned);
    for (i = 0; i < 3u; ++i)
        for (k = 0; k < 3u; ++k)
            capture.back->head[3u * i + k] = turned[3u * i] * game[3u * k] +
                turned[3u * i + 1u] * game[3u * k + 1u] + turned[3u * i + 2u] * game[3u * k + 2u];
}

/* The sky, drawn before the camera is set; it does not depend on the yaw. */
void request_scene_pair(int32_t pitch, int32_t roll)
{
    int16_t p = (int16_t)pitch, y = 0, r = (int16_t)roll;
    window saved = clip_window(), tall;

    capture.sky = capture.in_pass;
    if (!capture.in_pass || !capture.view.wide) {
        ef_original_request_scene_pair(pitch, roll);
        capture.sky = 0;
        return;
    }
    turn_by_head(&p, &y, &r);
    begin_world();
    camera_axes(p, 0, r, capture.dome_axes);
    tall.left = 0;
    tall.right = (int32_t)g_video_width - 1;
    tall.top = (int32_t)(capture.back->centre_y - DOME_TAN * capture.back->focal_y);
    tall.bottom = (int32_t)(capture.back->centre_y + DOME_TAN * capture.back->focal_y);
    capture.dome = 1;
    capture.dome_found = 0;
    set_clip_window(tall);
    ef_original_rebuild_clip_planes_ce354();
    ef_original_request_scene_pair(0, 0);
    if (capture.dome_found) {
        const ef_scene_vertex *edge = capture.dome_edge;
        record_ring(&edge[0], -QUARTER_TURN, &edge[0], capture.dome_end[0]);
        record_ring(&edge[1], capture.dome_end[1], &edge[1], QUARTER_TURN);
    }
    capture.dome = 0;
    capture.sky = 0;
    set_clip_window(saved);
    ef_original_rebuild_clip_planes_ce354();
}

void fill_rect_ceccc(uint32_t colour, int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{
    ef_scene_vertex style;

    if (!capture.dome) {
        ef_original_fill_rect_ceccc(colour, x0, y0, x1, y1);
        return;
    }
    memset(&style, 0, sizeof(style));
    style.kind = EF_SCENE_SOLID;
    style.value = (float)(colour & 0xffu);
    record_ring(&style, -QUARTER_TURN, &style, QUARTER_TURN);
}

/* All culling and clipping goes by the planes built here. */
void rebuild_clip_planes_ce354(void)
{
    if (capture.in_pass && capture.view.wide && !capture.dome && is_world_polygon()) {
        float focal_x = (float)(1u << (FOCAL_SHIFT_X & 31u));
        float focal_y = (float)(1u << (FOCAL_SHIFT_Y & 31u));
        int32_t x = CENTRE_X >> 16, y = CENTRE_Y >> 16;
        int32_t reach_x = (int32_t)(capture.view.tan_x * focal_x) + 1;
        int32_t reach_y = (int32_t)(capture.view.tan_y * focal_y) + 1;

        if (!is_widened())
            capture.game_window = clip_window();
        capture.wide_window.left = x - reach_x;
        capture.wide_window.right = x + reach_x;
        capture.wide_window.top = y - reach_y;
        capture.wide_window.bottom = y + reach_y;
        capture.widened = 1;
        set_clip_window(capture.wide_window);
    }
    ef_original_rebuild_clip_planes_ce354();
}

/* The rest of the frame goes by the game's own camera and window. */
static void end_wide_view(void)
{
    if (is_widened()) {
        set_clip_window(capture.game_window);
        ef_original_rebuild_clip_planes_ce354();
    }
    if (capture.turned)
        set_params_and_run_c4654((uint32_t)(int32_t)g_scene_last_angles[2],
                                 (uint32_t)(int32_t)g_scene_last_angles[1],
                                 (uint32_t)(int32_t)g_scene_last_angles[0]);
    capture.widened = 0;
    capture.turned = 0;
}

/* Pixels that still go to the frame buffer must stay inside it. */
void plot_byte_clipped(uint8_t value, int32_t x, int32_t y)
{
    if (is_widened() && (x < 0 || x >= (int32_t)g_video_width ||
                         y < 0 || y >= (int32_t)g_video_height))
        return;
    ef_original_plot_byte_clipped(value, x, y);
}

/* Only the mission loop calls this one, at the start of each frame. The
 * frame then runs the sort queue once for the sky and once, after the scene
 * nodes, for the world. */
void setup_viewport_window_76620(void)
{
    ef_scene_frame *frame = capture.back;

    static const float unturned[9] = { 1, 0, 0, 0, 1, 0, 0, 0, 1 };

    ef_original_setup_viewport_window_76620();
    capture.view = capture.next_view;
    capture.widened = capture.turned = 0;
    memcpy(frame->head, unturned, sizeof(frame->head));
    frame->width = g_video_width;
    frame->height = g_video_height;
    frame->vertex_count = frame->page_count = frame->lookup_count = frame->dropped = 0;
    capture.recorded = 0;
    capture.last_queue = 0;
    capture.in_pass = !capture.disabled && frame->width <= EF_SCENE_MAX_WIDTH &&
                      frame->height <= EF_SCENE_MAX_HEIGHT;
}

void visit_all_scene_nodes(void)
{
    ef_original_visit_all_scene_nodes();
    capture.last_queue = 1;
}

void renderer_finish_queue_c4167(void)
{
    ef_original_renderer_finish_queue_c4167();
    if (!capture.in_pass || !capture.last_queue)
        return;
    begin_world(); /* even if it is empty */
    end_wide_view();
    capture.in_pass = 0;
}

void cycle_page_dc280(void)
{
    if (capture.recorded) {
        ef_scene_frame *frame = capture.back;

        copy_screen(frame->overlay, frame);
        capture.back = capture.front;
        capture.front = frame;
        ++capture.serial;
    }
    capture.visible = capture.recorded;
    capture.recorded = 0;
    if (capture.in_pass)
        end_wide_view();
    capture.in_pass = 0;
    ef_original_cycle_page_dc280();
}

void mission_loop_3dd30(void)
{
    ef_original_mission_loop_3dd30();
    capture.visible = 0;
    capture.recorded = 0;
    capture.in_pass = 0;
}
