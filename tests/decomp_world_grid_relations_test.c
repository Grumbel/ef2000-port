/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

/* Asset-free C models of seven draft functions, not game differential proof. */
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"

#include <assert.h>
#include <math.h>
#include <string.h>

#define GRID_ADDRESS 0x002b0000u
#define ADJACENCY_ADDRESS 0x002c0000u
#define OBJECT_A_ADDRESS 0x00300000u
#define OBJECT_B_ADDRESS 0x00301000u
#define NODE_A_ADDRESS 0x002d0000u
#define NODE_B_ADDRESS 0x002d0100u

ef_addr32 g_flights;
ef_addr32 g_mission_groups;
ef_addr32 g_flak_burst_head;
ef_addr32 g_flak_burst_tail;
ef_addr32 g_flak_burst_free;
int16_t g_current_unit_index;
int16_t g_watched_unit;
ef_weapon_type g_weapon_type_records[256];
ef_network_player g_network_players[8];
double g_player_position[3];
double g_flight_activation_distance;
int16_t g_active_group;
uint8_t g_network_game;
uint8_t g_network_player_count;

static ef_flight_group grid[12];
static ef_mission_group adjacency[8];
static ef_flak_burst nodes[2];
static uint8_t objects[2][0x220];
static ef_addr32 objects_by_index[4];
static unsigned lookup_calls;
static unsigned reference_calls;
static unsigned external_calls;
static uint8_t reference_near;
static uint8_t external_near[8];

void *ef_guest_memory_ptr(ef_addr32 address)
{
    if (address >= GRID_ADDRESS && address < GRID_ADDRESS + sizeof(grid))
        return (uint8_t *)grid + (address - GRID_ADDRESS);
    switch (address) {
    case ADJACENCY_ADDRESS: return adjacency;
    case OBJECT_A_ADDRESS: return objects[0];
    case OBJECT_B_ADDRESS: return objects[1];
    case NODE_A_ADDRESS: return &nodes[0];
    case NODE_B_ADDRESS: return &nodes[1];
    default: assert(0 && "unmapped guest test address"); return 0;
    }
}

ef_addr32 lookup_filtered_indexed_object(int16_t index)
{
    ++lookup_calls;
    if (index >= 0 && index < 4) return objects_by_index[index];
    return 0;
}

uint8_t flight_near_player_x(int16_t cell)
{
    assert(cell == 1);
    ++reference_calls;
    return reference_near;
}

uint8_t flight_near_network_player_x(int16_t cell, uint8_t probe)
{
    assert(cell == 1 && probe < 8);
    ++external_calls;
    return external_near[probe];
}

static void write_word(uint8_t *bytes, size_t offset, int16_t value)
{
    uint16_t bits = (uint16_t)value;
    bytes[offset] = (uint8_t)bits;
    bytes[offset + 1] = (uint8_t)(bits >> 8);
}

static void set_attached(int16_t cell, unsigned slot, int16_t index)
{
    write_word((uint8_t *)&grid[cell], 0x50 + slot * 2, index);
}

static void reset_fixture(void)
{
    size_t i;
    memset(grid, 0, sizeof(grid));
    memset(adjacency, 0, sizeof(adjacency));
    memset(nodes, 0, sizeof(nodes));
    memset(objects, 0, sizeof(objects));
    memset(objects_by_index, 0, sizeof(objects_by_index));
    memset(g_weapon_type_records, 0, sizeof(g_weapon_type_records));
    memset(external_near, 0, sizeof(external_near));
    g_flights = GRID_ADDRESS;
    g_mission_groups = ADJACENCY_ADDRESS;
    g_flak_burst_head = 0;
    g_flak_burst_tail = 0;
    g_flak_burst_free = 0;
    g_watched_unit = 0;
    g_active_group = 0xff;
    g_network_game = 0;
    g_network_player_count = 0;
    lookup_calls = reference_calls = external_calls = 0;
    reference_near = 0;
    objects_by_index[1] = OBJECT_A_ADDRESS;
    objects_by_index[2] = OBJECT_B_ADDRESS;
    for (i = 0; i < 8; ++i) adjacency[2].flights[i] = 0xff;
    for (i = 0; i < 7; ++i) set_attached(1, (unsigned)i, -1);
}

static void test_pool(void)
{
    reset_fixture();
    g_flak_burst_head = NODE_A_ADDRESS;
    g_flak_burst_tail = NODE_A_ADDRESS;
    g_flak_burst_free = NODE_B_ADDRESS;
    nodes[0].next = NODE_B_ADDRESS;
    remove_oldest_flak_burst();
    assert(g_flak_burst_head == 0 && g_flak_burst_tail == 0);
    assert(g_flak_burst_free == NODE_A_ADDRESS && nodes[0].next == NODE_B_ADDRESS);

    reset_fixture();
    g_flak_burst_head = NODE_A_ADDRESS;
    g_flak_burst_tail = NODE_B_ADDRESS;
    nodes[0].next = NODE_B_ADDRESS;
    remove_oldest_flak_burst();
    assert(g_flak_burst_head == NODE_B_ADDRESS && g_flak_burst_tail == NODE_B_ADDRESS);
    assert(g_flak_burst_free == NODE_A_ADDRESS && nodes[0].next == 0);
}

