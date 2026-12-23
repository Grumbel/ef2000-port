/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

typedef struct {
    uint32_t transformed[3], world[3];
} ef_positioned_record_frame;

EF_STATIC_ASSERT(positioned_record_world, offsetof(ef_positioned_record_frame, world) == 12);
EF_STATIC_ASSERT(positioned_record_frame_size, sizeof(ef_positioned_record_frame) == 24);

/* 0xa04b4, 344 bytes. AX=record index, DX=point index; EDX scratch.
 * Sole direct caller 9f516..9f521 reads the signed word pair from script.
 * EAX/EDX results are not consumed; preserve the other five GPRs. */
void start_positioned_page_record_a04b4(uint32_t record_index, uint32_t point_index)
{
    ef_positioned_record_frame storage;
    ef_addr32 frame = ef_guest_address(&storage);
    ef_addr32 world = frame + 12u;
    ef_addr32 record = g_active_page_record_data + 0x0bu
        + (uint32_t)(int32_t)(int16_t)record_index * 29u;
    ef_addr32 point = g_active_page_point_data + 0x0au
        + (uint32_t)(int32_t)(int16_t)point_index * 6u;
    uint8_t flag;

    build_rotation_e994c(1u,
        (uint32_t)g_page_record_rotation[0],
        (uint32_t)g_page_record_rotation[1],
        (uint32_t)g_page_record_rotation[2]);
    transform_vector_e99b8(frame, EF_S16(point),
        EF_S32(point) >> 16, EF_S32(point + 2u) >> 16);
    EF_U32(world) = g_page_record_world_origin[0] + EF_U32(frame);
    EF_U32(world + 4u) = g_page_record_world_origin[1] + EF_U32(frame + 4u);
    EF_U32(world + 8u) = g_page_record_world_origin[2] + EF_U32(frame + 8u);

    if ((uint8_t)rotate_view_test_160156(
            EF_U16(g_active_page_point_data + 2u), EF_U32(world + 8u),
            EF_U32(world + 4u), EF_U32(world), world) != 0u) {
        g_script_record_identifier = (uint32_t)(int32_t)EF_S16(record);
        g_script_record_parameters = record + 0x14u;
        g_script_record_world_position = world;
        flag = EF_U8(record + 0x1cu);
        g_script_record_rotation = 0x0041718eu;
        /* Original tests once, then reads again on the nonzero path. */
        g_script_record_repeat = flag != 0u ? EF_U8(record + 0x1cu) : 1u;
        g_script_record_lookup_result = guest_callptr_stack1_ret_x(
            g_script_record_lookup_hook, (uint32_t)(int32_t)EF_S16(record));
        append_positioned_script_entry_160255();
    }
    guest_callptr4_x(g_positioned_record_hook,
        (uint32_t)(EF_S32(world) >> 16),
        (uint32_t)(EF_S32(world + 4u) >> 16),
        (uint32_t)(EF_S32(world + 8u) >> 16),
        EF_U8(g_active_page_record_data + 0x0au) & 0x0fu);
}

/* 0xa08c8, 356 bytes. AX=record index; all six other GPRs preserved.
 * Sole direct caller 9e8e0/9e8e3 supplies the next script word. */
