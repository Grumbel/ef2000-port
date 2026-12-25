/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The HUD and the cockpit's displays with more pixels than the game has.
 *
 * The game draws the HUD into its frame buffer and the displays into
 * 256x192 texture pages. Each of these surfaces has a fine copy here, some
 * times as wide and high. The hooks let the game draw as always and then
 * repeat lines, text, rectangles and polygons in the fine copy.
 *
 * Whatever is drawn in another way needs no hook: "low" holds the game's
 * pixels as far as the fine copy knows them, and wherever the game's surface
 * differs from it, the fine copy gets the game's pixels as squares. This is
 * done for the touched area before each repeated drawing call, which keeps
 * the order, and for everything at the end.
 *
 * Coordinates: the game's pixel n covers n .. n + 1. */

#include "fine_layer.h"

#include <math.h>
#include <string.h>

#include "ef_globals.h"
#include "ef_mem.h"
#include "span_style.h"

#define PAGE_WIDTH      256u
#define PAGE_HEIGHT     192u
#define IN_PAGE         EF_U8(0x00146e4bu) /* set by enter_scroll_mode_c39f0 */
#define HUD_LINE        0.6f    /* line widths in game pixels */
#define PAGE_LINE       1.0f
#define TEXT_LINE       0.7f
#define MAX_GLYPH       32
#define NEAR_DEPTH      16.0f
#define MAX_CORNERS     64
#define SINE(angle)     EF_S16(0x00141e08u + ((uint32_t)(uint16_t)(angle) >> 3) * 2u)
#define COSINE(angle)   EF_S16(0x00142e08u + ((uint32_t)(uint16_t)(angle) >> 3) * 2u)

/* Render object and vertex fields, as in scene_capture.c. */
#define OBJECT_SPAN(o)     EF_U32((o) + 0x24u)
#define OBJECT_VERTICES(o) EF_U32((o) + 0x4cu)
#define FOCAL_SHIFT_X      EF_U8(0x00164660u)
#define FOCAL_SHIFT_Y      EF_U8(0x00164664u)
#define CENTRE_X           EF_S32(0x00164658u)
#define CENTRE_Y           EF_S32(0x0016465cu)

void ef_original_renderer_viewport_five_c8ccc(uint16_t y1, uint16_t x1, uint16_t y0, uint16_t x0,
                                              uint16_t colour);
void ef_original_renderer_viewport_six_e7a34(uint16_t y1, uint16_t x1, uint16_t y0, uint16_t x0,
                                             uint16_t pattern, uint16_t colour);
void ef_original_draw_line_cf3a4(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint8_t colour);
void ef_original_draw_patterned_line_10d040(uint32_t pattern, uint8_t colour, ef_addr32 ends);
void ef_original_fill_rect_clipped_cec00(uint32_t colour, int32_t x0, int32_t y0, int32_t x1,
                                         int32_t y1);
void ef_original_draw_mono_glyph_cf7c4(ef_addr32 glyph, uint32_t y, uint32_t x, uint32_t colour);
void ef_original_draw_glyph_7x9_e5e90(uint32_t x, uint32_t y, uint32_t code);
void ef_original_draw_glyph_clipped_e5f64(int32_t x, int32_t y, uint32_t code);
void ef_original_draw_glyph_7x7_e5cf0(int32_t x, int32_t y, int32_t glyph);
void ef_original_draw_glyph_e5c30(uint32_t x, uint32_t y, uint32_t glyph);
void ef_original_draw_prop_text_15a14(uint32_t colour, int32_t x, int32_t y, uint32_t text);
void ef_original_draw_clipped_text_e605c(uint32_t colour, int32_t x, int32_t y, uint32_t text);
void ef_original_draw_text_box_1f994(int16_t index, ef_addr32 bitmap);
void ef_original_draw_framed_panel_38be8(uint32_t id, uint32_t y, uint32_t x);
void ef_original_blit_masked_cd82c(uint32_t y, uint32_t x, uint32_t height, uint32_t width,
                                   uint32_t src_y, uint32_t src_x, uint32_t src);
void ef_original_draw_dial_387e0(uint16_t angle, uint16_t rotation);
uint32_t ef_original_project_point_15c071(uint32_t depth, int32_t x, int32_t y, ef_addr32 out);
void ef_original_draw_compass_strip_3bf44(int16_t colour, int16_t pitch, int16_t roll);
void ef_original_draw_heading_tape_5b2f0(void);
void ef_original_draw_offset_frame_5b080(void);
void ef_original_draw_waypoint_boxes_5f220(void);
void ef_original_draw_contact_labels_5d1c4(void);
void ef_original_refresh_selected_label_5c354(void);
void ef_original_draw_tactical_marker_5c518(void);
void ef_original_draw_diamond_5d48c(uint32_t x, uint32_t y);
void ef_original_update_tactical_cursor_59fa4(void);

/* Game pixels; right and bottom are the first ones outside. */
typedef struct box { int left, top, right, bottom; } box;
typedef struct point2 { float x, y; } point2;

typedef struct surface {
    ef_addr32 base;
    unsigned width, height, scale;
    uint32_t version;
    uint8_t *low, *fine;
} surface;

/* Where a point on the game's screen would be without rounding. */
typedef struct exact_point { int16_t x, y; point2 rest; } exact_point;
#define EXACT_POINTS 256u
#define EXACT_SYMBOLS 64u

/* How the HUD function that is running places its symbols. */
enum placement {
    PLACE_ROUNDED, /* on the game's pixels */
    PLACE_FOLLOW,  /* everything moves with the last projected point */
    PLACE_MATCH,   /* every end of a line is a projected point */
    PLACE_TAPE     /* the heading tape */
};

static struct {
    int enabled, flying;
    int nested;              /* inside the original of a hook */
    int round_mask;          /* the next glyph cuts the attitude ball out */
    float polygon_shift;
    surface screen;
    int screen_open;
    surface pages[EF_SCENE_FINE_PAGES];
    unsigned page_count;
    uint32_t versions;
    enum placement placement;
    point2 shift, line_shift; /* PLACE_FOLLOW and PLACE_TAPE */
    int tape_left, tape_right;
    exact_point exact[EXACT_POINTS];
    unsigned exact_next;
    exact_point symbols[EXACT_SYMBOLS]; /* places taken in this frame */
    unsigned symbol_count;
    uint8_t screen_low[EF_SCENE_MAX_WIDTH * EF_SCENE_MAX_HEIGHT];
    uint8_t screen_fine[EF_SCENE_MAX_OVERLAY];
    uint8_t page_low[EF_SCENE_FINE_PAGES][PAGE_WIDTH * PAGE_HEIGHT];
    uint8_t page_fine[EF_SCENE_FINE_PAGES][EF_SCENE_FINE_WIDTH * EF_SCENE_FINE_HEIGHT];
} fine;

/* --- Surfaces ----------------------------------------------------------- */

static void touch(surface *s)
{
    s->version = ++fine.versions;
}

static box whole(const surface *s)
{
    box b = { 0, 0, (int)s->width, (int)s->height };
    return b;
}

