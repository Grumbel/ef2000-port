/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <string.h>

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_structs/campaign_nodes.h"

/* 0xb2e98,176 bytes. EAX record, EDX output; EAX/EDX scratch,
 * five other registers preserved, RET. Sole caller b2e55. */
void print_object_b2e98(ef_addr32 rec, uint32_t out)
{
    uint32_t flag = EF_BASE(rec)->reserved_2f;
    uint32_t weight[2];
    int32_t second = EF_BASE(rec)->supply;
    int32_t first = EF_BASE(rec)->number;
    uint32_t type = EF_BASE(rec)->type;
    ef_addr32 name = EF_BASE(rec)->name;
    ef_addr32 type_name = EF_U32(0x00132fb4u + type * 4u);
    ef_addr32 category = EF_U32(0x00132f5cu + (uint32_t)EF_BASE(rec)->side * 4u);
    uint32_t index = 0u;
    int32_t active;

    memcpy(weight, &EF_BASE(rec)->weight, sizeof weight);

    /* Two raw dwords occupy the original double's cdecl argument slot. */
    print_to_handle_b1bb0(out, 0x0018e454u, category, type_name, name,
        first, second, weight[0], weight[1], flag);
    print_coordinate_record_b2a2c(ef_guest_address(&EF_BASE(rec)->position), out);
    active = (int16_t)count_active_entries(rec);
    print_to_handle_b1bb0(out, 0x0018e478u, active);
    if (EF_BASE(rec)->slot_count > 0) {
        do {
            const ef_campaign_slot *slot = EF_BASE_SLOT(rec, (int16_t)index);
            if (slot->action != EF_ACTION_NONE)
                print_point_b2d8c(ef_guest_address(slot), out);
            index++;
        } while ((int16_t)index < EF_BASE(rec)->slot_count);
    }
    print_to_handle_b1bb0(out, 0x0018e488u);
}
