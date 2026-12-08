/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Aircraft type assignment for a mission request's flights. */

#include "ef_abi.h"
#include "ef_mem.h"

#define SQUADRON_ACTIVE 0x32u
#define SQUADRON_STOCK 0x33u
#define SQUADRON_USED 0x37u
#define SQUADRON_KEY 0x09u
#define REQUEST_FLIGHTS 0x04u
#define REQUEST_TABLE 0x05u
#define FLIGHT_SIZE 10u
#define FLIGHT_AIRCRAFT 0x03u
#define FLIGHT_CHOICES 0x04u
#define FLIGHT_TYPE 0x08u
#define TYPE_CHOICES 4
#define NO_TYPE 0x11u
#define TYPES_ALLOC_TEXT 0x001932f4u
#define COUNTS_ALLOC_TEXT 0x00193314u

/* 0x000f8624, 633 bytes. Give every used flight (nonzero first word) of
 * REQUEST the first of its up to four preferred aircraft types (0x11 ends
 * the list) of which SQUADRON still has enough aircraft, and reserve them
 * in the squadron's used counts. If a flight cannot be served, release the
 * reservations made so far and return 0. Otherwise claim LIST nodes for
 * each used flight in order (0xf8c98) and return 1. An inactive squadron
 * returns 0 at once. */
uint32_t assign_flight_types_f8624(ef_addr32 squadron, ef_addr32 request, ef_addr32 list,
                                   int16_t owner)
{
    ef_addr32 types;
    ef_addr32 counts;
    int16_t flight;
    int16_t claimed;

    if (EF_U8(squadron + SQUADRON_ACTIVE) == 0u)
        return 0u;
    types = guest_fn_cc6c0_x(EF_U8(request + REQUEST_FLIGHTS), TYPES_ALLOC_TEXT);
    counts = guest_fn_cc6c0_x(EF_U8(request + REQUEST_FLIGHTS), COUNTS_ALLOC_TEXT);
    fill_bytes_b3fb0(types, 0u, EF_U8(request + REQUEST_FLIGHTS));
    fill_bytes_b3fb0(counts, 0u, EF_U8(request + REQUEST_FLIGHTS));
    for (flight = 0; flight < (int16_t)EF_U8(request + REQUEST_FLIGHTS); flight++) {
        ef_addr32 entry = EF_U32(request + REQUEST_TABLE) + (int32_t)flight * FLIGHT_SIZE;
        uint16_t searching;
        int16_t choice;

        if (EF_S16(entry) == 0)
            continue;
        searching = 1;
        for (choice = 0; choice < TYPE_CHOICES && searching != 0; choice++) {
            uint8_t type;

            entry = EF_U32(request + REQUEST_TABLE) + (int32_t)flight * FLIGHT_SIZE;
            type = EF_U8(EF_U32(entry + FLIGHT_CHOICES) + choice);
            if (type == NO_TYPE)
                break;
            if ((int32_t)EF_U8(EF_U32(squadron + SQUADRON_STOCK) + type) -
                (int32_t)EF_U8(EF_U32(squadron + SQUADRON_USED) + type) >=
                (int32_t)EF_U8(entry + FLIGHT_AIRCRAFT)) {
                EF_U8(entry + FLIGHT_TYPE) = type;
                EF_U8(types + flight) = type;
                EF_U8(counts + flight) = EF_U8(entry + FLIGHT_AIRCRAFT);
                EF_U8(EF_U32(squadron + SQUADRON_USED) + type) += EF_U8(entry + FLIGHT_AIRCRAFT);
                searching = 0;
            }
        }
        if (searching != 0) {
            int16_t undo;

            for (undo = 0; undo < flight; undo++) {
                if (EF_S16(EF_U32(request + REQUEST_TABLE) + (int32_t)undo * FLIGHT_SIZE) != 0)
                    EF_U8(EF_U32(squadron + SQUADRON_USED) + EF_U8(types + undo)) -=
                        EF_U8(counts + undo);
            }
            if (types != 0u)
                guest_fn_cc768(types);
            if (counts != 0u)
                guest_fn_cc768(counts);
            return 0u;
        }
    }
    claimed = 0;
    for (flight = 0; flight < (int16_t)EF_U8(request + REQUEST_FLIGHTS); flight++) {
        ef_addr32 entry = EF_U32(request + REQUEST_TABLE) + (int32_t)flight * FLIGHT_SIZE;

        if (EF_S16(entry) != 0) {
            claim_list_nodes_f8c98((uint32_t)(int32_t)EF_S16(squadron + SQUADRON_KEY),
                                   (uint32_t)(int32_t)owner, (uint32_t)(int32_t)claimed,
                                   entry, list);
            claimed++;
        }
    }
    if (types != 0u)
        guest_fn_cc768(types);
    if (counts != 0u)
        guest_fn_cc768(counts);
    return 1u;
}
