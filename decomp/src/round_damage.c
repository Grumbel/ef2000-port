/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Damage a unit hit by a weapon round. */

#include "ef_abi.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define CURRENT_INDEX EF_U16(0x001f71cau) /* high word of 0x1f71c8 */
#define LOCAL_SIDE EF_U8(0x001a666bu)
#define NETWORK_GAME EF_U8(0x00127da9u)
#define NETWORK_HOST EF_U8(0x00127da8u)
#define SIDE_HITS 0x001a6378u /* words per side */
#define SIDE_COUNT 8u

#define ROUND_TYPE 0x18u  /* byte, weapon type */
#define ROUND_OWNER 0x4bu /* the firing object */

#define OBJECT_UNIT 0x16u     /* word, unit index */
#define OBJECT_POSITION 0x49u /* three doubles */
#define OBJECT_TYPE 0xe9u

/* Weapon type records of 0x91 bytes at 0x12bc94. */
#define WEAPON(type) (0x0012bc94u + (uint32_t)(type) * 0x91u)
#define WEAPON_CLASS 0x00u /* byte */
#define WEAPON_MASS 0x05u  /* double */
#define CLASS_BOMB 3u

#define TFX_GUN 0x1bu /* tfx2 weapon type of the gun */
#define FEET_PER_UNIT 2.4384 /* 8 ft in metres */
#define MASS_LIMIT 200
#define BOMB_DAMAGE 100u
#define DAMAGE_CRIPPLE 0x4cu
#define DAMAGE_HEAVY 0x50u
#define DAMAGE_LIGHT 3u
#define SOUND_HIT 0x34

static uint16_t random_word(void)
{
	return (uint16_t)half_word_9c960();
}

/* 0x8e940, 924 bytes. A round ROUND (EDX) hit the unit INDEX (AX) at the
 * world point (X (stack), Y (EBX), Z (ECX)) in 24.8 fixed point. Hits on the
 * player's own unit count against the local side in a network game. The hit
 * offset from the unit's centre and the round's impulse (its speed along its
 * forward axis, halved or quartered for bombs, times its mass capped at 200)
 * go to 0x748f4 with a damage value: 100 for bombs, else the table value for
 * the unit and weapon type, re-rolled for gun hits (from the network host's
 * roll, rare cripple hits on units of the secondary grid, light hits or
 * scattered damage of 8..13 by other gunners, and hits not by the gunner of
 * record mostly ignored) and with a 60% chance of heavy damage for 100 and
 * more. */
void hit_unit_with_round_8e940(int16_t index, ef_addr32 round, int32_t y, int32_t z, int32_t x)
{
	ef_addr32 object;
	double matrix[9];
	double offset[3];
	double impulse[3];
	double yaw;
	double pitch;
	double speed;
	double scale;
	uint16_t mass;
	uint8_t divisor;
	uint8_t gun;
	uint8_t damage;

	object = lookup_filtered_indexed_object(index);
	if (object == 0u || round == 0u)
		return;
	gun = (uint8_t)tfx2_weapon_type_8ac64(EF_U8(round + ROUND_TYPE));
	if (EF_U16(object + OBJECT_UNIT) == CURRENT_INDEX && LOCAL_SIDE < SIDE_COUNT && NETWORK_GAME != 0u) {
		EF_U16(SIDE_HITS + (uint32_t)LOCAL_SIDE * 2u)++;
		send_owner_summary_56a4c();
	}

	offset[0] = (double)x * FEET_PER_UNIT * 0.00390625;
	offset[1] = (double)y * FEET_PER_UNIT * 0.00390625;
	offset[2] = (double)z * FEET_PER_UNIT * 0.00390625;
	sub_vectors_doubles((ef_addr32)(uintptr_t)offset, object + OBJECT_POSITION, (ef_addr32)(uintptr_t)offset);
	transform_signed_angle_pair(round, (ef_addr32)(uintptr_t)&pitch, (ef_addr32)(uintptr_t)&yaw);
	build_rotation_matrix_e9cd8((ef_addr32)(uintptr_t)matrix, yaw, pitch, 0.0);
	convert_scene_scalar(round, (ef_addr32)(uintptr_t)&speed);

	divisor = EF_U8(WEAPON(EF_U8(round + ROUND_TYPE)) + WEAPON_CLASS) == CLASS_BOMB ? 4u : 2u;
	mass = (uint16_t)(int32_t)truncate_9d72c(EF_F64(WEAPON(EF_U8(round + ROUND_TYPE)) + WEAPON_MASS));
	if ((int16_t)mass > MASS_LIMIT)
		mass = MASS_LIMIT;
	scale = speed / (double)(int16_t)divisor;
	impulse[0] = scale * matrix[0] * (double)(int16_t)mass;
	impulse[1] = scale * matrix[3] * (double)(int16_t)mass;
	impulse[2] = scale * matrix[6] * (double)(int16_t)mass;

	if (EF_U8(WEAPON(EF_U8(round + ROUND_TYPE)) + WEAPON_CLASS) == CLASS_BOMB)
		damage = BOMB_DAMAGE;
	else
		damage = (uint8_t)lookup_mapped_code_bbdc4(0u, EF_U8(object + OBJECT_TYPE), gun);

	if (NETWORK_HOST != 0u && gun == TFX_GUN) {
		damage = (uint8_t)((uint32_t)random_word() % damage + damage);
	} else if (object_uses_secondary_grid(index) != 0u) {
		if (gun != TFX_GUN && damage == BOMB_DAMAGE && random_word() % 5u < 1u)
			damage = DAMAGE_CRIPPLE;
		if (gun == TFX_GUN && indexed_object_is_canonical(EF_U32(round + ROUND_OWNER)) != 0u) {
			if ((uint16_t)index == CURRENT_INDEX)
				claim_ui_slot_801e4(SOUND_HIT, 1u, 0u);
			if (random_word() % 20u > 7u)
				damage = DAMAGE_LIGHT;
		}
	} else if (gun == TFX_GUN && random_word() % 20u > 10u) {
		damage = DAMAGE_LIGHT;
	}

	if (gun == TFX_GUN && indexed_object_is_canonical(EF_U32(round + ROUND_OWNER)) == 0u) {
		if (random_word() % 50u != 0u)
			return;
		if ((uint16_t)index == CURRENT_INDEX)
			claim_ui_slot_801e4(SOUND_HIT, 1u, 0u);
		damage = (uint8_t)(random_word() % 6u + 8u);
	}
	if (damage >= BOMB_DAMAGE && gun != TFX_GUN && random_word() % 10u < 6u)
		damage = DAMAGE_HEAVY;
	send_or_defer_748f4(index, (uint32_t)(uintptr_t)offset, (uint32_t)(uintptr_t)impulse, damage);
}