static box intersect(box a, box b)
{
    if (a.left < b.left) a.left = b.left;
    if (a.top < b.top) a.top = b.top;
    if (a.right > b.right) a.right = b.right;
    if (a.bottom > b.bottom) a.bottom = b.bottom;
    return a;
}

/* The clip window of lines and polygons, and that of text. */
static box view_window(void)
{
    box b = { (int32_t)g_view_clip_left, (int32_t)g_view_clip_top,
              (int32_t)g_view_clip_right + 1, (int32_t)g_view_clip_bottom + 1 };
    return b;
}

static box text_window(void)
{
    box b = { g_draw_clip_left, g_draw_clip_top, g_draw_clip_right + 1, g_draw_clip_bottom + 1 };
    return b;
}

/* Take over what the game has changed in AREA without a hook. */
static void take_pixels(surface *s, box area)
{
    const unsigned pitch = s->width * s->scale;
    int x, y, changed = 0;
    unsigned i;

    area = intersect(area, whole(s));
    if (area.left >= area.right)
        return;
    for (y = area.top; y < area.bottom; ++y) {
        const uint8_t *game = ef_guest_memory_ptr(s->base + (uint32_t)y * s->width);
        uint8_t *low = s->low + (unsigned)y * s->width;

        if (memcmp(game + area.left, low + area.left, (size_t)(area.right - area.left)) == 0)
            continue;
        changed = 1;
        for (x = area.left; x < area.right; ++x) {
            uint8_t *out = s->fine + (unsigned)y * s->scale * pitch + (unsigned)x * s->scale;

            if (game[x] == low[x])
                continue;
            low[x] = game[x];
            for (i = 0; i < s->scale; ++i)
                memset(out + i * pitch, game[x], s->scale);
        }
    }
    if (changed)
        touch(s);
}

/* The fine copy is about to get what the game has drawn into AREA. */
static void accept_pixels(surface *s, box area)
{
    int y;

    area = intersect(area, whole(s));
    if (area.left >= area.right)
        return;
    for (y = area.top; y < area.bottom; ++y)
        memcpy(s->low + (unsigned)y * s->width + area.left,
               ef_guest_memory_ptr(s->base + (uint32_t)y * s->width + (uint32_t)area.left),
               (size_t)(area.right - area.left));
}

static surface *find_page(ef_addr32 address)
{
    unsigned i;

    for (i = 0; i < fine.page_count; ++i)
        if (fine.pages[i].base == address)
            return &fine.pages[i];
    return NULL;
}

/* The surface that the game draws into, or NULL. */
static surface *current_surface(void)
{
    ef_addr32 base = g_raster_framebuffer;
    surface *s;

    if (!fine.enabled || !fine.flying)
        return NULL;
    if (!IN_PAGE)
        return fine.screen_open && base == fine.screen.base &&
               g_raster_pitch == fine.screen.width ? &fine.screen : NULL;
    if (g_raster_pitch != PAGE_WIDTH || g_video_frame_bytes != PAGE_WIDTH * PAGE_HEIGHT)
        return NULL;
    s = find_page(base);
    if (s || fine.page_count == EF_SCENE_FINE_PAGES)
        return s;
    s = &fine.pages[fine.page_count];
    s->base = base;
    s->width = PAGE_WIDTH;
    s->height = PAGE_HEIGHT;
    s->scale = EF_SCENE_FINE_SCALE;
    s->low = fine.page_low[fine.page_count];
    s->fine = fine.page_fine[fine.page_count];
    memset(s->low, 0, sizeof(fine.page_low[0]));
    memset(s->fine, 0, sizeof(fine.page_fine[0]));
    touch(s);
    ++fine.page_count;
    return s;
}

/* Around the original of a hook. begin() returns NULL when the drawing call
 * is not to be repeated. */
static surface *begin(box area)
{
    surface *s = fine.nested ? NULL : current_surface();

    if (s)
        take_pixels(s, area);
    ++fine.nested;
    return s;
}

static int end(surface *s, box area)
{
    --fine.nested;
    if (!s)
        return 0;
    accept_pixels(s, area);
    touch(s);
    return 1;
}

void ef_fine_enable(int enabled)
{
    fine.enabled = enabled;
}

void ef_fine_start_flight(void)
{
    fine.flying = 1;
    fine.page_count = 0;
    fine.screen_open = 0;
}

void ef_fine_end_flight(void)
{
    fine.flying = 0;
    fine.screen_open = 0;
}

void ef_fine_begin_screen(unsigned width, unsigned height)
{
    surface *s = &fine.screen;

    s->base = g_raster_framebuffer;
    s->width = width;
    s->height = height;
    s->scale = width <= 320u ? 6u : 3u;
    while (width * height * s->scale * s->scale > EF_SCENE_MAX_OVERLAY)
        --s->scale;
    s->low = fine.screen_low;
    s->fine = fine.screen_fine;
    memset(s->low, EF_SCENE_KEY, width * height);
    memset(s->fine, EF_SCENE_KEY, width * height * s->scale * s->scale);
    fine.symbol_count = 0;
    fine.screen_open = 1;
}

void ef_fine_end_screen(ef_scene_frame *frame)
{
    surface *s = &fine.screen;

    take_pixels(s, whole(s));
    frame->overlay_scale = s->scale;
    memcpy(frame->overlay, s->fine, s->width * s->height * s->scale * s->scale);
    fine.screen_open = 0;
}

void ef_fine_copy_page(ef_scene_frame *frame, unsigned page, ef_addr32 address)
{
    surface *s = fine.enabled && fine.flying ? find_page(address) : NULL;
    unsigned slot;

    frame->page_fine[page] = 0;
    if (!s)
        return;
    slot = (unsigned)(s - fine.pages);
    take_pixels(s, whole(s));
    if (frame->fine_version[slot] != s->version) {
        memcpy(frame->fine_pages[slot], s->fine, sizeof(frame->fine_pages[slot]));
        frame->fine_version[slot] = s->version;
    }
    frame->page_fine[page] = (uint8_t)(slot + 1u);
}

/* --- Drawing ------------------------------------------------------------ */

static int round_pixel(float at)
{
    return (int)ceilf(fminf(fmaxf(at, -1e6f), 1e6f) - 0.5f);
}

static void fill_span(surface *s, box clip, int y, float x0, float x1, uint8_t colour)
{
    int scale = (int)s->scale;
    int left = round_pixel(x0), right = round_pixel(x1);

    if (left < clip.left * scale) left = clip.left * scale;
    if (right > clip.right * scale) right = clip.right * scale;
    if (left < right)
        memset(s->fine + (unsigned)y * s->width * s->scale + left, colour, (size_t)(right - left));
}