void start_rotated_page_record_a08c8(uint32_t record_index)
{
    ef_positioned_record_frame storage;
    ef_addr32 frame = ef_guest_address(&storage);
    ef_addr32 world = frame + 12u;
    ef_addr32 record, rotation;
    uint16_t x, y, z;
    uint8_t flag;

    if (g_page_record_visibility_gate <= -0x400)
        return;
    if (g_page_record_visibility_gate > 0)
        return;
    record = g_active_page_record_data + 0x0bu
        + (uint32_t)(int32_t)(int16_t)record_index * 29u;
    rotation = g_active_page_point_data
        + (uint32_t)(EF_S32(record + 0x10u) >> 16) * 2u;
    guest_callptr_eaxedx_x(g_page_point_setup_hook, 0u, 0u);
    guest_callptr_eaxedx_x(g_page_point_transform_hook, frame, 0x00417164u);
    if ((uint8_t)rotate_view_test_160156(
            EF_U16(g_active_page_point_data + 2u), EF_U32(frame + 8u),
            EF_U32(frame + 4u), EF_U32(frame), world) == 0u)
        return;

    x = (uint16_t)g_page_record_rotation[0];
    y = g_page_record_rotation_bias;
    g_page_record_adjusted_rotation[0] = x;
    g_page_record_adjusted_rotation[1] = (uint16_t)((uint16_t)g_page_record_rotation[1] + y);
    g_page_record_adjusted_rotation[2] = (uint16_t)g_page_record_rotation[2];
    g_script_record_identifier = (uint32_t)(int32_t)EF_S16(record);
    g_script_record_parameters = record + 0x14u;
    g_script_record_world_position = world;
    g_script_record_repeat = 1u;
    flag = EF_U8(record + 0x1cu);
    g_script_record_rotation = 0x00417188u;
    if (flag != 0u) {
        /* Read all offsets before publishing any modified angle. */
        x = (uint16_t)(g_page_record_adjusted_rotation[0] + EF_U16(rotation));
        y = (uint16_t)(g_page_record_adjusted_rotation[1] + EF_U16(rotation + 2u));
        z = (uint16_t)(g_page_record_adjusted_rotation[2] + EF_U16(rotation + 4u));
        g_page_record_adjusted_rotation[0] = x;
        g_page_record_adjusted_rotation[1] = y;
        flag = EF_U8(record + 0x1cu);
        g_page_record_adjusted_rotation[2] = z;
        g_script_record_repeat = flag;
    }
    g_script_record_lookup_result = guest_callptr_stack1_ret_x(
        g_script_record_lookup_hook, (uint32_t)(int32_t)EF_S16(record));
    guest_fn_160329_x();
}

/* 0xa0704, 452 bytes. AX=record index, DX=point index; EDX scratch.
 * Sole direct caller 9e8d6 loads the signed pair from the script. */
void start_offset_page_record_a0704(uint32_t record_index, uint32_t point_index)
{
    uint32_t storage[3];
    ef_addr32 world = ef_guest_address(storage);
    ef_addr32 record = g_active_page_record_data + 0x0bu
        + (uint32_t)(int32_t)(int16_t)record_index * 29u;
    ef_addr32 rotation = g_active_page_point_data
        + (uint32_t)(EF_S32(record + 0x10u) >> 16) * 2u;
    ef_addr32 point = g_active_page_point_data + 0x0au
        + (uint32_t)(int32_t)(int16_t)point_index * 6u;
    uint16_t x, y, z;
    uint32_t vx, vy, vz;
    uint8_t flag;

    g_page_point_work_coordinates[1] = EF_U16(point + 2u);
    guest_callptr_eaxedx_x(g_page_point_setup_hook,
        (uint32_t)(int32_t)EF_S16(point),
        (uint32_t)(EF_S32(point + 2u) >> 16));
    x = (uint16_t)(g_page_point_work_coordinates[0] + g_page_point_word_offsets[0]);
    y = (uint16_t)(g_page_point_work_coordinates[1] + g_page_point_word_offsets[1]);
    z = (uint16_t)(g_page_point_work_coordinates[2] + g_page_point_word_offsets[2]);
    g_page_point_work_coordinates[0] = x;
    vx = (uint32_t)(int16_t)g_page_point_work_coordinates[0];
    g_page_point_work_coordinates[1] = y;
    vy = (uint32_t)(int16_t)g_page_point_work_coordinates[1];
    g_page_point_work_coordinates[2] = z;
    vz = (uint32_t)(int16_t)g_page_point_work_coordinates[2];
    if ((uint8_t)rotate_view_test_160122(
            EF_U16(g_active_page_point_data + 2u), vz, vy, vx, world) != 0u) {
        g_page_record_adjusted_rotation[0] = (uint16_t)g_page_record_rotation[0];
        g_page_record_adjusted_rotation[1] = (uint16_t)g_page_record_rotation[1];
        g_page_record_adjusted_rotation[2] = (uint16_t)g_page_record_rotation[2];
        g_script_record_identifier = (uint32_t)(int32_t)EF_S16(record);
        g_script_record_parameters = record + 0x14u;
        g_script_record_rotation = 0x00417188u;
        g_script_record_world_position = world;
        flag = EF_U8(record + 0x1cu);
        g_script_record_repeat = 1u;
        if (flag != 0u) {
            x = (uint16_t)(g_page_record_adjusted_rotation[0] + EF_U16(rotation));
            y = (uint16_t)(g_page_record_adjusted_rotation[1] + EF_U16(rotation + 2u));
            z = (uint16_t)(g_page_record_adjusted_rotation[2] + EF_U16(rotation + 4u));
            g_page_record_adjusted_rotation[0] = x;
            g_page_record_adjusted_rotation[1] = y;
            flag = EF_U8(record + 0x1cu);
            g_page_record_adjusted_rotation[2] = z;
            g_script_record_repeat = flag;
        }
        g_script_record_lookup_result = guest_callptr_stack1_ret_x(
            g_script_record_lookup_hook, (uint32_t)(int32_t)EF_S16(record));
        append_positioned_script_entry_160255();
    }
    guest_callptr4_x(g_positioned_record_hook,
        (uint32_t)(EF_S32(world) >> 16),
        (uint32_t)(EF_S32(world + 4u) >> 16),
        (uint32_t)(EF_S32(world + 8u) >> 16),
        EF_U8(g_active_page_record_data + 0x0au) & 0x0fu);
}

