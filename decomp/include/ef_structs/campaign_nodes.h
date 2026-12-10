/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_CAMPAIGN_NODES_H
#define EF_STRUCTS_CAMPAIGN_NODES_H

#include "ef_types.h"

typedef struct EF_PACKED ef_campaign_target_area {
    uint8_t unknown_00[9];
    uint8_t kind;
    uint8_t unknown_0a[0x20];
    uint16_t value;
    ef_addr32 carriers;
    uint8_t unknown_30[2];
    uint16_t status;
} ef_campaign_target_area;
EF_STATIC_ASSERT(ef_campaign_target_kind_off, offsetof(ef_campaign_target_area, kind) == 9);
EF_STATIC_ASSERT(ef_campaign_target_value_off, offsetof(ef_campaign_target_area, value) == 0x2a);
EF_STATIC_ASSERT(ef_campaign_target_carriers_off, offsetof(ef_campaign_target_area, carriers) == 0x2c);
EF_STATIC_ASSERT(ef_campaign_target_status_off, offsetof(ef_campaign_target_area, status) == 0x32);

typedef struct EF_PACKED ef_campaign_carrier {
    uint8_t unknown_00[5];
    uint8_t value;
    uint8_t unknown_06[15];
} ef_campaign_carrier;
EF_STATIC_ASSERT(ef_campaign_carrier_size, sizeof(ef_campaign_carrier) == 21);
EF_STATIC_ASSERT(ef_campaign_carrier_value_off, offsetof(ef_campaign_carrier, value) == 5);

typedef struct EF_PACKED ef_campaign_mobile {
    uint8_t unknown_00[0x4d];
    ef_addr32 details;
    uint8_t unknown_51[4];
} ef_campaign_mobile;
EF_STATIC_ASSERT(ef_campaign_mobile_size, sizeof(ef_campaign_mobile) == 0x55);
EF_STATIC_ASSERT(ef_campaign_mobile_details_off, offsetof(ef_campaign_mobile, details) == 0x4d);

typedef struct EF_PACKED ef_campaign_side {
    uint8_t unknown_00[9];
    int16_t count;
    uint8_t kind;
    ef_addr32 first;
    ef_addr32 second;
    ef_addr32 third;
    ef_addr32 types;
    uint16_t words[9];
    uint8_t flags[3];
} ef_campaign_side;
EF_STATIC_ASSERT(ef_campaign_side_size, sizeof(ef_campaign_side) == 0x31);
EF_STATIC_ASSERT(ef_campaign_side_count_off, offsetof(ef_campaign_side, count) == 9);
EF_STATIC_ASSERT(ef_campaign_side_kind_off, offsetof(ef_campaign_side, kind) == 0xb);
EF_STATIC_ASSERT(ef_campaign_side_first_off, offsetof(ef_campaign_side, first) == 0xc);
EF_STATIC_ASSERT(ef_campaign_side_second_off, offsetof(ef_campaign_side, second) == 0x10);
EF_STATIC_ASSERT(ef_campaign_side_third_off, offsetof(ef_campaign_side, third) == 0x14);
EF_STATIC_ASSERT(ef_campaign_side_types_off, offsetof(ef_campaign_side, types) == 0x18);
EF_STATIC_ASSERT(ef_campaign_side_words_off, offsetof(ef_campaign_side, words) == 0x1c);
EF_STATIC_ASSERT(ef_campaign_side_flags_off, offsetof(ef_campaign_side, flags) == 0x2e);

typedef struct EF_PACKED ef_campaign_node_list {
    ef_addr32 head;
    ef_addr32 tail;
} ef_campaign_node_list;
EF_STATIC_ASSERT(ef_campaign_node_list_size, sizeof(ef_campaign_node_list) == 8);
EF_STATIC_ASSERT(ef_campaign_node_list_tail_off, offsetof(ef_campaign_node_list, tail) == 4);

/* Position fields of a campaign port returned by find_group_node_b4aec. */
typedef struct EF_PACKED ef_campaign_port {
    uint8_t unknown_00[0xb];
    uint8_t group;
    uint8_t unknown_0c[5];
    int32_t x;
    int32_t y;
} ef_campaign_port;
EF_STATIC_ASSERT(ef_campaign_port_group_off, offsetof(ef_campaign_port, group) == 0xb);
EF_STATIC_ASSERT(ef_campaign_port_x_off, offsetof(ef_campaign_port, x) == 0x11);
EF_STATIC_ASSERT(ef_campaign_port_y_off, offsetof(ef_campaign_port, y) == 0x15);

#endif
