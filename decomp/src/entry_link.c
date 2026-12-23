/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* 0xbe320,210 bytes. EAX first-list pointer, EDX second-list pointer;
 * EAX/EDX scratch, five preserved registers, RET. Sole caller b15e4. */
void link_matching_entries_be320(ef_addr32 listp, ef_addr32 otherp)
{
    ef_addr32 node = EF_U32(listp);
    ef_addr32 other;
    ef_mission_flight *flight;
    uint32_t index;
    uint32_t kind;
    uint16_t value;

    while (node != 0u) {
        if (EF_MISSION(node)->kind == EF_MISSION_KIND_PLANE) {
            kind = EF_MISSION(node)->type;
            if (kind != EF_MISSION_AWACS_PATROL && kind != EF_MISSION_JSTARS_PATROL && kind != EF_MISSION_REFUELLER_PATROL) {
                other = EF_U32(otherp);
                while (other != 0u) {
                    if (EF_MOBILE(other)->kind == EF_MISSION_KIND_PLANE && EF_MOBILE(other)->assigned != 0u) {
                        index = 0u;
                        while ((int32_t)(int16_t)index < EF_MISSION(node)->flight_count) {
                            flight = EF_MISSION_FLIGHT(node, (int16_t)index);
                            kind = flight->role;
                            if (kind != 6u && kind != 8u && kind != 7u && kind != 9u
                                && EF_MOBILE(other)->missions[0] == EF_MISSION(node)->number
                                && (uint16_t)index == (uint16_t)EF_MOBILE(other)->flights[0]) {
                                value = (uint16_t)guest_fn_bb7c0(ef_guest_address(flight));
                                EF_MOBILE(other)->reserved_53 = 0u;
                                EF_MOBILE(other)->weapon_load = value;
                            }
                            index++;
                        }
                    }
                    other = EF_MOBILE(other)->next;
                }
            }
        }
        node = EF_MISSION(node)->next;
    }
}
