/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>
#ifndef __WATCOMC__
#include <math.h>
#endif

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

typedef struct EF_PACKED outline_view {
    uint8_t prefix[0x41];
    uint16_t y_origin;
    uint16_t x_origin;
    uint8_t reserved1[0x24];
    uint16_t y_clip_origin;
    uint16_t x_clip_origin;
    uint8_t reserved2[4];
    uint16_t y_translation;
    uint16_t x_translation;
    uint8_t reserved3[0x2a];
    double scale;
} outline_view;

EF_STATIC_ASSERT(outline_y_clip_origin, offsetof(outline_view, y_clip_origin) == 0x69);
EF_STATIC_ASSERT(outline_y_translation, offsetof(outline_view, y_translation) == 0x71);
EF_STATIC_ASSERT(outline_scale, offsetof(outline_view, scale) == 0x9f);

typedef struct outline_projection {
    int32_t coordinate;
    int32_t offset;
    int32_t result;
} outline_projection;

#ifdef __WATCOMC__
static void project_outline_coordinate(outline_projection *projection, const double *scale);
#pragma aux project_outline_coordinate = \
    "fild dword ptr ss:[eax]" "fmul qword ptr [edx]" \
    "fiadd dword ptr ss:[eax+4]" "call truncate_9d72c" \
    "fistp dword ptr ss:[eax+8]" parm [eax] [edx] modify exact []
#else
/* truncate_9d72c chops toward zero; fistp then stores the integral value,
 * or the integer indefinite when it does not fit. */
static int32_t store_outline_integer(long double value)
{
    value = truncl(value);
    if (!(value >= -2147483648.0L && value < 2147483648.0L))
        return INT32_MIN;
    return (int32_t)value;
}

static void project_outline_coordinate(outline_projection *projection, const double *scale)
{
    projection->result = store_outline_integer(
        (long double)projection->coordinate * *scale + projection->offset);
}
#endif

static int32_t project_outline(int16_t coordinate, int16_t offset, const outline_view *view)
{
    outline_projection projection;
    projection.coordinate = coordinate;
    projection.offset = offset;
    project_outline_coordinate(&projection, &view->scale);
    return projection.result;
}

/* 0xc9a98. Draw the four sides in the original viewport order. */
void draw_scaled_outline_c9a98(uint32_t color, uint32_t first_y, uint32_t first_x,
                              uint32_t second_y, uint32_t second_x)
{
    const outline_view *view = ef_guest_memory_ptr(g_renderer_view_context);
    uint32_t marker = (uint8_t)color;
    int16_t y_offset;
    int16_t x_offset;
    int32_t near_y;
    int32_t near_x;
    int32_t far_y;
    int32_t far_x;

    if (!view || (int16_t)first_y == (int16_t)second_y ||
        (int16_t)first_x == (int16_t)second_x)
        return;

    y_offset = (int16_t)(view->y_origin + view->y_translation - view->y_clip_origin);
    x_offset = (int16_t)(view->x_origin + view->x_translation - view->x_clip_origin);

    near_y = project_outline((int16_t)first_y, y_offset, view);
    near_x = project_outline((int16_t)first_x, x_offset, view);
    far_x = project_outline((int16_t)second_x, x_offset, view);
    draw_tactical_line(far_x, near_y, near_x, near_y, marker);

    view = ef_guest_memory_ptr(g_renderer_view_context);
    near_y = project_outline((int16_t)first_y, y_offset, view);
    far_x = project_outline((int16_t)second_x, x_offset, view);
    far_y = project_outline((int16_t)second_y, y_offset, view);
    draw_tactical_line(far_x, far_y, far_x, near_y, marker);

    view = ef_guest_memory_ptr(g_renderer_view_context);
    far_y = project_outline((int16_t)second_y, y_offset, view);
    far_x = project_outline((int16_t)second_x, x_offset, view);
    near_x = project_outline((int16_t)first_x, x_offset, view);
    draw_tactical_line(near_x, far_y, far_x, far_y, marker);

    view = ef_guest_memory_ptr(g_renderer_view_context);
    far_y = project_outline((int16_t)second_y, y_offset, view);
    near_x = project_outline((int16_t)first_x, x_offset, view);
    near_y = project_outline((int16_t)first_y, y_offset, view);
    draw_tactical_line(near_x, near_y, near_x, far_y, marker);
}
typedef struct centered_projection {
    int32_t coordinate;
    int32_t offset;
    int32_t half_extent;
    int32_t result;
} centered_projection;