/* 0xa2728, 399 bytes. AX=record, DX/BX/CX=word coordinates.
 * Sole caller a26fc retains ESI/EDI; only ESI/EDI/EBP are preserved.
 * World output remains uninitialized if the original view test skips it. */
void start_coordinate_page_record_a2728(uint32_t record_index, uint32_t point_x,
    uint32_t point_y, uint32_t point_z)
{
    uint32_t storage[3];
    ef_addr32 world = ef_guest_address(storage);
    ef_addr32 record = g_active_page_record_data + 0x0bu
        + (uint32_t)(int32_t)(int16_t)record_index * 29u;
    ef_addr32 rotation = g_active_page_point_data
        + (uint32_t)(EF_S32(record + 0x10u) >> 16) * 2u;
    uint16_t x, y, z;
    uint32_t vx, vy, vz;
    uint8_t flag;

    g_page_point_work_coordinates[1] = (uint16_t)point_y;
    guest_callptr_eaxedx_x(g_page_point_setup_hook,
        (uint32_t)(int32_t)(int16_t)point_x,
        (uint32_t)(int32_t)(int16_t)point_z);
    x = (uint16_t)(g_page_point_work_coordinates[0] + g_page_point_word_offsets[0]);
    y = (uint16_t)(g_page_point_work_coordinates[1] + g_page_point_word_offsets[1]);
    z = (uint16_t)(g_page_point_work_coordinates[2] + g_page_point_word_offsets[2]);
    g_page_point_work_coordinates[0] = x;
    vx = (uint32_t)(int16_t)g_page_point_work_coordinates[0] << 16;
    g_page_point_work_coordinates[1] = y;
    vy = (uint32_t)(int16_t)g_page_point_work_coordinates[1] << 16;
    g_page_point_work_coordinates[2] = z;
    vz = (uint32_t)(int16_t)g_page_point_work_coordinates[2] << 16;
    if ((uint8_t)rotate_view_test_160156(
            EF_U16(g_active_page_point_data + 2u), vz, vy, vx, world) != 0u) {
        x = (uint16_t)((uint16_t)g_page_record_rotation[0] + EF_U16(rotation));
        y = EF_U16(rotation + 2u);
        g_page_record_adjusted_rotation[0] = x;
        y = (uint16_t)((uint16_t)g_page_record_rotation[1] + y + g_page_record_rotation_bias);
        z = EF_U16(rotation + 4u);
        g_page_record_adjusted_rotation[1] = y;
        g_page_record_adjusted_rotation[2] = (uint16_t)((uint16_t)g_page_record_rotation[2] + z);
        g_script_record_identifier = (uint32_t)(int32_t)EF_S16(record);
        g_script_record_parameters = record + 0x14u;
        g_script_record_world_position = world;
        flag = EF_U8(record + 0x1cu);
        g_script_record_rotation = 0x00417188u;
        g_script_record_repeat = flag != 0u ? EF_U8(record + 0x1cu) : 1u;
        g_script_record_lookup_result = guest_callptr_stack1_ret_x(
            g_script_record_lookup_hook, (uint32_t)(int32_t)EF_S16(record));
        append_positioned_script_entry_160255();
    }
    guest_callptr4_x(g_positioned_record_hook,
        (uint32_t)(EF_S32(world) >> 16),
        (uint32_t)(EF_S32(world + 4u) >> 16),
        (uint32_t)(EF_S32(world + 8u) >> 16),
        EF_U8(g_active_page_record_data + 0x0au) & 0x0fu);
}

