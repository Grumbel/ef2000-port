/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_structs/campaign_nodes.h"

/* 0xb2d8c, 155 bytes. EAX record, EDX output; six other registers
 * preserved, plain RET. Sole caller b2f28 advances nine-byte records. */
void print_point_b2d8c(ef_addr32 rec, uint32_t out)
{
    const ef_campaign_slot *slot = ef_guest_memory_ptr(rec);
    int32_t flight;
    int32_t mission_number;
    ef_addr32 action;
    ef_addr32 mission;
    uint32_t a, b, c;

    if (slot->action == EF_ACTION_NONE) {
        flight = slot->flight;
        mission_number = slot->mission;
        action = EF_U32(0x00132c2cu + (uint32_t)slot->action * 4u);
        c = slot->minute;
        b = slot->hour;
        a = slot->day;
        print_to_handle_b1bb0(out, 0x0018e3e8u, a, b, c, action, mission_number, flight);
    } else {
        flight = slot->flight;
        mission_number = slot->mission;
        mission = EF_U32(0x00132e6cu + (uint32_t)slot->mission_type * 4u);
        action = EF_U32(0x00132c2cu + (uint32_t)slot->action * 4u);
        c = slot->minute;
        b = slot->hour;
        a = slot->day;
        print_to_handle_b1bb0(out, 0x0018e418u, a, b, c, action, mission, mission_number, flight);
    }
}
