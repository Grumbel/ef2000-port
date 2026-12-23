/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#include <stdint.h>

/* B2 recipe: declare original register inputs, caller-live outputs and
 * clobbers in ef_abi.h #pragma aux; return any flags needed by C callers as
 * explicit values or out parameters. These functions preserve the renderer
 * queue's guest-memory effects, including its self-modified branch byte.
 * The x86 queue has TWO associated 16-bit arrays, indexed from one. A
 * self-modified displacement at c41c4 selects its overflow policy; the C
 * model keeps that byte in guest memory, without writing into executable
 * code in the host. All comparisons below are signed 16-bit comparisons. */

static int16_t key_at(uint32_t index)
{
    return EF_S16(0x146e54u + 2u * index);
}

static void move_pair(uint32_t to, uint32_t from)
{
    EF_U16(0x146e54u + 2u * to) = EF_U16(0x146e54u + 2u * from);
    EF_U16(0x147e54u + 2u * to) = EF_U16(0x147e54u + 2u * from);
}

static void swap_pair(uint32_t a, uint32_t b)
{
    uint16_t key = EF_U16(0x146e54u + 2u * a);
    uint16_t tag = EF_U16(0x147e54u + 2u * a);
    move_pair(a, b);
    EF_U16(0x146e54u + 2u * b) = key;
    EF_U16(0x147e54u + 2u * b) = tag;
}

static void queue_partial_quicksort(uint32_t low, uint32_t high)
{
    renderer_partial_quicksort_c3fd4((int32_t)low, (int32_t)high);
}

static void queue_insertion_sort(void)
{
    renderer_insertion_sort_c409c();
}

/* c3fd4, 200 bytes. The source uses the final element as the pivot and
 * skips runs of at most FIVE elements, which the finishing insertion sort
 * handles. The source assumes a sentinel at index zero for insertion sort. */
void renderer_partial_quicksort_c3fd4(int32_t low, int32_t high)
{
    int32_t left, right, pivot;
    if (high - low <= 4)
        return;
    pivot = key_at((uint32_t)high);
    left = low - 1;
    right = high;
    for (;;) {
        do { ++left; } while (pivot > key_at((uint32_t)left));
        do { --right; } while (pivot < key_at((uint32_t)right));
        if (left >= right)
            break;
        swap_pair((uint32_t)left, (uint32_t)right);
    }
    swap_pair((uint32_t)left, (uint32_t)high);
    renderer_partial_quicksort_c3fd4(low, left - 1);
    renderer_partial_quicksort_c3fd4(left + 1, high);
}

/* c409c, 103 bytes. Equal keys move to the right, so the original finishing
 * pass is NOT stable. Assumes key[0] holds a suitable lower-bound sentinel. */
void renderer_insertion_sort_c409c(void)
{
    uint32_t count = g_renderer_handler_count;
    uint32_t i;
    for (i = 1u; i < count; ++i) {
        int16_t key = key_at(i + 1u);
        uint16_t tag = EF_U16(0x147e54u + 2u * (i + 1u));
        uint32_t j = i;
        while (key <= key_at(j)) {
            move_pair(j + 1u, j);
            --j;
        }
        EF_U16(0x146e54u + 2u * (j + 1u)) = (uint16_t)key;
        EF_U16(0x147e54u + 2u * (j + 1u)) = tag;
    }
}

/* c4167, 73 bytes: finish any pending sort, then dispatch queued draw
 * handlers and the frame callback in that order. */
void renderer_finish_queue_c4167(void)
{
    if (EF_U8(0xc41c4u) != 0x6eu) {
        uint32_t count = g_renderer_handler_count;
        if (count >= 15u)
            queue_partial_quicksort(1u, count);
        if (count >= 2u) {
            queue_insertion_sort();
            EF_U8(0xc41c4u) = 0x6eu;
        }
    }
    run_handler_stack_c425a();
#ifdef EF_DECOMP_HOST_TEST
    renderer_frame_callback_c4167(g_renderer_frame_callback);
#else
    guest_callptr0_x(g_renderer_frame_callback);
#endif
}

/* 0x000c41b0, 170 bytes including the patched branch. AX supplies the sort key.
 * Signed word counts below0x800 use insertion, including negative words.
 * Overflow resets count to0x800 and uses a different path after sorting, by
 * changing the JGE rel8 displacement from 0x1b to 0x6e. */
void renderer_enqueue_c41b0(uint16_t key)
{
    uint16_t count = (uint16_t)(g_renderer_handler_count + 1u);
    g_renderer_handler_count = count;
    count = g_renderer_handler_count;
    if ((int16_t)count < 0x800) {
        uint16_t slot = g_render_queue_count;
        g_render_queue_count = count;
        EF_U16(0x147e56u + 2u * slot) = slot;
        EF_U16(0x146e56u + 2u * slot) = key;
    } else if (EF_U8(0xc41c4u) == 0x6eu) {
        EF_U16(0x147e54u) = key;
        g_renderer_handler_count = 0x800u;
        queue_insertion_sort();
        g_render_queue_count = EF_U16(0x148e54u);
    } else {
        uint32_t slot = g_render_queue_count;
        EF_U16(0x146e56u + 2u * slot) = key;
        EF_U16(0x147e56u + 2u * slot) = 0x7ffu;
        g_renderer_handler_count = 0x800u;
        queue_partial_quicksort(1u, g_renderer_handler_count);
        queue_insertion_sort();
        g_render_queue_count = EF_U16(0x148e54u);
        EF_U8(0xc41c4u) = 0x6eu;
    }
}

/* 0xc4105, 98 bytes. Start a new picture: forget the queued and drawn
 * objects and handlers and step the animation words. */
void begin_render_queue(void)
{
    g_drawn_object_count = 0;
    g_visible_object_count = 0;
    g_render_object_count = 0;
    g_renderer_handler_count = 0;
    g_render_queue_count = 0;
    EF_U8(0x000c41c4u) = 0x1b;
    if (g_animation_step_due != 0) {
        EF_U16(0x0015af80u) = EF_U16(0x0015af84u);
        EF_U16(0x0015af82u) = EF_U16(0x0015af86u);
    }
    EF_U16(0x0015af84u) = EF_U16(0x0015af80u);
    EF_U16(0x0015af86u) = EF_U16(0x0015af82u);
}
