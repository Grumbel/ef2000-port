/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

typedef struct {
    uint32_t world[3];
    ef_addr32 rotation, source;
    uint16_t channel, unused;
    uint32_t draw_count, update_count, update_index;
} ef_page_history_frame;
EF_STATIC_ASSERT(page_history_rotation, offsetof(ef_page_history_frame, rotation) == 12);
EF_STATIC_ASSERT(page_history_source, offsetof(ef_page_history_frame, source) == 16);
EF_STATIC_ASSERT(page_history_channel, offsetof(ef_page_history_frame, channel) == 20);
EF_STATIC_ASSERT(page_history_frame_size, sizeof(ef_page_history_frame) == 36);

static ef_addr32 page_history_state(ef_addr32 frame)
{
    uint32_t count = EF_U8(g_active_page_point_data + 1u);
    ef_addr32 base = g_active_page_record_data + 11u + count * 29u;
    return base + (uint32_t)(int32_t)EF_S16(frame + 20u) * 2u;
}

/* 0xa0f84,1181 bytes. AX source, DX point, BX channel; preserves
 * ECX/ESI/EDI/EBP. Sole direct caller9f0fa advances its interpreter PC
 * in ESI before the call and consumes no return value. */
void update_page_history_a0f84(uint32_t source_index, uint32_t point_index,
                              uint32_t channel)
{
    ef_page_history_frame storage;
    ef_addr32 frame = ef_guest_address(&storage);
    ef_addr32 resource, state, source, rotation, point, entry;
    uint32_t index, identifier;
    uint16_t x, y, z, yaw, step, limit, life;
    int16_t count, pitch, speed, entry_yaw;
    int32_t setup_z, setup_x;
    uint8_t updates, repeat;

    EF_U16(frame + 20u) = (uint16_t)channel;
    resource = g_active_page_point_data;
    /* Entry uses the initially captured resource, unlike later reloads. */
    count = EF_U8(resource + 1u);
    state = g_active_page_record_data + 11u + (uint32_t)count * 29u
        + (uint32_t)(int32_t)(int16_t)channel * 2u;
    source = g_active_page_record_data + 11u
        + (uint32_t)(int32_t)(int16_t)source_index * 29u;
    rotation = resource + (uint32_t)(EF_S32(source + 16u) >> 16) * 2u;
    EF_U32(frame + 12u) = rotation;
    point = resource + 10u + (uint32_t)(int32_t)(int16_t)point_index * 6u;
    g_page_point_work_coordinates[1] = EF_U16(point + 2u);
    setup_z = EF_S32(point + 2u) >> 16;
    EF_U32(frame + 16u) = source;
    setup_x = EF_S16(point);
    guest_callptr_eaxedx_x(g_page_point_setup_hook,
        (uint32_t)setup_x, (uint32_t)setup_z);

    step = g_page_point_word_offsets[0];
    x = g_page_point_work_coordinates[0];
    y = g_page_point_work_coordinates[1];
    z = g_page_point_work_coordinates[2];
    x = (uint16_t)(x + step);
    step = g_page_point_word_offsets[1];
    g_page_point_work_coordinates[0] = x;
    y = (uint16_t)(y + step);
    step = g_page_point_word_offsets[2];
    g_page_point_work_coordinates[1] = y;
    z = (uint16_t)(z + step);
    updates = g_animation_step_due;
    g_page_point_work_coordinates[2] = z;
    if (updates != 0u) {
        if (EF_U16(state) != 0u) {
            step = EF_U16(state + 6u);
            yaw = (uint16_t)(EF_U16(state + 8u) + step);
            limit = EF_U16(state + 2u);
            EF_U16(state + 8u) = yaw;
            if (yaw == limit || yaw == EF_U16(state + 4u))
                EF_U16(state + 6u) = (uint16_t)(0u - EF_U16(state + 6u));
            count = EF_S16(state + 20u);
            if (count < EF_S16(state + 14u)) {
                if (count != 0) {
                    entry = state + 22u + (uint32_t)(EF_S32(state + 18u) >> 16) * 10u;
                    count = EF_S16(state + 20u);
                    index = 0u;
                    if (count > 0) {
                        do {
                            EF_U16(entry) = EF_U16(entry - 10u);
                            EF_U16(entry + 2u) = EF_U16(entry - 8u);
                            EF_U16(entry + 4u) = EF_U16(entry - 6u);
                            EF_U16(entry + 6u) = EF_U16(entry - 4u);
                            EF_U16(entry + 8u) = EF_U16(entry - 2u);
                            ++index;
                            count = EF_S16(state + 20u);
                            entry -= 10u;
                        } while ((int16_t)index < count);
                    }
                }
                entry = state + 22u;
                life = EF_U16(state + 16u);
                yaw = g_page_record_rotation_bias;
                EF_U16(entry) = life;
                yaw = (uint16_t)(yaw + (uint16_t)g_page_record_rotation[1]);
                yaw = (uint16_t)(yaw + EF_U16(state + 8u));
                EF_U16(entry + 4u) = g_page_point_work_coordinates[0];
                EF_U16(entry + 6u) = g_page_point_work_coordinates[1];
                EF_U16(entry + 8u) = g_page_point_work_coordinates[2];
                source = EF_U32(frame + 16u);
                EF_U16(entry + 2u) = yaw;
                if (EF_U8(source + 28u) != 0u) {
                    rotation = EF_U32(frame + 12u);
                    yaw = EF_U16(entry + 2u);
                    yaw = (uint16_t)(yaw + EF_U16(rotation + 2u));
                    EF_U16(entry + 2u) = yaw;
                }
                EF_U16(state + 20u) = (uint16_t)(EF_U16(state + 20u) + 1u);
            }
        }
        count = EF_S16(state + 20u);
        if (count != 0) {
            EF_U32(frame + 28u) = (uint16_t)count;
            entry = state + 22u;
            EF_U32(frame + 32u) = 0u;
            if (count > 0) {
                do {
                    life = (uint16_t)(EF_U16(entry) - 1u);
                    EF_U16(entry) = life;
                    if ((int16_t)life <= 0)
                        EF_U16(state + 20u) = (uint16_t)(EF_U16(state + 20u) - 1u);
                    speed = (int16_t)(EF_S32(state + 16u) >> 16);
                    entry_yaw = (int16_t)(EF_S32(entry) >> 16);
                    pitch = (int16_t)(EF_S32(state + 8u) >> 16);
                    add_direction_offset_cee88(entry + 4u, (uint32_t)(int32_t)pitch,
                        (uint32_t)(int32_t)entry_yaw, speed);
                    entry += 10u;
                    index = EF_U32(frame + 32u) + 1u;
                    count = EF_S16(frame + 28u);
                    EF_U32(frame + 32u) = index;
                } while ((int16_t)index < count);
            }
        }
    }

    x = (uint16_t)(int16_t)g_page_point_work_coordinates[0];
    y = (uint16_t)(int16_t)g_page_point_work_coordinates[1];
    z = (uint16_t)(int16_t)g_page_point_work_coordinates[2];
    if ((uint8_t)rotate_view_test_160122(EF_U16(g_active_page_point_data + 2u),
            (uint32_t)(int32_t)(int16_t)z, (uint32_t)(int32_t)(int16_t)y,
            (uint32_t)(int32_t)(int16_t)x, frame) != 0u) {
        x = (uint16_t)g_page_record_rotation[0];
        yaw = g_page_record_rotation_bias;
        g_page_record_adjusted_rotation[0] = x;
        yaw = (uint16_t)(yaw + (uint16_t)g_page_record_rotation[1]);
        yaw = (uint16_t)(yaw + EF_U16(state + 8u));
        g_page_record_adjusted_rotation[2] = (uint16_t)g_page_record_rotation[2];
        source = EF_U32(frame + 16u);
        g_script_record_identifier = (uint32_t)(int32_t)EF_S16(source);
        source = EF_U32(frame + 16u);
        g_script_record_parameters = source + 20u;
        g_script_record_repeat = 1u;
        g_script_record_world_position = frame;
        source = EF_U32(frame + 16u);
        g_page_record_adjusted_rotation[1] = yaw;
        repeat = EF_U8(source + 28u);
        g_script_record_rotation = 0x00417188u;
        if (repeat != 0u) {
            rotation = EF_U32(frame + 12u);
            x = (uint16_t)(g_page_record_adjusted_rotation[0] + EF_U16(rotation));
            rotation = EF_U32(frame + 12u);
            y = (uint16_t)(g_page_record_adjusted_rotation[1] + EF_U16(rotation + 2u));
            rotation = EF_U32(frame + 12u);
            source = EF_U32(frame + 16u);
            z = (uint16_t)(g_page_record_adjusted_rotation[2] + EF_U16(rotation + 4u));
            g_page_record_adjusted_rotation[0] = x;
            g_page_record_adjusted_rotation[1] = y;
            repeat = EF_U8(source + 28u);
            g_page_record_adjusted_rotation[2] = z;
            g_script_record_repeat = repeat;
        }
        source = EF_U32(frame + 16u);
        g_script_record_lookup_result = guest_callptr_stack1_ret_x(
            g_script_record_lookup_hook, (uint32_t)(int32_t)EF_S16(source));
        append_positioned_script_entry_160255();
        state = page_history_state(frame);
        count = EF_S16(state + 20u);
        if (count != 0) {
            EF_U32(frame + 24u) = (uint16_t)count;
            g_page_record_adjusted_rotation[0] = EF_U16(state + 10u);
            index = 0u;
            g_page_record_adjusted_rotation[2] = 0u;
            if (count > 0) {
                do {
                    entry = state + 22u + (uint32_t)(int32_t)(int16_t)index * 10u;
                    x = (uint16_t)(EF_S32(entry + 2u) >> 16);
                    y = (uint16_t)(EF_S32(entry + 4u) >> 16);
                    z = (uint16_t)(EF_S32(entry + 6u) >> 16);
                    if ((uint8_t)rotate_view_test_160122(200u,
                            (uint32_t)(int32_t)(int16_t)z,
                            (uint32_t)(int32_t)(int16_t)y,
                            (uint32_t)(int32_t)(int16_t)x, frame) != 0u) {
                        g_page_record_adjusted_rotation[1] = EF_U16(entry + 2u);
                        g_script_record_identifier = (uint32_t)(EF_S32(state + 10u) >> 16);
                        g_script_record_world_position = frame;
                        source = EF_U32(frame + 16u);
                        g_script_record_parameters = 0x00132b3cu;
                        identifier = (uint32_t)(int32_t)EF_S16(source);
                        g_script_record_rotation = 0x00417188u;
                        g_script_record_repeat = 1u;
                        g_script_record_lookup_result = guest_callptr_stack1_ret_x(
                            g_script_record_lookup_hook, identifier);
                        append_positioned_script_entry_160255();
                    }
                    state = page_history_state(frame);
                    count = EF_S16(frame + 24u);
                    ++index;
                } while ((int16_t)index < count);
            }
        }
    }
    guest_callptr4_x(g_positioned_record_hook,
        (uint32_t)(EF_S32(frame) >> 16), (uint32_t)(EF_S32(frame + 4u) >> 16),
        (uint32_t)(EF_S32(frame + 8u) >> 16),
        EF_U8(g_active_page_record_data + 10u) & 15u);
}

