/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Placing the members of a group at its current waypoint. */

#include "ef_abi.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define GROUP_TABLE 0x0019bb58u
#define GROUP_STRIDE 0xcau
#define NO_GROUP 0xff
#define GROUP_PLACED 0x20u
#define GROUP_KIND 0x1au
#define GROUP_MEMBERS 0x50u /* 7 x int16 object ids, leader first */
#define GROUP_FORMATION 0x5eu
#define GROUP_SLOT_TABLE 0x5fu
#define GROUP_POSITION 0x61u /* x, y, z doubles */
#define GROUP_SPEED 0x79u
#define GROUP_HEADING 0x81u
#define GROUP_ROUTE 0x8au
#define GROUP_WAYPOINT 0x8eu
#define GROUP_BASE_HEIGHT 0x91u
#define GROUP_TOP_HEIGHT 0x99u
#define WAYPOINT_SIZE 25u
#define GROUP_MEMBER_COUNT 7
#define WAYPOINT_SCALE 0x0018260du
#define GROUND_CLEARANCE 0x00182615u
#define CLAMP_TO_GROUND 0x00125847u
#define NETWORK_GAME 0x00127da9u
#define OBJECT_ALTITUDE 0x177u

static ef_addr32 group_record(int16_t group)
{
    return EF_U32(GROUP_TABLE) + (int32_t)group * GROUP_STRIDE;
}

/* 0x0002e184, 783 bytes. Place the up to seven members of GROUP (0xff:
 * none): mark the group placed, point it at its current waypoint (except
 * for kinds 0, 3 and 10-12), keep it at least 500 below the ground when
 * byte 0x125847 is set, then create each member at the group position
 * (leader) or its formation offset (0x6e0b0). Kinds 7 and 10 use the
 * formation placer 0x7ee8, kinds 11 and 12 the slot placer 0x7e44; the
 * others go through 0x6d38c with the kind as mode (1 for kinds 8 and 17,
 * 15 for kind 14). Network games send the group state afterwards. */
void place_group_members_2e184(int16_t group)
{
    double waypoint[3];
    double position[3];
    double height_span;
    double ground;
    ef_addr32 record;
    ef_addr32 route;
    ef_addr32 object;
    int16_t slot;
    uint8_t kind;
    uint8_t mode;

    if ((int32_t)group == NO_GROUP)
        return;
    record = group_record(group);
    route = EF_U32(record + GROUP_ROUTE) + (uint32_t)EF_U8(record + GROUP_WAYPOINT) * WAYPOINT_SIZE;
    waypoint[0] = (double)EF_S32(route) * EF_F64(WAYPOINT_SCALE);
    waypoint[1] = (double)EF_S32(route + 4u) * EF_F64(WAYPOINT_SCALE);
    EF_U8(record + GROUP_PLACED) = 1u;
    kind = EF_U8(record + GROUP_KIND);
    ((uint32_t *)&waypoint[2])[0] = 0u;
    ((uint32_t *)&waypoint[2])[1] = 0u;
    height_span = EF_F64(record + GROUP_TOP_HEIGHT) - EF_F64(record + GROUP_BASE_HEIGHT);
    if (kind != 0u && kind != 3u && (kind < 10u || kind > 12u))
        EF_F64(group_record(group) + GROUP_HEADING) =
            atan2_b4620(waypoint[1] - EF_F64(group_record(group) + GROUP_POSITION + 8u),
                        waypoint[0] - EF_F64(group_record(group) + GROUP_POSITION));
    if (EF_U8(CLAMP_TO_GROUND) != 0u) {
        ground = lookup_scaled_cell_7b040(group_record(group) + GROUP_POSITION) +
                 EF_F64(GROUND_CLEARANCE);
        if (EF_F64(group_record(group) + GROUP_POSITION + 16u) > ground)
            EF_F64(group_record(group) + GROUP_POSITION + 16u) = ground;
    }
    for (slot = 0; slot < GROUP_MEMBER_COUNT; slot++) {
        record = group_record(group);
        if (slot == 0) {
            position[0] = EF_F64(record + GROUP_POSITION);
            position[1] = EF_F64(record + GROUP_POSITION + 8u);
            position[2] = EF_F64(record + GROUP_POSITION + 16u);
        } else {
            offset_in_unit_frame_6e0b0((ef_addr32)(uintptr_t)position,
                                       EF_S16(record + GROUP_MEMBERS + (uint32_t)slot * 2u),
                                       EF_S16(record + GROUP_MEMBERS),
                                       EF_U8(record + GROUP_FORMATION), (uint8_t)slot);
        }
        record = group_record(group);
        object = lookup_filtered_indexed_object(
            EF_S16(record + GROUP_MEMBERS + (uint32_t)slot * 2u));
        if (object == 0u)
            continue;
        kind = EF_U8(record + GROUP_KIND);
        switch (kind) {
        case 7:
        case 10:
            place_unit_in_formation_7ee8(EF_S16(record + GROUP_MEMBERS + (uint32_t)slot * 2u),
                                         EF_U8(record + GROUP_SLOT_TABLE));
            continue;
        case 11:
        case 12:
            place_unit_at_slot_7e44(EF_S16(record + GROUP_MEMBERS + (uint32_t)slot * 2u),
                                    EF_U8(record + GROUP_SLOT_TABLE));
            continue;
        case 8:
        case 17:
            mode = 1u;
            break;
        case 14:
            mode = 15u;
            break;
        default:
            mode = kind;
            break;
        }
        {
            double altitude = EF_F64(object + OBJECT_ALTITUDE) + height_span;

            record = group_record(group);
            guest_fn_6d38c_w((int32_t)EF_S16(record + GROUP_MEMBERS + (uint32_t)slot * 2u),
                             (ef_addr32)(uintptr_t)position,
                             EF_U32(record + GROUP_HEADING), EF_U32(record + GROUP_HEADING + 4u),
                             0u, 0u, 0u, 0u,
                             EF_U32(record + GROUP_SPEED), EF_U32(record + GROUP_SPEED + 4u),
                             ((uint32_t *)&altitude)[0], ((uint32_t *)&altitude)[1], mode);
        }
    }
    if (EF_U8(NETWORK_GAME) != 0u)
        send_unit_state_packet_54c10((uint32_t)(int32_t)group);
}