/* A convex polygon; the corners in game pixels, in either direction. */
static void fill_convex(surface *s, box clip, const point2 *corner, unsigned count, uint8_t colour)
{
    float scale = (float)s->scale, top = corner[0].y, bottom = corner[0].y;
    int y, last;
    unsigned i;

    clip = intersect(clip, whole(s));
    for (i = 1; i < count; ++i) {
        top = fminf(top, corner[i].y);
        bottom = fmaxf(bottom, corner[i].y);
    }
    y = round_pixel(top * scale);
    last = round_pixel(bottom * scale);
    if (y < clip.top * (int)s->scale) y = clip.top * (int)s->scale;
    if (last > clip.bottom * (int)s->scale) last = clip.bottom * (int)s->scale;
    for (; y < last; ++y) {
        float at = ((float)y + 0.5f) / scale, left = 1e9f, right = -1e9f;

        for (i = 0; i < count; ++i) {
            point2 a = corner[i], b = corner[(i + 1u) % count];
            float x;

            if ((a.y <= at) == (b.y <= at))
                continue;
            x = a.x + (at - a.y) / (b.y - a.y) * (b.x - a.x);
            left = fminf(left, x);
            right = fmaxf(right, x);
        }
        if (left < right)
            fill_span(s, clip, y, left * scale, right * scale, colour);
    }
}

static void fill_box(surface *s, box clip, float x0, float y0, float x1, float y1, uint8_t colour)
{
    point2 corner[4] = { { x0, y0 }, { x1, y0 }, { x1, y1 }, { x0, y1 } };
    fill_convex(s, clip, corner, 4u, colour);
}

/* Between the middles of two pixels, with square ends of half the width
 * times EXTEND. */
static void draw_line(surface *s, box clip, point2 a, point2 b, float width, float extend,
                      uint8_t colour)
{
    float dx = b.x - a.x, dy = b.y - a.y, length = hypotf(dx, dy);
    point2 corner[4];

    a.x += 0.5f;
    a.y += 0.5f;
    b.x += 0.5f;
    b.y += 0.5f;
    if (length < 0.01f) {
        fill_box(s, clip, a.x - 0.5f, a.y - 0.5f, a.x + 0.5f, a.y + 0.5f, colour);
        return;
    }
    dx *= 0.5f * width / length;
    dy *= 0.5f * width / length;
    a.x -= dx * extend;
    a.y -= dy * extend;
    b.x += dx * extend;
    b.y += dy * extend;
    corner[0].x = a.x + dy; corner[0].y = a.y - dx;
    corner[1].x = b.x + dy; corner[1].y = b.y - dx;
    corner[2].x = b.x - dy; corner[2].y = b.y + dx;
    corner[3].x = a.x - dy; corner[3].y = a.y + dx;
    fill_convex(s, clip, corner, 4u, colour);
}

/* A line with round ends, for the strokes of letters. */
static void draw_stroke(surface *s, box clip, point2 a, point2 b, float width, uint8_t colour)
{
    const float scale = (float)s->scale, radius = 0.5f * width * scale;
    float ax = (a.x + 0.5f) * scale, ay = (a.y + 0.5f) * scale;
    float dx = (b.x - a.x) * scale, dy = (b.y - a.y) * scale;
    float square = dx * dx + dy * dy;
    int left, right, top, bottom, x, y;

    clip = intersect(clip, whole(s));
    left = (int)floorf(fminf(ax, ax + dx) - radius);
    right = (int)ceilf(fmaxf(ax, ax + dx) + radius);
    top = (int)floorf(fminf(ay, ay + dy) - radius);
    bottom = (int)ceilf(fmaxf(ay, ay + dy) + radius);
    if (left < clip.left * (int)s->scale) left = clip.left * (int)s->scale;
    if (right > clip.right * (int)s->scale) right = clip.right * (int)s->scale;
    if (top < clip.top * (int)s->scale) top = clip.top * (int)s->scale;
    if (bottom > clip.bottom * (int)s->scale) bottom = clip.bottom * (int)s->scale;
    for (y = top; y < bottom; ++y)
        for (x = left; x < right; ++x) {
            float px = (float)x + 0.5f - ax, py = (float)y + 0.5f - ay, t = 0;

            if (square > 0)
                t = fminf(fmaxf((px * dx + py * dy) / square, 0.0f), 1.0f);
            px -= t * dx;
            py -= t * dy;
            if (px * px + py * py <= radius * radius)
                s->fine[(unsigned)y * s->width * s->scale + (unsigned)x] = colour;
        }
}

/* Turn the pixels of a letter back into the strokes they stand for: join the
 * middles of neighbours. Bit 31 of a row is its leftmost pixel. */
static void draw_glyph(surface *s, box clip, const uint32_t rows[MAX_GLYPH], int height, float left,
                       float top, uint8_t colour)
{
    int x, y;

#define LIT(column, row) ((column) >= 0 && (column) < 32 && (row) < height && \
                          (rows[row] << (column) & 0x80000000u) != 0)
    for (y = 0; y < height; ++y)
        for (x = 0; x < MAX_GLYPH; ++x) {
            point2 at = { left + (float)x, top + (float)y }, to = at;
            int east = LIT(x + 1, y), south = LIT(x, y + 1), south_east = LIT(x + 1, y + 1);

            if (!LIT(x, y))
                continue;
            draw_stroke(s, clip, at, at, TEXT_LINE, colour);
            if (east && south && south_east)
                fill_box(s, clip, at.x + 0.5f, at.y + 0.5f, at.x + 1.5f, at.y + 1.5f, colour);
            to.x = at.x + 1.0f;
            if (east)
                draw_stroke(s, clip, at, to, TEXT_LINE, colour);
            to.y = at.y + 1.0f;
            if (south_east && !east && !south)
                draw_stroke(s, clip, at, to, TEXT_LINE, colour);
            to.x = at.x;
            if (south)
                draw_stroke(s, clip, at, to, TEXT_LINE, colour);
            to.x = at.x - 1.0f;
            if (LIT(x - 1, y + 1) && !LIT(x - 1, y) && !south)
                draw_stroke(s, clip, at, to, TEXT_LINE, colour);
        }
#undef LIT
}

/* --- Positions between the pixels --------------------------------------- */

/* The game rounds what it projects to its pixels. Remember what was lost,
 * so that symbols can move smoothly and sit on their targets. */
static void remember_point(int16_t x, int16_t y, float exact_x, float exact_y)
{
    exact_point *p = &fine.exact[fine.exact_next++ % EXACT_POINTS];

    p->x = x;
    p->y = y;
    p->rest.x = exact_x - (float)x;
    p->rest.y = exact_y - (float)y;
}

static point2 find_rest(int x, int y)
{
    static const point2 none = { 0, 0 };
    unsigned i;

    for (i = 1; i <= EXACT_POINTS; ++i) {
        const exact_point *p = &fine.exact[(fine.exact_next - i) % EXACT_POINTS];
        if (p->x == x && p->y == y)
            return p->rest;
    }
    return none;
}

/* The same for a symbol. Aircraft in formation are often on the same pixel
 * of the game, which hides that there are several boxes: keep them on one
 * place. */