#ifdef __WATCOMC__
static void project_centered_coordinate(centered_projection *projection, const double *scale);
#pragma aux project_centered_coordinate = \
    "fild dword ptr ss:[eax]" "fmul qword ptr [edx]" \
    "fiadd dword ptr ss:[eax+4]" "fiadd dword ptr ss:[eax+8]" \
    "call truncate_9d72c" "fistp dword ptr ss:[eax+12]" \
    parm [eax] [edx] modify exact []
#else
static void project_centered_coordinate(centered_projection *projection, const double *scale)
{
    long double value = (long double)projection->coordinate * *scale;
    value += projection->offset;
    value += projection->half_extent;
    projection->result = store_outline_integer(value);
}
#endif

static int32_t project_centered(int16_t coordinate, int16_t offset, int32_t half_extent,
                                const outline_view *view)
{
    centered_projection projection;
    projection.coordinate = coordinate;
    projection.offset = offset;
    projection.half_extent = half_extent;
    project_centered_coordinate(&projection, &view->scale);
    return projection.result;
}

/* 0xc9cac. Project the center, then apply the screen-space half extents. */
void draw_centered_outline_c9cac(uint32_t color, uint32_t center_y, uint32_t center_x,
                                uint32_t height, uint32_t width)
{
    const outline_view *view = ef_guest_memory_ptr(g_renderer_view_context);
    uint32_t marker = (uint8_t)color;
    int32_t half_height = (int16_t)height / 2;
    int32_t half_width = (int16_t)width / 2;
    int16_t y_offset;
    int16_t x_offset;
    int32_t top;
    int32_t bottom;
    int32_t left;
    int32_t right;

    if (!view)
        return;

    y_offset = (int16_t)(view->y_origin + view->y_translation - view->y_clip_origin);
    x_offset = (int16_t)(view->x_origin + view->x_translation - view->x_clip_origin);

    top = project_centered((int16_t)center_y, y_offset, -half_height, view);
    left = project_centered((int16_t)center_x, x_offset, -half_width, view);
    right = project_centered((int16_t)center_x, x_offset, half_width, view);
    draw_tactical_line(right, top, left, top, marker);

    view = ef_guest_memory_ptr(g_renderer_view_context);
    top = project_centered((int16_t)center_y, y_offset, -half_height, view);
    right = project_centered((int16_t)center_x, x_offset, half_width, view);
    bottom = project_centered((int16_t)center_y, y_offset, half_height, view);
    draw_tactical_line(right, bottom, right, top, marker);

    view = ef_guest_memory_ptr(g_renderer_view_context);
    bottom = project_centered((int16_t)center_y, y_offset, half_height, view);
    right = project_centered((int16_t)center_x, x_offset, half_width, view);
    left = project_centered((int16_t)center_x, x_offset, -half_width, view);
    draw_tactical_line(left, bottom, right, bottom, marker);

    view = ef_guest_memory_ptr(g_renderer_view_context);
    bottom = project_centered((int16_t)center_y, y_offset, half_height, view);
    left = project_centered((int16_t)center_x, x_offset, -half_width, view);
    top = project_centered((int16_t)center_y, y_offset, -half_height, view);
    draw_tactical_line(left, top, left, bottom, marker);
}
typedef struct marker_vertex {
    int16_t y;
    int16_t x;
} marker_vertex;

EF_STATIC_ASSERT(marker_vertex_size, sizeof(marker_vertex) == 4);

#ifdef __WATCOMC__
extern const marker_vertex g_map_triangle[], g_map_pentagon[], g_map_hexagon[];
extern const marker_vertex g_map_rectangle[], g_map_octagon[], g_map_dodecagon[];
#else
#define g_map_triangle ((const marker_vertex *)ef_guest_memory_ptr(0x00126584u))
#define g_map_pentagon ((const marker_vertex *)ef_guest_memory_ptr(0x00126590u))
#define g_map_hexagon ((const marker_vertex *)ef_guest_memory_ptr(0x001265a4u))
#define g_map_rectangle ((const marker_vertex *)ef_guest_memory_ptr(0x001265bcu))
#define g_map_octagon ((const marker_vertex *)ef_guest_memory_ptr(0x001265ccu))
#define g_map_dodecagon ((const marker_vertex *)ef_guest_memory_ptr(0x001265ecu))
#endif

