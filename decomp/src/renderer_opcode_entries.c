/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Four handlers of the renderer object dispatcher 0xc4270, which calls
 * the table at 0xc3f88 by the object's type byte (0x148e58 + index) with
 * the object index in ESI. Types 0 and 4 are the two stream interpreters
 * 0xc5551 and 0xc5681 themselves; these handlers are types 8, 12, 16 and 20 and
 * either reset the type to an interpreter or toggle the object's hidden
 * bit (0x149658 + index), re-running the interpreter around a renderer
 * setup with code 15 (0xc4412) and a dispatch reinstall (0xc448b). */

#define OBJECT_TYPE        0x00148e58u
#define OBJECT_FLAGS       0x00149658u
#define INTERPRET_A        0x000c5551u
#define INTERPRET_B        0x000c5681u
#define TYPE_A             0u
#define TYPE_B             4u
#define FLAG_HIDDEN        0x80u
#define SETUP_CODE         15u

static void rerun(ef_addr32 interpreter, uint32_t index)
{
    setup_renderer_tables_c4412(SETUP_CODE);
    guest_callptr_esi_x(interpreter, index);
    install_graphics_dispatch_c448b();
}

/* Toggle the hidden bit; a cleared bit just re-runs the interpreter. */
static void toggle(ef_addr32 interpreter, uint32_t index)
{
    EF_U8(OBJECT_FLAGS + index) ^= FLAG_HIDDEN;
    if (EF_U8(OBJECT_FLAGS + index) == 0u)
        guest_callptr_esi_x(interpreter, index);
    else
        rerun(interpreter, index);
}

/* 0xc547f, 31 bytes. */
void renderer_toggle_opcode_a_c547f(uint32_t index)
{
    toggle(INTERPRET_A, index);
}

/* 0xc549e, 25 bytes. */
void renderer_reset_opcode_a_c549e(uint32_t index)
{
    EF_U8(OBJECT_TYPE + index) = TYPE_A;
    rerun(INTERPRET_A, index);
}

/* 0xc54b7, 31 bytes. */
void renderer_toggle_opcode_b_c54b7(uint32_t index)
{
    toggle(INTERPRET_B, index);
}

/* 0xc54d6, 25 bytes. */
void renderer_reset_opcode_b_c54d6(uint32_t index)
{
    EF_U8(OBJECT_TYPE + index) = TYPE_B;
    rerun(INTERPRET_B, index);
}

/* 0xc5e65. Return from the current renderer stream for opcode 0 or -4. */
void finish_renderer_stream(void)
{
}

#ifdef __WATCOMC__
/* Opcode values are signed byte offsets into the dispatch table. */
static int32_t read_renderer_opcode(ef_addr32 stream);
#pragma aux read_renderer_opcode parm [esi] value [eax] modify exact [eax]

static int32_t read_renderer_opcode(ef_addr32 stream)
{
    return (int16_t)EF_U16(stream);
}

static void resume_renderer_substream(ef_addr32 stream);
#pragma aux resume_renderer_substream = \
    "push esi" "call guest_fn_c5f08_x" "pop esi" "lodsw" \
    "call read_renderer_opcode" "add esi,2" \
    "jmp dword ptr g_renderer_stream_dispatch[eax]" \
    parm [esi] modify exact [eax ebx ecx edx esi edi ebp]

/* 0xc5f1c. Run the relative substream, then continue after its operand.
 * The final handler receives the interpreter's live registers and stack. */
void run_renderer_substream_c5f1c(ef_addr32 cursor)
{
    resume_renderer_substream(cursor);
}

typedef struct renderer_detail_entry {
    ef_addr32 cursor;
    int32_t detail;
    uint32_t limit;
    uint32_t dispatch_offset;
    uint32_t skip;
} renderer_detail_entry;

typedef char renderer_detail_entry_layout[
    sizeof(renderer_detail_entry) == 20
    && offsetof(renderer_detail_entry, cursor) == 0
    && offsetof(renderer_detail_entry, detail) == 4
    && offsetof(renderer_detail_entry, limit) == 8
    && offsetof(renderer_detail_entry, dispatch_offset) == 12
    && offsetof(renderer_detail_entry, skip) == 16 ? 1 : -1];

static uint32_t scan_renderer_detail(ef_addr32 cursor, uint32_t flags,
                                     renderer_detail_entry *entry);
#pragma aux scan_renderer_detail parm [eax] [edx] [ebx] value [eax] \
    modify exact [eax edx ebx]

