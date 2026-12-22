/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Debug page 1: camera and frame statistics. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F32(a) (*(float *)ef_guest_memory_ptr((ef_addr32)(a)))

/* Immediate operands patched into the 0xc4654 eye setup code. */
#define EYE_OPERAND(i) EF_U32(0x000c4756u + (uint32_t)(i) * 6u)
#define EYE_HIGH(i) EF_U16(0x00159094u + (uint32_t)(i) * 4u)
#define SCREEN_WIDTH 0x0015b744u
#define SCREEN_HEIGHT 0x0015b748u
#define TRACKED_NODE 0x00211ae0u    /* high word: scene node, 0 none */
#define CROSS_COLOR 6u

static int16_t high_word(uint32_t value)
{
    return (int16_t)((int32_t)value >> 16);
}

static int32_t fixed_to_int16(ef_addr32 address)
{
    return (int16_t)(EF_S32(address) >> 8);
}

static void reset_clip(void)
{
    store_four_dwords_17cf9c(0u, EF_U32(SCREEN_WIDTH) - 1u, 0u, EF_U32(SCREEN_HEIGHT) - 1u);
}

/* Two diagonals of size 2 * HALF through the projected point. */
static void draw_cross(const int16_t *screen, int32_t half)
{
    int32_t x = screen[0];
    int32_t y = screen[1];

    renderer_viewport_five_c8ccc((uint16_t)(y + half), (uint16_t)(x + half),
                                 (uint16_t)(y - half), (uint16_t)(x - half), CROSS_COLOR);
    renderer_viewport_five_c8ccc((uint16_t)(y + half), (uint16_t)(x - half),
                                 (uint16_t)(y - half), (uint16_t)(x + half), CROSS_COLOR);
}

/* 0x0003d4b0, 765 bytes. Set up the eye, then print the camera and frame
 * statistics. For a tracked scene node, mark its position (large cross)
 * and its target (small cross) when they project onto the screen. */
void draw_debug_view_page_3d4b0(void)
{
    ef_addr32 node;
    int16_t screen[2];

    set_params_and_run_c4654((uint32_t)(int32_t)high_word(EF_U32(0x002144a6u)),
                             (uint32_t)(int32_t)high_word(EF_U32(0x002144a4u)),
                             (uint32_t)(int32_t)high_word(EF_U32(0x002144a2u)));
    EYE_OPERAND(0) = (uint32_t)g_scene_runtime_triplet[2];
    EYE_OPERAND(1) = (uint32_t)g_scene_runtime_triplet[1];
    EYE_OPERAND(2) = (uint32_t)g_scene_runtime_triplet[0];
    EYE_HIGH(0) = (uint16_t)high_word(EYE_OPERAND(0));
    EYE_HIGH(1) = (uint16_t)high_word(EYE_OPERAND(1));
    EYE_HIGH(2) = (uint16_t)high_word(EYE_OPERAND(2));
    latch_values_ce328(0u, EF_U32(SCREEN_WIDTH) - 1u, 0u, EF_U32(SCREEN_HEIGHT) - 1u);
    reset_clip();
    draw_formatted_text_3d308(0, 3, 0x001838b8u, g_gameport_axis_four_first_sample);
    draw_formatted_text_3d308(0, 4, 0x001838c0u, g_gameport_axes[2].average);
    draw_formatted_text_3d308(0, 5, 0x001838ccu, (int32_t)high_word(EF_U32(0x0019844au)));
    EF_U32(0x004209c8u) = 0u;
    EF_U32(0x004209c0u) = 0u;
    EF_U32(0x004209c4u) = 0u;
    if (EF_U16(TRACKED_NODE + 2u) != 0u) {
        node = lookup_scene_node(high_word(EF_U32(TRACKED_NODE)));
        if (node != 0u) {
            if (project_fixedpoint_pair_from_stack((uint32_t)fixed_to_int16(node + 8u),
                                                   (uint32_t)fixed_to_int16(node + 4u),
                                                   (uint32_t)fixed_to_int16(node),
                                                   ef_guest_address(screen)) != 0u) {
                reset_clip();
                draw_cross(screen, 20);
            }
            if (project_fixedpoint_pair_from_stack((uint32_t)fixed_to_int16(node + 0x5cu),
                                                   (uint32_t)fixed_to_int16(node + 0x58u),
                                                   (uint32_t)fixed_to_int16(node + 0x54u),
                                                   ef_guest_address(screen)) != 0u) {
                reset_clip();
                draw_cross(screen, 10);
            }
        }
    }
    draw_formatted_text_3d308(0, 0xe, 0x001838dcu, (uint32_t)g_control_damping);
    draw_formatted_text_3d308(0, 0xf, 0x001838ecu, EF_U32(0x0019721cu),
                              (double)EF_F32(0x001a356cu), (double)EF_F32(0x001a357cu));
    draw_formatted_text_3d308(0, 0x11, 0x0018390cu, get_global_b3d60(), read_counter_b3d68());
    draw_formatted_text_3d308(0, 0x12, 0x0018392cu, (int32_t)high_word(EF_U32(0x002119f2u)),
                              (int32_t)high_word(EF_U32(0x00211adeu)));
    draw_formatted_text_3d308(0, 0x13, 0x00183944u, (uint32_t)g_palette_flash_level);
    draw_formatted_text_3d308(0, 0x14, 0x00183950u, g_filtered_object_lookup_calls);
    g_filtered_object_lookup_calls = 0u;
}