typedef struct {
    uint8_t header[12], position[12], reserved[12], rotation[12], tail[30];
} ef_page_chain_record;

EF_STATIC_ASSERT(page_chain_position, offsetof(ef_page_chain_record, position) == 12);
EF_STATIC_ASSERT(page_chain_rotation, offsetof(ef_page_chain_record, rotation) == 36);
EF_STATIC_ASSERT(page_chain_stride, sizeof(ef_page_chain_record) == 78);

/* 0xa0228, 651 bytes. AX=record, DX=point; EDX scratch.
 * Sole caller9e881 supplies script words; retain EBX/ECX/ESI/EDI/EBP. */
void start_chain_page_record_a0228(uint32_t record_index, uint32_t point_index)
{
    uint32_t storage[3];
    ef_addr32 world = ef_guest_address(storage);
    ef_addr32 record, rotation, point, entry;
    int32_t index;
    uint16_t x, y, z, bias;
    uint32_t vx, vy, vz, component;
    uint8_t flag;

    index = (int32_t)(int16_t)find_chain_entry_a0018((uint16_t)record_index,
        (uint16_t)g_active_page_identifier);
    if (index == -1)
        return;
    record = g_active_page_record_data + 0x0bu
        + (uint32_t)(int32_t)(int16_t)record_index * 29u;
    rotation = g_active_page_point_data
        + (uint32_t)(EF_S32(record + 0x10u) >> 16) * 2u;
    point = g_active_page_point_data + 0x0au
        + (uint32_t)(int32_t)(int16_t)point_index * 6u;
    g_page_point_work_coordinates[1] = EF_U16(point + 2u);
    guest_callptr_eaxedx_x(g_page_point_setup_hook,
        (uint32_t)(int32_t)EF_S16(point),
        (uint32_t)(EF_S32(point + 2u) >> 16));
    x = (uint16_t)(g_page_point_work_coordinates[0] + g_page_point_word_offsets[0]);
    y = (uint16_t)(g_page_point_work_coordinates[1] + g_page_point_word_offsets[1]);
    z = (uint16_t)(g_page_point_work_coordinates[2] + g_page_point_word_offsets[2]);
    entry = 0x00416e40u + (uint32_t)index * 78u;
    g_page_point_work_coordinates[2] = z;
    g_page_point_work_coordinates[0] = x;
    component = (uint32_t)(EF_S32(entry + 12u) >> 8);
    x = (uint16_t)((uint32_t)(int16_t)g_page_point_work_coordinates[0] + component);
    g_page_point_work_coordinates[1] = y;
    g_page_point_work_coordinates[0] = x;
    component = (uint32_t)(EF_S32(entry + 16u) >> 8);
    g_page_point_work_coordinates[1] = (uint16_t)((uint32_t)(int16_t)g_page_point_work_coordinates[1] + component);
    component = (uint32_t)(EF_S32(entry + 20u) >> 8);
    g_page_point_work_coordinates[2] = (uint16_t)((uint32_t)(int16_t)g_page_point_work_coordinates[2] + component);
    vx = (uint32_t)(int16_t)g_page_point_work_coordinates[0] << 16;
    vy = (uint32_t)(int16_t)g_page_point_work_coordinates[1] << 16;
    vz = (uint32_t)(int16_t)g_page_point_work_coordinates[2] << 16;
    if ((uint8_t)rotate_view_test_160156(
            EF_U16(g_active_page_point_data + 2u), vz, vy, vx, world) != 0u) {
        x = (uint16_t)g_page_record_rotation[0];
        bias = g_page_record_rotation_bias;
        g_page_record_adjusted_rotation[0] = x;
        y = (uint16_t)((uint16_t)g_page_record_rotation[1] + bias);
        x = g_page_record_adjusted_rotation[0];
        g_page_record_adjusted_rotation[1] = y;
        g_page_record_adjusted_rotation[2] = (uint16_t)g_page_record_rotation[2];
        x = (uint16_t)(x + EF_U16(entry + 36u));
        y = g_page_record_adjusted_rotation[1];
        bias = EF_U16(entry + 40u);
        g_script_record_rotation = 0x00417188u;
        y = (uint16_t)(y + bias);
        bias = EF_U16(entry + 44u);
        z = g_page_record_adjusted_rotation[2];
        g_page_record_adjusted_rotation[0] = x;
        z = (uint16_t)(z + bias);
        g_script_record_identifier = (uint32_t)(int32_t)EF_S16(record);
        g_page_record_adjusted_rotation[1] = y;
        g_script_record_parameters = record + 0x14u;
        g_script_record_repeat = 1u;
        g_script_record_world_position = world;
        flag = EF_U8(record + 0x1cu);
        g_page_record_adjusted_rotation[2] = z;
        if (flag != 0u) {
            x = (uint16_t)(g_page_record_adjusted_rotation[0] + EF_U16(rotation));
            y = (uint16_t)(y + EF_U16(rotation + 2u));
            bias = EF_U16(rotation + 4u);
            g_page_record_adjusted_rotation[0] = x;
            z = (uint16_t)(z + bias);
            g_page_record_adjusted_rotation[1] = y;
            flag = EF_U8(record + 0x1cu);
            g_page_record_adjusted_rotation[2] = z;
            g_script_record_repeat = flag;
        }
        g_script_record_lookup_result = guest_callptr_stack1_ret_x(
            g_script_record_lookup_hook, (uint32_t)(int32_t)EF_S16(record));
        append_positioned_script_entry_160255();
    }
    guest_callptr4_x(g_positioned_record_hook,
        (uint32_t)(EF_S32(world) >> 16),
        (uint32_t)(EF_S32(world + 4u) >> 16),
        (uint32_t)(EF_S32(world + 8u) >> 16),
        EF_U8(g_active_page_record_data + 0x0au) & 0x0fu);
}