static uint32_t scan_renderer_detail(ef_addr32 cursor, uint32_t flags,
                                     renderer_detail_entry *entry)
{
    uint32_t stride = (flags & 0x400u) != 0u ? -2u : 2u;
    int16_t detail = (int16_t)entry->detail;
    uint16_t limit = EF_U16(cursor);
    cursor += stride;

    if (detail < (int16_t)limit) {
        entry->cursor = cursor;
        entry->limit = (entry->limit & 0xffff0000u) | limit;
        return 0u;
    }

    do {
        limit = EF_U16(cursor);
        cursor += stride;
    } while (detail > (int16_t)limit);

    entry->limit = (entry->limit & 0xffff0000u) | limit;
    entry->dispatch_offset = EF_U16(cursor + 0x0eu);
    entry->skip = EF_U16(cursor + 0x1eu);
    entry->cursor = cursor + entry->skip + 0x1eu;
    return 1u;
}

/* Restore the interpreter ABI before either the tail jump or the return.
 * CMP must be the last flag-changing instruction before the continuation. */
#define FIND_RENDERER_DETAIL \
    "pushfd" "pop edx" "mov eax,esi" "mov ebx,esp" \
    "call scan_renderer_detail" "test eax,eax" "jz short outside_detail"

#define FINISH_RENDERER_DETAIL(tail_jump) \
    "mov esi,[esp]" "mov edx,[esp+4]" "mov ebx,[esp+12]" "mov eax,[esp+16]" \
    "cmp dx,[esp+8]" "lea esp,[esp+24]" \
    tail_jump \
    "outside_detail:" "mov esi,[esp]" "mov edx,[esp+4]" "mov eax,[esp+8]" \
    "mov ebx,[esp+20]" "cmp dx,ax" "lea esp,[esp+24]"

static void dispatch_renderer_detail(ef_addr32 cursor);
#pragma aux dispatch_renderer_detail = \
    "mov g_renderer_stream_stack,esp" "push ebx" "sub esp,20" \
    "mov edx,g_renderer_detail_operand" "sar edx,24" \
    "mov [esp+4],edx" "mov dword ptr [esp+8],0" \
    FIND_RENDERER_DETAIL FINISH_RENDERER_DETAIL("jmp dword ptr g_renderer_detail_dispatch[ebx]") \
    parm [esi] modify exact [eax ebx ecx edx esi edi ebp]

static uint32_t read_object_stream_id(uint32_t index);
#pragma aux read_object_stream_id parm [esi] value [eax] modify exact [eax]

static uint32_t read_object_stream_id(uint32_t index)
{
    ef_addr32 table = ef_guest_address(&g_render_queue_identifier);
    return EF_U16(table + index * 2u);
}

/* Both object types resolve the same shape and scale before selecting
 * detail. They differ in the continuation table used for the record. */
#define PREPARE_OBJECT_DETAIL \
    "pushfd" "call read_object_stream_id" "popfd" "call guest_fn_b3f58" \
    "mov edi,esi" "mov esi,eax" "call guest_fn_c54ef_x" \
    "push ebx" "sub esp,20" "mov [esp+4],edx" "mov [esp+8],eax"

static void dispatch_object_stream_a(uint32_t index);
#pragma aux dispatch_object_stream_a = \
    PREPARE_OBJECT_DETAIL FIND_RENDERER_DETAIL \
    FINISH_RENDERER_DETAIL("jmp dword ptr g_renderer_object_dispatch_a[ebx]") \
    parm [esi] modify exact [eax ebx ecx edx esi edi ebp]

static void dispatch_object_stream_b(uint32_t index);
#pragma aux dispatch_object_stream_b = \
    PREPARE_OBJECT_DETAIL FIND_RENDERER_DETAIL \
    FINISH_RENDERER_DETAIL("jmp dword ptr g_renderer_object_dispatch_b[ebx]") \
    parm [esi] modify exact [eax ebx ecx edx esi edi ebp]

#undef PREPARE_OBJECT_DETAIL
#undef FIND_RENDERER_DETAIL
#undef FINISH_RENDERER_DETAIL

/* 0xc5551 and 0xc5681. Resolve an object and enter its detail stream. */
void render_object_stream_a_c5551(uint32_t index)
{
    dispatch_object_stream_a(index);
}

void render_object_stream_b_c5681(uint32_t index)
{
    dispatch_object_stream_b(index);
}

/* 0xc5e02. Select the first eligible detail limit and pass its record
 * to the renderer dispatcher with the original interpreter frame. */
void select_renderer_detail_c5e02(ef_addr32 cursor)
{
    dispatch_renderer_detail(cursor);
}

static uint32_t lookup_global_shape_id(uint32_t incoming_eax,
                                       ef_addr32 table, uint32_t index);
#pragma aux lookup_global_shape_id parm [eax] [edi] [ebx] value [eax] modify exact [eax]

