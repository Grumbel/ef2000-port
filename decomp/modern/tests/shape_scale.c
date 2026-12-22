/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Run a synthetic object at the camera origin, where the translation
 * is zero in every mesh's units. No game image, window or headset needed. */
#include "decomp_image.h"
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#include <stdio.h>
#include <string.h>

enum { SCALE = 4, TRANSLATE = 8, DISPLACE = 12, CHECK = 16 };
enum { AIRFRAME = 0, PANEL = 48 };
static unsigned checks;
static int failed;

/* The final opcode of each test stream calls the guest dispatcher.
 * Check the live units before the interpreter returns to its caller. */
void __wrap_guest_callptr0_x(ef_addr32 handler)
{
    if (handler != CHECK || ef_shape_vertex_scale(g_renderer_vertex_base + AIRFRAME) != 210 ||
        ef_shape_vertex_scale(g_renderer_vertex_base + PANEL) != 1500 ||
        ef_shape_scale() != (checks == 0 ? 210 : 1500))
        failed = 1;
    ++checks;
}

int __wrap_main(void)
{
    static const uint8_t blank = 0;
    static const uint16_t stream[] = {
        SCALE, 210, TRANSLATE, AIRFRAME,
        SCALE, 1500, TRANSLATE, PANEL,
        DISPLACE, AIRFRAME, 4, /* call the second CHECK relative to this word */
        CHECK, /* return from the parent */
        CHECK  /* return from the displaced substream */
    };
    const ef_addr32 shape = 0x250000u;

    if (ef_decomp_memory_load(&blank, 1, 0x500000u) != 0)
        return 1;
    g_renderer_vertex_base = 0x200000u;
    g_stack_pool_handle_count = 1;
    g_stack_pool_handle_table = 0x240000u;
    EF_U32(g_stack_pool_handle_table) = shape;
    g_render_queue_identifier = 1;
    g_renderer_object_dispatch_a[0] = 0xc559du; /* unrotated, first detail level */
    g_renderer_stream_dispatch[SCALE / 4] = 0xc6e68u;
    g_renderer_stream_dispatch[TRANSLATE / 4] = 0xc7694u;
    g_renderer_stream_dispatch[DISPLACE / 4] = 0xc6b24u;
    g_renderer_stream_dispatch[CHECK / 4] = CHECK;
    memcpy(ef_guest_memory_ptr(shape + 0x24u), stream, sizeof(stream));
    render_object_stream_a_c5551(0);
    if (failed || checks != 2 || ef_shape_scale() != 1 ||
        ef_shape_vertex_scale(g_renderer_vertex_base + PANEL) != 1) {
        fputs("Incorrect shape units at the camera origin\n", stderr);
        return 1;
    }
    ef_decomp_memory_release();
    return 0;
}
