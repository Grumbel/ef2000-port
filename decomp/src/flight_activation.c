/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"

/* 0x2b558. Let flight INDEX intercept flight TARGET. The target learns its
 * interceptor, in a network game only on the machine that runs it. */
void intercept_flight(int16_t index, int16_t target)
{
    ef_flight_group *flight = EF_FLIGHT_GROUP(index);
    flight->intercept_kind = EF_TARGET_FLIGHT;
    flight->intercept_target = target;

    if (g_network_game == 0 ||
        EF_FLIGHT_GROUP(target)->owner == g_local_player) {
        EF_FLIGHT_GROUP(target)->intercepted_by = index;
    }

    order_flight_mode(index, EF_MODE_INTERCEPT);
    copy_intercepted_flight_position(index);
}

/* 0x2e030. Stop simulating the units of a flight one by one; from now on it
 * moves as a whole. Its fuel is worked out and remembered, and sent in a
 * network game. */
void deactivate_flight(int16_t index)
{
    if (index != 0xff) {
        ef_flight_group *flight = EF_FLIGHT_GROUP(index);
        flight->active = 0;
        update_flight_fuel_x(index);
        flight = EF_FLIGHT_GROUP(index);
        flight->last_fuel = flight->fuel;
        if (g_network_game != 0) {
            send_flight_state_x(index);
        }
    }
}
