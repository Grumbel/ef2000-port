/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Fill a flight record's route points from an outbound path, an end point
 * and a return path. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Path: int16 point count, then a pointer to 25-byte points. */
#define PATH_COUNT         0x00u
#define PATH_POINTS        0x02u

#define PATH_POINT(path, index) \
    ((const ef_mission_waypoint *)ef_guest_memory_ptr(EF_U32((path) + PATH_POINTS)) + (index))

static ef_mission_waypoint *point_at(ef_addr32 flight, int32_t index)
{
    return EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT_AT(flight), index);
}

/* Copy one 25-byte point the way the original's rep movsd/movsb does. */
static void copy_point(ef_mission_waypoint *to, const ef_mission_waypoint *from)
{
    *to = *from;
}

/* Copy the points of PATH in reverse order to the points from FIRST on,
 * until index LIMIT + count; each gets no action and HEIGHT. */
static void copy_reversed(ef_addr32 flight, ef_addr32 path, int16_t first, int32_t limit, int16_t height)
{
    int16_t j = first;
    int16_t m = (int16_t)(EF_U16(path + PATH_COUNT) - 1u);

    while ((int32_t)j < limit + (int32_t)(int16_t)EF_U16(path + PATH_COUNT)) {
        ef_mission_waypoint *point = point_at(flight, j);

        copy_point(point, PATH_POINT(path, (int32_t)m));
        point->action = EF_ACTION_NONE;
        point->height = height;
        m--;
        j++;
    }
}

/* 0xb8cf8, 1057 bytes. The route starts at point 1, or at point 2 when
 * SKIP_FIRST is set for a flight kind other than 9 and RETURN_DIRECT is
 * not 1 (kind 3 always uses SKIP_FIRST). The points of OUTBOUND follow
 * at HEIGHT; for kinds 2 and 10 the last one, the ingress, is at height 5.
 * The next point is the end point (X, Y), whose form depends on the kind:
 * kinds 2/10 take OFFSET_X/OFFSET_Y and strike there, kind 12 lands, kind 3
 * is at height 250, kind 9 (or RETURN_DIRECT 1) a pair of unload points, kind 11 the end
 * point itself and other kinds Y - 2. Unless the kind is 12, the points of
 * RETURN_PATH follow in reverse; they start one point later after a pair
 * and are also read when RETURN_PATH is null. */
void build_route_points_b8cf8(ef_addr32 flight, ef_addr32 outbound, ef_addr32 return_path, uint32_t x,
                              uint32_t y, uint16_t offset_x, uint16_t offset_y, uint8_t skip_first,
                              uint8_t return_direct, int16_t height)
{
    uint32_t kind = EF_MISSION_FLIGHT_AT(flight)->role;
    int16_t start, i;
    ef_mission_waypoint *point;

    if (kind != 3u && (kind == 9u || return_direct == 1u))
        start = 1;
    else
        start = (int16_t)((skip_first != 0u) + 1);

    for (i = start; (int32_t)i < (int32_t)start + (int32_t)(int16_t)EF_U16(outbound + PATH_COUNT); i++) {
        point = point_at(flight, i);
        copy_point(point, PATH_POINT(outbound, ((int32_t)i - (int32_t)start)));
        point->action = EF_ACTION_NONE;
        point->height = height;
        if (return_direct == 1u)
            continue;
        if ((int32_t)i == (int32_t)(int16_t)EF_U16(outbound + PATH_COUNT) + (int32_t)start - 1 &&
            (EF_MISSION_FLIGHT_AT(flight)->role == 2u || EF_MISSION_FLIGHT_AT(flight)->role == 10u)) {
            point->height = 5;
            point->action = EF_ACTION_INGRESS;
        } else {
            point->height = height;
            point->action = EF_ACTION_NONE;
        }
    }

    kind = EF_MISSION_FLIGHT_AT(flight)->role;
    point = point_at(flight, i);
    if (kind == 2u || kind == 10u) {
        point->x = x;
        point->y = y;
        point->offset_x = offset_x;
        point->offset_y = offset_y;
        point->action = EF_ACTION_STRIKE_TARGET;
    } else if (kind == 12u) {
        point->x = x;
        point->y = y;
        point->offset_x = 0;
        point->offset_y = 0;
        point->action = EF_ACTION_LANDING;
        point->height = 0;
    } else if (kind == 3u) {
        point->x = x;
        point->y = y;
        point->offset_x = 0;
        point->offset_y = 0;
        point->action = EF_ACTION_NONE;
        point->height = 250;
    } else if (kind == 9u || return_direct == 1u) {
        point->x = x;
        point->y = y;
        point->offset_x = 0;
        point->offset_y = 0;
        point->action = EF_ACTION_UNLOAD;
        point->height = height;
        point = point_at(flight, (int32_t)i + 1);
        point->x = x;
        point->y = y;
        point->offset_x = 0;
        point->offset_y = 0;
        point->action = EF_ACTION_UNLOAD;
        point->height = height;
    } else {
        point->x = x;
        point->y = kind == 11u ? y : y - 2u;
        point->offset_x = 0;
        point->offset_y = 0;
        point->action = EF_ACTION_NONE;
        point->height = height;
    }

    if (return_path != 0u && EF_MISSION_FLIGHT_AT(flight)->role != 9u && return_direct != 1u) {
        if (EF_MISSION_FLIGHT_AT(flight)->role == 12u)
            return;
        copy_reversed(flight, return_path, (int16_t)(i + 1), (int32_t)i + 1, height);
    } else {
        copy_reversed(flight, return_path, (int16_t)(i + 2), (int32_t)i + 2, height);
    }
}
