/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>

#include "ef_abi.h"
#include "ef_mem.h"

#ifdef __WATCOMC__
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

extern ef_addr32 g_renderer_view_context;

typedef struct outline_projection {
    int32_t coordinate;
    int32_t offset;
    int32_t result;
} outline_projection;

static void project_outline_coordinate(outline_projection *projection, const double *scale);
#pragma aux project_outline_coordinate = \
    "fild dword ptr ss:[eax]" "fmul qword ptr [edx]" \
    "fiadd dword ptr ss:[eax+4]" "call truncate_9d72c" \
    "fistp dword ptr ss:[eax+8]" parm [eax] [edx] modify exact []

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

static void project_centered_coordinate(centered_projection *projection, const double *scale);
#pragma aux project_centered_coordinate = \
    "fild dword ptr ss:[eax]" "fmul qword ptr [edx]" \
    "fiadd dword ptr ss:[eax+4]" "fiadd dword ptr ss:[eax+8]" \
    "call truncate_9d72c" "fistp dword ptr ss:[eax+12]" \
    parm [eax] [edx] modify exact []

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

extern const marker_vertex g_map_triangle[], g_map_pentagon[], g_map_hexagon[];
extern const marker_vertex g_map_rectangle[], g_map_octagon[], g_map_dodecagon[];
extern ef_addr32 g_map_marker_outline;
extern int16_t g_map_marker_y_offset, g_map_marker_x_offset;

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

    g_map_marker_outline = (ef_addr32)(uintptr_t)outline;
    load_sincos_dc7bc((uint16_t)angle);
    for (i = 0; i < count; ++i) {
        marker_vertex first;
        marker_vertex second;
        const marker_vertex *vertices = ef_guest_memory_ptr(g_map_marker_outline);
        rotate_point_dc7e4((ef_addr32)(uintptr_t)&first, vertices[i].y, vertices[i].x);
        vertices = ef_guest_memory_ptr(g_map_marker_outline);
        vertices += i + 1 == count ? 0 : i + 1;
        rotate_point_dc7e4((ef_addr32)(uintptr_t)&second, vertices->y, vertices->x);
        draw_tactical_line(center_x + second.x, center_y + second.y,
                           center_x + first.x, center_y + first.y, marker);
    }
}
#endif
