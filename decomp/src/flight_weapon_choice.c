/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"

static uint8_t category_priority(uint8_t type)
{
    if (type == 6 || type == 7 || type == 8 || type == 14 || type == 28)
        return 1;
    if (type == 12 || type == 13) return 2;
    if (type == 9 || type == 15) return 3;
    return 0xff;
}

/* 0x2da54. Choose the weapon a flight attacks with: the best air-to-ground
 * store on its first unit that is not the player. */
void choose_attack_weapon(int16_t index)
{
    ef_flight_group *flight;
    int16_t object_index;
    ef_addr32 object;
    uint8_t selected_priority = 0xff;
    uint8_t selected_type = 0;
    uint16_t i;

    if (index == 0xff) return;
    flight = EF_FLIGHT_GROUP(index);
    {
        const uint8_t *p = (const uint8_t *)flight;
        uint16_t index_at_50 = (uint16_t)p[0x50] | ((uint16_t)p[0x51] << 8);
        uint16_t offset = (int32_t)index_at_50 ==
                          g_watched_unit ?
                          0x52 : 0x50;
        object_index = (int16_t)((uint16_t)p[offset] | ((uint16_t)p[offset + 1] << 8));
    }
    object = lookup_filtered_indexed_object(object_index);
    if (object == 0) return;

    {
        const uint8_t *bytes = (const uint8_t *)ef_guest_memory_ptr(object);
        for (i = 0; i < 20; ++i) {
            uint16_t offset = (uint16_t)(0x19b + i * 3);
            uint8_t type = bytes[offset];
            uint16_t present = (uint16_t)bytes[offset + 1] |
                               ((uint16_t)bytes[offset + 2] << 8);
            if (present != 0 &&
                (g_weapon_type_records[(int8_t)type].target_class == 2 || type == 1)) {
                uint8_t priority = category_priority(type);
                if (priority < selected_priority) {
                    selected_priority = priority;
                    selected_type = type;
                }
            }
        }
    }
    /* Reload the base after the lookup and scan; C original does so. */
    EF_FLIGHT_GROUP(index)->attack_weapon = selected_type;
}

/* 0x2dce0. Whether an active flight is less than 120 km from the player or a
 * network player. All players are checked, also after a match. */
uint8_t flight_near_any_player(int16_t index)
{
    uint8_t result;
    uint16_t i;
    if (index == 0xff) return 0;

    result = (uint8_t)(flight_near_player_x(index) != 0);
    if (g_network_game != 0) {
        for (i = 0; i < g_network_player_count; ++i) {
            if (flight_near_network_player_x(index, (uint8_t)i) != 0) result = 1;
        }
    }
    if (EF_FLIGHT_GROUP(index)->mode == EF_MODE_NONE) result = 0;
    return result;
}