/* 0x4110c. Rotate and close a map marker's outline around its center. */
void draw_map_marker_outline_4110c(uint32_t shape, int16_t marker, int16_t y, int16_t x,
                                 int16_t fallback_count, uint32_t angle)
{
    const outline_view *view = ef_guest_memory_ptr(g_renderer_view_context);
    const marker_vertex *outline;
    int16_t center_y = (int16_t)project_outline(y, g_map_marker_y_offset, view);
    int16_t center_x = (int16_t)project_outline(x, g_map_marker_x_offset, view);
    int count;
    int i;

    switch ((uint16_t)shape) {
    case 1: outline = g_map_triangle; count = 3; break;
    case 2: outline = g_map_pentagon; count = 5; break;
    case 3: outline = g_map_hexagon; count = 6; break;
    case 4: outline = g_map_rectangle; count = 4; break;
    case 5: outline = g_map_octagon; count = 8; break;
    case 6: outline = g_map_dodecagon; count = 12; break;
    default:
        outline = g_map_triangle;
        count = fallback_count > 1 ? fallback_count : 1;
        break;
    }

    g_map_marker_outline = ef_guest_address(outline);
    load_sincos_dc7bc((uint16_t)angle);
    for (i = 0; i < count; ++i) {
        marker_vertex first;
        marker_vertex second;
        const marker_vertex *vertices = ef_guest_memory_ptr(g_map_marker_outline);
        rotate_point_dc7e4(ef_guest_address(&first), vertices[i].y, vertices[i].x);
        vertices = ef_guest_memory_ptr(g_map_marker_outline);
        vertices += i + 1 == count ? 0 : i + 1;
        rotate_point_dc7e4(ef_guest_address(&second), vertices->y, vertices->x);
        draw_tactical_line(center_x + second.x, center_y + second.y,
                           center_x + first.x, center_y + first.y, marker);
    }
}
#ifdef __WATCOMC__
static void load_cursor_axis(const double *scale, int16_t coordinate, int16_t offset);
#pragma aux load_cursor_axis = \
    "push ebx" "push edx" "fild word ptr [esp]" "fmul qword ptr [eax]" \
    "fild word ptr [esp+4]" "faddp st(1),st" "add esp,8" \
    parm [eax] [edx] [ebx] modify exact []

static void copy_cursor_axis(void);
#pragma aux copy_cursor_axis = "fld st(0)" modify exact []
static void swap_cursor_axes(void);
#pragma aux swap_cursor_axes = "fxch st(1)" modify exact []
static void displace_cursor_axis(const double *delta);
#pragma aux displace_cursor_axis = "fadd qword ptr [eax]" parm [eax] modify exact []
static int32_t round_cursor_axis(void);
#pragma aux round_cursor_axis = "call truncate_9d72c" \
    "push eax" "fistp dword ptr [esp]" "pop eax" value [eax] modify exact [eax]
#else
/* The original keeps the projected axes on the x87 stack between the
 * integer conversions; model that stack with extended temporaries. */
static long double cursor_stack[4];
static int cursor_depth;

static void load_cursor_axis(const double *scale, int16_t coordinate, int16_t offset)
{
    long double value = (long double)coordinate * *scale;
    cursor_stack[cursor_depth++] = value + (long double)offset;
}

static void copy_cursor_axis(void)
{
    cursor_stack[cursor_depth] = cursor_stack[cursor_depth - 1];
    cursor_depth++;
}

static void swap_cursor_axes(void)
{
    long double top = cursor_stack[cursor_depth - 1];
    cursor_stack[cursor_depth - 1] = cursor_stack[cursor_depth - 2];
    cursor_stack[cursor_depth - 2] = top;
}

static void displace_cursor_axis(const double *delta)
{
    cursor_stack[cursor_depth - 1] += *delta;
}

static int32_t round_cursor_axis(void)
{
    return store_outline_integer(cursor_stack[--cursor_depth]);
}
#endif

/* Each stroke shares the projected axes across multiple integer conversions. */
static void draw_cursor_vertical(void)
{
    const outline_view *view = ef_guest_memory_ptr(g_renderer_view_context);
    int32_t top;
    int32_t bottom;
    int32_t right;

    load_cursor_axis(&view->scale, g_map_cursor_previous_y, g_map_marker_y_offset);
    copy_cursor_axis();
    displace_cursor_axis(&g_map_cursor_top);
    top = round_cursor_axis();

    load_cursor_axis(&view->scale, g_map_cursor_previous_x, g_map_marker_x_offset);
    displace_cursor_axis(&g_map_cursor_right);
    right = round_cursor_axis();
    displace_cursor_axis(&g_map_cursor_bottom);
    bottom = round_cursor_axis();

    draw_tactical_line(right, bottom, right, top, 1);
}

