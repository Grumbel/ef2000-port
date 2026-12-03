/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"

#ifdef __WATCOMC__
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

extern const arc_stream g_renderer_arc_template;
extern const double g_renderer_arc_x_scale;
extern ef_addr32 g_renderer_view_context;

static const double arc_radians_per_degree = 0.01745;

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

void draw_indexed_arc_c9734(uint32_t index, uint32_t y, uint32_t x, uint32_t start,
                           uint32_t end, uint32_t y_radius, uint32_t x_radius)
{
    arc_stream stream;
    arc_sample sample;
    ef_addr32 view;

    copy_arc_template(&stream, &g_renderer_arc_template);
    if ((int16_t)end < (int16_t)start)
        end += 360u;

    view = g_renderer_view_context;
    stream.index = (uint8_t)index;
    stream.vertices[0].y = (uint16_t)(y + EF_U16(view + 0x41) + EF_U16(view + 0x71));
    stream.vertices[0].x = (uint16_t)(x + EF_U16(view + 0x43) + EF_U16(view + 0x73));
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
            view = g_renderer_view_context;
            ++vertex;
            stream.vertices[vertex].y =
                (uint16_t)(y + (uint16_t)sample.y + EF_U16(view + 0x41) + EF_U16(view + 0x71));
            stream.vertices[vertex].x =
                (uint16_t)(x + (uint16_t)sample.x + EF_U16(view + 0x43) + EF_U16(view + 0x73));

            /* A full stream leaves this angle for the next stream to reuse. */
            if (vertex == 13)
                break;
            start += 7u;
            if ((int16_t)start > (int16_t)end)
                start = end;
        } while (!reached_end);

        stream.count = (uint16_t)(vertex + 1);
        render_index_stream_c4d43((ef_addr32)(uintptr_t)&stream);
    }
}
#endif