static point2 symbol_rest(int x, int y)
{
    exact_point *symbol = fine.symbols;
    unsigned i;

    for (i = 0; i < fine.symbol_count; ++i, ++symbol)
        if (symbol->x == x && symbol->y == y)
            return symbol->rest;
    if (i == EXACT_SYMBOLS)
        return find_rest(x, y);
    symbol->x = (int16_t)x;
    symbol->y = (int16_t)y;
    symbol->rest = find_rest(x, y);
    ++fine.symbol_count;
    return symbol->rest;
}

/* Where to draw something that the game puts at (X, Y) of the surface. */
static point2 place(const surface *s, int x, int y)
{
    point2 p = { (float)x, (float)y }, rest = { 0, 0 };

    if (s == &fine.screen) {
        if (fine.placement == PLACE_FOLLOW || fine.placement == PLACE_TAPE)
            rest = fine.shift;
        else if (fine.placement == PLACE_MATCH)
            rest = find_rest(x, y);
    }
    p.x += rest.x;
    p.y += rest.y;
    return p;
}

static void place_line(const surface *s, point2 *a, point2 *b, int x0, int y0, int x1, int y1)
{
    if (s == &fine.screen && fine.placement == PLACE_TAPE) {
        /* The arrows at the ends of the tape stay where they are. */
        int fixed = x0 == fine.tape_left || x0 == fine.tape_right ||
                    x1 == fine.tape_left || x1 == fine.tape_right;
        float shift = fixed ? 0.0f : fine.line_shift.x;

        a->x = (float)x0 + shift;
        a->y = (float)y0;
        b->x = (float)x1 + shift;
        b->y = (float)y1;
        return;
    }
    *a = place(s, x0, y0);
    *b = place(s, x1, y1);
}

static float line_width(const surface *s)
{
    return s == &fine.screen ? HUD_LINE * (float)s->width / 320.0f : PAGE_LINE;
}

/* --- Hooks: lines ------------------------------------------------------- */

static box line_area(int x0, int y0, int x1, int y1)
{
    box b = { x0 < x1 ? x0 : x1, y0 < y1 ? y0 : y1, (x0 > x1 ? x0 : x1) + 1,
              (y0 > y1 ? y0 : y1) + 1 };
    return b;
}

static void repeat_line(surface *s, box clip, int x0, int y0, int x1, int y1, uint8_t colour)
{
    point2 a, b;

    place_line(s, &a, &b, x0, y0, x1, y1);
    draw_line(s, clip, a, b, line_width(s), 1.0f, colour);
}

/* The runs of set bits in PATTERN, one bit per pixel. The game rotates the
 * pattern before it tests the lowest bit. */
static void repeat_dashes(surface *s, box clip, int x0, int y0, int x1, int y1, uint32_t pattern,
                          uint8_t colour)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y1 - y0 : y0 - y1;
    int last = dx > dy ? dx : dy, i, start;
    point2 a, b;

    place_line(s, &a, &b, x0, y0, x1, y1);
    if (pattern == 0xffffffffu || last == 0) {
        if (pattern & 2u)
            draw_line(s, clip, a, b, line_width(s), 1.0f, colour);
        return;
    }
    for (i = 0; i <= last; ++i) {
        float t0, t1;
        point2 from, to;

        if (!(pattern >> ((i + 1) & 31) & 1u))
            continue;
        start = i;
        while (i < last && (pattern >> ((i + 2) & 31) & 1u))
            ++i;
        t0 = ((float)start - 0.5f) / (float)last;
        t1 = ((float)i + 0.5f) / (float)last;
        from.x = a.x + t0 * (b.x - a.x);
        from.y = a.y + t0 * (b.y - a.y);
        to.x = a.x + t1 * (b.x - a.x);
        to.y = a.y + t1 * (b.y - a.y);
        draw_line(s, clip, from, to, line_width(s), 0.0f, colour);
    }
}

void renderer_viewport_five_c8ccc(uint16_t y1, uint16_t x1, uint16_t y0, uint16_t x0,
                                  uint16_t colour)
{
    int ax = (int16_t)x0, ay = (int16_t)y0, bx = (int16_t)x1, by = (int16_t)y1;
    box clip = view_window(), area = intersect(line_area(ax, ay, bx, by), clip);
    surface *s = begin(area);

    ef_original_renderer_viewport_five_c8ccc(y1, x1, y0, x0, colour);
    if (end(s, area))
        repeat_line(s, clip, ax, ay, bx, by, (uint8_t)colour);
}

void renderer_viewport_six_e7a34(uint16_t y1, uint16_t x1, uint16_t y0, uint16_t x0,
                                 uint16_t pattern, uint16_t colour)
{
    int ax = (int16_t)x0, ay = (int16_t)y0, bx = (int16_t)x1, by = (int16_t)y1;
    box clip = view_window(), area = intersect(line_area(ax, ay, bx, by), clip);
    surface *s = begin(area);

    ef_original_renderer_viewport_six_e7a34(y1, x1, y0, x0, pattern, colour);
    if (end(s, area))
        repeat_dashes(s, clip, ax, ay, bx, by, (pattern & 0xffu) * 0x01010101u, (uint8_t)colour);
}

void draw_line_cf3a4(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint8_t colour)
{
    int ax = (int16_t)x0, ay = (int16_t)y0, bx = (int16_t)x1, by = (int16_t)y1;
    box area = line_area(ax, ay, bx, by);
    surface *s = begin(area);

    ef_original_draw_line_cf3a4(x0, y0, x1, y1, colour);
    if (end(s, area)) {
        /* Lines without clipping of their own do not belong to a target. */
        enum placement saved = fine.placement;

        if (saved == PLACE_TAPE)
            fine.placement = PLACE_ROUNDED;
        repeat_line(s, whole(s), ax, ay, bx, by, colour);
        fine.placement = saved;
    }
}

void draw_patterned_line_10d040(uint32_t pattern, uint8_t colour, ef_addr32 ends)
{
    int ax = EF_S16(ends), ay = EF_S16(ends + 2u), bx = EF_S16(ends + 4u), by = EF_S16(ends + 6u);
    box area = line_area(ax, ay, bx, by);
    surface *s = begin(area);

    ef_original_draw_patterned_line_10d040(pattern, colour, ends);
    if (end(s, area))
        repeat_dashes(s, whole(s), ax, ay, bx, by, pattern, colour);
}

/* --- Hooks: rectangles and points --------------------------------------- */

static void repeat_fill(surface *s, box clip, box area, uint8_t colour)
{
    point2 at = place(s, area.left, area.top);

    fill_box(s, clip, at.x, at.y, at.x + (float)(area.right - area.left),
             at.y + (float)(area.bottom - area.top), colour);
}

void ef_fine_fill(uint32_t colour, int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                  void (*original)(uint32_t, int32_t, int32_t, int32_t, int32_t))
{
    box area = line_area(x0, y0, x1, y1);
    surface *s = begin(area);

    original(colour, x0, y0, x1, y1);
    if (end(s, area))
        repeat_fill(s, whole(s), area, (uint8_t)colour);
}

