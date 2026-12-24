/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define SITE_SPEED_SCALE     EF_F64(0x001833f8u)
#define SINE_TABLE           0x00141e06u /* signed word in the high half */
#define COSINE_TABLE         0x00142e06u

#define ARRIVED_DISTANCE_SQ 0x800

/* 0x37eac, 309 bytes. Let ground site INDEX drive for VALUE seconds. Only the
 * machine that runs the site does so. While no player is near, the site itself
 * moves (0x37fe4); once one is, its units are placed and drive themselves, and
 * the site follows the first of them (0x381a0) until all players are far away.
 * IMMEDIATE moves the site in any case. */
void step_ground_site(int16_t index, double value, uint32_t immediate)
{
    const int16_t *clock = (const int16_t *)g_reference_clock;
    ef_ground_site *site;

    g_site_clock = (int32_t)clock[0] * 3600 + (int32_t)clock[1] * 60 + clock[2];
    site = EF_GROUND_SITE(index);
    if (site->owner != g_local_player)
        return;
    if (site->active != 0u) {
        if ((uint8_t)immediate != 0u) {
            move_ground_site(index, value);
            return;
        }
        if (site->in_scene == 1u) {
            follow_leading_unit((uint32_t)(int32_t)index);
            if (site_far_from_all_players(index))
                EF_GROUND_SITE(index)->in_scene = 0u;
        } else {
            move_ground_site(index, value);
            if (site_near_any_player(index)) {
                site = EF_GROUND_SITE(index);
                site->in_scene = 1u;
                place_site_units(ef_guest_address(site));
            }
        }
    }
    if (g_network_game != 0u && (uint8_t)immediate == 0u && EF_GROUND_SITE(index)->type >= EF_SITE_SHIPS)
        nop_54b9c();
}

static int32_t square(int32_t value)
{
    return (int32_t)((uint32_t)value * (uint32_t)value);
}

/* 0x37fe4, 441 bytes. Move ground site INDEX towards its waypoint for VALUE
 * seconds, at three quarters of the speed of its units and at least one unit of
 * length. Units further than sqrt(0x800) away are placed again (0x37934). At
 * the waypoint the next one follows (0x3856c), but a timed one only once its
 * time is over, and never with a negative time. */
void move_ground_site(int16_t index, double value)
{
    ef_ground_site *site = EF_GROUND_SITE(index);
    const ef_scene_node *leader;
    const ef_site_waypoint *waypoint;
    ef_addr32 node;
    int32_t ty, th, tx, dx, dy, dz, dist_sq, speed, step;

    node = guest_lookup_object_8ffe8(site->units[0]);
    if (node == 0)
        return;
    leader = EF_SCENE_NODE(node);
    if (site->waypoint == 0)
        return;
    waypoint = EF_SITE_WAYPOINT(site->waypoint);
    ty = waypoint->y;
    th = waypoint->height;
    tx = waypoint->x;
    dx = (leader->position[0] >> 8) - ty;
    dy = (leader->position[1] >> 8) - th;
    dz = (leader->position[2] >> 8) - tx;
    if ((int32_t)abs_a28f2(dx) < 0x8000 && (int32_t)abs_a28f2(dy) < 0x8000
        && (int32_t)abs_a28f2(dz) < 0x8000)
        dist_sq = (int32_t)((uint32_t)square(dx) + (uint32_t)square(dy)
            + (uint32_t)square(dz));
    else
        dist_sq = 0x7fffffff;

    if (dist_sq > ARRIVED_DISTANCE_SQ) {
        int32_t y = site->position_y;
        int32_t x = site->position_x;

        speed = EF_GROUND_UNIT_TYPE(leader->type)->speed;
        speed = speed * 3 / 4;
        step = (int32_t)truncate_9d72c(value * SITE_SPEED_SCALE
            * (double)speed) >> 8;
        if (step == 0)
            step = 1;
        if (square(step) < dist_sq) {
            int32_t angle = angle_of_b3b1c(ty - y, tx - x);
            uint32_t i = (uint32_t)(uint16_t)angle >> 3;
            int32_t s = (int32_t)EF_U32(SINE_TABLE + i * 2u) >> 16;
            int32_t c = (int32_t)EF_U32(COSINE_TABLE + i * 2u) >> 16;

            site->position_y = y + ((int32_t)((uint32_t)s * (uint32_t)step) >> 15);
            site->heading = (uint16_t)angle;
            site->position_x = x + ((int32_t)((uint32_t)c * (uint32_t)step) >> 15);
        } else {
            site->position_y = ty;
            site->position_x = tx;
            dist_sq = 0;
        }
        place_site_units(ef_guest_address(site));
    }

    if (dist_sq <= ARRIVED_DISTANCE_SQ) {
        waypoint = EF_SITE_WAYPOINT(site->waypoint);

        if (waypoint->timed != 1u) {
            advance_site_waypoint(ef_guest_address(site));
        } else {
            int32_t time = waypoint->leave_time;

            if (time >= 0 && time < g_site_clock)
                advance_site_waypoint(ef_guest_address(site));
        }
    }
}
