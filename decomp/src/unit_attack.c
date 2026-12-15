/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* One attack attempt of a unit against its current target. */

#include "ef_abi.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define PLAYER_OBJECT_ID 0x001f71cau
#define PLAYER_DAMAGE 0x001a3100u
#define PLAYER_HEALTH 0x001a30d0u
#define HEALTH_BIAS 0x001824a4u
#define SKILL_INDEX 0x001264e2u
#define SKILL_TABLE 0x001264e3u /* 5-byte rows: air, ground ... */
#define SKILL_SCALE 0x001824bcu
#define AIR_SCALE 0x001824b4u
#define GROUND_SCALE 0x001824acu
#define CURRENT_SCREEN 0x0041f833u
#define OBJECT_TARGET 0x1cu
#define OBJECT_SHOTS 0x1dau
#define TARGET_KIND 0x18u
#define KIND_AIRCRAFT 0x13u
#define MAX_RANGE 0x002b40d5
#define OUT_OF_AMMO_SOUND 0x43u
#define COCKPIT_SCREEN 0x70u

/* fistp of an already truncated value. */
static int32_t store_integer(double x);
#pragma aux store_integer = "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [eax] modify exact [eax]
#ifdef EF_DECOMP_NATIVE
static int32_t store_integer(double x)
{
    return (int32_t)__builtin_rint(x);
}
#endif

/* 0x00029b14, 699 bytes. Fire one shot of the unit INDEX at its target.
 * Without a target the shot is wasted (the cockpit plays sound 0x43 when
 * out of ammunition). A target beyond 0x2b40d5 on the larger axis misses.
 * Otherwise the hit chance in percent is 1 + the angle between the line
 * of sight and the unit's heading, scaled by the skill table (0x1264e3)
 * and a health factor for the player's unit, or by a fixed factor for
 * units without the secondary grid, clamped to 0..100 and passed to
 * 0x886d0. Each shot fired uses one round. */
void unit_attack_tick_29b14(int32_t index)
{
    double line_of_sight[3];
    double normalized[3];
    double heading[3];
    double unit_position[3];
    double target_position[3];
    double pitch;
    double yaw;
    double angle;
    double factor;
    double chance;
    ef_addr32 object;
    ef_addr32 target;
    int16_t percent;
    uint8_t skill;

    object = lookup_filtered_indexed_object((int16_t)index);
    if (object == 0u)
        return;
    if ((int16_t)index == EF_S16(PLAYER_OBJECT_ID)) {
        if ((EF_U32(PLAYER_DAMAGE + 4u) & 0x7fffffffu) != 0u || EF_U32(PLAYER_DAMAGE) != 0u)
            factor = 0.5;
        else
            factor = 1.0 - EF_F64(PLAYER_HEALTH) + EF_F64(HEALTH_BIAS);
    } else {
        factor = 1.0;
    }
    target = EF_U32(object + OBJECT_TARGET);
    if (target == 0u) {
        if (EF_U16(object + OBJECT_SHOTS) != 0u) {
            unit_event_886d0(object, 0u);
            EF_U16(object + OBJECT_SHOTS)--;
        } else if (EF_U8(CURRENT_SCREEN) == COCKPIT_SCREEN) {
            trigger_sound_8160c(OUT_OF_AMMO_SOUND);
        }
        return;
    }
    if (EF_U16(object + OBJECT_SHOTS) == 0u)
        return;
    if ((int32_t)abs_cf94a(EF_S32(target) - EF_S32(object)) >
        (int32_t)abs_cf94a(EF_S32(target + 8u) - EF_S32(object + 8u))) {
        if ((int32_t)abs_cf94a(EF_S32(target) - EF_S32(object)) > MAX_RANGE) {
            unit_event_886d0(object, 0u);
            return;
        }
    } else if ((int32_t)abs_cf94a(EF_S32(target + 8u) - EF_S32(object + 8u)) > MAX_RANGE) {
        unit_event_886d0(object, 0u);
        return;
    }
    convert_navigation_vector(object, ef_guest_address(unit_position));
    convert_scene_vector(target, ef_guest_address(target_position));
    scaled_rotation_29adc(object, ef_guest_address(&pitch), ef_guest_address(&yaw));
    subtract_scene_vectors(ef_guest_address(line_of_sight), ef_guest_address(target_position),
                           ef_guest_address(unit_position));
    normalize_vector_b4424(ef_guest_address(normalized), ef_guest_address(line_of_sight));
    direction_vector_88fb4(ef_guest_address(heading), 0u, 0u, 0u, yaw, pitch);
    angle = angle_between_88ff8(ef_guest_address(line_of_sight), ef_guest_address(heading));
    if (object_uses_secondary_grid((int16_t)index) != 0u) {
        if (EF_U8(target + TARGET_KIND) == KIND_AIRCRAFT)
            skill = EF_U8(SKILL_TABLE + (uint32_t)EF_U8(SKILL_INDEX) * 5u);
        else
            skill = EF_U8(SKILL_TABLE + 1u + (uint32_t)EF_U8(SKILL_INDEX) * 5u);
        chance = (double)(int16_t)skill * EF_F64(SKILL_SCALE) * factor * angle;
    } else if (EF_U8(target + TARGET_KIND) == KIND_AIRCRAFT) {
        chance = angle * EF_F64(AIR_SCALE);
    } else {
        chance = angle * EF_F64(GROUND_SCALE);
    }
    percent = (int16_t)store_integer(truncate_9d72c(chance + 1.0));
    if (percent < 0)
        percent = 0;
    if (percent > 100)
        percent = 100;
    unit_event_886d0(object, (uint32_t)(int32_t)percent);
    EF_U16(object + OBJECT_SHOTS)--;
}
