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
        guest_fn_712e8();
}

static void run_state_9(ef_addr32 unit)
{
    if (kind_flag_39_6c488(unit))
        advance_state_7104c();
    else
        guest_fn_7156c();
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
            guest_fn_70a58();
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
        guest_fn_770d4(PLAYER_SLOT);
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