static void draw_cursor_diagonal(const double *end_y_offset)
{
    const outline_view *view = ef_guest_memory_ptr(g_renderer_view_context);
    int32_t start_y;
    int32_t start_x;
    int32_t end_y;
    int32_t end_x;

    load_cursor_axis(&view->scale, g_map_cursor_previous_y, g_map_marker_y_offset);
    copy_cursor_axis();
    start_y = round_cursor_axis();

    load_cursor_axis(&view->scale, g_map_cursor_previous_x, g_map_marker_x_offset);
    copy_cursor_axis();
    displace_cursor_axis(&g_map_cursor_left);
    start_x = round_cursor_axis();
    swap_cursor_axes();
    displace_cursor_axis(end_y_offset);
    end_y = round_cursor_axis();
    displace_cursor_axis(&g_map_cursor_right);
    end_x = round_cursor_axis();

    draw_tactical_line(end_x, end_y, start_x, start_y, 1);
}

/* 0x4161c. Draw the marker at the previous endpoint, then save the next one. */
void draw_map_cursor_4161c(uint32_t color, int16_t index, uint8_t label, int16_t next_y,
                          uint32_t next_x)
{
    if (index > 0) {
        ef_addr32 filename = ef_guest_address(g_campaign_map_filename);
        uint32_t line_color = (uint8_t)color;
        if (guest_strcmp(filename, ef_guest_address(g_norway_map_filename)) == 0 ||
            guest_strcmp(filename, ef_guest_address(g_map03_filename)) == 0)
            line_color = 15;
        draw_scaled_rect_c95ac(line_color, g_map_cursor_previous_y, g_map_cursor_previous_x,
                               next_y, (int16_t)next_x);
    }

    if (guest_strcmp(g_map_cursor_labels[label], ef_guest_address(g_strike_target_label)) == 0) {
        draw_cursor_vertical();
        draw_cursor_diagonal(&g_map_cursor_top);
        draw_cursor_diagonal(&g_map_cursor_bottom);
    } else {
        ef_addr32 sprite = g_map_sprite_sheet + g_map_cursor_sheet_column +
            (uint32_t)(index - 1) * 20u + (uint32_t)g_map_cursor_sheet_row * 640u;
        draw_scaled_sprite_ca620(sprite, (int16_t)(g_map_cursor_previous_y - 10),
                                 (int16_t)(g_map_cursor_previous_x - 7), 20, 13, 640);
    }

    g_map_cursor_previous_y = next_y;
    g_map_cursor_previous_x = (int16_t)next_x;
}

/* Store the integral x87 result without an intermediate double rounding. */
#ifdef __WATCOMC__
static int32_t store_tactical_integer(double angle);
#pragma aux store_tactical_integer = "push eax" "fistp dword ptr [esp]" "pop eax"     parm [8087] value [eax] modify exact [eax]
#else
static int32_t store_tactical_integer(double angle)
{
    return (int32_t)angle;
}
#endif

/* 0x5dc20, 497 bytes. Draw a two-segment bearing marker for an object. */
void draw_tactical_bearing_5dc20(int16_t x, int16_t y, int16_t size, ef_addr32 address)
{
    const ef_motion_object *object = ef_guest_memory_ptr(address);
    const ef_motion_object *watched = ef_guest_memory_ptr(
        lookup_filtered_indexed_object((int16_t)(g_grid_secondary_selector >> 16)));
    int16_t screen[3][2];
    volatile double dx;
    volatile double dy;
    int32_t bearing;
    unsigned index;

    g_tactical_bearing_vertices[0][0] = (int16_t)(-(int32_t)size / 3);
    g_tactical_bearing_vertices[0][1] = (int16_t)((int32_t)size * 2);
    g_tactical_bearing_vertices[1][1] = (int16_t)((int32_t)size * 4 / 3);
    dx = object->position[0] - watched->position[0];
    dy = object->position[1] - watched->position[1];
    g_tactical_bearing_vertices[2][0] = (int16_t)((int32_t)size / 3);
    g_tactical_bearing_vertices[2][1] = g_tactical_bearing_vertices[0][1];

    bearing = store_tactical_integer(truncate_9d72c(
        atan2_b4620(dy, dx) * 32767.0 * 0.3183098861827565));
    load_sincos_dc7bc((uint16_t)((uint32_t)(int32_t)object->heading_word - (uint32_t)bearing));

    for (index = 0; index < 3; ++index)
        rotate_point_dc7e4(ef_guest_address(&screen[index]),
                           g_tactical_bearing_vertices[index][0],
                           g_tactical_bearing_vertices[index][1]);

    for (index = 0; index < 3; ++index) {
        screen[index][0] = (int16_t)(screen[index][0] + x);
        screen[index][1] = (int16_t)(screen[index][1] + y);
    }
    draw_tactical_line(screen[1][1], screen[1][0], screen[0][1], screen[0][0], g_tactical_marker_code);
    draw_tactical_line(screen[2][1], screen[2][0], screen[1][1], screen[1][0], g_tactical_marker_code);
}

