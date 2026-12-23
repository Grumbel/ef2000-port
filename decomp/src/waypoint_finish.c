/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define NO_FLIGHT 0xff

/* Kinds of waypoints, named for what a flight does there. */
enum {
    KIND_MOVE = 1, KIND_PATROL = 2, KIND_PATROL_LOOP = 3, KIND_INGRESS = 4, KIND_TARGET = 5,
    KIND_HOLD = 6, KIND_ASSIGN = 7
};

static const ef_waypoint *current_waypoint(int16_t index)
{
    const ef_flight_group *flight = EF_FLIGHT_GROUP(index);
    return ef_guest_memory_ptr(flight->waypoints + (uint32_t)flight->waypoint * (uint32_t)sizeof(ef_waypoint));
}

/* Flights in these states do not start to hold. */
static int state_is_busy(uint8_t state)
{
    return state == 8 || state == 9 || state == 11 || state == 2 || state == 3 || state == 4 || state == 12;
}

/* 0x857bc, 615 bytes. A flight has reached its waypoint: do what the kind
 * asks for and go on to the next one (0x8516c). A flight the player leads
 * only goes on, except at the first three kinds here.
 * - ingress and target points change the flight's state;
 * - at the end of a patrol loop the flight goes back over the patrol points
 *   until the waypoint's time has come;
 * - at a patrol point it goes on while it has weapons and fuel, else it tries
 *   0x2b508 when out of fuel, else it heads for its last waypoint;
 * - at a hold point an idle flight without a partner takes state 8 and stays. */
void finish_waypoint_857bc(int16_t index)
{
    ef_flight_group *flight = EF_FLIGHT_GROUP(index);
    const ef_waypoint *waypoint;

    /* The original converts the position and drops the results. */
    (void)double_to_scaled_b4250(flight->position[0]);
    (void)double_to_scaled_b4250(flight->position[1]);
    waypoint = current_waypoint(index);
    switch (waypoint->kind) {
    case KIND_INGRESS:
        set_grid_link_state((int16_t)index, EF_MODE_STRIKE);
        advance_waypoint_8516c(index);
        return;
    case KIND_TARGET:
        set_record_state_2b0b4((uint32_t)(int32_t)index, 1);
        advance_waypoint_8516c(index);
        return;
    case KIND_PATROL_LOOP:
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
    case KIND_MOVE:
        if (flight->formation != 1)
            set_unit_mode_488f8(index, 1);
        break;
    case KIND_PATROL:
        if ((uint8_t)owner_has_weight_8557c((uint32_t)(int32_t)index) == 0) { /* AL result */
            go_to_last_waypoint(index);
        } else if (row_within_reach_85420(index)) {
            EF_FLIGHT_GROUP(index)->keep_schedule = 0;
            advance_waypoint_8516c(index);
            guest_fn_2b95c_x(index);
        } else if (!try_assign_2b508(index)) {
            go_to_last_waypoint(index);
        }
        return;
    case KIND_HOLD:
        if (!state_is_busy(flight->mode) && flight->intercept_target == NO_FLIGHT)
            set_record_state_2b0b4((uint32_t)(int32_t)index, 8);
        return;
    case KIND_ASSIGN:
        try_assign_2b508(index);
        break;
    }
    advance_waypoint_8516c(index);
}
