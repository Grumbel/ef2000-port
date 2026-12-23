/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"

#include <math.h>

/* 0x2bbd0. Another flight of the mission group whose mission is strike, or
 * 0xff. */
int16_t find_strike_flight(int16_t index)
{
    const ef_flight_group *flight = EF_FLIGHT_GROUP(index);
    const ef_mission_group *groups =
        (const ef_mission_group *)ef_guest_memory_ptr(g_mission_groups);
    int16_t group = flight->mission_group;
    uint16_t member;
    for (member = 0; member < 8; ++member) {
        int16_t other = groups[group].flights[member];
        if (other != 0xff && other != index && EF_FLIGHT_GROUP(other)->mission == EF_FLIGHT_MISSION_STRIKE) {
            return other;
        }
    }
    return 0xff;
}

/* 0x2bb3c. Flat distance between two flights in metres. The original calls
 * 0xb415c, which gives 0 for a sum that is not positive but takes the root
 * of a NaN. */
double distance_between_flights(int16_t first, int16_t second)
{
    const ef_flight_group *a = EF_FLIGHT_GROUP(first);
    const ef_flight_group *b = EF_FLIGHT_GROUP(second);
    double dx = (double)((long double)a->position[0] - (long double)b->position[0]);
    double dy = (double)((long double)a->position[1] - (long double)b->position[1]);
    long double sum = (long double)dx * dx + (long double)dy * dy;
    /* 0xb415c uses x87 FCOMP/JAE: an unordered (NaN) comparison takes
     * the sqrt path, not the nonpositive-result path. */
    return 0.0L >= sum ? 0.0 : sqrt((double)sum);
}

/* 0x2bc3c. Distance from a flight to the strike flight of its mission group,
 * when that is the player's group and the strike flight is active; else 0. */
double distance_to_strike_flight(int16_t index)
{
    if (g_active_group != 0xff) {
        const ef_flight_group *player = EF_FLIGHT_GROUP(g_active_group);
        const ef_flight_group *flight = EF_FLIGHT_GROUP(index);
        if (player->mission_group == flight->mission_group) {
            int16_t strike = find_strike_flight(index);
            if (strike != 0xff && EF_FLIGHT_GROUP(strike)->mode != EF_MODE_NONE) {
                return distance_between_flights(strike, index);
            }
        }
    }
    return 0.0;
}

/* 0x2c0ec. Whether a unit of the flight has a target of another side. */
uint8_t flight_targets_enemy(int16_t index)
{
    uint16_t slot;
    for (slot = 0; slot < 7; ++slot) {
        ef_addr32 object = lookup_filtered_indexed_object(EF_FLIGHT_GROUP(index)->units[slot]);
        if (object != 0) {
            const uint8_t *obj = (const uint8_t *)ef_guest_memory_ptr(object);
            int16_t target_unit = (int16_t)((uint16_t)obj[0x146] |
                                                 ((uint16_t)obj[0x147] << 8));
            ef_addr32 target = lookup_filtered_indexed_object(target_unit);
            if (target != 0) {
                const uint8_t *other = (const uint8_t *)ef_guest_memory_ptr(target);
                int16_t own_flight = (int16_t)((uint16_t)obj[0x28] |
                                               ((uint16_t)obj[0x29] << 8));
                int16_t target_flight = (int16_t)((uint16_t)other[0x28] |
                                                ((uint16_t)other[0x29] << 8));
                if ((uint16_t)EF_FLIGHT_GROUP(own_flight)->side !=
                    (uint16_t)EF_FLIGHT_GROUP(target_flight)->side) {
                    return 1;
                }
            }
        }
    }
    return 0;
}