/* 0x9f940,446 bytes. AX=record, DX=point; EDX scratch.
 * Sole direct caller9e847 supplies script words and retains ESI. */
void dispatch_offset_page_record_9f940(uint32_t record_index, uint32_t point_index)
{
    uint32_t storage[3];
    ef_addr32 world = ef_guest_address(storage);
    ef_addr32 record = g_active_page_record_data + 0x0bu
        + (uint32_t)(int32_t)(int16_t)record_index * 29u;
    ef_addr32 rotation = g_active_page_point_data
        + (uint32_t)(EF_S32(record + 0x10u) >> 16) * 2u;
    ef_addr32 point = g_active_page_point_data + 0x0au
        + (uint32_t)(int32_t)(int16_t)point_index * 6u;
    uint16_t x, y, z;
    uint32_t vx, vy, vz;
    uint8_t flag;

    g_page_point_work_coordinates[1] = EF_U16(point + 2u);
    guest_callptr_eaxedx_x(g_page_point_setup_hook,
        (uint32_t)(int32_t)EF_S16(point),
        (uint32_t)(EF_S32(point + 2u) >> 16));
    x = (uint16_t)(g_page_point_work_coordinates[0] + g_page_point_word_offsets[0]);
    y = (uint16_t)(g_page_point_work_coordinates[1] + g_page_point_word_offsets[1]);
    z = (uint16_t)(g_page_point_work_coordinates[2] + g_page_point_word_offsets[2]);
    g_page_point_work_coordinates[0] = x;
    vx = (uint32_t)(int16_t)g_page_point_work_coordinates[0];
    g_page_point_work_coordinates[1] = y;
    vy = (uint32_t)(int16_t)g_page_point_work_coordinates[1];
    g_page_point_work_coordinates[2] = z;
    vz = (uint32_t)(int16_t)g_page_point_work_coordinates[2];
    if ((uint8_t)rotate_view_test_160122(
            EF_U16(g_active_page_point_data + 2u), vz, vy, vx, world) != 0u) {
        x = (uint16_t)g_page_record_rotation[0];
        y = g_page_record_rotation_bias;
        g_page_record_adjusted_rotation[0] = x;
        g_page_record_adjusted_rotation[1] = (uint16_t)((uint16_t)g_page_record_rotation[1] + y);
        g_page_record_adjusted_rotation[2] = (uint16_t)g_page_record_rotation[2];
        g_script_record_identifier = (uint32_t)(int32_t)EF_S16(record);
        g_script_record_repeat = 1u;
        g_script_record_parameters = record + 0x14u;
        g_script_record_world_position = world;
        flag = EF_U8(record + 0x1cu);
        g_script_record_rotation = 0x00417188u;
        if (flag != 0u) {
            x = (uint16_t)(g_page_record_adjusted_rotation[0] + EF_U16(rotation));
            y = (uint16_t)(g_page_record_adjusted_rotation[1] + EF_U16(rotation + 2u));
            z = EF_U16(rotation + 4u);
            z = (uint16_t)(g_page_record_adjusted_rotation[2] + z);
            g_page_record_adjusted_rotation[0] = x;
            g_page_record_adjusted_rotation[1] = y;
            flag = EF_U8(record + 0x1cu);
            g_page_record_adjusted_rotation[2] = z;
            g_script_record_repeat = flag;
        }
        guest_fn_16018a_x();
    }
    guest_callptr4_x(g_positioned_record_hook,
        (uint32_t)(EF_S32(world) >> 16),
        (uint32_t)(EF_S32(world + 4u) >> 16),
        (uint32_t)(EF_S32(world + 8u) >> 16),
        EF_U8(g_active_page_record_data + 0x0au) & 0x0fu);
}

