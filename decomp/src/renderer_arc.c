/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_structs/gui.h"

#if !defined(__WATCOMC__)
#include "ef_globals.h"
#endif

typedef struct arc_vertex {
    uint16_t y;
    uint16_t x;
} arc_vertex;

typedef struct arc_stream {
    uint16_t index;
    uint16_t count;
    arc_vertex vertices[15];
} arc_stream;

typedef struct arc_sample {
    int16_t angle;
    int16_t y_radius;
    int16_t x_radius;
    uint16_t padding;
    int32_t y;
    int32_t x;
} arc_sample;

#if defined(__WATCOMC__)
extern const arc_stream g_renderer_arc_template;
extern const double g_renderer_arc_x_scale;
extern ef_addr32 g_gui_window;
#else
#define g_renderer_arc_template (*(const arc_stream *)ef_guest_memory_ptr(0x000c8df0u))
#define g_renderer_arc_x_scale (*(const double *)ef_guest_memory_ptr(0x0018f04eu))
#endif

static const double arc_radians_per_degree = 0.01745;

#if defined(__WATCOMC__)
static void copy_arc_template(arc_stream *stream, const arc_stream *source);
#pragma aux copy_arc_template = "mov ecx,16" "rep movsd" \
    parm [edi] [esi] modify exact [ecx edi esi]

/* Keep both trig results on the x87 stack until the original truncations. */
static void sample_arc(arc_sample *sample, const double *radians, const double *x_scale);
#pragma aux sample_arc = \
    "fild word ptr ss:[esi]" "fmul qword ptr [edx]" "fld st(0)" \
    "call sin_b45ac" "fxch st(1)" "call cos_b45a2" \
    "fild word ptr ss:[esi+2]" "fmulp st(2),st" "fxch st(1)" \
    "call truncate_9d72c" "fistp dword ptr ss:[esi+8]" \
    "fild word ptr ss:[esi+4]" "fmulp st(1),st" "fmul qword ptr [ecx]" \
    "call truncate_9d72c" "fistp dword ptr ss:[esi+12]" \
    parm [esi] [edx] [ecx] modify exact [eax]
#else
static void copy_arc_template(arc_stream *stream, const arc_stream *source)
{
    *stream = *source;
}

/* In double instead of the x87's extended precision; for angles in whole
 * degrees both truncate to the same pixels. */
static void sample_arc(arc_sample *sample, const double *radians, const double *x_scale)
{
    double angle = (double)sample->angle * *radians;

    sample->y = (int32_t)(sin_b45ac(angle) * sample->y_radius);
    sample->x = (int32_t)(cos_b45a2(angle) * sample->x_radius * *x_scale);
}
#endif

void draw_indexed_arc_c9734(uint32_t index, uint32_t y, uint32_t x, uint32_t start,
                           uint32_t end, uint32_t y_radius, uint32_t x_radius)
{
    arc_stream stream;
    arc_sample sample;
    ef_addr32 window;

    copy_arc_template(&stream, &g_renderer_arc_template);
    if ((int16_t)end < (int16_t)start)
        end += 360u;

    window = g_gui_window;
    stream.index = (uint8_t)index;
    stream.vertices[0].y = (uint16_t)(y + (uint16_t)EF_WINDOW(window)->x + (uint16_t)EF_WINDOW(window)->view_x);
    stream.vertices[0].x = (uint16_t)(x + (uint16_t)EF_WINDOW(window)->y + (uint16_t)EF_WINDOW(window)->view_y);
    stream.vertices[14] = stream.vertices[0];

    sample.y_radius = (int16_t)y_radius;
    sample.x_radius = (int16_t)x_radius;
    while ((int16_t)start < (int16_t)end) {
        unsigned vertex = 0;
        int reached_end;
        do {
            reached_end = (int16_t)start == (int16_t)end;
            sample.angle = (int16_t)start;
            sample_arc(&sample, &arc_radians_per_degree, &g_renderer_arc_x_scale);
            window = g_gui_window;
            ++vertex;
            stream.vertices[vertex].y =
                (uint16_t)(y + (uint16_t)sample.y + (uint16_t)EF_WINDOW(window)->x + (uint16_t)EF_WINDOW(window)->view_x);
            stream.vertices[vertex].x =
                (uint16_t)(x + (uint16_t)sample.x + (uint16_t)EF_WINDOW(window)->y + (uint16_t)EF_WINDOW(window)->view_y);

            /* A full stream leaves this angle for the next stream to reuse. */
            if (vertex == 13)
                break;
            start += 7u;
            if ((int16_t)start > (int16_t)end)
                start = end;
        } while (!reached_end);

        stream.count = (uint16_t)(vertex + 1);
        render_index_stream_c4d43(ef_guest_address(&stream));
    }
}
