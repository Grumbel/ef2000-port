/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Selecting a camera view by name ("SetGenView"). */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define DIAGNOSTIC 0x00132a74u
#define PRESETS 0x0019bf80u      /* 20 named presets of 0x9c bytes */
#define PRESET_SIZE 0x9cu
#define VIEW_TYPES 0x0019cbb0u   /* 40 named view types of 0xa1 bytes */
#define VIEW_TYPE_SIZE 0xa1u
#define VIEW_FIRST 0x0019e5e4u   /* byte, 1 before the first view is set */
#define VIEW_PRESET 0x0019e543u  /* int16, matched preset or -1 */
#define VIEW_TYPE 0x0019e549u    /* int16 */
#define VIEW_PAGE 0x0019e54bu    /* int16 */
#define VIEW_OFFSETS 0x0019e57eu /* three dwords */

/* Offset I of the view type: its base value at BASE plus a random amount in
 * [-range, range) when the range at +0x54 is not zero. */
static int32_t jittered(ef_addr32 type, int16_t i, uint32_t base)
{
    int32_t range = EF_S32(type + 0x54u + (uint32_t)(int32_t)i * 4u);
    int32_t offset = 0;

    if (range != 0)
        offset = (int32_t)(uint16_t)half_word_9c960() % (range * 2) - range;
    return offset + EF_S32(type + base + (uint32_t)(int32_t)i * 4u);
}

/* 0x2fbc4, 895 bytes. Set the general view NAME: a matching preset
 * (0x19bf80) supplies its view type (+0x4c) and label; otherwise the name,
 * possibly replaced through the page table (0xa1a40/0xa1a90), is looked up
 * among the view types. The type's fields, labels and (jittered) offsets
 * are copied into the current view at 0x19e4d8..0x19e5de; type 3 also
 * takes its alternative offsets and advances the position (0x316b8). An
 * unknown name is reported and then used as type -1. */
void set_general_view_2fbc4(ef_addr32 name)
{
    char buffer[0x28];
    ef_addr32 preset;
    ef_addr32 type;
    ef_addr32 page = 0;
    int32_t value;
    int16_t index = -1;
    int16_t i;

    if (EF_U8(VIEW_FIRST) == 1u)
        EF_U16(VIEW_PRESET) = 0xffffu;
    EF_U8(VIEW_FIRST) = 1;
    copy_string_9d749(ef_guest_address(buffer), name);
    for (i = 0; i < 20; ++i) {
        preset = PRESETS + (uint32_t)(int32_t)i * PRESET_SIZE;
        if (guest_strcmp(ef_guest_address(buffer), preset) == 0) {
            EF_U16(VIEW_PRESET) = (uint16_t)i;
            g_key_view_hold = EF_U16(preset + 0x60u);
            g_key_view_step = 0;
            index = (int16_t)EF_U16(preset + 0x4cu);
            copy_string_9d749(0x0019e516u, preset + 0x1eu);
            break;
        }
    }
    if (index == -1) {
        value = lookup_name_value_a1a40(ef_guest_address(buffer));
        if (value != 0) {
            if (EF_U16(VIEW_PAGE) != 0u && EF_U16(VIEW_PAGE) != 0xffffu)
                page = find_page_pair_a1a90((int16_t)EF_U16(VIEW_PAGE), value);
            if (page != 0u)
                copy_string_9d749(ef_guest_address(buffer), page);
        }
        for (i = 0; i < 40; ++i) {
            if (guest_strcmp(ef_guest_address(buffer), VIEW_TYPES + (uint32_t)(int32_t)i * VIEW_TYPE_SIZE) == 0) {
                index = i;
                break;
            }
        }
    }
    if (index == -1)
        guest_callptr2_x(EF_U32(DIAGNOSTIC), 0x001826ccu /* "Views.c, SetGenView: Failed to find view type in table - %s" */,
                         (uint32_t)(uintptr_t)buffer);

    type = VIEW_TYPES + (uint32_t)(int32_t)index * VIEW_TYPE_SIZE;
    g_key_view_elapsed = 0;
    g_key_view_orbit_mode = EF_U8(type + 0x3du);
    EF_U8(0x0019e58au) = EF_U8(type + 0x7cu);
    g_key_view_position_mode = EF_U8(type + 0x3cu);
    g_camera_view_position_percent = EF_U8(type + 0x3eu);
    g_camera_view_blend_percent = EF_U8(type + 0x3fu);
    EF_U32(0x0019e55bu) = EF_U32(type + 0x4fu);
    g_camera_view_mode = EF_U8(type + 0x53u);
    EF_U8(0x0019e5d9u) = EF_U8(type + 0x9bu);
    EF_U16(0x0019e5dau) = EF_U16(type + 0x9cu);
    EF_U16(0x0019e5dcu) = EF_U16(type + 0x9eu);
    EF_U8(0x0019e5deu) = EF_U8(type + 0xa0u);
    EF_U16(VIEW_TYPE) = (uint16_t)index;
    g_sam_coverage_width = EF_U16(type + 0x83u);
    g_key_view_coverage_offset = EF_U16(type + 0x85u);
    EF_U16(0x0019e5a3u) = EF_U16(type + 0x8du);
    EF_U16(0x002144b2u) = 0xfa;
    copy_string_9d749(0x0019e534u, type + 0x40u);
    copy_string_9d749(0x0019e4f8u, type + 0x1eu);
    for (i = 0; i < 3; ++i) {
        EF_S32(VIEW_OFFSETS + (uint32_t)(int32_t)i * 4u) = jittered(type, i, 0x60u);
        EF_S32(0x0019e58bu + (uint32_t)(int32_t)i * 4u) = (int16_t)EF_U16(type + 0x7du + (uint32_t)(int32_t)i * 2u);
        EF_S32(0x0019e597u + (uint32_t)(int32_t)i * 4u) = (int16_t)EF_U16(type + 0x87u + (uint32_t)(int32_t)i * 2u);
        EF_U16(0x0019e5a9u + (uint32_t)(int32_t)i * 2u) = EF_U16(type + 0x8fu + (uint32_t)(int32_t)i * 2u);
        EF_U16(0x0019e5afu + (uint32_t)(int32_t)i * 2u) = EF_U16(type + 0x95u + (uint32_t)(int32_t)i * 2u);
    }
    if (EF_U32(type + 0x78u) == 3u) {
        for (i = 0; i < 3; ++i)
            EF_S32(VIEW_OFFSETS + (uint32_t)(int32_t)i * 4u) = jittered(type, i, 0x6cu);
        advance_position_316b8();
        for (i = 0; i < 3; ++i)
            EF_U32(0x0019e5b5u + (uint32_t)(int32_t)i * 4u) = EF_U32(0x0019e5c1u + (uint32_t)(int32_t)i * 4u);
    }
    build_mode_label_326d8();
}