/* 0x9fc00,467 bytes. AX=record, DX=point; EDX scratch.
 * Call sites9e86c/9f1f4/9f220 retain interpreter state in ESI/EBX. */
void start_biased_page_record_9fc00(uint32_t record_index, uint32_t point_index)
{
    uint32_t storage[3];
    ef_addr32 world = ef_guest_address(storage);
    ef_addr32 record = g_active_page_record_data + 0x0bu
        + (uint32_t)(int32_t)(int16_t)record_index * 29u;
    ef_addr32 rotation = g_active_page_point_data
        + (uint32_t)(EF_S32(record + 0x10u) >> 16) * 2u;
    ef_addr32 point = g_active_page_point_data + 0x0au
        + (uint32_t)(int32_t)(int16_t)point_index * 6u;
    uint16_t x, y, z;
    uint32_t vx, vy, vz;
    uint8_t flag;

    g_page_point_work_coordinates[1] = EF_U16(point + 2u);
    guest_callptr_eaxedx_x(g_page_point_setup_hook,
        (uint32_t)(int32_t)EF_S16(point),
        (uint32_t)(EF_S32(point + 2u) >> 16));
    x = (uint16_t)(g_page_point_work_coordinates[0] + g_page_point_word_offsets[0]);
    y = (uint16_t)(g_page_point_work_coordinates[1] + g_page_point_word_offsets[1]);
    z = (uint16_t)(g_page_point_work_coordinates[2] + g_page_point_word_offsets[2]);
    g_page_point_work_coordinates[0] = x;
    vx = (uint32_t)(int16_t)g_page_point_work_coordinates[0] << 16;
    g_page_point_work_coordinates[1] = y;
    vy = (uint32_t)(int16_t)g_page_point_work_coordinates[1] << 16;
    g_page_point_work_coordinates[2] = z;
    vz = (uint32_t)(int16_t)g_page_point_work_coordinates[2] << 16;
    if ((uint8_t)rotate_view_test_160156(
            EF_U16(g_active_page_point_data + 2u), vz, vy, vx, world) != 0u) {
        x = (uint16_t)g_page_record_rotation[0];
        y = g_page_record_rotation_bias;
        g_page_record_adjusted_rotation[0] = x;
        g_page_record_adjusted_rotation[1] = (uint16_t)((uint16_t)g_page_record_rotation[1] + y);
        g_page_record_adjusted_rotation[2] = (uint16_t)g_page_record_rotation[2];
        g_script_record_identifier = (uint32_t)(int32_t)EF_S16(record);
        g_script_record_repeat = 1u;
        g_script_record_parameters = record + 0x14u;
        g_script_record_world_position = world;
        flag = EF_U8(record + 0x1cu);
        g_script_record_rotation = 0x00417188u;
        if (flag != 0u) {
            x = (uint16_t)(g_page_record_adjusted_rotation[0] + EF_U16(rotation));
            y = (uint16_t)(g_page_record_adjusted_rotation[1] + EF_U16(rotation + 2u));
            z = EF_U16(rotation + 4u);
            z = (uint16_t)(g_page_record_adjusted_rotation[2] + z);
            g_page_record_adjusted_rotation[0] = x;
            g_page_record_adjusted_rotation[1] = y;
            flag = EF_U8(record + 0x1cu);
            g_page_record_adjusted_rotation[2] = z;
            g_script_record_repeat = flag;
        }
        g_script_record_lookup_result = guest_callptr_stack1_ret_x(
            g_script_record_lookup_hook, (uint32_t)(int32_t)EF_S16(record));
        append_positioned_script_entry_160255();
    }
    guest_callptr4_x(g_positioned_record_hook,
        (uint32_t)(EF_S32(world) >> 16),
        (uint32_t)(EF_S32(world + 4u) >> 16),
        (uint32_t)(EF_S32(world + 8u) >> 16),
        EF_U8(g_active_page_record_data + 0x0au) & 0x0fu);
}