static uint32_t lookup_global_shape_id(uint32_t incoming_eax,
                                       ef_addr32 table, uint32_t index)
{
    return (incoming_eax & 0xffff0000u) | EF_U16(table + index * 2u);
}

static uint8_t renderer_shape_detail_flag(ef_addr32 shape);
#pragma aux renderer_shape_detail_flag parm [esi] value [al] modify exact [eax]

static uint8_t renderer_shape_detail_flag(ef_addr32 shape)
{
    return EF_U8(shape + 0x20u) & 4u;
}

static uint32_t dispatch_global_shape(void);
/* The detail interpreter can unwind directly to its caller's saved ESP.
 * Keep that frame live across both dispatch and the returning error hook. */
#pragma aux dispatch_global_shape = \
    "push ebp" "mov ebp,esp" "push ebp" "push esi" "push edi" \
    "push ebx" "push ecx" "push edx" \
    "movzx ebx,word ptr [ebp+8]" "mov edi,g_renderer_global_shape_ids" \
    "call lookup_global_shape_id" "cmp ax,0ffffh" "je short finish_global_shape" \
    "push g_renderer_stream_stack" "push g_renderer_global_shape_active" \
    "mov dword ptr g_renderer_global_shape_active,1" "call guest_fn_b3f58" \
    "mov esi,eax" "call renderer_shape_detail_flag" "test al,al" "mov eax,esi" \
    "jz short invalid_global_shape" "call select_renderer_detail_c5e02" \
    "pop g_renderer_global_shape_active" "pop g_renderer_stream_stack" \
    "finish_global_shape:" "pop edx" "pop ecx" "pop ebx" "pop edi" \
    "pop esi" "pop ebp" "leave" "jmp short done_global_shape" \
    "invalid_global_shape:" "movzx eax,word ptr [edi+ebx*2]" "push eax" \
    "call guest_fn_dead0_x" "push eax" "push offset g_renderer_not_global_shape_message" \
    "call dword ptr g_gui_error_hook" "jmp select_renderer_detail_c5e02" \
    "done_global_shape:" parm [] value [eax] modify exact [eax ebx ecx edx esi edi ebp]

/* 0xc5d8f. Resolve the shape and render its detail stream in global mode. */
uint32_t render_global_shape_c5d8f(uint32_t incoming_eax, uint32_t object_index)
{
    (void)incoming_eax;
    (void)object_index;
    return dispatch_global_shape();
}

static uint64_t global_shape_slot_registers(uint32_t shape_id, ef_addr32 slot);
#pragma aux global_shape_slot_registers = "nop" \
    parm [eax] [edx] value [edx eax] modify exact [eax edx]

static uint64_t read_global_shape_slot(uint32_t operand);
#pragma aux read_global_shape_slot parm [eax] value [edx eax] modify exact [eax edx]

static uint64_t read_global_shape_slot(uint32_t operand)
{
    ef_addr32 slot = g_renderer_global_shape_ids + (uint16_t)operand;
    uint32_t shape_id = (operand & 0xffff0000u) | EF_U16(slot);
    return global_shape_slot_registers(shape_id, slot);
}

static int32_t resume_global_shape_error(ef_addr32 cursor);
#pragma aux resume_global_shape_error parm [esi] value [eax] modify exact [eax]

static int32_t resume_global_shape_error(ef_addr32 cursor)
{
    g_texture_shade_page = g_texture_remap_base;
    return read_renderer_opcode(cursor);
}

static uint32_t dispatch_global_shape_opcode(uint32_t operand);
/* Keep ESI and the enclosing mode saved on the renderer's stack while
 * the nested detail stream can unwind to its own call frame. */
#pragma aux dispatch_global_shape_opcode = \
    "push edx" "call read_global_shape_slot" "mov ebx,edx" "pop edx" \
    "cmp ax,0ffffh" "je short finish_shape_opcode" \
    "push esi" "push g_renderer_stream_stack" "push g_renderer_global_shape_active" \
    "mov dword ptr g_renderer_global_shape_active,1" "call guest_fn_b3f58" \
    "mov esi,eax" "call renderer_shape_detail_flag" "test al,al" "mov eax,esi" \
    "jz short invalid_shape_opcode" "call select_renderer_detail_c5e02" \
    "pop g_renderer_global_shape_active" "pop g_renderer_stream_stack" \
    "pop esi" "finish_shape_opcode:" "jmp short done_shape_opcode" \
    "invalid_shape_opcode:" "movzx eax,word ptr [ebx]" "push eax" \
    "call guest_fn_dead0_x" "push eax" "push offset g_renderer_not_global_shape_message" \
    "call dword ptr g_gui_error_hook" "call resume_global_shape_error" "add esi,2" \
    "jmp dword ptr g_renderer_stream_dispatch[eax]" \
    "done_shape_opcode:" parm [eax] value [eax] modify exact [eax ebx ecx edx esi edi ebp]

