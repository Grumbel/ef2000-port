/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_SCENE_FORMATION_H
#define EF_STRUCTS_SCENE_FORMATION_H

#include "ef_types.h"

/* Where a unit of a ground site drives: right, up and ahead of the first unit
 * (placement 0) or of the unit in front of it (1). */
typedef struct EF_PACKED ef_scene_formation_slot {
    int16_t offset[3];
    uint8_t placement;
} ef_scene_formation_slot;

EF_STATIC_ASSERT(ef_formation_offset_off, offsetof(ef_scene_formation_slot, offset) == 0);
EF_STATIC_ASSERT(ef_formation_placement_off, offsetof(ef_scene_formation_slot, placement) == 6);
EF_STATIC_ASSERT(ef_formation_slot_size, sizeof(ef_scene_formation_slot) == 7);

#endif