#define TACTICAL_LABELS_ENABLED 0x001a6636u
#define TACTICAL_WATCHED_ROW 0x001f71ccu
#define TACTICAL_PLAYER_IDS 0x001a63b0u
#define TACTICAL_PLAYER_NAMES 0x001a62f0u
#define TACTICAL_PLAYER_NAME_LENGTH 17u

static void draw_tactical_dashes(int32_t y0, int32_t x0, int32_t y1, int32_t x1)
{
    guest_fn_e7a34_x(y0, x0, y1, x1, 0xaaaau, g_tactical_marker_code);
}

static uint16_t tactical_marker_locator(const ef_motion_object *object)
{
    const ef_world_grid_cell *cell = ef_guest_memory_ptr(
        g_world_grid_base + (int32_t)object->world_grid_row * sizeof(*cell));
    return (uint32_t)cell->locator_packed >> 16;
}

static void draw_centered_tactical_label(ef_addr32 label, uint32_t color,
                                         int32_t center, int16_t y)
{
    /* The original width call sees y and the label after the format. */
    int16_t width = (int16_t)formatted_width_48da0(label, (int32_t)y, label);

    draw_formatted_text_mode_48bb0(color, (uint8_t)(1 - g_tactical_display_mode),
                                   (int16_t)(center - (width >> 1)), y, label);
}

/* 0x5d87c, 843 bytes. Draw a dashed marker and the associated object label. */
void draw_dashed_tactical_marker_5d87c(int16_t x, int16_t y, ef_addr32 address)
{
    const ef_motion_object *object = ef_guest_memory_ptr(address);
    int16_t size = (int16_t)((uint32_t)g_tactical_cross_radius
                            << (g_tactical_display_mode & 31u));
    int32_t left = (int32_t)x - size;
    int32_t right = (int32_t)x + size;
    int32_t top = (int32_t)y - size;
    int32_t bottom = (int32_t)y + size;
    int32_t label_y = (int32_t)y + 2 * size;
    ef_addr32 label;

    draw_tactical_dashes(top, right, top, left);
    draw_tactical_dashes(bottom, right, top, right);
    draw_tactical_dashes(bottom, left, bottom, right);
    draw_tactical_dashes(top, left, bottom, left);
    if (address != 0)
        draw_tactical_bearing_5dc20(x, y, size, address);

    if (tactical_marker_locator(object) == g_info_target_id) {
        draw_tactical_dashes(bottom, right, top, left);
        draw_tactical_dashes(top, right, bottom, left);
    }

    if (EF_U16(TACTICAL_LABELS_ENABLED) == 0)
        return;

    if (g_world_grid_mode != 0) {
        int32_t player = object->network_player;
        uint32_t color = 2u;
        uint16_t object_id = (uint32_t)object->index_packed >> 16;

        if (player >= 8 || EF_U16(TACTICAL_PLAYER_IDS + player * 2) != object_id)
            return;
        label = TACTICAL_PLAYER_NAMES + player * TACTICAL_PLAYER_NAME_LENGTH;
        if (label == 0)
            return;
        draw_centered_tactical_label(label, 3u, x + 1, (int16_t)(label_y + 1));
        if (g_kots_lock == 1 || tactical_marker_locator(object) == 0)
            color = 12u;
        draw_centered_tactical_label(label, color, x, (int16_t)label_y);
        return;
    }

    if (object->world_grid_row != EF_S16(TACTICAL_WATCHED_ROW) ||
        (object->flags & 4u) != 0)
        return;
    label = address + offsetof(ef_motion_object, tactical_label);
    if (label == 0)
        return;
    draw_centered_tactical_label(label, 3u, x + 1, (int16_t)(label_y + 1));
    draw_centered_tactical_label(label, 2u, x, (int16_t)label_y);
}

