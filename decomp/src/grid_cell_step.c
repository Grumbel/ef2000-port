/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/world_grid.h"

#define FLIGHT_NONE      0xff
#define CONNECTION_MODE_RECORDING 3u

/* 0x2e740, 461 bytes. Move a flight by RATE seconds. Near a player its units
 * are placed and simulated one by one, far away it moves as a whole.
 * IMMEDIATE always moves it as a whole. In a network game only the owner
 * moves a flight; a player who leads a flight that another machine runs asks
 * for it. */
void step_flight(int32_t flight_index, double rate, uint32_t immediate)
{
    int16_t index = (int16_t)flight_index;
    ef_flight_group *flight;
    ef_addr32 obj;

    if (g_frontend_connection_mode == CONNECTION_MODE_RECORDING)
        record_track_sample_2e494();
    if (index == FLIGHT_NONE)
        return;
    flight = EF_FLIGHT_GROUP(index);
    if (flight->count == 0u)
        flight->mode = EF_MODE_NONE;
    if (flight->mode == EF_MODE_NONE)
        return;
    g_flight_step_rate = rate;

    if ((uint8_t)immediate == 1u) {
        flight->active = 0u;
        move_flight_2ced4(index, rate);
        update_unit_2d488(index, rate);
        return;
    }

    if (g_network_game != 0u && flight->owner != g_local_player) {
        obj = lookup_filtered_indexed_object(
            flight->units[0]);
        if (obj != 0u && EF_U16(obj + 0x18u) == (uint16_t)g_local_player)
            send_flight_state_request(index);
        return;
    }

    if (index == g_active_group) {
        if (EF_FLIGHT_GROUP(g_active_group)->active == 0u)
            place_group_members_2e184(index);
        track_flight_2c778(index);
    } else if (flight->active == 1u) {
        if ((uint8_t)flight_far_from_players((uint32_t)(int32_t)index) != 0u)
            deactivate_flight(index);
        else
            track_flight_2c778(index);
    } else if (flight_near_any_player(index) != 0u) {
        place_group_members_2e184(index);
    } else {
        move_flight_2ced4(index, rate);
    }
    update_unit_2d488(index, rate);

    if (g_network_game == 0u || (uint8_t)immediate != 0u)
        return;
    flight = EF_FLIGHT_GROUP(index);
    if (flight->owner == g_local_player || flight->owner == FLIGHT_NONE)
        send_unit_state_packet_54c10(index);
}
