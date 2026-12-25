/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Ejection from the aircraft: Shift+Esc pressed twice launches the seat as a new
 * camera chain record. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/camera_chain.h"

enum {
    CHAIN_RECORD_COUNT = 100,
    CHAIN_END = -1,
    FRAME_UNUSED = -1,
    FRAME_LIMIT = 1000,
    SPEECH_EJECT = 0x69,
    OBJECT_ANGLES = 0x0c,
    OBJECT_SPEED = 0x12,
    SEAT_OFFSET = -17000
};

/* 0x9731c, 139 bytes. Take a record out of the chain, if it is in it. */
void unlink_camera_chain_record(int16_t index)
{
    int16_t previous = CHAIN_END;
    int16_t current = g_camera_chain_head;

    while (current != CHAIN_END && current != index) {
        previous = current;
        current = g_camera_chain_records[current].next;
    }
    if (current != index)
        return;
    if (previous != CHAIN_END)
        g_camera_chain_records[previous].next = g_camera_chain_records[current].next;
    else
        g_camera_chain_head = g_camera_chain_records[current].next;
}

/* 0x972d4, 72 bytes. Index of a record to fill: the first unused one, or
 * else the one with the lowest frame, taken out of the chain. */
int16_t claim_camera_chain_record(void)
{
    int16_t lowest_frame = FRAME_LIMIT;
    int16_t lowest = 0;
    int16_t i;

    for (i = 0; i < CHAIN_RECORD_COUNT; i++) {
        const ef_camera_chain_record *record = &g_camera_chain_records[i];

        if (record->frame == FRAME_UNUSED)
            return i;
        if (lowest_frame > record->frame) {
            lowest_frame = record->frame;
            lowest = i;
        }
    }
    unlink_camera_chain_record(lowest);
    return lowest;
}

/* 0x973a8, 188 bytes. Launch a record at the head of the chain. The four
 * arguments point to three dwords each. */
void launch_camera_chain_record(ef_addr32 position, ef_addr32 velocity, ef_addr32 angles,
                                ef_addr32 angle_rates)
{
    int16_t index = claim_camera_chain_record();
    ef_camera_chain_record *record = &g_camera_chain_records[index];

    record->next = g_camera_chain_head;
    g_camera_chain_head = index;
    record->moving = 1;
    record->frame = 0;
    record->depth = 0;
    record->vertical_rate = -0.01f;
    record->unit = g_watched_unit;
    store_triple_ea864(ef_guest_address(record->offset), 0, 0, 0);
    copy_vector3(ef_guest_address(record->position), position);
    copy_vector3(ef_guest_address(record->velocity), velocity);
    copy_vector3(ef_guest_address(&record->angle_a), angles);
    copy_vector3(ef_guest_address(record->angle_rates), angle_rates);
}

/* 0x97b60, 328 bytes. Eject from the watched aircraft: say so and launch
 * the seat along the aircraft's up axis, with part of its speed. */
void eject_watched_pilot(void)
{
    int16_t speech[2];
    int32_t matrix[9];
    int32_t position[3];
    int32_t velocity[3];
    int32_t up[3];
    int32_t angles[3];
    int32_t angle_rates[3];
    ef_addr32 matrix_address = ef_guest_address(matrix);
    ef_addr32 object = lookup_filtered_indexed_object(g_watched_unit);
    double lift;

    if (object == 0)
        return;
    speech[0] = 1;
    speech[1] = SPEECH_EJECT;
    queue_speech_samples(0, ef_guest_address(speech), prepare_block_81308());
    play_queued_speech_81448();

    store_triple_ea864(ef_guest_address(position), (uint32_t)EF_UNIT(object)->x, (uint32_t)EF_UNIT(object)->y,
                       (uint32_t)EF_UNIT(object)->z);
    set_identity_matrix(matrix_address);
    update_scene_angle_first(matrix_address, (uint16_t)-EF_S16(object + OBJECT_ANGLES + 2u));
    update_scene_angle_second(matrix_address, (uint16_t)-EF_S16(object + OBJECT_ANGLES));
    update_scene_angle_third(matrix_address, EF_U16(object + OBJECT_ANGLES + 4u));

    store_triple_ea864(ef_guest_address(up), 0, (uint32_t)SEAT_OFFSET, 0);
    transform_vector_by_matrix_ea9ec(ef_guest_address(up), matrix_address);
    /* 0 while the canopy points up, -1 upside down. */
    lift = (up[1] * 5.88235294117647e-05 + -1.0) * 0.5 + -0.001;
    store_triple_ea864(ef_guest_address(velocity), 0,
                       (uint32_t)(int32_t)truncate_9d72c(lift * 17000.0f),
                       (uint32_t)(int32_t)truncate_9d72c(EF_S32(object + OBJECT_SPEED) * 0.001));
    transform_vector_by_matrix_ea9ec(ef_guest_address(velocity), matrix_address);

    store_triple_ea864(ef_guest_address(angles),
                       (uint32_t)(int32_t)EF_S16(object + OBJECT_ANGLES),
                       (uint32_t)(int32_t)EF_S16(object + OBJECT_ANGLES + 2u),
                       (uint32_t)(int32_t)EF_S16(object + OBJECT_ANGLES + 4u));
    store_triple_ea864(ef_guest_address(angle_rates), 0, 0, 0);
    launch_camera_chain_record(ef_guest_address(position), ef_guest_address(velocity),
                               ef_guest_address(angles), ef_guest_address(angle_rates));
}
