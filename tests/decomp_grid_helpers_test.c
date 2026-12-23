/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* Asset-free host model, never a claim of original-game differential proof. */
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"

#include <assert.h>
#include <math.h>
#include <string.h>

#define GRID_ADDR 0x002b0000u
#define EXTERNAL_ADDR 0x002c0000u
#define OBJECT1_ADDR 0x002a0000u
#define OBJECT2_ADDR 0x002a1000u

ef_addr32 g_group_table;
ef_addr32 g_ground_sites;
uint8_t g_network_game;
uint8_t g_local_player;
int16_t g_active_group;
double g_external_grid_scale;
double g_grid_limit_scale;
ef_grid_type_record g_grid_type_records[256];
int16_t g_indexed_object_count;
ef_addr32 g_indexed_object_table[8];
uint32_t g_filtered_object_lookup_calls;
int16_t g_excluded_object_index;

static ef_flight_group grid[8];
static ef_external_grid_node external[8];
static uint8_t object1[0x1a0];
static uint8_t object2[0x1a0];
static unsigned state_calls;

void *ef_guest_memory_ptr(ef_addr32 address)
{
    if (address >= GRID_ADDR && address < GRID_ADDR + sizeof(grid)) return (uint8_t *)grid + (address - GRID_ADDR);
    if (address == EXTERNAL_ADDR) return external;
    if (address == OBJECT1_ADDR) return object1;
    if (address == OBJECT2_ADDR) return object2;
    assert(0 && "unmapped guest address");
    return 0;
}

void set_grid_link_state(int16_t cell, int16_t mode)
{
    assert(cell == 1 && mode == 3);
    assert(grid[1].intercept_kind == 1);
    assert(grid[1].intercept_target == 2);
    ++state_calls;
}

static void reset_fixture(void)
{
    memset(grid, 0, sizeof(grid));
    memset(external, 0, sizeof(external));
    memset(g_grid_type_records, 0, sizeof(g_grid_type_records));
    memset(g_indexed_object_table, 0, sizeof(g_indexed_object_table));
    memset(object1, 0, sizeof(object1));
    memset(object2, 0, sizeof(object2));
    g_group_table = GRID_ADDR;
    g_ground_sites = EXTERNAL_ADDR;
    g_network_game = 0;
    g_local_player = 0x61;
    g_active_group = -1;
    g_external_grid_scale = 1.25;
    g_grid_limit_scale = 10.0;
    g_indexed_object_count = 8;
    g_excluded_object_index = -1;
    g_filtered_object_lookup_calls = 0;
    g_indexed_object_table[1] = OBJECT1_ADDR;
    g_indexed_object_table[2] = OBJECT2_ADDR;
    state_calls = 0;
}

static void test_grid_unlink(void)
{
    reset_fixture();
    grid[1].mode = 3;
    grid[1].intercept_kind = 0;
    grid[1].intercept_target = 2;
    grid[2].intercepted_by = 1;
    detach_grid_link_on_mode_change(1, 4);
    assert(grid[2].intercepted_by == 0xff);
    assert(grid[1].intercept_target == 0xff);
    assert(grid[1].intercept_kind == 0xff);

    reset_fixture();
    grid[1].mode = 3;
    grid[1].intercept_target = 2;
    grid[2].intercepted_by = 1;
    detach_grid_link_on_mode_change(1, 3);
    assert(grid[1].intercept_target == 2 && grid[2].intercepted_by == 1);

    reset_fixture();
    grid[1].mode = 3;
    grid[1].intercept_target = 0xff;
    detach_grid_link_on_mode_change(1, 4);
    assert(grid[1].intercept_target == 0xff && grid[1].intercept_kind == 0);

    reset_fixture();
    grid[1].mode = 3;
    grid[1].intercept_kind = 1;
    grid[1].intercept_target = 2;
    grid[2].intercepted_by = 1;
    detach_grid_link_on_mode_change(1, 4);
    assert(grid[1].intercept_target == 2 && grid[2].intercepted_by == 1);

    reset_fixture();
    grid[1].mode = 6;
    grid[1].mission = 7;
    detach_grid_link_on_mode_change(1, 4);
    assert(grid[1].target_kind == 0xff);
    reset_fixture();
    grid[1].mode = 6;
    grid[1].mission = 6;
    g_active_group = 1;
    detach_grid_link_on_mode_change(1, 4);
    assert(grid[1].target_kind == 0);
}