/* 0xa1424, 161 bytes. Stamp a page cell with a scaled duration and a command code. */
void stamp_page_cell_a1424(int16_t column, int16_t value, uint32_t code, uint8_t flag)
{
    ef_addr32 base = g_active_page_record_data + 0xbu;
    ef_addr32 cell = base + (uint32_t)EF_U8(g_active_page_point_data + 1u) * 29u + (uint32_t)((int32_t)column * 2);
    int16_t scale = (int16_t)EF_U16(EF_U32(0x00132accu));
    int16_t result;

    if (scale != 0) {
        result = (int16_t)(((int32_t)value * (int32_t)scale) / 100);
        if (value < 1)
            result = 1;
    } else {
        result = 1;
    }
    EF_U8(cell + 3u) = 0;
    EF_U8(cell + 4u) = 0;
    EF_U8(cell + 5u) = 0;
    EF_U8(cell + 7u) = 0;
    EF_U8(cell + 6u) = flag;
    EF_U8(cell + 2u) = (uint8_t)result;
    EF_U16(cell) = (uint16_t)((code & 0x3ffu) | 0x2c00u);
}

/* 0xa2698, 141 bytes. Apply a page cell to a slot unless the slot is locked, and refresh it. */
void apply_page_cell_a2698(int16_t slot, int16_t column)
{
    ef_addr32 base = g_active_page_record_data + 0xbu;
    ef_addr32 record = base + (uint32_t)((int32_t)slot * 29);
    ef_addr32 cell;

    if ((EF_U8(record + 0x1cu) & 0x80u) != 0)
        return;
    cell = base + (uint32_t)EF_U8(g_active_page_point_data + 1u) * 29u + (uint32_t)((int32_t)column * 2);
    start_coordinate_page_record_a2728((int32_t)slot,
                   (int32_t)(int16_t)EF_U16(cell + 8u),
                   (int32_t)(int16_t)EF_U16(cell + 0xau),
                   (int32_t)(int16_t)EF_U16(cell + 0xcu));
    if ((EF_U8(record + 0x1cu) & 0x40u) != 0)
        return;
    if (g_animation_step_due == 0)
        return;
    step_animation_script_a207c(cell, record);
}
