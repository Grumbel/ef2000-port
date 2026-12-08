/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Deciding whether a computer-controlled aircraft fires a weapon. */

#include "ef_abi.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define FRAME_RATE 0x00127d92u
#define SHOOTER 0x001f71bcu         /* the attacking object */
#define SHOOTER_UNIT 0x001f71c8u    /* s16 unit index of the shooter */
#define TARGET_RANGE 0x001f7000u
#define TARGET_HEIGHT 0x001f7018u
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

double guest_fn_28b80(int16_t unit, uint32_t weapon); /* 0x28b80 AX/EDX -> ST0 */
#pragma aux guest_fn_28b80 modify [eax edx]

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

    if (EF_U16(FRAME_RATE) == 0u)
        return 0;
    if (random_below(25 / (int32_t)EF_U16(FRAME_RATE) + 1) != 0)
        return 0;
    record = WEAPON_TABLE + (uint32_t)weapon * WEAPON_SIZE;
    if ((double)EF_S32(record + WEAPON_MAX_RANGE) * EF_F64(RANGE_UNIT) < EF_F64(TARGET_RANGE))
        return 0;
    if ((double)EF_S16(record + WEAPON_MIN_RANGE) * EF_F64(RANGE_UNIT) > EF_F64(TARGET_RANGE))
        return 0;
    shooter = EF_U32(SHOOTER);
    if (filtered_object_has_link(EF_S16(shooter + OBJ_TARGET)) != 0u &&
        random_below(100) != 0 && weapon != WEAPON_GUN)
        return 0;
    shooter = EF_U32(SHOOTER);
    bearing = abs_double_b427c(unit_bearing_6a3e4((uint32_t)(int32_t)EF_S16(SHOOTER_UNIT),
                                                  (uint32_t)(int32_t)EF_S16(shooter + OBJ_TARGET)));
    if (is_dogfighter(EF_U8(EF_U32(SHOOTER) + OBJ_MODEL)) &&
        (weapon == WEAPON_SHORT_A || weapon == WEAPON_SHORT_B)) {
        if ((double)(random_below(50) + 51) * EF_F64(PERCENT) * EF_F64(DEGREES) < bearing)
            return 0;
        if ((double)(random_below(40) + 61) * EF_F64(PERCENT) * EF_F64(HEIGHT_UNIT) <
            EF_F64(TARGET_HEIGHT))
            return 0;
    } else {
        kind = EF_U8(record + WEAPON_KIND);
        if (kind == KIND_HEAT_SEEKER) {
            if ((double)((random_below(50) + 51) / 100) * EF_F64(DEGREES) < bearing)
                return 0;
            if (EF_F64(TARGET_HEIGHT) > EF_F64(LOW_TARGET_HEIGHT))
                return 0;
        } else if (kind == KIND_RADAR) {
            if (EF_U8(EF_U32(SHOOTER) + OBJ_EVADING) != 0u && random_below(5) != 0)
                return 0;
            if (EF_F64(TARGET_HEIGHT) > EF_F64(LOW_TARGET_HEIGHT))
                return 0;
        }
    }
    shooter = EF_U32(SHOOTER);
    if (EF_U16(shooter + OBJ_TARGET) == NO_TARGET)
        return 0;
    target = lookup_filtered_indexed_object(EF_S16(shooter + OBJ_TARGET));
    if (target != 0u && setup_line_query_28aa8(target, EF_U32(SHOOTER), weapon) != 0u)
        return 0;
    if (guest_fn_28b80(EF_S16(EF_U32(SHOOTER) + OBJ_UNIT), weapon) < EF_F64(TARGET_RANGE))
        return 0;
    return 1;
}