/* 0xc74bc. The opcode operand is the byte displacement of a shape ID. */
uint32_t render_global_shape_opcode_c74bc(uint32_t operand)
{
    return dispatch_global_shape_opcode(operand);
}

typedef struct renderer_line_inputs {
    uint32_t first;
    uint32_t second;
    uint32_t flags;
    ef_addr32 vertices;
} renderer_line_inputs;

typedef char renderer_line_inputs_layout[
    sizeof(renderer_line_inputs) == 16
    && offsetof(renderer_line_inputs, first) == 0
    && offsetof(renderer_line_inputs, second) == 4
    && offsetof(renderer_line_inputs, flags) == 8
    && offsetof(renderer_line_inputs, vertices) == 12 ? 1 : -1];

static uint32_t renderer_screen_point(ef_addr32 vertex)
{
    uint32_t y = EF_U32(vertex + 0x1cu);
    return (y & 0xffff0000u) | EF_U16(vertex + 0x1au);
}

static uint32_t prepare_line_inputs(ef_addr32 cursor, uint32_t flags,
                                    renderer_line_inputs *inputs);
#pragma aux prepare_line_inputs parm [esi] [ecx] [eax] value [eax] \
    modify exact [eax ebx ecx edx]

static uint32_t prepare_line_inputs(ef_addr32 cursor, uint32_t flags,
                                    renderer_line_inputs *inputs)
{
    ef_addr32 vertices = g_renderer_vertex_base;
    uint32_t first = EF_U16(cursor);
    uint32_t second = EF_U16(cursor + 2u);
    uint8_t shared = EF_U8(vertices + first + 0x20u) & EF_U8(vertices + second + 0x20u);

    inputs->first = first;
    inputs->second = second;
    inputs->flags = (flags & 0xffffff00u) | shared;
    inputs->vertices = vertices;
    if ((shared & 1u) == 0u)
        return 0u;

    /* With both points projected, bypass the 3D clipper. Preserve the
     * scratch writes and the values each projected point leaves in ECX/EAX. */
    inputs->flags = renderer_screen_point(vertices + first);
    g_renderer_line_points[0] = inputs->flags;
    inputs->first = renderer_screen_point(vertices + second);
    g_renderer_line_points[1] = inputs->first;
    return 1u;
}

static void dispatch_renderer_line(ef_addr32 cursor);
/* The line clipper and viewport clipper share a scratch record. Both
 * receive the interpreter registers, and the final carry controls drawing. */
#pragma aux dispatch_renderer_line = \
    "call guest_fn_c6428_x" "sub esp,16" "mov eax,esp" "call prepare_line_inputs" \
    "test eax,eax" "mov eax,[esp]" "mov edx,[esp+4]" \
    "mov ecx,[esp+8]" "mov ebx,[esp+12]" "lea esp,[esp+16]" \
    "mov edi,offset g_renderer_line_points" "jnz short projected_line" \
    "test cl,1" "mov ebx,edi" "call guest_fn_d299c_x" "or al,al" \
    "jnz short clip_viewport_line" "lea edi,[esi+4]" "stc" "jmp short done_line" \
    "projected_line:" "add edi,8" \
    "clip_viewport_line:" "lea edi,[esi+4]" "mov esi,offset g_renderer_line_points" \
    "call guest_fn_fd518_x" "done_line:" \
    parm [esi] modify exact [eax ebx ecx edx esi edi ebp]

/* 0xc6370. Read the line opcode and prepare its clipped screen endpoints. */
void prepare_renderer_line_c6370(ef_addr32 cursor)
{
    dispatch_renderer_line(cursor);
}

typedef struct renderer_curve_vertices {
    ef_addr32 base;
    ef_addr32 first;
    ef_addr32 second;
    ef_addr32 third;
    ef_addr32 cursor;
    uint32_t last_word;
} renderer_curve_vertices;

typedef char renderer_curve_vertices_layout[
    sizeof(renderer_curve_vertices) == 24
    && offsetof(renderer_curve_vertices, base) == 0
    && offsetof(renderer_curve_vertices, first) == 4
    && offsetof(renderer_curve_vertices, second) == 8
    && offsetof(renderer_curve_vertices, third) == 12
    && offsetof(renderer_curve_vertices, cursor) == 16
    && offsetof(renderer_curve_vertices, last_word) == 20 ? 1 : -1];

static void read_renderer_curve(ef_addr32 cursor, renderer_curve_vertices *curve,
                                uint32_t flags);
