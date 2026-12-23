/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"

static ef_ground_site *ground_site(int16_t index)
{
    return (ef_ground_site *)((uint8_t *)ef_guest_memory_ptr(g_ground_sites)
                               + (int32_t)index * 0x45);
}

/* 0x2afcc. Before flight INDEX changes to NEXT_MODE: a flight that stops
 * intercepting another one lets go of it. A close support flight that leaves
 * its attack forgets the target, unless it is the player's flight. No target
 * is 0xff, not -1. */
void end_intercept_on_mode_change(int16_t index, uint8_t next_mode)
{
    ef_flight_group *flight = EF_FLIGHT_GROUP(index);
    if (flight->mode == EF_MODE_INTERCEPT) {
        if (flight->intercept_kind == EF_TARGET_FLIGHT) {
            int16_t target = flight->intercept_target;
            if (target != 0xff) {
                ef_flight_group *other = EF_FLIGHT_GROUP(target);
                if (other->intercepted_by == index && next_mode != 3) {
                    other->intercepted_by = 0xff;
                    flight->intercept_target = 0xff;
                    flight->intercept_kind = EF_TARGET_NONE;
                }
            }
        }
    } else if (flight->mode == EF_MODE_ATTACK_SITE) {
        if ((flight->mission == EF_FLIGHT_MISSION_CLOSE_SUPPORT || flight->mission == EF_FLIGHT_MISSION_BATTLEFIELD) &&
            index != g_active_group) {
            EF_FLIGHT_GROUP(index)->target_kind = EF_TARGET_NONE;
        }
    }
}

/* 0x2b5c0. Let flight INDEX go for ground site SITE. The site keeps only the
 * low byte of the flight number. */
void intercept_site(int16_t index, int16_t site)
{
    ef_flight_group *flight = EF_FLIGHT_GROUP(index);
    flight->intercept_kind = EF_TARGET_SITE;
    flight->intercept_target = site;
    if (g_network_game == 0 ||
        ground_site(site)->owner == g_local_player) {
        ground_site(site)->intercepted_by = (uint8_t)index;
    }
    order_flight_mode(index, EF_MODE_INTERCEPT);
    copy_intercepted_site_position(index);
}

/* 0x2b634. Copy the position of the flight that flight INDEX intercepts into
 * its record. */
void copy_intercepted_flight_position(int16_t index)
{
    ef_flight_group *flight = EF_FLIGHT_GROUP(index);
    ef_flight_group *source = EF_FLIGHT_GROUP(flight->intercept_target);
    flight->intercept_position[0] = source->position[0];
    flight->intercept_position[1] = source->position[1];
    flight->intercept_position[2] = source->position[2];
}

/* 0x2b690. Copy the position of the ground site that flight INDEX goes for
 * into its record, in metres. */
void copy_intercepted_site_position(int16_t index)
{
    ef_flight_group *flight = EF_FLIGHT_GROUP(index);
    ef_ground_site *source = ground_site(flight->intercept_target);
    flight->intercept_position[0] = (double)((long double)source->position_x *
                                          (long double)g_site_position_scale);
    flight->intercept_position[1] = (double)((long double)source->position_y *
                                          (long double)g_site_position_scale);
    flight->intercept_position[2] = (double)((long double)source->position_height *
                                          (long double)g_site_position_scale);
}
