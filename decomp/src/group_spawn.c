/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Placing the members of a group at its current waypoint. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define NO_GROUP 0xff
#define WAYPOINT_SIZE 25u
#define GROUP_MEMBER_COUNT 7
#define WAYPOINT_SCALE 0x0018260du
#define GROUND_CLEARANCE 0x00182615u
#define OBJECT_ALTITUDE 0x177u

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
    ef_flight_group *record;
    ef_addr32 route;
    ef_addr32 object;
    int16_t slot;
    uint8_t kind;
    uint8_t mode;

    if ((int32_t)group == NO_GROUP)
        return;
    record = EF_FLIGHT_GROUP(group);
    route = record->waypoints + (uint32_t)record->waypoint * WAYPOINT_SIZE;
    waypoint[0] = (double)EF_S32(route) * EF_F64(WAYPOINT_SCALE);
    waypoint[1] = (double)EF_S32(route + 4u) * EF_F64(WAYPOINT_SCALE);
    record->active = 1u;
    kind = record->mode;
    ((uint32_t *)&waypoint[2])[0] = 0u;
    ((uint32_t *)&waypoint[2])[1] = 0u;
    height_span = record->fuel - record->last_fuel;
    if (kind != EF_MODE_NONE && kind != EF_MODE_INTERCEPT && (kind < EF_MODE_WAIT_FOR_RUNWAY || kind > EF_MODE_IN_HANGAR))
        EF_FLIGHT_GROUP(group)->heading =
            atan2_b4620(waypoint[1] - EF_FLIGHT_GROUP(group)->position[1],
                        waypoint[0] - EF_FLIGHT_GROUP(group)->position[0]);
    if (g_flight_world_active != 0u) {
        ground = lookup_scaled_cell_7b040(ef_guest_address(EF_FLIGHT_GROUP(group)->position)) +
                 EF_F64(GROUND_CLEARANCE);
        if (EF_FLIGHT_GROUP(group)->position[2] > ground)
            EF_FLIGHT_GROUP(group)->position[2] = ground;
    }
    for (slot = 0; slot < GROUP_MEMBER_COUNT; slot++) {
        record = EF_FLIGHT_GROUP(group);
        if (slot == 0) {
            position[0] = record->position[0];
            position[1] = record->position[1];
            position[2] = record->position[2];
        } else {
            offset_in_unit_frame_6e0b0(ef_guest_address(position),
                                       record->units[slot],
                                       record->units[0],
                                       record->formation, (uint8_t)slot);
        }
        record = EF_FLIGHT_GROUP(group);
        object = lookup_filtered_indexed_object(
            record->units[slot]);
        if (object == 0u)
            continue;
        kind = record->mode;
        switch (kind) {
        case EF_MODE_TAKE_OFF:
        case EF_MODE_WAIT_FOR_RUNWAY:
            place_unit_in_formation_7ee8(record->units[slot],
                                         record->base);
            continue;
        case EF_MODE_TAXI:
        case EF_MODE_IN_HANGAR:
            place_unit_at_slot_7e44(record->units[slot],
                                    record->base);
            continue;
        case EF_MODE_WAIT_TO_LAND:
        case EF_MODE_EVADE:
            mode = 1u;
            break;
        case EF_MODE_REFUEL:
            mode = 15u;
            break;
        default:
            mode = kind;
            break;
        }
        {
            double altitude = EF_F64(object + OBJECT_ALTITUDE) + height_span;

            record = EF_FLIGHT_GROUP(group);
            guest_fn_6d38c_w((int32_t)record->units[slot],
                             ef_guest_address(position),
                             EF_DOUBLE_WORDS(record->heading),
                             0u, 0u, 0u, 0u,
                             EF_DOUBLE_WORDS(record->speed),
                             ((uint32_t *)&altitude)[0], ((uint32_t *)&altitude)[1], mode);
        }
    }
    if (g_network_game != 0u)
        send_unit_state_packet_54c10((uint32_t)(int32_t)group);
}
