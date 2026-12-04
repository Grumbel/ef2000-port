/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_STRUCTS_OBJECT_RELATION_H
#define EF_STRUCTS_OBJECT_RELATION_H

#include "ef_types.h"

/* Fields used by indexed object relation and engagement updates. */
typedef struct EF_PACKED ef_object_relation_fields {
    uint8_t unknown_000[0x24];
    uint8_t flags;           /* +0x24 */
    uint8_t unknown_025[3];
    int16_t grid_index;       /* +0x28 */
    uint8_t unknown_02a[0x11c];
    uint16_t active_slot;     /* +0x146 */
    uint8_t unknown_148[0x10];
    uint16_t pending_slot;    /* +0x158 */
    double target_score;     /* +0x15a */
    uint8_t unknown_162[8];
    int16_t scene_reference; /* +0x16a */
    uint8_t state;           /* +0x16c */
} ef_object_relation_fields;

EF_STATIC_ASSERT(ef_relation_flags_off, offsetof(ef_object_relation_fields, flags) == 0x24);
EF_STATIC_ASSERT(ef_relation_scene_ref_off, offsetof(ef_object_relation_fields, scene_reference) == 0x16a);
EF_STATIC_ASSERT(ef_relation_active_off,
                 offsetof(ef_object_relation_fields, active_slot) == 0x146);
EF_STATIC_ASSERT(ef_relation_pending_off,
                 offsetof(ef_object_relation_fields, pending_slot) == 0x158);

EF_STATIC_ASSERT(ef_relation_grid_off, offsetof(ef_object_relation_fields, grid_index) == 0x28);
EF_STATIC_ASSERT(ef_relation_target_score_off, offsetof(ef_object_relation_fields, target_score) == 0x15a);
EF_STATIC_ASSERT(ef_relation_state_off, offsetof(ef_object_relation_fields, state) == 0x16c);

#endif
