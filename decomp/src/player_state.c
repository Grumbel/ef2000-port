/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define PLAYER_UNIT          EF_U32(0x001f71bcu)
#define PLAYER_SLOT          ((int16_t)EF_U16(0x001f71c8u))
#define UNIT_TYPES           EF_U32(0x0019bb58u)
#define UNIT_TYPE_SIZE       0xcau

#define UNIT_TYPE            0x28u   /* int16, index into the type table */
#define UNIT_KIND            0xe9u   /* byte, index into g_object_kind_modes */
#define UNIT_TARGET          0x146u  /* int16 object index */
#define UNIT_STATE           0x16cu  /* byte */
#define UNIT_AIRBORNE        0x18du  /* byte */

#define KIND_MODE_SIZE       0xe5u
#define KIND_MODE_FLAG_39    0x39u   /* byte flag: states 7 and 9 use the first handler */

#define TYPE_CLASS           0x1bu   /* byte */
#define TYPE_TARGET_TYPE     0xb9u   /* word */
#define TYPE_NO_TARGET_TYPE  0xbbu   /* byte */

enum {
    CLASS_RANDOM_0 = 0, CLASS_RANDOM_2 = 2, CLASS_RUN_770D4 = 5, CLASS_TARGET_TYPE = 9, CLASS_RANDOM_13 = 13
};

static ef_addr32 unit_type_6c488(ef_addr32 unit)
{
    return UNIT_TYPES + (uint32_t)(int32_t)(int16_t)EF_U16(unit + UNIT_TYPE) * UNIT_TYPE_SIZE;
}

static int kind_flag_39_6c488(ef_addr32 unit)
{
    return g_object_kind_modes[(uint32_t)EF_U8(unit + UNIT_KIND) * KIND_MODE_SIZE + KIND_MODE_FLAG_39] != 0u;
}

/* States 7 and 9 pick their handler by the kind mode's flag 0x39. */
static void run_state_7(ef_addr32 unit)
{
    if (kind_flag_39_6c488(unit))
        check_player_altitude_711f0();
    else
        update_player_departure_712e8();
}

static void run_state_9(ef_addr32 unit)
{
    if (kind_flag_39_6c488(unit))
        advance_state_7104c();
    else
        fly_runway_approach_7156c();
}

static int state_may_hand_over(void)
{
    uint8_t state = EF_U8(PLAYER_UNIT + UNIT_STATE);

    return state == 1u || state == 3u || state == 4u;
}

/* 0x6c488, 647 bytes, all registers preserved: run the player unit's state
 * handler. Airborne, states 7, 9, 10 and 11 have handlers and nothing else
 * follows. On the ground the unit is refreshed first and states 1..7, 9,
 * 15 and 16 dispatched; then, by the unit type's class, classes 0, 2 and
 * 13 hand over (0x6b344) when a random word is a multiple of 100, class 5
 * runs 0x770d4, and class 9 hands over when its configured target type
 * matches the target's while its byte 0xbb is clear; handing over needs states 1, 3, 4
 * and 0x6aeb4's consent. Finish by updating the current object's engagement. */
