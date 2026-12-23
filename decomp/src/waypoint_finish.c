/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define NO_FLIGHT 0xff

static const ef_waypoint *current_waypoint(int16_t index)
{
    const ef_flight_group *flight = EF_FLIGHT_GROUP(index);
    return EF_CURRENT_WAYPOINT(flight);
}

/* Flights in these states do not start to wait for landing. */
static int state_is_busy(uint8_t state)
{
    return state == EF_MODE_WAIT_TO_LAND || state == EF_MODE_LAND || state == EF_MODE_TAXI ||
        state == EF_MODE_DOGFIGHT || state == EF_MODE_INTERCEPT || state == EF_MODE_SEARCH ||
        state == EF_MODE_IN_HANGAR;
}

/* 0x857bc, 615 bytes. A flight has reached its waypoint: do what the kind
 * asks for and go on to the next one (0x8516c). A flight the player leads
 * only goes on, except at the first three kinds here.
 * - ingress and target points change the flight's state;
 * - at the end of a patrol loop the flight goes back over the patrol points
 *   until the waypoint's time has come;
 * - at a patrol point it goes on while it has weapons and fuel, else it goes
 *   to a tanker when low on fuel, else to its last waypoint;
 * - at a landing point an idle flight that intercepts nobody waits to land;
 * - at a refuelling point it goes to a tanker. */
void finish_waypoint_857bc(int16_t index)
{
    ef_flight_group *flight = EF_FLIGHT_GROUP(index);
    const ef_waypoint *waypoint;

    /* The original converts the position and drops the results. */
    (void)double_to_scaled_b4250(flight->position[0]);
    (void)double_to_scaled_b4250(flight->position[1]);
    waypoint = current_waypoint(index);
    switch (waypoint->kind) {
    case EF_WAYPOINT_INGRESS:
        order_flight_mode((int16_t)index, EF_MODE_STRIKE);
        advance_waypoint_8516c(index);
        return;
    case EF_WAYPOINT_TARGET:
        set_flight_mode((uint32_t)(int32_t)index, 1);
        advance_waypoint_8516c(index);
        return;
    case EF_WAYPOINT_PATROL_LOOP:
        if (waypoint_has_time(ef_guest_address(waypoint->time)) && waypoint_time_reached(index)) {
            EF_FLIGHT_GROUP(index)->keep_schedule = 0;
            advance_waypoint_8516c(index);
        } else {
            back_to_patrol_start_85380((uint32_t)(int32_t)index);
        }
        return;
    }

    if (index == g_active_group) {
        flight = EF_FLIGHT_GROUP(g_active_group);
        if (EF_FLIGHT_MEMBER_IS(flight, 0, g_watched_unit) && flight->active == 1) {
            advance_waypoint_8516c(g_active_group);
            return;
        }
    }

    flight = EF_FLIGHT_GROUP(index);
    switch (current_waypoint(index)->kind) {
    case EF_WAYPOINT_MOVE:
        if (flight->formation != 1)
            set_flight_formation(index, 1);
        break;
    case EF_WAYPOINT_PATROL:
        if ((uint8_t)owner_has_weight_8557c((uint32_t)(int32_t)index) == 0) { /* AL result */
            go_to_last_waypoint(index);
        } else if (flight_can_reach_base(index)) {
            EF_FLIGHT_GROUP(index)->keep_schedule = 0;
            advance_waypoint_8516c(index);
            guest_fn_2b95c_x(index);
        } else if (!send_flight_to_tanker(index)) {
            go_to_last_waypoint(index);
        }
        return;
    case EF_WAYPOINT_LAND:
        if (!state_is_busy(flight->mode) && flight->intercept_target == NO_FLIGHT)
            set_flight_mode((uint32_t)(int32_t)index, EF_MODE_WAIT_TO_LAND);
        return;
    case EF_WAYPOINT_REFUEL:
        send_flight_to_tanker(index);
        break;
    }
    advance_waypoint_8516c(index);
}
