/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/object_relation.h"

static const ef_object_relation_fields *current_engagement_object(void)
{
    return ef_guest_memory_ptr(g_current_object);
}

static const ef_world_grid_cell *engagement_grid_row(int16_t index)
{
    return ef_guest_memory_ptr(g_world_grid_base +
        (uint32_t)((int32_t)index * (int32_t)sizeof(ef_world_grid_cell)));
}

static int engagement_can_transition(uint8_t state)
{
    return state == 1 || state == 3;
}

static int16_t engagement_unit_index(void)
{
    return (int16_t)g_grid_secondary_selector;
}

/* 0x6c710, 463 bytes. Update the current object and its engagement state. */
void update_current_object_engagement_6c710(void)
{
    const ef_object_relation_fields *object;

    update_unit_engagement_29f54(engagement_unit_index());
    if (current_engagement_object()->state == 2)
        return;

    update_indexed_object_relation(engagement_unit_index());
    if (g_current_object_target != 0) {
        place_dummy_plane_73084(g_current_object_target);
        register_view_target_2479c(engagement_unit_index(), g_excluded_object_index, 0);
        object = current_engagement_object();
        if (engagement_can_transition(object->state)) {
            draw_object_entries_46168((uint32_t)(int32_t)engagement_unit_index(),
                                     0x2f, object->pending_slot, 0, 0);
            transition_indexed_object_state(engagement_unit_index(), 2);
            set_indexed_object_mode(engagement_unit_index(), 8);
        }
        return;
    }

    object = current_engagement_object();
    if (!(object->target_score > g_engagement_notice_threshold))
        return;

    draw_object_entries_46168((uint32_t)(int32_t)engagement_unit_index(),
                             0x2e, object->pending_slot, 0, 0);
    object = current_engagement_object();
    if (engagement_can_transition(object->state) &&
        object_kind_is_eligible(engagement_grid_row(object->grid_index)->object_type)) {
        uint8_t detail = engagement_grid_row(current_engagement_object()->grid_index)->detail_mode;
        if (detail != 0 && detail != 2 && detail != 13 &&
            !(current_engagement_object()->target_score > g_engagement_eligible_grid_threshold))
            return;
    } else {
        object = current_engagement_object();
        if (!(object->target_score > g_engagement_default_threshold) ||
            object->grid_index == g_active_grid_index)
            return;
    }
    transition_indexed_object_state(engagement_unit_index(), 2);
}