void step_player_unit_6c488(void)
{
    ef_addr32 unit = PLAYER_UNIT;
    ef_addr32 type;

    if (EF_U8(unit + UNIT_AIRBORNE) != 0u) {
        switch (EF_U8(unit + UNIT_STATE)) {
        case 7:
            run_state_7(unit);
            break;
        case 9:
            run_state_9(unit);
            break;
        case 10:
            reset_motion_limits_70698();
            break;
        case 11:
            steer_taxi_route_70a58();
            break;
        }
        return;
    }

    refresh_player_6c8e0();
    unit = PLAYER_UNIT;
    switch (EF_U8(unit + UNIT_STATE)) {
    case 1:
        update_chase_grid_view_6e59c();
        break;
    case 2:
        update_target_view_6f15c();
        break;
    case 3:
        aim_chase_camera_6f2bc();
        break;
    case 4:
        aim_camera_fixed_6f3e0();
        break;
    case 5:
        fly_to_target_waypoint_6f504();
        break;
    case 6:
        update_gun_mount_70278();
        break;
    case 7:
        run_state_7(unit);
        break;
    case 9:
        run_state_9(unit);
        break;
    case 15:
        (void)forward_object_level();
        break;
    case 16:
        place_link_point_70438();
        break;
    }

    switch (EF_U8(unit_type_6c488(PLAYER_UNIT) + TYPE_CLASS)) {
    case CLASS_RANDOM_0:
    case CLASS_RANDOM_2:
    case CLASS_RANDOM_13:
        if ((uint16_t)half_word_9c960() % 100u == 0u && state_may_hand_over() && guest_fn_6aeb4(PLAYER_SLOT))
            unit_owner_update_6b344((uint32_t)(int32_t)PLAYER_SLOT);
        break;
    case CLASS_RUN_770D4:
        update_linked_unit_slots_770d4(PLAYER_SLOT);
        break;
    case CLASS_TARGET_TYPE:
        if (state_may_hand_over() && guest_fn_6aeb4(PLAYER_SLOT)) {
            ef_addr32 target = lookup_filtered_indexed_object((int16_t)EF_U16(PLAYER_UNIT + UNIT_TARGET));

            type = unit_type_6c488(PLAYER_UNIT);
            if (EF_U8(type + TYPE_NO_TARGET_TYPE) == 0u
                && EF_U16(target + UNIT_TYPE) == EF_U16(type + TYPE_TARGET_TYPE))
                unit_owner_update_6b344((uint32_t)(int32_t)PLAYER_SLOT);
        }
        break;
    }
    update_current_object_engagement_6c710();
}

static double departure_pitch(double height)
{
    return (height * g_player_departure_pitch_height_factor *
        g_player_departure_pitch_height_gain + g_player_departure_pitch_bias_degrees) *
        g_player_departure_pitch_pi * g_player_departure_pitch_half_turn_scale;
}

/* 0x712e8, 641 bytes. Hold the departure height until the speed threshold,
 * then update pitch and report the transition to the next state. */
void update_player_departure_712e8(void)
{
    ef_motion_object *object = ef_guest_memory_ptr(g_current_object);

    if (object->flight_state != 0) {
        const ef_world_grid_cell *cell = ef_guest_memory_ptr(g_world_grid_base +
            (int32_t)object->world_grid_row * (int32_t)sizeof(ef_world_grid_cell));
        volatile double heading = sub_entry_value_81ec(cell->heading_entry, cell->heading_subentry);

        g_chase_distance = g_player_minimum_ground_speed_demand * g_player_departure_initial_demand_scale;
        g_chase_bank_target = 0.0;
        object = ef_guest_memory_ptr(g_current_object);
        object->flags |= 0x40u;
        compute_turn_rate_6eaf4(0u, 0u, 0u, 0u, 1.3);
        g_chase_pitch = 0.0;
        object = ef_guest_memory_ptr(g_current_object);
        if (g_chase_forward_speed > g_player_minimum_ground_speed_demand) {
            g_chase_distance = g_player_minimum_ground_speed_demand * g_player_departure_accelerated_demand_scale;
            g_chase_pitch = departure_pitch(object->position[2]);
            if (g_player_departure_reference_height * g_player_departure_release_height_scale >
                object->position[2])
                object->flight_state = 0;
        } else {
            object->position[2] = g_player_departure_reference_height;
        }
        damp_chase_bank_6e8d8(2.5);
        g_chase_heading = heading;
        store_scaled_angle_difference_6ebbc();
        return;
    }

    g_chase_bank_target = 0.0;
    compute_turn_rate_6eaf4(0u, 0u, 0u, 0u, 1.3);
    object = ef_guest_memory_ptr(g_current_object);
    g_chase_pitch = departure_pitch(object->position[2]);
    damp_chase_bank_6e8d8(2.5);
    object = ef_guest_memory_ptr(g_current_object);
    if ((object->flags & 0x40u) != 0 &&
        g_player_departure_reference_height - g_player_departure_clearance > object->position[2] &&
        (object->flags & 0x10u) == 0) {
        draw_object_entries_46168((uint32_t)(int32_t)(int16_t)g_grid_secondary_selector, 0x5bu, 0u, 0u, 0u);
        object = ef_guest_memory_ptr(g_current_object);
        object->flags &= (uint8_t)~0x40u;
    }
    if (!(object->position[2] >= g_player_departure_transition_height)) {
        transition_indexed_object_state((int16_t)g_grid_secondary_selector, 1u);
        g_chase_distance = g_chase_grid_distance;

        object = ef_guest_memory_ptr(g_current_object);
        if ((object->class_code == 0x20u || object->class_code == 0x21u) &&
            g_tactical_action_enabled != 0) {
            run_page_text_9e508(object->tactical_text_page, 0x29u);
            object = ef_guest_memory_ptr(g_current_object);
            if (g_world_grid_mode != 0 &&
                (object->network_player == g_world_grid_marker || object->network_player == 0xff))
                send_object_code_39((int16_t)(object->index_packed >> 16));
        }
    }
}