static int32_t tactical_gear_label_half_width(ef_addr32 label)
{
    int16_t width = (int16_t)formatted_text_width_48c34(
        g_tactical_display_mode == 1 ? 0u : 1u, label);
    return ((int32_t)width - 1) >> 1;
}

static void latch_tactical_gear_clip(void)
{
    store_four_dwords_17cf9c(g_tactical_min_x, g_tactical_max_x,
                             g_tactical_min_y, g_tactical_max_y);
    latch_values_ce328(g_tactical_min_x, g_tactical_max_x,
                       g_tactical_min_y, g_tactical_max_y);
}

/* 0x5c0cc, 521 bytes. Draw the gear-status bar and its travel label. */
void draw_tactical_gear_indicator_5c0cc(void)
{
    int32_t offset = 3 * g_tactical_layouts[g_tactical_layout_index].indicator_y / 4;
    int16_t x = g_tactical_coordinate_offset_x;
    uint8_t zoom = g_tactical_display_mode;
    int32_t gap = zoom == 0 ? 5 : 7;
    int16_t y = (int16_t)(((uint32_t)offset << (zoom & 31u))
                          + g_tactical_coordinate_offset_y);
    int32_t height = store_tactical_integer(truncate_9d72c(
        -g_tactical_gear_height * g_tactical_feet_per_meter));
    ef_addr32 label = ef_guest_address(g_tactical_gear_transition_text);
    int32_t half_width = tactical_gear_label_half_width(label);
    int16_t text_y;
    int16_t level;

    if (height > 1000 && g_landing_gear_down == 0)
        return;

    latch_tactical_gear_clip();
    g_tactical_pending_line.color = g_tactical_marker_code;
    g_tactical_pending_line.x0 = (int16_t)(x - half_width);
    g_tactical_pending_line.y0 = y;
    g_tactical_pending_line.x1 = (int16_t)(x + half_width);
    g_tactical_pending_line.y1 = y;
    forward_record_cf78c();

    level = g_tactical_gear_level;
    if (level == 0) {
        label = ef_guest_address(g_tactical_gear_deployed_text);
        text_y = (int16_t)(y + (gap >> 1));
        half_width = tactical_gear_label_half_width(label);
    } else if (level <= 80) {
        text_y = (int16_t)(y - (gap >> 1));
    } else if (level == 100) {
        return;
    } else {
        label = ef_guest_address(g_tactical_gear_retracting_text);
        text_y = (int16_t)(y - gap);
        half_width = tactical_gear_label_half_width(label);
    }
    draw_formatted_text_mode_48bb0(g_tactical_marker_code,
                                   (uint8_t)(1 - g_tactical_display_mode),
                                   (int16_t)(x - half_width), text_y, label);
}

/* The guest uses a 32-bit shift count and wraps its unsigned offsets. */
static uint32_t tactical_scaled_offset(int32_t value, uint8_t zoom)
{
    return (uint32_t)value << (zoom & 31u);
}

static void draw_tactical_climb_tick(int16_t x, int16_t base_y, int32_t offset,
                                      ef_addr32 label)
{
    uint8_t zoom = g_tactical_display_mode;
    uint32_t y = (uint32_t)base_y + tactical_scaled_offset(offset, zoom);
    int16_t label_y;
    int32_t width;

    draw_tactical_line(y, x, y, (uint32_t)x - tactical_scaled_offset(2, zoom),
                        g_tactical_marker_code);
    zoom = g_tactical_display_mode;
    if (zoom == 0)
        return;

    label_y = (int16_t)((uint32_t)base_y + tactical_scaled_offset(offset, zoom) - 2u);
    width = formatted_text_width_48c34(1u, label, (int32_t)label_y, label);
    draw_formatted_text_mode_48bb0(g_tactical_marker_code, 1u,
        (int16_t)((uint32_t)x - width - tactical_scaled_offset(3, g_tactical_display_mode)),
        label_y, label);
}

