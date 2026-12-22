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
#define LINE_ENDS       0x0015908cu /* two screen points: x, y words */
#define LINE_COLOUR     EF_U8(0x0015908au)
#define TRAIL_Z(r)      EF_S32((r) + 0x20u)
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
void ef_original_put_pixel_fedcc(uint32_t row, uint32_t x, uint32_t colour);
void ef_original_put_block2_feddc(uint32_t row, uint32_t x, uint32_t colour);
void ef_original_draw_disc_fdf60(uint32_t r, uint32_t y, uint32_t x);
void ef_original_draw_trail_segment_80568(ef_addr32 a, ef_addr32 b, int16_t shade);
void ef_original_plot_double_pixel_fedfc(uint32_t colour, int32_t y, int32_t x);
void ef_original_plot_pixel_fee30(uint32_t colour, int32_t y, int32_t x);

typedef struct point3 { float x, y, z; } point3;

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

static void read_vertex(ef_scene_vertex *out, ef_addr32 v)
{
    out->x = (float)VERTEX_X(v) / 65536.0f;
    out->y = (float)VERTEX_Y(v) / 65536.0f;
    out->z = (float)VERTEX_Z(v) / 65536.0f;
    /* The rasterizer rounds texels and shades to the nearest. */
    out->u = (float)VERTEX_U(v) / 65536.0f + 0.5f;
    out->v = (float)VERTEX_V(v) / 65536.0f + 0.5f;
    if (out->kind == EF_SCENE_SHADED)
        out->value = (float)VERTEX_SHADE(v) / 65536.0f;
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
    frame->vertex_count = (unsigned)(out - frame->vertices);
}

/* The world fills the screen. Polygons in a smaller window belong to a
 * display drawn on top. */
static int is_world_polygon(void)
{
    return g_view_clip_left == 0u && g_view_clip_right == g_video_width - 1u;
}

/* Whether a drawing call now belongs to the world. */
static int recording(void)
{
    if (!capture.in_pass || !is_world_polygon())
        return 0;
    begin_world();
    return 1;
}

void process_render_object_d23d8(uint32_t object)
{
    if (!recording()) {
        ef_original_process_render_object_d23d8(object);
        return;
    }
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
static void record_solid(const point3 *points, unsigned count, uint8_t colour)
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
            v->kind = EF_SCENE_SOLID;
            v->value = colour;
        }
    }
}

static void record_square(point3 p, float pixels, uint8_t colour)
{
    float w = pixels * p.z / capture.back->focal_x, h = pixels * p.z / capture.back->focal_y;
    point3 corner[4] = { p, p, p, p };

    corner[1].x += w;
    corner[2].x += w;
    corner[2].y += h;
    corner[3].y += h;
    record_solid(corner, 4u, colour);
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
        record_square(a, 1.0f, colour);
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
    record_solid(corner, 4u, colour);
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
    if (capture.in_pass && ends == LINE_ENDS) {
        if (!capture.clipped_line && recording()) {
            capture.line[0] = find_point(EF_S16(ends), EF_S16(ends + 2u));
            capture.line[1] = find_point(EF_S16(ends + 4u), EF_S16(ends + 6u));
        }
        capture.clipped_line = 0;
    }
    return ef_original_clip_line_to_viewport(ends);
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

void put_pixel_fedcc(uint32_t row, uint32_t x, uint32_t colour)
{
    if (recording())
        record_square(find_point((int16_t)x, (int16_t)row), 1.0f, (uint8_t)colour);
    else
        ef_original_put_pixel_fedcc(row, x, colour);
}

void put_block2_feddc(uint32_t row, uint32_t x, uint32_t colour)
{
    if (recording())
        record_square(find_point((int16_t)x, (int16_t)row), 2.0f, (uint8_t)colour);
    else
        ef_original_put_block2_feddc(row, x, colour);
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
    record_solid(corner, CORNERS, LOGIC_COLOUR);
}

/* Smoke trails scatter pixels around the line between two records. */
void draw_trail_segment_80568(ef_addr32 a, ef_addr32 b, int16_t shade)
{
    capture.trail_depth = ((float)TRAIL_Z(a) + (float)TRAIL_Z(b)) / 131072.0f;
    ef_original_draw_trail_segment_80568(a, b, shade);
}

static int record_trail_pixel(int32_t x, int32_t y, float pixels, uint32_t colour)
{
    if (!recording())
        return 0;
    record_square(at_screen((float)x, (float)y, fmaxf(capture.trail_depth, NEAR_DEPTH)),
                  pixels, (uint8_t)colour);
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

/* Only the mission loop calls this one, at the start of each frame. The
 * frame then runs the sort queue once for the sky and once, after the scene
 * nodes, for the world. */
void setup_viewport_window_76620(void)
{
    ef_scene_frame *frame = capture.back;

    ef_original_setup_viewport_window_76620();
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