#pragma aux read_renderer_curve parm [esi] [eax] [edx] modify exact [eax edx]

static void read_renderer_curve(ef_addr32 cursor, renderer_curve_vertices *curve,
                                uint32_t flags)
{
    ef_addr32 base = g_renderer_vertex_base;
    uint32_t step = (flags & 0x400u) != 0u ? -2u : 2u;
    uint16_t last;
    uint8_t shared;

    curve->first = base + EF_U16(cursor);
    cursor += step;
    curve->second = base + EF_U16(cursor);
    cursor += step;
    last = EF_U16(cursor);
    curve->third = base + last;
    shared = EF_U8(curve->first + 0x20u) & EF_U8(curve->second + 0x20u)
             & EF_U8(curve->third + 0x20u);
    curve->last_word = (last & 0xff00u) | shared;
    curve->base = base;
    curve->cursor = cursor + step;
}

typedef struct renderer_curve_winding {
    uint32_t first_product;
    uint32_t second_product;
    int32_t x_delta;
} renderer_curve_winding;

typedef char renderer_curve_winding_layout[
    sizeof(renderer_curve_winding) == 12
    && offsetof(renderer_curve_winding, first_product) == 0
    && offsetof(renderer_curve_winding, second_product) == 4
    && offsetof(renderer_curve_winding, x_delta) == 8 ? 1 : -1];

static void renderer_curve_products(ef_addr32 first, ef_addr32 second,
                                    ef_addr32 third, renderer_curve_winding *winding);
#pragma aux renderer_curve_products parm [ebx] [edi] [ecx] [eax] \
    modify exact [eax ecx edx]

static void renderer_curve_products(ef_addr32 first, ef_addr32 second,
                                    ef_addr32 third, renderer_curve_winding *winding)
{
    int32_t x0 = (int16_t)EF_U16(first + 0x1au);
    int32_t y0 = (int16_t)EF_U16(first + 0x1eu);
    int32_t x1 = (int16_t)EF_U16(second + 0x1au);
    int32_t y1 = (int16_t)EF_U16(second + 0x1eu);
    int32_t x2 = (int16_t)EF_U16(third + 0x1au);
    /* Only the third vertex's Y difference wraps to a signed word. */
    int32_t y_delta = (int16_t)(EF_U16(third + 0x1eu) - (uint16_t)y0);

    winding->x_delta = x1 - x0;
    winding->first_product = (uint32_t)(y1 - y0) * (uint32_t)(x2 - x0);
    winding->second_product = (uint32_t)y_delta * (uint32_t)winding->x_delta;
}

static void dispatch_renderer_curve(ef_addr32 cursor);
/* Projection reports success in ZF. The curve rasterizer consumes six
 * packed words on the original stack, preceded by the subdivision count. */
#pragma aux dispatch_renderer_curve = \
    "mov ecx,3" "call dword ptr g_renderer_vertex_hook" \
    "sub esp,24" "pushfd" "pop edx" "mov eax,esp" "call read_renderer_curve" \
    "mov edx,[esp]" "mov ebx,[esp+4]" "mov edi,[esp+8]" \
    "mov ebp,[esp+12]" "mov esi,[esp+16]" "mov eax,[esp+20]" \
    "lea esp,[esp+24]" "test al,1" "jnz short curve_winding" \
    "mov g_renderer_projection_vertices,ebx" "mov g_renderer_projection_vertices+4,edi" \
    "mov g_renderer_projection_vertices+8,ebp" "call guest_fn_c7408_x" \
    "jz short curve_done" \
    "curve_winding:" "sub esp,12" "mov eax,esp" "mov ecx,ebp" "call renderer_curve_products" \
    "mov ecx,[esp]" "mov eax,[esp+4]" "mov edx,[esp+8]" "lea esp,[esp+12]" \
    "sub eax,ecx" "js short curve_done" \
    "push word ptr [ebx+1eh]" "push word ptr [ebx+1ah]" \
    "push word ptr [ebp+1eh]" "push word ptr [ebp+1ah]" \
    "push word ptr [edi+1eh]" "push word ptr [edi+1ah]" \
    "push 3" "call guest_fn_fd164_x" "curve_done:" \
    parm [esi] modify exact [eax ebx ecx edx esi edi ebp]

/* 0xc75d4. Resolve and project three vertices, then draw a front-facing curve. */
void draw_renderer_curve_c75d4(ef_addr32 cursor)
{
    dispatch_renderer_curve(cursor);
}

typedef struct renderer_quad_input {
    ef_addr32 cursor;
    uint32_t shared_word;
} renderer_quad_input;