/* 0x5ba10, 891 bytes. Draw the altitude dots and the climb-rate pointer. */
void draw_tactical_altitude_scale_5ba10(int16_t x, int16_t y)
{
    int32_t last_dot;
    int32_t dot;
    uint8_t zoom;
    int16_t climb;
    uint32_t arm;

    if (g_tactical_altitude_ring_ready == 0)
        build_ring_table_5b9a8();

    last_dot = (g_info_altitude % 1000) / 100;
    zoom = g_tactical_display_mode;
    x = (int16_t)(tactical_scaled_offset(x, zoom) + g_tactical_coordinate_offset_x);
    y = (int16_t)(tactical_scaled_offset(y, zoom) + g_tactical_coordinate_offset_y);
    for (dot = 0; dot <= last_dot; ++dot) {
        zoom = g_tactical_display_mode;
        plot_byte_clipped(g_tactical_marker_code,
            (int32_t)((uint32_t)x + tactical_scaled_offset(g_tactical_altitude_ring[dot].x, zoom)),
            (int32_t)((uint32_t)y - tactical_scaled_offset(g_tactical_altitude_ring[dot].y, zoom)));
    }

    if (g_cockpit_mode != 2 && g_cockpit_mode != 6)
        return;

    zoom = g_tactical_display_mode;
    y = (int16_t)((uint32_t)y + tactical_scaled_offset(16, zoom));
    draw_tactical_line((uint32_t)y + tactical_scaled_offset(20, zoom), x,
                        (uint32_t)y - tactical_scaled_offset(2, zoom), x,
                        g_tactical_marker_code);
    draw_tactical_climb_tick(x, y, 0, ef_guest_address(g_tactical_climb_top_text));
    draw_tactical_climb_tick(x, y, 10, ef_guest_address(g_tactical_climb_middle_text));
    draw_tactical_climb_tick(x, y, 20, ef_guest_address(g_tactical_climb_bottom_text));

    climb = (int16_t)store_tactical_integer(truncate_9d72c(
        g_tactical_climb_rate * g_tactical_climb_ft_per_meter *
        g_tactical_climb_scale * g_tactical_climb_step));
    if (climb > 20)
        climb = 20;
    if (climb < -20)
        climb = -20;

    zoom = g_tactical_display_mode;
    arm = tactical_scaled_offset(2, zoom);
    y = (int16_t)((uint32_t)y + tactical_scaled_offset(10, zoom) +
                  tactical_scaled_offset(climb >> 1, zoom));
    x = (int16_t)((uint32_t)x + arm);
    draw_tactical_line((uint32_t)y - arm, (uint32_t)x + arm, y, x, g_tactical_marker_code);
    arm = tactical_scaled_offset(2, g_tactical_display_mode);
    draw_tactical_line((uint32_t)y + arm, (uint32_t)x + arm, y, x, g_tactical_marker_code);
}

static void latch_tactical_readout_clip(void)
{
    latch_values_ce328(g_tactical_min_x, g_tactical_max_x,
                       g_tactical_min_y, g_tactical_max_y);
    store_four_dwords_17cf9c(g_tactical_min_x, g_tactical_max_x,
                             g_tactical_min_y, g_tactical_max_y);
}

static void draw_tactical_readout_diagonal(int16_t y0, int16_t y1)
{
    g_tactical_pending_line.color = g_tactical_marker_code;
    g_tactical_pending_line.x0 = g_tactical_min_x;
    g_tactical_pending_line.y0 = y0;
    g_tactical_pending_line.x1 = g_tactical_max_x;
    g_tactical_pending_line.y1 = y1;
    forward_record_cf78c();
}

/* 0x5bd8c, 750 bytes. Draw the flight readout and advance its warning blink. */
void draw_tactical_flight_readout_5bd8c(void)
{
    char text[12];
    ef_addr32 buffer = ef_guest_address(text);
    ef_addr32 format;
    int16_t half_width;
    int16_t phase;

    latch_tactical_readout_clip();
    format = ef_guest_address(g_info_radar_altitude ?
        g_tactical_radar_altitude_format : g_tactical_barometric_altitude_format);
    guest_sprintf_a4342(buffer, format, g_info_altitude);
    half_width = (int16_t)draw_tactical_item_metric(buffer) >> 1;
    draw_tactical_coordinates((int16_t)(48 - half_width), -40, buffer);
    draw_tactical_altitude_scale_5ba10(48, g_tactical_display_mode == 0 ? -38 : -39);

    if (g_tactical_mach < 1.0) {
        guest_sprintf_a4342(buffer, ef_guest_address(g_tactical_airspeed_format),
                            g_tactical_airspeed * g_tactical_airspeed_scale);
        draw_tactical_coordinates(-60, -40, buffer);
    } else {
        guest_sprintf_a4342(buffer, ef_guest_address(g_tactical_mach_format),
                            g_tactical_mach);
        draw_cell_text_5e1b0(-60, -40, ef_guest_address(g_tactical_mach_prefix),
                              (int32_t)buffer);
    }
    draw_heading_tape_5b2f0();

    if (g_scene_direction_changed == 0) {
        latch_tactical_readout_clip();
        draw_compass_strip_3bf44(g_tactical_marker_code,
                                 (int16_t)-(int32_t)g_palette_index_x,
                                 (int16_t)-(int32_t)g_palette_index_y);
        draw_offset_frame_5b080();
    }

    /* The original x87 comparisons also enter the warning path on NaN. */
    if (!(g_warning_value >= g_tactical_bingo_limit) && g_tactical_warning_phase < 30) {
        format = ef_guest_address(g_warning_value <= 1.0 ?
            g_tactical_bingo_text : g_tactical_fuel_low_text);
        half_width = (int16_t)draw_tactical_item_metric(format) >> 1;
        draw_tactical_coordinates((int16_t)-half_width, -40, format);
    }

    if (g_tactical_cross_visible != 0) {
        draw_tactical_readout_diagonal(g_tactical_min_y, g_tactical_max_y);
        draw_tactical_readout_diagonal(g_tactical_max_y, g_tactical_min_y);
    }

    phase = (int16_t)(g_tactical_warning_phase + g_simulation_tick_step);
    g_tactical_warning_phase = phase;
    if (phase > 60)
        g_tactical_warning_phase = (int16_t)(phase - 60);
}

