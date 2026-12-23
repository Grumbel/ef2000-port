/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Advancing the AI mode (+0x16d) of the current object. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* Object record fields. */
#define OBJECT_ROLE 0x2au      /* byte, 0 or 2 may engage */
#define OBJECT_GRID_CELL 0x28u /* int16 at the high half of +0x26 */
#define OBJECT_TARGET 0x43u    /* int16 at the high half of +0x41 */
#define OBJECT_POSITION 0x49u  /* three doubles */
#define OBJECT_ALTITUDE 0x59u  /* double */
#define OBJECT_LEADER 0x146u   /* int16 at the high half of +0x144 */
#define OBJECT_DAMAGE 0x15au   /* double */
#define OBJECT_MODE 0x16du     /* byte */

/* The original's fcomp/jne equality: an unordered (NaN) VALUE counts as
 * equal. A plain == against a constant becomes an integer bit compare. */
static int x87_equals(double value, double constant)
{
    volatile double other = constant;

    return value == other;
}

static uint8_t grid_byte(ef_addr32 object, uint32_t field)
{
    return EF_FLIGHT_GROUP(EF_S16(object + OBJECT_GRID_CELL))->name[field - 1];
}

static void dispatch_event(uint32_t kind)
{
    dispatch_unit_event_46254((uint32_t)(int32_t)g_current_unit_index, EF_S16(g_current_object + OBJECT_TARGET), kind, 0u,
                              0u, 0u);
}

/* True when the leader exists and the two positions agree (0x7b08c). */
static int leader_reached(void)
{
    ef_addr32 leader = lookup_filtered_indexed_object(EF_S16(g_current_object + OBJECT_LEADER));

    return leader != 0u &&
           (uint8_t)store_scaled_vectors_7b08c(g_current_object + OBJECT_POSITION, leader + OBJECT_POSITION) != 0u;
}

/* 0x239ac, 1128 bytes. Update the current object's mode. With a target
 * (0x1f71c0) it is placed (0x73084), registered as viewed and, closer than
 * 6000 to the excluded object, switched to mode 8; without one a missing
 * or hidden (flags 4/8) leader drops the mode (0x2546c). An idle (mode 0)
 * object of role 0 or 2 between 6000 and 40000 from its target, within
 * 2000 of it, starts an attack event (0x15/0x16 when its grid cell allows
 * it and two coin tosses say so, else mode 6/7 with event 0x17/0x18).
 * Then the mode advances: 0 -> 1 under 10000; 1 -> 0 at the leader, else
 * -> 2 for an eligible kind when the speed/turn ratio allows the climb;
 * 2 -> 0 at the leader, on a steep climb or beyond 8000; 3..7 -> 0;
 * 8 -> 2 when the target is gone or flagged (+0x42). A damage
 * level above 0.6 raises event 0x10 while the double at 0x1f6fe8 is 5. */
void update_object_mode_239ac(void)
{
    ef_addr32 target = g_current_object_target;
    ef_addr32 leader;
    uint8_t role;
    uint8_t kind;
    double ratio;

    if (EF_U8(g_current_object + OBJECT_MODE) != 8u) {
        if (target != 0u) {
            place_dummy_plane_73084(target);
            set_pursuit_geometry_2479c(g_current_unit_index, g_excluded_object_index, 3u);
            if (indexed_object_distance(g_current_unit_index, g_excluded_object_index) < 6000.0 &&
                lookup_indexed_object(g_excluded_object_index) != 0u)
                set_indexed_object_mode(g_current_unit_index, 8u);
        } else if (EF_U16(g_current_object + OBJECT_LEADER) == 0xffu) {
            update_current_mode_2546c();
        } else {
            leader = lookup_filtered_indexed_object(EF_S16(g_current_object + OBJECT_LEADER));
            if (leader != 0u && (EF_U8(leader + 0x24u) & 0x0cu) != 0u)
                update_current_mode_2546c();
        }

        role = EF_U8(g_current_object + OBJECT_ROLE);
        if ((role == 0u || role == 2u) && EF_U8(g_current_object + OBJECT_MODE) == 0u && g_ai_target_range > 6000.0 &&
            g_ai_target_range < 40000.0 && lookup_filtered_indexed_object(EF_S16(g_current_object + OBJECT_TARGET)) != 0u &&
            indexed_object_distance(g_current_unit_index, EF_S16(g_current_object + OBJECT_TARGET)) < 2000.0) {
            if (grid_byte(g_current_object, 0x1bu) != 0u && (uint16_t)half_word_9c960() % 2u == 0u) {
                dispatch_event((uint16_t)half_word_9c960() % 2u == 0u ? 0x15u : 0x16u);
            } else if ((uint16_t)half_word_9c960() % 4u == 0u) {
                set_indexed_object_mode(g_current_unit_index, 6u);
                dispatch_event(0x17u);
            } else {
                set_indexed_object_mode(g_current_unit_index, 7u);
                dispatch_event(0x18u);
            }
        }
    }

    switch (EF_U8(g_current_object + OBJECT_MODE)) {
    case 0:
        if (g_ai_target_range < 10000.0)
            set_indexed_object_mode(g_current_unit_index, 1u);
        break;
    case 1:
        leader = lookup_filtered_indexed_object(EF_S16(g_current_object + OBJECT_LEADER));
        if (leader == 0u)
            break;
        if ((uint8_t)store_scaled_vectors_7b08c(g_current_object + OBJECT_POSITION, leader + OBJECT_POSITION) != 0u) {
            set_indexed_object_mode(g_current_unit_index, 0u);
            break;
        }
        if (g_ai_pitch_rate_limit == 0.0)
            break;
        ratio = g_ai_speed / g_ai_pitch_rate_limit;
        if (g_ai_target_range < 6000.0 && ratio * -3.0 > EF_F64(g_current_object + OBJECT_ALTITUDE) - g_ai_ground_ahead) {
            kind = grid_byte(g_current_object, 0x19u);
            if (object_kind_is_eligible(kind) != 0u && kind != 0x16u)
                set_indexed_object_mode(g_current_unit_index, 2u);
        }
        break;
    case 2:
        if (leader_reached())
            set_indexed_object_mode(g_current_unit_index, 0u);
        if (g_ai_pitch_rate_limit == 0.0)
            break;
        ratio = g_ai_speed / g_ai_pitch_rate_limit;
        if (ratio * 2.0 > g_ai_ground_ahead - EF_F64(g_current_object + OBJECT_ALTITUDE) || g_ai_target_range > 8000.0)
            set_indexed_object_mode(g_current_unit_index, 0u);
        break;
    case 8:
        target = g_current_object_target;
        if (target == 0u || EF_U8(target + 0x42u) != 0u)
            set_indexed_object_mode(g_current_unit_index, 2u);
        break;
    default:
        set_indexed_object_mode(g_current_unit_index, 0u);
        break;
    }

    if (x87_equals(g_pursuit_flight_state, 5.0) && EF_F64(g_current_object + OBJECT_DAMAGE) > 0.6)
        dispatch_event(0x10u);
}

/* 0xcbfa0, 79 bytes. Default range of an object: 400 for kinds 1 and 3, else 300. */
int32_t default_range_cbfa0(ef_addr32 object)
{
    uint8_t kind = EF_U8(object + 0xbu);

    if (kind == 1 || kind == 3)
        return 400;
    return 300;
}
