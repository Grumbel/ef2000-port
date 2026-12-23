/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define BURST_ZONE_SIZE     16u      /* low x, low y, high x, high y (int32) */
#define BURST_HEIGHT_LOW    (-2500)  /* g_player_height window, negative is up */
#define BURST_HEIGHT_HIGH   (-1150)
#define BURST_ANGLE_STEP    50
#define BURST_RANGE_MASK    0x7f
#define BURST_NEAR          10       /* closer bursts push the player's unit */
#define BURST_DAMAGE        4        /* closer still damage it */
#define BURST_LIFT_MASK     0x3f

static int32_t spread(int32_t limit, int32_t offset)
{
    return (limit - (int32_t)abs_a28f2(offset)) * 10;
}

/* One burst at a pseudo-random point around the player. */
static void burst_near_player(void)
{
    uint16_t seed = g_burst_seed;
    int16_t s = (int16_t)seed;
    int16_t offset[2];
    int32_t pos[3];
    int32_t lift;
    int16_t range;

    g_burst_origin_x = g_player_x;
    g_burst_origin_y = g_player_y;
    g_burst_cooldown = (uint16_t)(seed & 1u);
    g_burst_seed = (uint16_t)(seed + (uint16_t)g_burst_angle);
    g_burst_angle = (int16_t)((uint16_t)g_burst_angle + (uint16_t)(s >> 1) + (uint16_t)((seed & 1u) << 15));
    load_sincos_dc7bc(seed);
    g_burst_angle = (int16_t)(g_burst_angle + BURST_ANGLE_STEP);
    rotate_point_dc7e4(ef_guest_address(offset), 0, (int16_t)(g_burst_angle & BURST_RANGE_MASK));
    lift = (int32_t)(seed & BURST_LIFT_MASK) - 32;
    pos[0] = g_player_x + offset[0];
    pos[1] = g_player_height + lift;
    pos[2] = g_player_y + offset[1];

    range = (int16_t)(g_burst_angle & BURST_RANGE_MASK);
    if (range < BURST_NEAR) {
        uint32_t unit = (uint32_t)g_watched_unit;
        double push[3];
        double size[3];

        if (range < BURST_DAMAGE)
            raise_random_counters_74ed8(unit, (uint32_t)(int32_t)range);
        size[0] = (double)spread(BURST_RANGE_MASK, offset[0]);
        size[1] = (double)spread(BURST_RANGE_MASK, offset[1]);
        size[2] = (double)spread(32, lift);
        push[0] = (double)offset[0];
        push[1] = (double)offset[1];
        push[2] = (double)lift;
        apply_impulse_74d98(unit, ef_guest_address(push), ef_guest_address(size));
    }
    queue_grid_node_2a8ac(0, ef_guest_address(pos));
}

/* 0x2a4c8, 600 bytes. While the player flies between heights 1150 and
 * 2500 (g_player_height -1150..-2500) and above the scene gate height,
 * count the burst cooldown down; once it is zero, the first burst zone
 * (rectangles at g_secondary_parser_text, g_burst_zone_count of them)
 * that contains the player gets a burst: a grid node queued at a point
 * offset from the player by the angle sequence in g_burst_seed and
 * g_burst_angle. A burst within range 10 also pushes the player's unit
 * (0x74d98), within 4 it raises its damage counters (0x74ed8). */
void spawn_zone_burst_2a4c8(void)
{
    int16_t i;

    if (g_burst_zone_count == 0)
        return;
    if (g_player_height > BURST_HEIGHT_HIGH || g_player_height < BURST_HEIGHT_LOW)
        return;
    if (g_cloud_layer_enabled != 0 && (g_cloud_layer_height_packed >> 16) > g_player_height)
        return;
    if (g_burst_cooldown != 0)
        --g_burst_cooldown;
    for (i = 0; g_burst_cooldown == 0 && i < g_burst_zone_count; ++i) {
        ef_addr32 zone = g_secondary_parser_text + (uint32_t)((int32_t)i * (int32_t)BURST_ZONE_SIZE);

        if (point_range_contains_limits(EF_S32(zone), EF_S32(zone + 4u), EF_S32(zone + 8u), EF_S32(zone + 12u))) {
            burst_near_player();
            break;
        }
    }
}

/* 0x2a4a0, 40 bytes. Signed rectangle test: EAX <= limit_x, EBX >= limit_x,
 * EDX <= limit_y, ECX >= limit_y with limits at 0x1a5bec and 0x1a5be8. */
uint8_t point_range_contains_limits(int32_t low_x, int32_t low_y, int32_t high_x, int32_t high_y)
{
    int32_t limit_x = g_player_x;
    int32_t limit_y;
    if (low_x > limit_x)
        return 0;
    if (high_x < limit_x)
        return 0;
    limit_y = g_player_y;
    if (low_y > limit_y)
        return 0;
    if (high_y < limit_y)
        return 0;
    return 1;
}

/* 0x2a794, 23 bytes. Clear three dwords at 0x19bb38..40. */
void clear_dwords_19bb38(void)
{
    g_grid_node_free = 0;
    g_grid_node_head = 0;
    g_grid_node_tail = 0;
}

/* 0x2a720, 113 bytes. Empty the flak burst list and link its twenty 22-byte
 * entries into the free list, with the page "fx_flak" when enabled. */
void init_flak_bursts(void)
{
    int16_t i;
    g_burst_origin_x = 0;
    g_burst_origin_y = 0;
    g_grid_node_free = 0;
    g_grid_node_head = 0;
    g_grid_node_tail = 0;
    for (i = 0; i < 0x14; ++i) {
        uint32_t entry = (uint32_t)(int32_t)i * 0x16u + 0x0019b980u;
        if (g_environment_view_flags & 1u)
            EF_U16(entry + 8u) = (uint16_t)load_page(0x001824d4u);
        EF_U32(entry + 0x12u) = g_grid_node_free;
        g_grid_node_free = entry;
    }
}

/* 0x2a7ac, 74 bytes. Load the page TEXT into page word SLOT of all twenty
 * flak bursts and link them into the free list again. */
void load_flak_burst_page(ef_addr32 text, uint32_t slot)
{
    int16_t i;
    for (i = 0; i < 0x14; ++i) {
        uint32_t entry = (uint32_t)(int32_t)i * 0x16u + 0x0019b980u;
        EF_U16(entry + slot * 2u + 8u) = (uint16_t)load_page(text);
        EF_U32(entry + 0x12u) = g_grid_node_free;
        g_grid_node_free = entry;
    }
}