static int16_t tactical_feature_half_extent(int32_t extent)
{
    return (int16_t)store_tactical_integer(truncate_9d72c(
        extent * g_tactical_feature_distance_scale * g_tactical_feature_half_scale));
}

static int16_t tactical_feature_heading(const ef_tactical_feature_source *source)
{
    return (int16_t)store_tactical_integer(truncate_9d72c(
        source->heading * g_tactical_feature_heading_scale));
}

static void build_tactical_feature_segment(ef_tactical_feature_segment *segment,
                                            int32_t origin_x, int32_t origin_y,
                                            int16_t length, int32_t height)
{
    int16_t offset[2];
    ef_addr32 offset_address = ef_guest_address(offset);

    rotate_point_dc7e4(offset_address, 0, length);
    segment->end_x = (uint32_t)origin_x + offset[0];
    segment->end_y = (uint32_t)origin_y + offset[1];
    rotate_point_dc7e4(offset_address, 0, (int16_t)(length * 4));
    segment->start_x = (uint32_t)segment->end_x + offset[0];
    segment->start_y = (uint32_t)segment->end_y + offset[1];
    segment->start_z = height;
    rotate_point_dc7e4(ef_guest_address(&segment->side_x), 20, 0);
}

/* 0x5ebb8, 711 bytes. Build two opposite segments for each active feature. */
void rebuild_tactical_feature_segments_5ebb8(void)
{
    int32_t index;

    if (g_tactical_feature_source == 0)
        return;

    g_tactical_feature_count = EF_U8(g_active_coordinate_source + 0x13u);
    for (index = 0; index < g_tactical_feature_count; ++index) {
        const ef_tactical_feature_source *source = ef_guest_memory_ptr(
            g_tactical_feature_source + index * sizeof(*source));
        ef_tactical_feature_segment *outbound = &g_tactical_feature_segments[2 * index];
        ef_tactical_feature_segment *inbound = outbound + 1;
        int32_t length = source->length / 6;
        int32_t height = (int32_t)((uint32_t)length * (uint32_t)-0x1ad4) >> 15;

        outbound->half_length = tactical_feature_half_extent(source->length);
        outbound->half_width = tactical_feature_half_extent(source->width);
        outbound->origin_y = ((uint32_t)source->tile_y << 11) + source->offset_y + 1024u;
        outbound->end_z = 0;
        outbound->origin_x = ((uint32_t)source->tile_x << 11) + source->offset_x + 1024u;
        outbound->heading = tactical_feature_heading(source);
        load_sincos_dc7bc((uint16_t)-(int32_t)outbound->heading);
        build_tactical_feature_segment(outbound, outbound->origin_x, outbound->origin_y,
                                        length, height);

        source = ef_guest_memory_ptr(g_tactical_feature_source + index * sizeof(*source));
        inbound->half_length = length;
        inbound->half_width = (int16_t)(source->width / 6);
        inbound->end_z = 0;
        inbound->heading = tactical_feature_heading(source);
        load_sincos_dc7bc((uint16_t)(0x8000u - inbound->heading));
        build_tactical_feature_segment(inbound, outbound->origin_x, outbound->origin_y,
                                        length, height);
    }
}
