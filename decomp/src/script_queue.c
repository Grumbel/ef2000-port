/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#ifndef EF_DECOMP_NATIVE
extern int32_t g_script_record_identifier;
extern uint32_t g_script_record_page;
extern int32_t g_view_minimum_plane_distance;
#endif

/* Match the fixed-point rounding in 0x1600c4, including 32-bit wrap. */
static uint32_t rounded_component_square(uint32_t value)
{
    uint32_t sign = (uint32_t)((int32_t)value >> 31);
    value = (value ^ sign) - sign;
    value = (uint32_t)((int32_t)(value + 0x8000u) >> 16);
    return value * value;
}

static void append_script_entry(uint8_t kind)
{
    ef_addr32 world = g_script_record_world_position;
    uint32_t x = EF_U32(world);
    uint32_t y = EF_U32(world + 4u);
    uint32_t z = EF_U32(world + 8u);
    uint32_t repeat = g_script_record_repeat;
    uint8_t value = EF_U8(g_script_record_parameters);
    uint32_t slot = g_script_queue_slot;
    uint32_t dword_offset = slot * 4u;
    uint32_t word_offset = slot * 2u;
    uint32_t length, sign, signed_length, bias, magnitude;
    ef_addr32 rotation;
    uint16_t rx, ry, rz;

    EF_U8(0x00149e58u + slot) = (uint8_t)repeat;
    EF_U8(0x00149658u + slot) = value;
    EF_U8(0x00148e58u + slot) = kind;
    EF_U8(0x0014a658u + slot) = 0u;
    if (kind == 0x2cu) {
        int32_t distance = g_view_minimum_plane_distance;
        if (distance >= 0 && distance != 0x7d00)
            EF_U8(0x0014a658u + slot) = 1u;
    }
    EF_U32(0x00150e58u + dword_offset) = x;
    EF_U32(0x00152e58u + dword_offset) = y;
    EF_U32(0x00154e58u + dword_offset) = z;
    length = integer_sqrt(rounded_component_square(x)
        + rounded_component_square(y) + rounded_component_square(z));
    sign = (uint32_t)((int32_t)z >> 31);
    signed_length = (length ^ sign) - sign;
    /* Reload script globals after the preceding possibly aliasing stores. */
    EF_U32(0x00156e58u + dword_offset) = g_script_record_parameters;
    EF_U16(0x0014ae58u + word_offset) = (uint16_t)g_script_record_identifier;
    EF_U16(0x0014fe58u + word_offset) = (uint16_t)length;
    rotation = g_script_record_rotation;
    rx = EF_U16(rotation);
    ry = EF_U16(rotation + 2u);
    rz = EF_U16(rotation + 4u);
    EF_U16(0x0014be58u + word_offset) = rx;
    EF_U16(0x0014ce58u + word_offset) = ry;
    EF_U16(0x0014de58u + word_offset) = rz;
    EF_U16(0x0014ee58u + word_offset) = (uint16_t)g_script_record_page;
    bias = g_script_record_lookup_result;
    if (kind == 0x38u) {
        sign = (uint32_t)((int32_t)bias >> 31);
        magnitude = (bias ^ sign) - sign;
        /* SAR retains the negative INT32_MIN absolute-value overflow case. */
        bias += (uint32_t)((int32_t)magnitude >> 2);
    }
    renderer_enqueue_c41b0((uint16_t)(signed_length + bias));
}

/* 0x160255. Enqueue a positioned script record with its visibility flag. */
void append_positioned_script_entry_160255(void)
{
    append_script_entry(0x2cu);
}

/* 0x160329. Enqueue a rotated script record with the adjusted depth key. */
void append_rotated_script_entry_160329(void)
{
    append_script_entry(0x38u);
}
