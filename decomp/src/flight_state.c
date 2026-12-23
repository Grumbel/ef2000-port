/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"

/* 0x2b884. Whether unit INDEX is the first of its flight. A negative index
 * never matches. */
uint8_t unit_leads_flight(int16_t index)
{
    ef_addr32 addr = lookup_filtered_indexed_object(index);
    if (addr != 0) {
        const uint8_t *object = (const uint8_t *)ef_guest_memory_ptr(addr);
        int32_t flight_index = (int16_t)((uint16_t)object[0x28] |
                                       ((uint16_t)object[0x29] << 8));
        ef_flight_group *flight = EF_FLIGHT_GROUP((int16_t)flight_index);
        if (EF_FLIGHT_MEMBER_IS(flight, 0, index)) {
            return 1;
        }
    }
    return 0;
}

/* 0x2b910. Set how far the departure of a flight is (0 taxiing, 1 taking
 * off, 2 away) and announce it with event 0x58 + VALUE from its leader. */
void set_flight_departure(int16_t index, uint8_t value)
{
    ef_flight_group *flight = EF_FLIGHT_GROUP(index);
    int16_t leader = flight->units[0];
    dispatch_indexed_object_event(leader, (int16_t)(0x58 + value),
                                  0, 0, 0);
    flight = EF_FLIGHT_GROUP(index); /* original reloads the base after dispatch */
    flight->departure = value;
}

/* 0x2b95c. Switch the radar of a flight on, if its aircraft have one and it
 * is off, and announce it with event 7. The leader is read again after each
 * call, as in the original. */
void switch_on_flight_radar(int16_t index)
{
    ef_flight_group *flight = EF_FLIGHT_GROUP(index);
    if (flight->radar_on == 0 &&
        g_object_type_flags[(uint32_t)flight->aircraft * 0xe5] != 0) {
        int16_t leader = flight->units[0];
        switch_on_unit_radar(leader);
        /* The original rereads the index from the (possibly changed) flight
         * after the state call, before dispatching the event. */
        leader = EF_FLIGHT_GROUP(index)->units[0];
        dispatch_indexed_object_event(leader, 7, 0, 0, 0);
        EF_FLIGHT_GROUP(index)->radar_on = 1;
    }
}

/* 0x2ba14. Switch the jammers of a flight on, if it has any and they are
 * off, and announce it with event 8. The leader is read again after each
 * call, as in the original. */
void switch_on_flight_ecm(int16_t index)
{
    ef_flight_group *flight = EF_FLIGHT_GROUP(index);
    if (flight->ecm_power != 0 && flight->ecm_on == 0) {
        int16_t leader = flight->units[0];
        switch_on_unit_ecm(leader);
        leader = EF_FLIGHT_GROUP(index)->units[0];
        dispatch_indexed_object_event(leader, 8, 0, 0, 0);
        EF_FLIGHT_GROUP(index)->ecm_on = 1;
    }
}