typedef char renderer_quad_input_layout[
    sizeof(renderer_quad_input) == 8
    && offsetof(renderer_quad_input, cursor) == 0
    && offsetof(renderer_quad_input, shared_word) == 4 ? 1 : -1];

static void read_renderer_quad(ef_addr32 cursor, uint32_t flags,
                               renderer_quad_input *input);
#pragma aux read_renderer_quad parm [esi] [edx] [eax] modify exact [eax edx]

static void read_renderer_quad(ef_addr32 cursor, uint32_t flags,
                               renderer_quad_input *input)
{
    ef_addr32 base = g_renderer_vertex_base;
    uint32_t step = (flags & 0x400u) != 0u ? -2u : 2u;
    uint16_t offset = 0u;
    uint8_t shared = 0xffu;
    unsigned i;

    for (i = 0; i < 4; ++i) {
        offset = EF_U16(cursor);
        g_renderer_projection_vertices[i] = base + offset;
        cursor += step;
    }
    for (i = 0; i < 4; ++i)
        shared &= EF_U8(g_renderer_projection_vertices[i] + 0x20u);
    input->cursor = cursor;
    input->shared_word = (offset & 0xff00u) | shared;
}

typedef struct renderer_quad_winding {
    renderer_curve_winding products;
    uint32_t result_ebx;
    uint32_t *points;
} renderer_quad_winding;

typedef char renderer_quad_winding_layout[
    sizeof(renderer_quad_winding) == 20
    && offsetof(renderer_quad_winding, products) == 0
    && offsetof(renderer_quad_winding, result_ebx) == 12
    && offsetof(renderer_quad_winding, points) == 16 ? 1 : -1];

static void pack_renderer_quad(ef_addr32 first, ef_addr32 second,
                               ef_addr32 third, ef_addr32 fourth,
                               renderer_quad_winding *winding);
#pragma aux pack_renderer_quad parm [ebx] [edi] [ecx] [edx] [eax] \
    modify exact [eax ebx ecx edx]

static void pack_renderer_quad(ef_addr32 first, ef_addr32 second,
                               ef_addr32 third, ef_addr32 fourth,
                               renderer_quad_winding *winding)
{
    uint32_t *points = winding->points;
    int32_t x0, y0, x1, y1, x2, y_delta;

    points[0] = (EF_U32(first + 0x1cu) & 0xffff0000u)
                | EF_U16(first + 0x1au);
    points[1] = (EF_U32(second + 0x1cu) & 0xffff0000u)
                | EF_U16(second + 0x1au);
    points[2] = (EF_U32(third + 0x1cu) & 0xffff0000u)
                | EF_U16(third + 0x1au);
    points[3] = (EF_U32(fourth + 0x1cu) & 0xffff0000u)
                | EF_U16(fourth + 0x1au);
    x0 = (int16_t)points[0];
    y0 = (int16_t)(points[0] >> 16);
    x1 = (int16_t)points[1];
    y1 = (int16_t)(points[1] >> 16);
    x2 = (int16_t)points[2];
    y_delta = (int16_t)(points[2] >> 16) - y0;
    winding->result_ebx = (uint32_t)y0;
    if (points == g_renderer_quad_controls) {
        /* Offset curves subtract the third Y coordinate as a 16-bit word. */
        y_delta = (int16_t)y_delta;
        winding->result_ebx = points[3];
    }
    winding->products.x_delta = x1 - x0;
    winding->products.first_product = (uint32_t)(y1 - y0) * (uint32_t)(x2 - x0);
    winding->products.second_product = (uint32_t)y_delta * (uint32_t)(x1 - x0);
}

#define DRAW_QUAD_EDGE(control, end, start) \
    #control #end #start "push 2" "call guest_fn_fd164_x"

#define READ_QUAD_FOR_PROJECTION \
    "mov ecx,4" "call dword ptr g_renderer_vertex_hook" \
    "sub esp,8" "pushfd" "pop edx" "mov eax,esp" "call read_renderer_quad" \
    "mov esi,[esp]" "mov eax,[esp+4]" "lea esp,[esp+8]" \
    "mov ebx,g_renderer_projection_vertices" "mov edi,g_renderer_projection_vertices+4" \
    "mov ebp,g_renderer_projection_vertices+8" "mov edx,g_renderer_projection_vertices+12" \
    "test al,1" "jnz short quad_winding" "call guest_fn_c73b0_x" \
    "jz near ptr quad_done"

#define CHECK_QUAD_WINDING(points) \
    "quad_winding:" "sub esp,20" points \
    "mov eax,esp" "mov ecx,ebp" "call pack_renderer_quad" \
    "mov ecx,[esp]" "mov eax,[esp+4]" "mov edx,[esp+8]" "mov ebx,[esp+12]" \
    "lea esp,[esp+20]" "sub eax,ecx" "js near ptr quad_done"