void fill_rect_clipped_cec00(uint32_t colour, int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{
    box area = line_area(x0, y0, x1, y1), clip = view_window();
    surface *s = begin(area);

    ef_original_fill_rect_clipped_cec00(colour, x0, y0, x1, y1);
    if (end(s, area))
        repeat_fill(s, clip, area, (uint8_t)colour);
}

void ef_fine_plot(uint8_t colour, int32_t x, int32_t y, void (*original)(uint8_t, int32_t, int32_t))
{
    box area = line_area(x, y, x, y);
    surface *s = begin(area);

    original(colour, x, y);
    if (end(s, area))
        repeat_fill(s, view_window(), area, colour);
}

/* --- Hooks: text -------------------------------------------------------- */

static void repeat_glyph(surface *s, const uint32_t rows[MAX_GLYPH], int height, int x, int y,
                         uint8_t colour)
{
    point2 at = place(s, x, y);

    if (fine.placement == PLACE_MATCH) { /* decided for the whole text */
        at.x = (float)x + fine.shift.x;
        at.y = (float)y + fine.shift.y;
    }
    draw_glyph(s, text_window(), rows, height, at.x, at.y, colour);
}

/* A glyph of the ball's size blanks the corners of the square around it. */
static void clear_around_ball(surface *s, box area, uint8_t colour)
{
    float scale = (float)s->scale, radius = (float)g_dial_radius * scale;
    int x, y;

    area = intersect(area, whole(s));
    for (y = area.top * (int)s->scale; y < area.bottom * (int)s->scale; ++y)
        for (x = area.left * (int)s->scale; x < area.right * (int)s->scale; ++x) {
            float dx = (float)x + 0.5f - (float)g_dial_x * scale;
            float dy = (float)y + 0.5f - (float)g_dial_y * scale;

            if (dx * dx + dy * dy > radius * radius)
                s->fine[(unsigned)y * s->width * s->scale + (unsigned)x] = colour;
        }
}

void draw_framed_panel_38be8(uint32_t id, uint32_t y, uint32_t x)
{
    fine.round_mask = 1;
    ef_original_draw_framed_panel_38be8(id, y, x);
    fine.round_mask = 0;
}

void draw_mono_glyph_cf7c4(ef_addr32 glyph, uint32_t y, uint32_t x, uint32_t colour)
{
    int width = EF_U8(glyph), height = EF_U8(glyph + 1u), left = (int16_t)x, top = (int16_t)y;
    box area = { left, top, left + width, top + height };
    surface *s = NULL;
    uint32_t rows[MAX_GLYPH] = { 0 };
    int i, k;

    if (width <= MAX_GLYPH && height <= MAX_GLYPH) {
        s = begin(area);
        for (i = 0; i < height; ++i)
            for (k = 0; k < (width + 7) / 8; ++k)
                rows[i] |= (uint32_t)EF_U8(glyph + 2u + (uint32_t)(i * ((width + 7) / 8) + k))
                           << (24 - 8 * k);
        for (i = 0; i < height && width > 0; ++i) /* no bits beyond the width */
            rows[i] &= 0xffffffffu << (32 - width);
    } else {
        ++fine.nested;
    }
    ef_original_draw_mono_glyph_cf7c4(glyph, y, x, colour);
    if (!end(s, area))
        return;
    if (fine.round_mask)
        clear_around_ball(s, area, (uint8_t)colour);
    else
        repeat_glyph(s, rows, height, left, top, (uint8_t)colour);
}

/* The fonts of the 640x480 mode have a byte per row and seven columns. */
static void read_font(uint32_t rows[MAX_GLYPH], ef_addr32 bits, int height)
{
    int i;

    for (i = 0; i < height; ++i)
        rows[i] = (uint32_t)(EF_U8(bits + (uint32_t)i) & 0xfeu) << 24;
}

static ef_addr32 glyph_7x9(uint32_t code)
{
    return code & 0x80u ? 0x0015feb0u + (code & 0x1fu) * 9u : 0x0015fc70u + (code & 0x3fu) * 9u;
}

void draw_glyph_7x9_e5e90(uint32_t x, uint32_t y, uint32_t code)
{
    box area = { (int)x, (int)y, (int)x + 7, (int)y + 9 };
    surface *s = begin(area);
    uint32_t rows[MAX_GLYPH];

    ef_original_draw_glyph_7x9_e5e90(x, y, code);
    if (end(s, area)) {
        read_font(rows, glyph_7x9(code), 9);
        repeat_glyph(s, rows, 9, (int)x, (int)y, EF_U8(0x00433ec0u));
    }
}

void draw_glyph_clipped_e5f64(int32_t x, int32_t y, uint32_t code)
{
    box area = { x, y, x + 7, y + 9 };
    surface *s = begin(area);
    uint32_t rows[MAX_GLYPH];

    ef_original_draw_glyph_clipped_e5f64(x, y, code);
    if (end(s, area)) {
        read_font(rows, glyph_7x9(code), 9);
        repeat_glyph(s, rows, 9, x, y, EF_U8(0x00433ec0u));
    }
}

void draw_glyph_7x7_e5cf0(int32_t x, int32_t y, int32_t glyph)
{
    box area = { x, y, x + 7, y + 7 };
    surface *s = begin(area);
    uint32_t rows[MAX_GLYPH];

    ef_original_draw_glyph_7x7_e5cf0(x, y, glyph);
    if (end(s, area)) {
        read_font(rows, 0x0015fab0u + (uint32_t)glyph * 7u, 7);
        repeat_glyph(s, rows, 7, x, y, EF_U8(0x00433eb0u));
    }
}

void draw_glyph_e5c30(uint32_t x, uint32_t y, uint32_t glyph)
{
    box area = { (int)x, (int)y, (int)x + 7, (int)y + 7 };
    surface *s = begin(area);
    uint32_t rows[MAX_GLYPH];

    ef_original_draw_glyph_e5c30(x, y, glyph);
    if (end(s, area)) {
        read_font(rows, 0x0015fab0u + glyph * 7u, 7);
        repeat_glyph(s, rows, 7, (int)x, (int)y, EF_U8(0x00433eb0u));
    }
}

void draw_prop_text_15a14(uint32_t colour, int32_t x, int32_t y, uint32_t text)
{
    if (fine.placement == PLACE_MATCH)
        fine.shift = find_rest((int16_t)x, (int16_t)y);
    ef_original_draw_prop_text_15a14(colour, x, y, text);
}

void draw_clipped_text_e605c(uint32_t colour, int32_t x, int32_t y, uint32_t text)
{
    if (fine.placement == PLACE_MATCH)
        fine.shift = find_rest(x, y);
    ef_original_draw_clipped_text_e605c(colour, x, y, text);
}

/* The message box moves its lines up by eight rows when it is full. */
void draw_text_box_1f994(int16_t index, ef_addr32 bitmap)
{
    enum { LINE = 8 };
    ef_addr32 record = 0x00127a98u + (uint32_t)((int32_t)index * 10);
    int width = EF_S16(record + 4u), height = EF_S16(record + 6u);
    int left = EF_S16(record) - (width >> 1), top = EF_S16(record + 2u) - (height >> 1);
    int8_t slot = (int8_t)EF_U8(record + 8u);
    surface *s;
    int y;

    ef_original_draw_text_box_1f994(index, bitmap);
    if (!fine.enabled || !fine.flying || fine.nested || slot == -1)
        return;
    s = find_page(get_texture_slot(slot));
    if (!s || left < 0 || top < 0 || height <= LINE || width <= 0 ||
        left + width > (int)s->width || top + height > (int)s->height)
        return;
    /* Did it, and is there anything to see of that? */
    for (y = 0; y < height - LINE; ++y)
        if (memcmp(ef_guest_memory_ptr(s->base + (uint32_t)((top + y) * (int)s->width + left)),
                   s->low + (top + y + LINE) * (int)s->width + left, (size_t)width) != 0)
            return;
    for (y = 0; y < height - LINE; ++y)
        if (memcmp(s->low + (top + y) * (int)s->width + left,
                   s->low + (top + y + LINE) * (int)s->width + left, (size_t)width) != 0)
            break;
    if (y == height - LINE)
        return;
    for (y = top; y < top + height - LINE; ++y) {
        unsigned pitch = s->width * s->scale, i;

        memmove(s->low + y * (int)s->width + left, s->low + (y + LINE) * (int)s->width + left,
                (size_t)width);
        for (i = 0; i < s->scale; ++i) {
            uint8_t *row = s->fine + ((unsigned)y * s->scale + i) * pitch + (unsigned)left * s->scale;
            memmove(row, row + LINE * s->scale * pitch, (unsigned)width * s->scale);
        }
    }
    touch(s);
}

/* From one display to another. Texel 0 is transparent. */
void blit_masked_cd82c(uint32_t y, uint32_t x, uint32_t height, uint32_t width, uint32_t src_y,
                       uint32_t src_x, uint32_t src)
{
    int left = (int16_t)x, top = (int16_t)y, from_x = (int16_t)src_x, from_y = (int16_t)src_y;
    int columns = (int)(width & 0xffffu), rows = (int)(height & 0xffffu);
    box area = { left, top, left + columns, top + rows };
    surface *target = fine.nested ? NULL : current_surface(), *source = NULL;
    unsigned i, k;

    if (target && target != &fine.screen)
        source = find_page(src);
    if (!source || source == target || left < 0 || top < 0 || from_x < 0 || from_y < 0 ||
        area.right > (int)target->width || area.bottom > (int)target->height ||
        from_x + columns > (int)source->width || from_y + rows > (int)source->height) {
        ef_original_blit_masked_cd82c(y, x, height, width, src_y, src_x, src);
        return;
    }
    take_pixels(source, whole(source));
    begin(area);
    ef_original_blit_masked_cd82c(y, x, height, width, src_y, src_x, src);
    end(target, area);
    for (i = 0; i < (unsigned)rows * target->scale; ++i) {
        uint8_t *out = target->fine + ((unsigned)top * target->scale + i) * target->width *
                       target->scale + (unsigned)left * target->scale;
        const uint8_t *in = source->fine + ((unsigned)from_y * source->scale + i) * source->width *
                            source->scale + (unsigned)from_x * source->scale;

        for (k = 0; k < (unsigned)columns * target->scale; ++k)
            if (in[k] != 0u)
                out[k] = in[k];
    }
}

/* --- Hooks: polygons ---------------------------------------------------- */

typedef struct corner { float x, y, z, u, v, shade; } corner;

static corner between(corner a, corner b, float t)
{
    corner c = { a.x + t * (b.x - a.x), a.y + t * (b.y - a.y), a.z + t * (b.z - a.z),
                 a.u + t * (b.u - a.u), a.v + t * (b.v - a.v), a.shade + t * (b.shade - a.shade) };
    return c;
}

/* A texel by its 16.16 coordinates, from the fine copy of the page if there
 * is one. */
static inline uint8_t sample_page(const uint8_t *page, const surface *source, uint32_t mask_u,
                                  uint32_t mask_v, int32_t u, int32_t v)
{
    uint32_t column = (uint32_t)(u >> 16) & mask_u, row = (uint32_t)(v >> 16) & mask_v;

    if (source && row < PAGE_HEIGHT) {
        uint32_t x = column * EF_SCENE_FINE_SCALE + (((uint32_t)u & 0xffffu) * EF_SCENE_FINE_SCALE >> 16);
        uint32_t y = row * EF_SCENE_FINE_SCALE + (((uint32_t)v & 0xffffu) * EF_SCENE_FINE_SCALE >> 16);
        return source->fine[y * EF_SCENE_FINE_WIDTH + x];
    }
    return page[row * 256u + column];
}

static int32_t fixed(float value)
{
    return (int32_t)(fminf(fmaxf(value, -32000.0f), 32000.0f) * 65536.0f);
}

static void fill_textured(uint8_t *row, int count, const ef_span_style *style, const surface *source,
                          corner at, corner step)
{
    const uint8_t *page = ef_guest_memory_ptr(style->page);
    uint32_t mask_u = style->tile_u - 1u, mask_v = style->tile_v - 1u;
    /* Most of these polygons are flat pictures: no division per pixel. */
    int flat = fabsf(step.z) * (float)count < 1e-6f * at.z, i;
    int32_t u = fixed(at.u / at.z), v = fixed(at.v / at.z);
    int32_t step_u = flat ? fixed(step.u / at.z) : 0, step_v = flat ? fixed(step.v / at.z) : 0;

    for (i = 0; i < count; ++i) {
        uint8_t texel = sample_page(page, source, mask_u, mask_v, u, v);

        if (style->kind == EF_SCENE_BLEND_TEXTURED)
            row[i] = style->blend_table[texel * 256u + row[i]];
        else if (style->kind != EF_SCENE_MASKED || texel != 0u)
            row[i] = style->lookup[texel];
        if (flat) {
            u += step_u;
            v += step_v;
        } else {
            float z = 1.0f / (at.z + (float)(i + 1) * step.z);

            u = fixed((at.u + (float)(i + 1) * step.u) * z);
            v = fixed((at.v + (float)(i + 1) * step.v) * z);
        }
    }
}

/* X and Y are fine pixels by now, U, V and SHADE divided by z, and Z is 1/z. */
static void fill_triangle(surface *s, box clip, const corner v[3], const ef_span_style *style,
                          const surface *source)
{
    const float x1 = v[1].x - v[0].x, y1 = v[1].y - v[0].y;
    const float x2 = v[2].x - v[0].x, y2 = v[2].y - v[0].y;
    const float area = x1 * y2 - x2 * y1;
    int scale = (int)s->scale, y, last;
    corner step;
    unsigned i;

    /* The game drops polygons that appear counterclockwise. */
    if (!(area > 1e-3f))
        return;
    /* Change from one pixel to the next on its right. */
    step = between(v[0], v[1], y2 / area);
    step.z += -y1 / area * (v[2].z - v[0].z) - v[0].z;
    step.u += -y1 / area * (v[2].u - v[0].u) - v[0].u;
    step.v += -y1 / area * (v[2].v - v[0].v) - v[0].v;
    step.shade += -y1 / area * (v[2].shade - v[0].shade) - v[0].shade;
    y = round_pixel(fminf(fminf(v[0].y, v[1].y), v[2].y));
    last = round_pixel(fmaxf(fmaxf(v[0].y, v[1].y), v[2].y));
    if (y < clip.top * scale) y = clip.top * scale;
    if (last > clip.bottom * scale) last = clip.bottom * scale;
    for (; y < last; ++y) {
        float at = (float)y + 0.5f, from = 1e9f, to = -1e9f;
        uint8_t *row = s->fine + (unsigned)y * s->width * s->scale;
        int x, right;

        for (i = 0; i < 3u; ++i) {
            const corner *a = &v[i], *b = &v[(i + 1u) % 3u];
            float cut;

            if ((a->y <= at) == (b->y <= at))
                continue;
            cut = a->x + (at - a->y) / (b->y - a->y) * (b->x - a->x);
            from = fminf(from, cut);
            to = fmaxf(to, cut);
        }
        x = round_pixel(from);
        right = round_pixel(to);
        if (x < clip.left * scale) x = clip.left * scale;
        if (right > clip.right * scale) right = clip.right * scale;
        if (style->kind == EF_SCENE_SOLID) {
            if (x < right)
                memset(row + x, style->colour, (size_t)(right - x));
            continue;
        }
        if (x >= right)
            continue;
        if (style->kind == EF_SCENE_REMAP) {
            for (; x < right; ++x)
                row[x] = style->lookup[row[x]];
        } else if (style->kind == EF_SCENE_STIPPLE) {
            for (x += (x + y + 1) & 1; x < right; x += 2)
                row[x] = style->colour;
        } else {
            float px = (float)x + 0.5f - v[0].x, py = at - v[0].y;
            float b = (px * y2 - x2 * py) / area, c = (x1 * py - px * y1) / area;
            corner first = between(v[0], v[1], b);

            first.z += c * (v[2].z - v[0].z);
            first.u += c * (v[2].u - v[0].u);
            first.v += c * (v[2].v - v[0].v);
            first.shade += c * (v[2].shade - v[0].shade);
            if (style->kind != EF_SCENE_SHADED) {
                fill_textured(row + x, right - x, style, source, first, step);
                continue;
            }
            for (i = 0; x < right; ++x, ++i) {
                float shade = (first.shade + (float)i * step.shade) / (first.z + (float)i * step.z);
                row[x] = style->lookup[(int)fminf(fmaxf(shade + 0.5f, 0.0f), 255.0f)];
            }
        }
    }
}

/* The corners in front of the camera. */
static unsigned read_polygon(uint32_t object, corner out[2 * MAX_CORNERS])
{
    ef_addr32 list = OBJECT_VERTICES(object);
    int32_t count = EF_S32(list), i;
    corner previous = { 0 }, next;
    unsigned used = 0;

    if (count < 3 || count > MAX_CORNERS)
        return 0;
    for (i = 0; i <= count; ++i) {
        ef_addr32 v = EF_U32(list + 4u + 4u * (uint32_t)(i % count));

        next.x = (float)EF_S32(v) / 65536.0f;
        next.y = (float)EF_S32(v + 4u) / 65536.0f;
        next.z = (float)EF_S32(v + 8u) / 65536.0f;
        /* The rasterizer rounds texels to the nearest. */
        next.u = (float)EF_S32(v + 0x24u) / 65536.0f + 0.5f;
        next.v = (float)EF_S32(v + 0x28u) / 65536.0f + 0.5f;
        next.shade = (float)EF_S32(v + 0x2cu) / 65536.0f;
        if (i > 0) {
            if ((previous.z < NEAR_DEPTH) != (next.z < NEAR_DEPTH))
                out[used++] = between(previous, next,
                                      (NEAR_DEPTH - previous.z) / (next.z - previous.z));
            if (next.z >= NEAR_DEPTH)
                out[used++] = next;
        }
        previous = next;
    }
    return used;
}

void ef_fine_polygon(uint32_t object, void (*original)(uint32_t))
{
    float focal_x = (float)(1u << (FOCAL_SHIFT_X & 31u));
    float focal_y = (float)(1u << (FOCAL_SHIFT_Y & 31u));
    float centre_x = (float)CENTRE_X / 65536.0f + 0.5f + fine.polygon_shift;
    float centre_y = (float)CENTRE_Y / 65536.0f + 0.5f + fine.polygon_shift;
    corner v[2 * MAX_CORNERS];
    ef_span_style style;
    unsigned count = 0, i;
    box clip = view_window(), area = { 32767, 32767, -32768, -32768 };
    surface *s = fine.nested ? NULL : current_surface(), *source = NULL;

    if (!s || !ef_read_span_style(&style, OBJECT_SPAN(object)) ||
        (count = read_polygon(object, v)) < 3u) {
        original(object); /* any pixels are taken over later */
        return;
    }
    for (i = 0; i < count; ++i) {
        float z = 1.0f / v[i].z;
        float x = fminf(fmaxf(v[i].x * z * focal_x + centre_x, -30000.0f), 30000.0f);
        float y = fminf(fmaxf(v[i].y * z * focal_y + centre_y, -30000.0f), 30000.0f);

        if (area.left > (int)x - 1) area.left = (int)x - 1;
        if (area.top > (int)y - 1) area.top = (int)y - 1;
        if (area.right < (int)x + 2) area.right = (int)x + 2;
        if (area.bottom < (int)y + 2) area.bottom = (int)y + 2;
        v[i].x = x * (float)s->scale;
        v[i].y = y * (float)s->scale;
        v[i].z = z;
        v[i].u *= z;
        v[i].v *= z;
        v[i].shade *= z;
    }
    area = intersect(area, clip);
    clip = intersect(clip, whole(s));
    if (style.page) {
        source = find_page(style.page);
        if (source == s)
            source = NULL;
        if (source)
            take_pixels(source, whole(source));
    }
    begin(area);
    original(object);
    end(s, area);
    for (i = 2; i < count; ++i) {
        corner triangle[3] = { v[0], v[i - 1u], v[i] };
        fill_triangle(s, clip, triangle, &style, source);
    }
}

/* The attitude ball of the displays is cut out of a square of an even number
 * of pixels, so its middle is a corner of pixels. */
void draw_dial_387e0(uint16_t angle, uint16_t rotation)
{
    fine.polygon_shift = g_dial_shape == 1u ? -0.5f : 0.0f;
    ef_original_draw_dial_387e0(angle, rotation);
    fine.polygon_shift = 0.0f;
}

/* --- Hooks: symbols that move between the pixels ------------------------ */

static void with_placement(enum placement placement, void (*original)(void))
{
    enum placement saved = fine.placement;

    fine.placement = placement;
    fine.shift.x = fine.shift.y = 0;
    original();
    fine.placement = saved;
}

uint32_t project_point_15c071(uint32_t depth, int32_t x, int32_t y, ef_addr32 out)
{
    uint32_t visible = ef_original_project_point_15c071(depth, x, y, out);
    float z = (float)(int32_t)depth / 65536.0f;

    if (visible && fine.flying) {
        int16_t column = EF_S16(out), row = EF_S16(out + 2u);

        remember_point(column, row,
                       (float)(x >> (EF_U8(0x0015c090u) & 31u)) / z + (float)EF_S16(0x0015bdb8u),
                       (float)(y >> (EF_U8(0x0015c0a4u) & 31u)) / z + (float)EF_S16(0x0015bdbcu));
        if (fine.placement == PLACE_FOLLOW) {
            fine.shift = symbol_rest(column, row);
            /* The flight path marker is held at the edge of the HUD. */
            if (row < (int16_t)g_tactical_min_y || row > (int16_t)g_tactical_max_y)
                fine.shift.y = 0;
        }
    }
    return visible;
}

void draw_waypoint_boxes_5f220(void)
{
    with_placement(PLACE_MATCH, ef_original_draw_waypoint_boxes_5f220);
}

void draw_contact_labels_5d1c4(void)
{
    with_placement(PLACE_FOLLOW, ef_original_draw_contact_labels_5d1c4);
}

void refresh_selected_label_5c354(void)
{
    with_placement(PLACE_FOLLOW, ef_original_refresh_selected_label_5c354);
}

void draw_tactical_marker_5c518(void)
{
    with_placement(PLACE_FOLLOW, ef_original_draw_tactical_marker_5c518);
}

void update_tactical_cursor_59fa4(void)
{
    with_placement(PLACE_FOLLOW, ef_original_update_tactical_cursor_59fa4);
}

/* The flight path marker. */
void draw_offset_frame_5b080(void)
{
    with_placement(PLACE_FOLLOW, ef_original_draw_offset_frame_5b080);
}

/* The diamond around a target that was projected earlier in the frame. */
void draw_diamond_5d48c(uint32_t x, uint32_t y)
{
    enum placement saved = fine.placement;

    if (saved == PLACE_ROUNDED) {
        fine.placement = PLACE_FOLLOW;
        fine.shift = symbol_rest((int16_t)x, (int16_t)y);
    }
    ef_original_draw_diamond_5d48c(x, y);
    fine.placement = saved;
}

/* The pitch ladder: work out its points as the original does, but without
 * rounding, before it draws them. */
static float plane_axis(uint32_t from_y, uint32_t from_x, uint32_t shift, uint16_t centre,
                        int32_t x, int32_t y, float depth)
{
    int32_t sum = (int32_t)((uint32_t)y * from_y + (uint32_t)x * from_x);

    return (float)(sum >> (shift & 31u)) / depth + (float)(int16_t)centre;
}

static void remember_ladder_point(float base_x, float base_y, const uint16_t base[2], int16_t x,
                                  int16_t y, int16_t roll, int16_t add_x, int16_t add_y)
{
    float sine = (float)SINE(roll) / 32768.0f, cosine = (float)COSINE(roll) / 32768.0f;
    uint16_t turned[2];

    rotate_point_dc7e4(ef_guest_address(turned), x, y);
    remember_point((int16_t)(turned[0] + base[0] + add_x), (int16_t)(turned[1] + base[1] + add_y),
                   (float)x * cosine - (float)y * sine + base_x + (float)add_x,
                   (float)y * cosine + (float)x * sine + base_y + (float)add_y);
}

void draw_compass_strip_3bf44(int16_t colour, int16_t pitch, int16_t roll)
{
    enum { ROWS = 37, ROW_BYTES = 0x48 };
    ef_addr32 table = EF_U32(0x0012637cu + (uint32_t)g_tactical_display_mode * 4u);
    int32_t first = -(int32_t)pitch / 0x38e + 15, i;
    int16_t turn = (int16_t)-roll;
    enum placement saved = fine.placement;

    if (current_surface() == &fine.screen) {
        load_sincos_dc7bc((uint16_t)turn);
        for (i = first; i <= first + 6; ++i) {
            ef_addr32 row = table + (uint32_t)(i * ROW_BYTES);
            int32_t x, y, sum;
            uint16_t base[2];
            float depth, base_x, base_y;
            uint32_t k;

            if (i < 0 || i >= ROWS)
                continue;
            x = EF_S16(row + 0x42u);
            y = EF_S16(row + 0x40u);
            pair_word_dc5a9(x, y, ef_guest_address(base));
            sum = (int32_t)((uint32_t)y * EF_U32(0x000dc5b6u) + (uint32_t)x * EF_U32(0x000dc5bfu));
            depth = fmaxf((float)sum / 65536.0f, 32.0f);
            base_x = plane_axis(EF_U32(0x000dc5d7u), EF_U32(0x000dc5e0u), EF_U8(0x000dc5e8u),
                                EF_U16(0x000dc606u), x, y, depth);
            base_y = plane_axis(EF_U32(0x000dc60fu), EF_U32(0x000dc618u), EF_U8(0x000dc620u),
                                EF_U16(0x000dc63eu), x, y, depth);
            for (k = 0; k < 16u; k += 2u) {
                remember_ladder_point(base_x, base_y, base, EF_S16(row + k),
                                      EF_S16(row + 0x10u + k), turn, 0, 0);
                remember_ladder_point(base_x, base_y, base, EF_S16(row + 0x20u + k),
                                      EF_S16(row + 0x30u + k), turn, 0, 0);
            }
            remember_ladder_point(base_x, base_y, base, EF_S16(row), EF_S16(row + 0x10u), turn,
                                  (int16_t)(2 << g_tactical_display_mode),
                                  (int16_t)(-2 * (1 << g_tactical_display_mode)));
        }
        fine.placement = PLACE_MATCH;
    }
    ef_original_draw_compass_strip_3bf44(colour, pitch, roll);
    fine.placement = saved;
}

/* How far the game's rounding moves a mark of the heading tape, which has
 * 24 pixels for ten degrees. */
static float tape_rest(uint16_t heading)
{
    int32_t tenths = (int32_t)heading * 3600 >> 16;
    float exact = fmodf((float)heading * (3600.0f / 65536.0f), 100.0f) * 0.24f;

    return exact - (float)(tenths % 100 * 24 / 100);
}

void draw_heading_tape_5b2f0(void)
{
    enum placement saved = fine.placement;
    int half = 0x20 << g_tactical_display_mode, middle = (int16_t)g_tactical_coordinate_offset_x;
    float zoom = (float)(1 << g_tactical_display_mode);

    fine.placement = PLACE_TAPE;
    fine.shift.x = -tape_rest((uint16_t)g_view_heading) * zoom;
    fine.shift.y = 0;
    fine.line_shift.x = fine.shift.x + tape_rest((uint16_t)g_info_heading) * zoom;
    fine.tape_left = middle - half;
    fine.tape_right = middle + half;
    ef_original_draw_heading_tape_5b2f0();
    fine.placement = saved;
}