/* 0x770d4, 505 bytes. Check each linked unit and reassign invalid or
 * inactive links after dispatching the appropriate state events. */
void update_linked_unit_slots_770d4(int16_t unit_index)
{
    ef_addr32 unit_address = lookup_filtered_indexed_object(unit_index);
    const ef_linked_object *unit;
    ef_addr32 record_address;
    const ef_object_link_record *record;
    uint8_t count;
    uint8_t slot;

    if (unit_address == 0)
        return;

    unit = ef_guest_memory_ptr(unit_address);
    record_address = g_object_link_record_base +
        (uint32_t)unit->link_owner_slot * sizeof(ef_object_link_record);
    record = ef_guest_memory_ptr(record_address);
    count = g_object_link_profiles[record->profile].slot_count;
    for (slot = 0; slot < count; ++slot) {
        int16_t linked_index = EF_S16(record_address + offsetof(ef_object_link_record, slots) +
                                     (uint32_t)slot * sizeof(int16_t));
        ef_addr32 linked_address = lookup_filtered_indexed_object(linked_index);
        const ef_linked_object *linked;
        const ef_world_grid_cell *cell;

        if (linked_address == 0) {
            assign_slot_77088(unit_address, slot);
            continue;
        }
        linked = ef_guest_memory_ptr(linked_address);
        cell = ef_guest_memory_ptr(g_world_grid_base +
            (linked->grid_index_packed >> 16) * (int32_t)sizeof(ef_world_grid_cell));
        if (cell->reset_state != 1) {
            assign_slot_77088(unit_address, slot);
            continue;
        }
        if (linked->linked_state == 0)
            continue;

        if ((uint16_t)half_word_9c960() % 10u == 0u &&
            !(object_type_limit(linked_address) * g_linked_unit_limit_factor >= linked->current_limit)) {
            int16_t selected;

            dispatch_unit_event_46254((uint32_t)(int32_t)unit_index, linked_index, 0x4bu, 0u, 0u, 0u);
            dispatch_unit_event_46254((uint32_t)(int32_t)unit_index, linked_index, 0x46u, 0u, 0u, 0u);
            selected = (int16_t)(g_grid_secondary_selector >> 16);
            if (selected == linked->parent_identifier && linked->state == 0x0e &&
                !(g_gauge_fraction >= g_linked_unit_transition_gauge))
                transition_indexed_object_state(selected, 1u);
        }

        if (unit->state == 2)
            dispatch_unit_event_46254((uint32_t)(int32_t)unit_index, linked_index, 0x4cu, 0u, 0u, 0u);
        if (linked->state != 0x0e) {
            reset_unit_slot_775f0((uint32_t)(int32_t)unit_index, (uint32_t)(int32_t)linked_index);
            assign_slot_77088(unit_address, slot);
        }
    }
}