#define DRAW_PROJECTED_QUAD \
    "mov ecx,4" "mov esi,offset g_renderer_quad_controls" "call guest_fn_c8c78_x" \
    DRAW_QUAD_EDGE(push g_renderer_quad_controls+12, push g_renderer_quad_controls, push g_renderer_quad_corners) \
    DRAW_QUAD_EDGE(push g_renderer_quad_controls, push g_renderer_quad_controls+4, push g_renderer_quad_corners+4) \
    DRAW_QUAD_EDGE(push g_renderer_quad_controls+4, push g_renderer_quad_controls+8, push g_renderer_quad_corners+8) \
    DRAW_QUAD_EDGE(push g_renderer_quad_controls+8, push g_renderer_quad_controls+12, push g_renderer_quad_corners+12)

static void dispatch_quad_curves(ef_addr32 cursor);
/* The projector returns ZF and the four guest vertex registers. Keep the
 * rasterizer's packed stack arguments and the point-pair cursor in their
 * original guest ABI. */
#pragma aux dispatch_quad_curves = \
    READ_QUAD_FOR_PROJECTION \
    CHECK_QUAD_WINDING("mov dword ptr [esp+16],offset g_renderer_quad_corners") \
    "push esi" "mov edi,offset g_renderer_quad_controls" \
    "mov ebx,g_renderer_projection_vertices" "mov esi,g_renderer_projection_vertices+4" "call guest_fn_c737c_x" \
    "mov ebx,g_renderer_projection_vertices+4" "mov esi,g_renderer_projection_vertices+8" "call guest_fn_c737c_x" \
    "mov ebx,g_renderer_projection_vertices+8" "mov esi,g_renderer_projection_vertices+12" "call guest_fn_c737c_x" \
    "mov ebx,g_renderer_projection_vertices+12" "mov esi,g_renderer_projection_vertices" "call guest_fn_c737c_x" \
    DRAW_PROJECTED_QUAD \
    "pop esi" "quad_done:" parm [esi] modify exact [eax ebx ecx edx esi edi ebp]

/* 0xc71dc. Project a front-facing quad and draw its four curved edges. */
void draw_renderer_quad_curves_c71dc(ef_addr32 cursor)
{
    dispatch_quad_curves(cursor);
}

static void set_renderer_quad_displacement(void);
#pragma aux set_renderer_quad_displacement parm [] modify exact [eax ecx edx]

static void set_renderer_quad_displacement(void)
{
    ef_addr32 second = g_renderer_projection_vertices[1];
    ef_addr32 fourth = g_renderer_projection_vertices[3];

    g_renderer_quad_displacement[0] = EF_U32(second) - EF_U32(fourth);
    g_renderer_quad_displacement[1] = EF_U32(second + 4u) - EF_U32(fourth + 4u);
    g_renderer_quad_displacement[2] = EF_U32(second + 8u) - EF_U32(fourth + 8u);
}

static void dispatch_offset_quad_curves(ef_addr32 cursor);
/* The point projectors consume EBX and the ESI/EDI scratch cursors.
 * They fill the rasterizer's start points, two for each opposite vertex. */
#pragma aux dispatch_offset_quad_curves = \
    READ_QUAD_FOR_PROJECTION \
    CHECK_QUAD_WINDING("mov dword ptr [esp+16],offset g_renderer_quad_controls") \
    "push esi" "call set_renderer_quad_displacement" \
    "mov edi,offset g_renderer_quad_corners" "mov esi,offset g_renderer_quad_offset_point" \
    "mov ebx,g_renderer_projection_vertices" \
    "call guest_fn_c89cc_x" "call guest_fn_c89f4_x" \
    "mov ebx,g_renderer_projection_vertices+8" \
    "call guest_fn_c89f4_x" "call guest_fn_c89cc_x" \
    DRAW_PROJECTED_QUAD \
    "pop esi" "quad_done:" parm [esi] modify exact [eax ebx ecx edx esi edi ebp]

/* 0xc8820. Draw a front-facing quad with edge start points projected along
 * the displacement between its second and fourth vertices. */
void draw_renderer_offset_quad_curves_c8820(ef_addr32 cursor)
{
    dispatch_offset_quad_curves(cursor);
}

#undef DRAW_PROJECTED_QUAD
#undef CHECK_QUAD_WINDING
#undef READ_QUAD_FOR_PROJECTION
#undef DRAW_QUAD_EDGE

static uint32_t copy_renderer_transform(uint32_t *destination, const uint32_t *source)
{
    uint32_t i;
    uint32_t value = 0u;
    for (i = 0u; i < 9u; ++i) {
        value = source[i];
        destination[i] = value;
    }
    return value;
}

