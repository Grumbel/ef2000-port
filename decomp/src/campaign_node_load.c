/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/campaign_nodes.h"

#define CAMPAIGN_ALLOCATOR    0x0000e764u
#define ERR_LOOKUP_FILE       0x0018123cu
#define ERR_OPEN_FILE         0x00181268u
#define LABEL_DIFFICULTY      0x00181294u
#define ERR_DIFFICULTY        0x001812a0u
#define LABEL_PERFORMANCE     0x001812d8u
#define ERR_PERFORMANCE       0x001812e4u
#define LABEL_WORLD_STATUS    0x0018131cu
#define ERR_WORLD_STATUS      0x0018132cu
#define LABEL_TARGET_COUNT    0x00181364u
#define ERR_TARGET_COUNT      0x00181378u
#define LABEL_TARGET_NAME     0x001813b4u
#define ERR_TARGET_NAME       0x001813bcu
#define ERR_TARGET_LOOKUP     0x001813f0u
#define LABEL_CARRIER_VALUES  0x00181428u
#define LABEL_ALL_CARRIERS    0x0018142cu
#define ERR_MOBILE_RECORD     0x00181430u
#define ERR_SIDE_RECORD       0x00181454u
#define ERR_SIDE_FIRST        0x00181480u
#define ERR_SIDE_SECOND       0x001814acu
#define ERR_SIDE_THIRD        0x001814d8u
#define ERR_SIDE_TYPES        0x00181504u
#define ERR_ADD_SIDE          0x00181530u
#define ERR_PERFORMANCE_LIMIT 0x0018155cu

#define TERRITORY_WIDTH 40
#define TERRITORY_HEIGHT 40
#define SIDE_TYPE_COUNT 24

static ef_addr32 allocate_parser_block(uint32_t size)
{
    return guest_callptr_eax_ret_x(g_parser_text_allocator, size);
}

static int current_token_matches(ef_addr32 label)
{
    return guest_strcmp(ef_guest_address(g_parser_token_text), label) == 0;
}

static void read_label(ef_addr32 label, ef_addr32 error)
{
    read_parser_line();
    read_parser_token();
    if (!current_token_matches(label)) {
        guest_callptr3_x(g_gui_error_hook, error, ef_guest_address(g_parser_token_text),
                         g_parser_error_context);
    }
}

static void read_target_area(ef_addr32 areas)
{
    ef_addr32 name, address;
    ef_campaign_target_area *area;
    int16_t carrier_count;
    int16_t i;

    read_label(LABEL_TARGET_NAME, ERR_TARGET_NAME);
    name = duplicate_parser_token();
    address = find_unique_node_ffb4(name, areas);
    if (address == 0)
        guest_callptr3_x(g_gui_error_hook, ERR_TARGET_LOOKUP, name, g_parser_error_context);
    free_checked(name);

    area = (ef_campaign_target_area *)ef_guest_memory_ptr(address);
    area->kind = (uint8_t)read_parser_enum();
    area->status = (uint16_t)read_parser_integer();
    carrier_count = (int16_t)read_parser_integer();
    area->value = (uint16_t)read_parser_integer();
    read_parser_token();
    if (current_token_matches(LABEL_CARRIER_VALUES)) {
        read_parser_line();
        for (i = 0; i < carrier_count; ++i) {
            uint8_t value = (uint8_t)read_parser_integer();
            ef_campaign_carrier *entries = (ef_campaign_carrier *)ef_guest_memory_ptr(area->carriers);
            entries[i].value = value;
        }
    } else if (current_token_matches(LABEL_ALL_CARRIERS)) {
        for (i = 0; i < carrier_count; ++i) {
            ef_campaign_carrier *entries = (ef_campaign_carrier *)ef_guest_memory_ptr(area->carriers);
            entries[i].value = 100;
        }
    }
}

static void read_mobile_record(ef_addr32 head, ef_addr32 tail)
{
    ef_addr32 address = allocate_parser_block(sizeof(ef_campaign_mobile));
    ef_campaign_mobile *mobile = EF_MOBILE(address);

    mobile->pilot = allocate_parser_block(sizeof(ef_campaign_pilot));
    parse_record_fcf4(address);
    if (address == 0)
        stdout_printf_cd12e(ERR_MOBILE_RECORD);
    else
        list_insert_head(address, head, tail);
}

static void allocate_side_array(int16_t count, void *slot, ef_addr32 error)
{
    struct EF_PACKED pointer_slot { ef_addr32 address; };
    ef_addr32 address = allocate_parser_block((uint32_t)(int32_t)count);

    ((struct pointer_slot *)slot)->address = address;
    if (address == 0)
        guest_callptr2_x(g_gui_error_hook, error, (uint32_t)(int32_t)count);
}

static void read_side_bytes(ef_addr32 address, int16_t count)
{
    uint8_t *values = (uint8_t *)ef_guest_memory_ptr(address);
    int16_t i;

    for (i = 0; i < count; ++i)
        values[i] = (uint8_t)read_parser_integer();
}

