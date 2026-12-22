/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The staged run of the current object against its target. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define CURRENT_INDEX EF_S16(0x001f71c8u) /* index of the current object */
#define RANGE EF_F64(0x001f70a0u)         /* range to the target */
#define WEIGHT EF_F64(0x001f7068u)
#define HEADING EF_F64(0x001f70f8u)
#define HEIGHT EF_F64(0x001f7088u)
#define SAVED_SLOT 0x0019b2d2u            /* word */

/* Object record fields. */
#define OBJECT_FLAGS 0x24u
#define OBJECT_GRID_CELL 0x28u
#define OBJECT_TARGET 0x43u
#define OBJECT_POSITION 0x49u
#define OBJECT_LEADER 0x146u
#define OBJECT_CLOSING 0x150u /* double */
#define OBJECT_SLOT 0x158u
#define OBJECT_HEADING 0x162u /* double */
#define OBJECT_MODE 0x16du
#define OBJECT_STAGE 0x16eu

static uint16_t grid_key(ef_addr32 object)
{
    return EF_U16(g_world_grid_base + 0xcau * (uint32_t)(int32_t)EF_S16(object + OBJECT_GRID_CELL) + 0x15u);
}

static void dispatch_event(uint32_t kind)
{
    dispatch_unit_event_46254((uint32_t)(int32_t)CURRENT_INDEX, EF_S16(g_current_object + OBJECT_TARGET), kind, 0u,
                              0u, 0u);
}

/* 0x25c98, 1156 bytes. Advance the current object's run against its target
 * (+0x43) by stage (+0x16e); SIDE (AL) picks the break direction. A target
 * that is not the selected object (0x1f71ca), not the matching partner
 * mode (7 against 6, 6 against 7) or flagged 2, 4 or 8 drops the mode
 * (0x2546c). Stage 1 announces the run (event 0x1e for side 1, else 0x1f)
 * and drops the mode when the leader (+0x146) is gone or shares the grid
 * key without 0x6aeb4. Stage 2 views the leader, sets the camera distance
 * 0x1f7100 and keeps the heading; it advances on a closing rate above 0.01
 * (twice above 0.05, once on a relation). Stage 3 eases the view weight
 * with the distance, turns the heading by +-0.2 pi, clamps the height to
 * 200 below 0x1284d4, starts the camera (0x6ebe0) and, beyond the range
 * 0x1f7000, saves the slot and raises event 0x22. Stage 4 restores the slot
 * and, once the closing rate is negative, takes over the target's leader
 * when that one is usable before dropping the mode. */
void run_attack_stage_25c98(uint8_t side)
{
    ef_addr32 target;
    ef_addr32 leader;
    ef_addr32 other;
    double limit;
    uint8_t flags;

    register_view_target_2479c(CURRENT_INDEX, EF_S16(g_current_object + OBJECT_LEADER), 0u);
    target = lookup_filtered_indexed_object(EF_S16(g_current_object + OBJECT_TARGET));
    if (target == 0u)
        return;
    if ((uint16_t)g_watched_unit != EF_U16(g_current_object + OBJECT_TARGET)) {
        if ((EF_U8(g_current_object + OBJECT_MODE) == 7u && EF_U8(target + OBJECT_MODE) != 6u) ||
            (EF_U8(g_current_object + OBJECT_MODE) == 6u && EF_U8(target + OBJECT_MODE) != 7u) ||
            (EF_U8(target + OBJECT_FLAGS) & 0x0eu) != 0u)
            update_current_mode_2546c();
    }

    switch (EF_U8(g_current_object + OBJECT_STAGE)) {
    case 1:
        dispatch_event(side == 1u ? 0x1eu : 0x1fu);
        leader = lookup_filtered_indexed_object(EF_S16(g_current_object + OBJECT_LEADER));
        if (leader == 0u && choose_fighter_target_6aeb4(CURRENT_INDEX) == 0u)
            update_current_mode_2546c();
        if (leader != 0u && grid_key(leader) == grid_key(g_current_object) && choose_fighter_target_6aeb4(CURRENT_INDEX) == 0u)
            update_current_mode_2546c();
        EF_U8(g_current_object + OBJECT_STAGE)++;
        break;
    case 2:
        select_view_object_24e58((uint32_t)(int32_t)EF_S16(g_current_object + OBJECT_LEADER));
        g_chase_distance = (RANGE * 12.0 * 1e-05 + 0.995) * EF_F64(0x001f6fe0u);
        EF_U32(g_current_object + OBJECT_HEADING) = EF_U32(0x001f70f8u);
        EF_U32(g_current_object + OBJECT_HEADING + 4u) = EF_U32(0x001f70fcu);
        if (!(EF_F64(g_current_object + OBJECT_CLOSING) > 0.01))
            break;
        if (check_current_object_relation() != 0u)
            EF_U8(g_current_object + OBJECT_STAGE)++;
        if (EF_F64(g_current_object + OBJECT_CLOSING) > 0.05)
            EF_U8(g_current_object + OBJECT_STAGE)++;
        break;
    case 3:
        WEIGHT = guest_fn_dcb96_x(-distance_2d_b415c(g_current_object + OBJECT_POSITION, 0x001f7020u) * 0.0025);
        HEADING = EF_F64(g_current_object + OBJECT_HEADING);
        if (side == 1u)
            HEADING += 0.6283185307200001;
        if (side == 0u)
            HEADING += -0.6283185307200001;
        HEADING = wrap_angle_b42f0(HEADING);
        EF_U32(0x001f7088u) = EF_U32(0x001f7030u);
        EF_U32(0x001f708cu) = EF_U32(0x001f7034u);
        limit = g_pursuit_ground_height + -200.0;
        if (HEIGHT > limit)
            HEIGHT = limit;
        g_chase_shake = EF_F64(0x001f7058u) * 3.0 + g_pursuit_relative_turn + 1.0;
        if (0.0 > g_chase_shake)
            g_chase_shake = 3.0;
        update_camera_pitch_6ebe0(2.5, 1.3, 0.0, 0.0, RANGE);
        guest_fn_24f24_x();
        if (check_current_object_relation() != 0u)
            sync_current_object_slot();
        if (!(indexed_object_distance(CURRENT_INDEX, EF_S16(g_current_object + OBJECT_TARGET)) > g_target_route_range))
            break;
        EF_U16(SAVED_SLOT) = EF_U16(g_current_object + OBJECT_SLOT);
        dispatch_event(0x22u);
        EF_U8(g_current_object + OBJECT_STAGE)++;
        break;
    case 4:
        select_view_object_24e58((uint32_t)(int32_t)EF_S16(g_current_object + OBJECT_LEADER));
        EF_U16(g_current_object + OBJECT_SLOT) = EF_U16(SAVED_SLOT);
        if (check_current_object_relation() != 0u)
            sync_current_object_slot();
        if (!(0.0 > EF_F64(g_current_object + OBJECT_CLOSING)))
            break;
        target = lookup_filtered_indexed_object(EF_S16(g_current_object + OBJECT_TARGET));
        if (target == 0u)
            break;
        other = lookup_filtered_indexed_object(EF_S16(target + OBJECT_LEADER));
        if (other == 0u)
            break;
        flags = EF_U8(other + OBJECT_FLAGS);
        if ((flags & 0x0cu) == 0u &&
            ((flags & 0x02u) == 0u || object_uses_secondary_grid(EF_S16(other + 0x16u)) != 0u))
            EF_U16(g_current_object + OBJECT_LEADER) = EF_U16(target + OBJECT_LEADER);
        update_current_mode_2546c();
        break;
    }
}