static uint32_t save_renderer_transform(uint32_t *frame);
#pragma aux save_renderer_transform parm [eax] value [eax] modify exact [eax]

static uint32_t save_renderer_transform(uint32_t *frame)
{
    return copy_renderer_transform(frame, g_renderer_transform);
}

static uint32_t apply_renderer_transform_product(void);
#pragma aux apply_renderer_transform_product parm [] value [eax] modify exact [eax]

static uint32_t apply_renderer_transform_product(void)
{
    return copy_renderer_transform(g_renderer_transform, g_renderer_transform_product);
}

static uint32_t restore_renderer_transform(const uint32_t *frame);
#pragma aux restore_renderer_transform parm [eax] value [eax] modify exact [eax]

static uint32_t restore_renderer_transform(const uint32_t *frame)
{
    return copy_renderer_transform(g_renderer_transform, frame);
}

static uint32_t set_renderer_translation(ef_addr32 vertex);
#pragma aux set_renderer_translation parm [ebx] value [eax] modify exact [eax]

static uint32_t set_renderer_translation(ef_addr32 vertex)
{
    g_renderer_translate_x_operand = EF_U32(vertex);
    g_renderer_translate_y_operand = EF_U32(vertex + 4u);
    g_renderer_detail_operand = EF_U32(vertex + 8u);
    return g_renderer_detail_operand;
}

static void dispatch_transformed_substream(ef_addr32 cursor);
/* The interpreter uses the saved matrix as its EBP frame while dispatching
 * the relative substream. Preserve that frame at both guest call sites. */
#pragma aux dispatch_transformed_substream = \
    "sub esp,24h" "mov ebp,esp" "pushfd" "mov eax,ebp" \
    "call save_renderer_transform" "popfd" \
    "push esi" "mov ebx,[esi]" "mov esi,offset g_renderer_transform" \
    "mov edi,offset g_renderer_transform_product" "call matrix_mul_transposed_fceb4" \
    "call apply_renderer_transform_product" "pop esi" \
    "add esi,12h" "lodsw" "movzx ebx,ax" "add ebx,g_renderer_vertex_base" \
    "push g_renderer_translate_x_operand" "push g_renderer_translate_y_operand" \
    "push g_renderer_detail_operand" "call set_renderer_translation" \
    "push esi" "call guest_fn_c5f08_x" "pop esi" \
    "pop g_renderer_detail_operand" "pop g_renderer_translate_y_operand" \
    "pop g_renderer_translate_x_operand" \
    "mov ebp,esp" "mov eax,ebp" "call restore_renderer_transform" \
    "add esp,24h" "lodsw" "call read_renderer_opcode" "add esi,2" \
    "jmp dword ptr g_renderer_stream_dispatch[eax]" \
    parm [esi] modify exact [eax ebx ecx edx esi edi ebp]

/* 0xc6b80. Apply a local transform for the duration of a relative substream. */
void render_transformed_substream_c6b80(ef_addr32 cursor)
{
    dispatch_transformed_substream(cursor);
}
static void dispatch_translated_object(ef_addr32 cursor);
/* The object handler sees the current matrix frame and may switch DS.
 * Restore DS before touching the enclosing object's transform. */
#pragma aux dispatch_translated_object = \
    "sub esp,24h" "mov ebp,esp" "pushfd" "mov eax,ebp" \
    "call save_renderer_transform" "popfd" \
    "lodsw" "movzx ebx,ax" "add ebx,g_renderer_vertex_base" \
    "push g_renderer_translate_x_operand" "push g_renderer_translate_y_operand" \
    "push g_renderer_detail_operand" "pushfd" "call set_renderer_translation" "popfd" \
    "lodsw" "movzx ebx,ax" "push ds" "push esi" \
    "mov eax,g_renderer_page_selector" "call dword ptr g_renderer_object_handlers[ebx]" \
    "pop esi" "pop ds" \
    "pop g_renderer_detail_operand" "pop g_renderer_translate_y_operand" \
    "pop g_renderer_translate_x_operand" \
    "mov ebp,esp" "mov eax,ebp" "call restore_renderer_transform" \
    "add esp,24h" "call read_renderer_opcode" "add esi,2" \
    "jmp dword ptr g_renderer_stream_dispatch[eax]" \
    parm [esi] modify exact [eax ebx ecx edx esi edi ebp]

/* 0xc7f0c. Render an object at a stream vertex, then resume the outer stream. */
void render_translated_object_c7f0c(ef_addr32 cursor)
{
    dispatch_translated_object(cursor);
}
#endif
