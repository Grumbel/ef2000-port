/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Deciding whether a computer-controlled aircraft fires a weapon. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define RANGE_UNIT 0x00182414u
#define LOW_TARGET_HEIGHT 0x0018241cu
#define DEGREES 0x00182424u
#define PERCENT 0x0018242cu
#define HEIGHT_UNIT 0x00182434u

#define WEAPON_TABLE 0x0012bc97u
#define WEAPON_SIZE 0x91u
#define WEAPON_KIND 0x00u
#define WEAPON_MIN_RANGE 0x0au      /* s16 */
#define WEAPON_MAX_RANGE 0x0cu      /* s32 */

#define OBJ_UNIT 0x16u
#define OBJ_MODEL 0xe9u
#define OBJ_EVADING 0x13fu
#define OBJ_TARGET 0x146u           /* s16, 0xff none */
#define NO_TARGET 0xffu

#define KIND_HEAT_SEEKER 1u
#define KIND_RADAR 2u
#define WEAPON_GUN 1u
#define WEAPON_SHORT_A 3u
#define WEAPON_SHORT_B 0x13u


static int32_t random_below(int32_t limit)
{
    return (int32_t)(uint16_t)guest_random_word() % limit;
}

/* Models that only get the close-range dogfight test. */
static int is_dogfighter(uint8_t model)
{
    return model == 0u || model == 3u || model == 0xeu || model == 9u || model == 0xbu ||
           model == 0xau;
}

/* 0x00028ed8, 803 bytes. Return 1 when the shooter should fire WEAPON
 * now: a random draw paced to about four times a second, the target
 * range inside the weapon's limits, a random hold-off when the target
 * is linked, then a bearing and height test that depends on the
 * shooter's model and the weapon kind, a clear line to the target and
 * finally the weapon's own reach. */
uint8_t should_fire_weapon_28ed8(uint8_t weapon)
{
    ef_addr32 shooter;
    ef_addr32 record;
    ef_addr32 target;
    double bearing;
    uint8_t kind;

    if (g_simulation_tick_step == 0u)
        return 0;
    if (random_below(25 / (int32_t)g_simulation_tick_step + 1) != 0)
        return 0;
    record = WEAPON_TABLE + (uint32_t)weapon * WEAPON_SIZE;
    if ((double)EF_S32(record + WEAPON_MAX_RANGE) * EF_F64(RANGE_UNIT) < g_target_route_range)
        return 0;
    if ((double)EF_S16(record + WEAPON_MIN_RANGE) * EF_F64(RANGE_UNIT) > g_target_route_range)
        return 0;
    shooter = g_current_object;
    if (filtered_object_has_link(EF_S16(shooter + OBJ_TARGET)) != 0u &&
        random_below(100) != 0 && weapon != WEAPON_GUN)
        return 0;
    shooter = g_current_object;
    bearing = abs_double_b427c(unit_bearing_6a3e4((uint32_t)(int32_t)g_current_unit_index,
                                                  (uint32_t)(int32_t)EF_S16(shooter + OBJ_TARGET)));
    if (is_dogfighter(EF_U8(g_current_object + OBJ_MODEL)) &&
        (weapon == WEAPON_SHORT_A || weapon == WEAPON_SHORT_B)) {
        if ((double)(random_below(50) + 51) * EF_F64(PERCENT) * EF_F64(DEGREES) < bearing)
            return 0;
        if ((double)(random_below(40) + 61) * EF_F64(PERCENT) * EF_F64(HEIGHT_UNIT) <
            g_tactical_target_angle)
            return 0;
    } else {
        kind = EF_U8(record + WEAPON_KIND);
        if (kind == KIND_HEAT_SEEKER) {
            if ((double)((random_below(50) + 51) / 100) * EF_F64(DEGREES) < bearing)
                return 0;
            if (g_tactical_target_angle > EF_F64(LOW_TARGET_HEIGHT))
                return 0;
        } else if (kind == KIND_RADAR) {
            if (EF_U8(g_current_object + OBJ_EVADING) != 0u && random_below(5) != 0)
                return 0;
            if (g_tactical_target_angle > EF_F64(LOW_TARGET_HEIGHT))
                return 0;
        }
    }
    shooter = g_current_object;
    if (EF_U16(shooter + OBJ_TARGET) == NO_TARGET)
        return 0;
    target = lookup_filtered_indexed_object(EF_S16(shooter + OBJ_TARGET));
    if (target != 0u && setup_line_query_28aa8(target, g_current_object, weapon) != 0u)
        return 0;
    if (weapon_effective_range_28b80(EF_S16(g_current_object + OBJ_UNIT), (int16_t)weapon) < g_target_route_range)
        return 0;
    return 1;
}