static void test_linked_grid_position(void)
{
    reset_fixture();
    grid[1].intercept_target = 2;
    grid[2].position[0] = -9.75;
    grid[2].position[1] = 0.125;
    grid[2].position[2] = 65536.5;
    copy_grid_link_position(1);
    assert(grid[1].intercept_position[0] == -9.75);
    assert(grid[1].intercept_position[1] == 0.125);
    assert(grid[1].intercept_position[2] == 65536.5);
}

static void test_external_link(void)
{
    reset_fixture();
    external[2].component_a = 10;
    external[2].component_b = -20;
    external[2].component_c = 50;
    link_external_grid_cell(1, 2);
    assert(grid[1].intercept_kind == 1 && grid[1].intercept_target == 2);
    assert(external[2].back_reference == 1);
    assert(state_calls == 1);
    assert(grid[1].intercept_position[0] == 62.5);
    assert(grid[1].intercept_position[1] == 12.5);
    assert(grid[1].intercept_position[2] == -25);

    reset_fixture();
    g_network_game = 1;
    external[2].marker = 0x22;
    link_external_grid_cell(1, 2);
    assert(external[2].back_reference == 0);
    reset_fixture();
    g_network_game = 1;
    external[2].marker = g_local_player;
    link_external_grid_cell(1, 2);
    assert(external[2].back_reference == 1);
}

static void set_index(int16_t cell, unsigned entry, int16_t index)
{
    uint8_t *bytes = (uint8_t *)&grid[cell];
    unsigned offset = 0x50 + entry * 2;
    bytes[offset] = (uint8_t)index;
    bytes[offset + 1] = (uint8_t)((uint16_t)index >> 8);
}

static void set_object_limit(uint8_t *object, double limit)
{
    memcpy(object + 0x177, &limit, sizeof(limit));
}

static double read_pending_limit(const ef_flight_group *row)
{
    double value;
    memcpy(&value, &row->fuel, sizeof(value));
    return value;
}

static void test_limit_recalculation(void)
{
    reset_fixture();
    grid[1].aircraft = 2;
    g_grid_type_records[2].limit_a = 100;
    g_grid_type_records[2].limit_b = 40;
    g_grid_type_records[2].limit_multiplier = 2;
    set_index(1, 0, 1);
    set_index(1, 1, 2);
    set_index(1, 2, -1);
    set_object_limit(object1, 150.0);
    set_object_limit(object2, 70.0);
    recompute_grid_limit(1);
    assert(read_pending_limit(&grid[1]) == 70.0);
    assert(g_filtered_object_lookup_calls == 7);

    reset_fixture();
    grid[1].aircraft = 2;
    g_grid_type_records[2].limit_a = 10;
    g_grid_type_records[2].limit_b = 40;
    g_grid_type_records[2].limit_multiplier = 2;
    recompute_grid_limit(1);
    assert(read_pending_limit(&grid[1]) == 70.0);
    assert(g_filtered_object_lookup_calls == 7);
    recompute_grid_limit(0xff);
    assert(g_filtered_object_lookup_calls == 7);

    reset_fixture();
    grid[1].aircraft = 2;
    g_grid_type_records[2].limit_a = 100;
    set_index(1, 0, 1);
    set_index(1, 1, 2);
    set_object_limit(object1, NAN);
    set_object_limit(object2, 45.0);
    recompute_grid_limit(1);
    assert(read_pending_limit(&grid[1]) == 45.0);
    assert(g_filtered_object_lookup_calls == 7);
}

int main(void)
{
    test_grid_unlink();
    test_linked_grid_position();
    test_external_link();
    test_limit_recalculation();
    return 0;
}
