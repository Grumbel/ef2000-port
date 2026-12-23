/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xfba6c, 105 bytes. EAX/EDX match values, EBX list-head address;
 * EAX count, EBX/EDX scratch. ECX/ESI/EDI/EBP preserved, plain RET.
 * Callers bfcb6 and fba63 consume the low AX result. */
uint32_t count_matching_entries_fba6c(uint32_t a, uint32_t b, ef_addr32 listp)
{
    ef_addr32 node;
    const ef_mission_flight *flight;
    uint32_t total = 0;
    uint16_t index;

    node = EF_U32(listp);
    while (node != 0u) {
        index = 0;
        while ((int16_t)index < EF_MISSION(node)->flight_count) {
            flight = EF_MISSION_FLIGHT(node, (int16_t)index);
            if (flight->start.x == a && flight->start.y == b
                && EF_MISSION(node)->kind == EF_MISSION_KIND_GROUND) {
                if ((uint16_t)is_kind_bcbc0(flight->type) != 0u)
                    total++;
            }
            index++;
        }
        node = EF_MISSION(node)->next;
    }
    return total;
}