static void test_neighbor_and_distance(void)
{
    reset_fixture();
    grid[1].mission_group = 2;
    grid[0].mission_group = 2;
    adjacency[2].flights[0] = 1; /* Ignore self. */
    adjacency[2].flights[1] = 3;
    adjacency[2].flights[2] = 4;
    grid[3].mission = 2;
    grid[4].mission = 1;
    grid[4].mode = 2;
    assert(find_strike_flight(1) == 4);
    g_active_group = 0;
    grid[1].position[0] = 3.0;
    grid[1].position[1] = 4.0;
    grid[4].position[0] = 0.0;
    grid[4].position[1] = 0.0;
    assert(distance_between_flights(1, 4) == 5.0);
    assert(distance_to_strike_flight(1) == 5.0);
    grid[4].mode = 0;
    assert(distance_to_strike_flight(1) == 0.0);
    grid[4].mode = 2;
    grid[0].mission_group = 1;
    assert(distance_to_strike_flight(1) == 0.0);
    grid[0].mission_group = 2;
    g_active_group = 0xff;
    assert(distance_to_strike_flight(1) == 0.0);
    g_active_group = 0;
    adjacency[2].flights[2] = 0xff;
    assert(find_strike_flight(1) == 0xff);
    assert(distance_to_strike_flight(1) == 0.0);
    grid[1].position[0] = 13.0;
    assert(distance_between_flights(1, 4) == sqrt(185.0));
    grid[1].position[0] = NAN;
    assert(isnan(distance_between_flights(1, 4)));
}

static void test_cross_object_relation(void)
{
    reset_fixture();
    set_attached(1, 0, 1);
    write_word(objects[0], 0x146, 2); /* 0x144 high word */
    write_word(objects[0], 0x28, 3);  /* 0x26 high word */
    write_word(objects[1], 0x28, 4);
    grid[3].side = 7;
    grid[4].side = 8;
    assert(flight_targets_enemy(1) == 1);
    assert(lookup_calls == 2);
    lookup_calls = 0;
    grid[4].side = grid[3].side;
    assert(flight_targets_enemy(1) == 0);
    assert(lookup_calls == 8);
    lookup_calls = 0;
    objects_by_index[2] = 0;
    assert(flight_targets_enemy(1) == 0);
    assert(lookup_calls == 8);
}

static void set_feature(unsigned slot, uint8_t type, uint16_t present)
{
    uint16_t offset = (uint16_t)(0x19b + slot * 3);
    objects[0][offset] = type;
    write_word(objects[0], offset + 1, (int16_t)present);
}

static void test_category_selection(void)
{
    reset_fixture();
    set_attached(1, 0, 1);
    g_weapon_type_records[15].target_class = 2;
    g_weapon_type_records[12].target_class = 2;
    g_weapon_type_records[6].target_class = 2;
    g_weapon_type_records[7].target_class = 2;
    set_feature(0, 15, 1);
    set_feature(1, 12, 1);
    set_feature(2, 6, 1);
    set_feature(3, 7, 1);
    choose_attack_weapon(1);
    assert(grid[1].attack_weapon == 6 && lookup_calls == 1);

    lookup_calls = 0;
    set_feature(2, 6, 0);
    choose_attack_weapon(1);
    assert(grid[1].attack_weapon == 7 && lookup_calls == 1);

    lookup_calls = 0;
    g_weapon_type_records[7].target_class = 1;
    choose_attack_weapon(1);
    assert(grid[1].attack_weapon == 12 && lookup_calls == 1);

    lookup_calls = 0;
    g_watched_unit = 1;
    set_attached(1, 1, 3); /* Switch to +0x52 if unsigned +0x50 equals 1. */
    choose_attack_weapon(1);
    assert(grid[1].attack_weapon == 12 && lookup_calls == 1);

    lookup_calls = 0;
    g_watched_unit = 0;
    objects_by_index[1] = 0;
    grid[1].attack_weapon = 0xaa;
    choose_attack_weapon(1);
    assert(grid[1].attack_weapon == 0xaa && lookup_calls == 1);

    /* The left-hand unsigned 16-bit index 0xffff must NOT equal a
     * sign-extended -1 in the high word of the selector. */
    reset_fixture();
    set_attached(1, 0, -1);
    set_attached(1, 1, 2);
    g_watched_unit = -1;
    grid[1].attack_weapon = 0xaa;
    choose_attack_weapon(1);
    assert(grid[1].attack_weapon == 0xaa && lookup_calls == 1);

    lookup_calls = 0;
    choose_attack_weapon(0xff);
    assert(lookup_calls == 0);
}

static void test_visibility(void)
{
    reset_fixture();
    assert(flight_near_any_player(0xff) == 0);
    assert(reference_calls == 0);
    grid[1].mode = 3;
    reference_near = 1;
    assert(flight_near_any_player(1) == 1);
    assert(reference_calls == 1 && external_calls == 0);

    reference_near = 0;
    g_network_game = 1;
    g_network_player_count = 3;
    external_near[0] = 1;
    external_near[2] = 1;
    assert(flight_near_any_player(1) == 1);
    assert(reference_calls == 2 && external_calls == 3);
    grid[1].mode = 0;
    assert(flight_near_any_player(1) == 0);
    assert(reference_calls == 3 && external_calls == 6);
    grid[1].mode = 3;
    external_near[0] = external_near[2] = 0;
    assert(flight_near_any_player(1) == 0);
    assert(external_calls == 9);
}

int main(void)
{
    test_pool();
    test_neighbor_and_distance();
    test_cross_object_relation();
    test_category_selection();
    test_visibility();
    return 0;
}