static void read_side_record(int16_t count, ef_addr32 head, ef_addr32 tail)
{
    ef_addr32 address = allocate_parser_block(sizeof(ef_campaign_side));
    ef_campaign_side *side = (ef_campaign_side *)ef_guest_memory_ptr(address);
    ef_addr32 table;
    uint16_t *types;
    int16_t i;

    if (address == 0)
        guest_callptr2_x(g_gui_error_hook, ERR_SIDE_RECORD, sizeof(ef_campaign_side));
    allocate_side_array(count, &side->first, ERR_SIDE_FIRST);
    allocate_side_array(count, &side->second, ERR_SIDE_SECOND);
    allocate_side_array(count, &side->third, ERR_SIDE_THIRD);
    table = allocate_parser_block(SIDE_TYPE_COUNT * sizeof(uint16_t));
    side->types = table;
    if (table == 0)
        guest_callptr1_x(g_gui_error_hook, ERR_SIDE_TYPES);
    side->count = count;
    side->kind = (uint8_t)read_parser_integer();

    read_side_bytes(side->first, count);
    read_side_bytes(side->second, count);
    read_side_bytes(side->third, count);
    types = (uint16_t *)ef_guest_memory_ptr(side->types);
    for (i = 0; i < SIDE_TYPE_COUNT; ++i)
        types[i] = (uint16_t)read_parser_integer();
    for (i = 0; i < 9; ++i)
        side->words[i] = (uint16_t)read_parser_integer();
    for (i = 0; i < 3; ++i)
        side->flags[i] = (uint8_t)read_parser_integer();

    if (address == 0)
        stdout_printf_cd12e(ERR_ADD_SIDE);
    else
        list_insert_head(address, head, tail);
    read_parser_line();
}

/* 0x1001c, 1414 bytes. Read the campaign variable file into the supplied
 * target and mobile counts, mobile and allegiance lists, and territory map. */
uint32_t load_campaign_variables_1001c(uint32_t *target_count, ef_addr32 areas,
                                      uint32_t *mobile_count, ef_addr32 mobiles,
                                      ef_addr32 mobile_tail, ef_addr32 sides,
                                      ef_addr32 side_tail, uint8_t *territory,
                                      ef_addr32 filename, uint32_t load_profile)
{
    int32_t i;
    int16_t side_count;

    g_parser_text_allocator = CAMPAIGN_ALLOCATOR;
    g_parser_error_context = 0;
    if (guest_callptr_eax_ret_x(g_resource_size_hook, filename) == 0)
        guest_callptr2_x(g_gui_error_hook, ERR_LOOKUP_FILE, filename);
    g_campaign_variable_handle = open_resource_9ccb8(filename);
    if (g_campaign_variable_handle == 0xffffffffu)
        guest_callptr2_x(g_gui_error_hook, ERR_OPEN_FILE, filename);

    initialize_parser_records();
    read_label(LABEL_DIFFICULTY, ERR_DIFFICULTY);
    if ((uint8_t)load_profile != 0) {
        g_combat_skill_level = (uint8_t)read_parser_integer();
        g_campaign_difficulty = g_combat_skill_level;
    }
    read_label(LABEL_PERFORMANCE, ERR_PERFORMANCE);
    if ((uint8_t)load_profile != 0) {
        g_performance_display = (uint8_t)read_parser_integer();
        g_performance_value = (uint8_t)read_parser_integer();
    }
    read_label(LABEL_WORLD_STATUS, ERR_WORLD_STATUS);
    g_campaign_day = (int16_t)read_parser_integer();
    g_campaign_hour = (int16_t)read_parser_integer();
    g_campaign_minute = (int16_t)read_parser_integer();
    g_campaign_orientation_kind = (int16_t)read_parser_integer();
    g_campaign_orientation_spread = (int16_t)read_parser_integer();
    g_campaign_orientation_heading = (int16_t)read_parser_integer();

    read_label(LABEL_TARGET_COUNT, ERR_TARGET_COUNT);
    *target_count = (uint32_t)read_parser_integer();
    for (i = 0; i < (int32_t)*target_count; ++i)
        read_target_area(areas);

    read_parser_line();
    read_parser_token();
    *mobile_count = (uint32_t)read_parser_integer();
    g_campaign_mobile_index = 0;
    for (i = 0; i < (int32_t)*mobile_count; ++i)
        read_mobile_record(mobiles, mobile_tail);

    read_parser_line();
    read_parser_token();
    side_count = (int16_t)read_parser_integer();
    read_parser_line();
    for (i = 0; i < side_count; ++i)
        read_side_record(side_count, sides, side_tail);

    for (i = 0; i < TERRITORY_WIDTH * TERRITORY_HEIGHT; ++i) {
        if (i != 0 && i % TERRITORY_WIDTH == 0)
            read_parser_line();
        territory[i] = (uint8_t)read_parser_integer();
    }
    close_request_9ce84(g_campaign_variable_handle);
    if (g_performance_value > 100)
        guest_callptr1_x(g_gui_error_hook, ERR_PERFORMANCE_LIMIT);
    return 1;
}

/* 0xffb4, 103 bytes. Find the node whose name matches; abort unless exactly one matches. */
ef_addr32 find_unique_node_ffb4(ef_addr32 name, ef_addr32 head)
{
    ef_addr32 node;
    int16_t matches = 0;

    for (node = EF_U32(head); node != 0; node = EF_U32(node + 4u)) {
        if ((uint32_t)guest_strcmp(name, EF_U32(node + 0xcu)) == 0)
            matches++;
    }
    if (matches != 1)
        guest_report_parser_enum_error(0x00181220u, name, (uint32_t)(int32_t)matches);
    for (node = EF_U32(head); node != 0; node = EF_U32(node + 4u)) {
        if ((uint32_t)guest_strcmp(name, EF_U32(node + 0xcu)) == 0)
            return node;
    }
    return 0;
}