/* 0x9fdd4, 72 bytes. Select the entry with the smallest rating below 10 and activate it; -1 slot ends early. */
int32_t select_lowest_rated_entry_9fdd4(void)
{
    int16_t best = 10;
    int16_t best_index = 0;
    int16_t i;

    for (i = 0; i < 10; i++) {
        ef_addr32 rec = (uint32_t)(int32_t)i * 0x4eu;
        int16_t rating;

        if ((EF_S32(rec + 0x00416e44u) >> 16) == -1)
            return i;
        rating = EF_S16(rec + 0x00416e46u);
        if (best > rating) {
            best = rating;
            best_index = i;
        }
    }
    guest_fn_9fe1c_x(best_index);
    return best_index;
}

/* 0x9fe1c, 139 bytes. Unlink an id from the singly linked list of 78-byte records. */
void unlink_record_9fe1c(int16_t id)
{
    int16_t previous = -1;
    int16_t current = g_page_record_chain_head;

    while (current != -1 && current != id) {
        previous = current;
        current = (int16_t)EF_U16(0x00416e44u + (uint32_t)((int32_t)current * 0x4e));
    }
    if (current != id)
        return;
    if (previous == -1)
        g_page_record_chain_head = EF_U16(0x00416e44u + (uint32_t)((int32_t)current * 0x4e));
    else
        EF_U16(0x00416e44u + (uint32_t)((int32_t)previous * 0x4e)) =
            EF_U16(0x00416e44u + (uint32_t)((int32_t)current * 0x4e));
}

/* 0x9d7d4, 54 bytes. Reset the clip words; the first stores are overwritten in the original. */
void set_clip_9d7d4(int32_t x, int32_t y)
{
    g_page_point_work_coordinates[0] = (uint16_t)x;
    g_page_point_work_coordinates[2] = (uint16_t)y;
    g_page_record_rotation_bias = 0x8000u;
    g_page_point_work_coordinates[0] = (uint16_t)(0u - (uint32_t)x);
    g_page_point_work_coordinates[2] = (uint16_t)(0u - (uint32_t)y);
}
