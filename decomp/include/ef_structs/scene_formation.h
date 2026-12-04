/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_SCENE_FORMATION_H
#define EF_STRUCTS_SCENE_FORMATION_H

#include "ef_types.h"

#define EF_SCENE_FORMATION_MEMBERS 10

typedef struct EF_PACKED ef_scene_formation_group {
    uint8_t unknown_00[7];
    uint32_t origin[3];
    uint8_t unknown_13;
    uint16_t heading;
    uint8_t unknown_16[0x0f];
    uint8_t formation;
    uint8_t unknown_26[2];
    int16_t member_id[EF_SCENE_FORMATION_MEMBERS];
} ef_scene_formation_group;

typedef struct EF_PACKED ef_scene_formation_slot {
    int16_t offset[3];
    uint8_t placement;
} ef_scene_formation_slot;

EF_STATIC_ASSERT(ef_formation_origin_off, offsetof(ef_scene_formation_group, origin) == 7);
EF_STATIC_ASSERT(ef_formation_heading_off, offsetof(ef_scene_formation_group, heading) == 0x14);
EF_STATIC_ASSERT(ef_formation_number_off, offsetof(ef_scene_formation_group, formation) == 0x25);
EF_STATIC_ASSERT(ef_formation_members_off, offsetof(ef_scene_formation_group, member_id) == 0x28);
EF_STATIC_ASSERT(ef_formation_offset_off, offsetof(ef_scene_formation_slot, offset) == 0);
EF_STATIC_ASSERT(ef_formation_placement_off, offsetof(ef_scene_formation_slot, placement) == 6);
EF_STATIC_ASSERT(ef_formation_slot_size, sizeof(ef_scene_formation_slot) == 7);

#endif
