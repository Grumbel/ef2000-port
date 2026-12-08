/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Flight route node lists built from a group's waypoint segments. */

#include "ef_abi.h"
#include "ef_mem.h"

#define WAYPOINT_SIZE 17u
#define SEGMENT_SIZE 6u
#define FLIGHT_SIZE 0x7cu
#define ROUTE_SLOT_SIZE 0xcau
#define ERROR_HOOK 0x00132a74u
#define NO_WAYPOINTS_TEXT 0x00184968u
#define MAP_SCALE 0x00184990u
#define GROUP_ROUTE_TABLE 0x001fcb40u
#define ROUTE_SLOTS 0x0019bb58u

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

typedef void (EF_CDECL *RouteError)(uint32_t format, ...);

/* Map coordinates are stored with a 7500-unit bias away from zero and
 * three times the node resolution. */
static int32_t unbias_coordinate(int32_t value)
{
    if (value != 0) {
        if (value < 0)
            value = (value - 7500) / 3;
        if (value > 0)
            value = (value + 7500) / 3;
    }
    return value;
}

/* 0x0004ae5c, 625 bytes. Build the route of flight INDEX of GROUP. Every
 * waypoint segment of the flight, last first, becomes a 16-byte record
 * (0x82024) heading a list of 17-byte nodes (0x82000) made from its
 * waypoints, again last first. A record holds the heading from the
 * previous node to the next one, taken only when that node's kind is 0 or
 * 1. The finished list goes into a 12-byte head (0x8204c) stored in the
 * group's route slot, together with the distance of the final node from
 * the origin. A flight without waypoints reports an error; the distance
 * is then left unset (ORIGINAL BUG: uninitialized stack). */
void build_flight_route_4ae5c(ef_addr32 group, uint32_t unused, uint8_t index)
{
    ef_addr32 route;
    ef_addr32 node = 0u;
    ef_addr32 list = 0u;
    ef_addr32 head;
    double heading = 0.0;
    double distance;
    int32_t segment;
    int16_t group_id;
    int16_t slot;

    (void)unused;
    route = EF_U32(EF_U32(group + 0x13u) + (uint32_t)index * FLIGHT_SIZE + 0x74u);
    for (segment = EF_S16(route + 1u) - 1; segment >= 0; segment--) {
        ef_addr32 waypoints = EF_U32(route + 3u) + (uint32_t)segment * SEGMENT_SIZE;
        int32_t point;

        node = 0u;
        for (point = EF_S16(waypoints) - 1; point >= 0; point--) {
            ef_addr32 waypoint = EF_U32(waypoints + 2u) + (uint32_t)point * WAYPOINT_SIZE;
            int32_t x = unbias_coordinate(EF_S32(waypoint + 4u));
            int32_t y = unbias_coordinate(EF_S32(waypoint));
            int32_t altitude = -(int32_t)EF_S16(waypoint + 8u) / 8;
            uint8_t kind = EF_U8(waypoint + 0x10u);

            if (node != 0u && (EF_U8(node + 0xcu) == 0u || EF_U8(node + 0xcu) == 1u))
                heading = atan2_b4620((double)(EF_S32(node + 4u) - y),
                                      (double)(EF_S32(node) - x));
            node = make_record_17_82000(node, (uint32_t)x, (uint32_t)y,
                                        (uint32_t)altitude, kind);
        }
        list = make_record_16_82024(list, node, (uint32_t)(segment - 1), 0u,
                                    ((uint32_t *)&heading)[0], ((uint32_t *)&heading)[1]);
        EF_U32(list + 8u) = ((uint32_t *)&heading)[0];
        EF_U32(list + 0xcu) = ((uint32_t *)&heading)[1];
    }
    group_id = EF_S16(group + 0x10u);
    if (node != 0u) {
        double first = square_double_b3fd0((double)EF_S32(node) * EF_F64(MAP_SCALE));
        distance = guest_fn_a4470(square_double_b3fd0((double)EF_S32(node + 4u) *
                                                      EF_F64(MAP_SCALE)) + first);
    } else {
        ((RouteError)(uintptr_t)EF_U32(ERROR_HOOK))(NO_WAYPOINTS_TEXT, (int32_t)group_id,
                                                   (uint32_t)index);
    }
    slot = EF_S16(EF_U32(GROUP_ROUTE_TABLE) + (int32_t)group_id * 17 + (uint32_t)index * 2u + 1u);
    head = make_node_8204c(list);
    EF_U32(EF_U32(ROUTE_SLOTS) + (int32_t)slot * (int32_t)ROUTE_SLOT_SIZE + 0xbdu) = head;
    EF_U32(head + 4u) = ((uint32_t *)&distance)[0];
    EF_U32(head + 8u) = ((uint32_t *)&distance)[1];
}
