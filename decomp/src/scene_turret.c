/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The weapon parts of a scene object (a gun or launcher on a ship or
 * ground site): choosing a target, aiming and firing. */

#include "ef_abi.h"
#include "ef_mem.h"

#define FRAME_STEP EF_U16(0x00127d92u)
#define NETWORK_HOST EF_U8(0x00127da8u)
#define NETWORK_GAME EF_U8(0x00127da9u)
#define SKILL EF_U8(0x001264e2u)
#define RARE_FRAME EF_U8(0x001251acu) /* set on about one frame in twenty */
#define WEAPON_RANGE(kind) EF_S32(0x0012bca3u + (uint32_t)(kind) * 0x91u)

/* Scene node fields. */
#define NODE_X 0x00u
#define NODE_Y 0x04u
#define NODE_Z 0x08u
#define NODE_PITCH 0x0cu /* word */
#define NODE_YAW 0x0eu   /* word */
#define NODE_ROLL 0x10u  /* word */
#define NODE_ID 0x16u    /* word */
#define NODE_PARTS 0x48u /* pointer to 0x44-byte part records */
#define PART_SIZE 0x44u

/* Part fields. */
#define PART_X 0x00u
#define PART_Y 0x04u
#define PART_Z 0x08u
#define PART_AIM 0x0cu       /* elevation word, then heading word */
#define PART_HEADING 0x0eu
#define PART_FLAGS 0x16u
#define PART_TIMER 0x18u     /* byte, frames since the last action */
#define PART_KIND 0x19u      /* byte, weapon type */
#define PART_FIXED 0x1bu     /* byte, keep the aimed heading */
#define PART_ROUNDS 0x1cu    /* word */
#define PART_MIN_AIM 0x22u   /* word */
#define PART_MAX_AIM 0x24u   /* word */
#define PART_REST 0x26u      /* word, heading of a fixed part */
#define PART_MOUNT 0x28u     /* three int32 offsets from the node */
#define PART_TARGET 0x42u    /* word, unit index; 0xff for none */
#define FLAG_FIRED 0x04u
#define NO_TARGET 0xff

/* Kind 1 is the long-range missile; it leads its target. */
#define KIND_MISSILE 1u

/* The unit fields used here. */
#define UNIT_FLAGS 0x24u    /* byte */
#define UNIT_ID 0x16u       /* word */
#define UNIT_ROUND 0x1cu    /* int32, a round already aimed at it */
#define UNIT_SHADOW 0x49u
#define FLAG_DYING 0x04u
#define FLAG_DEAD 0x08u

#define GRID_TO_FEET 2.4384
#define LEAD_SCALE 0.000975609756097561
#define FEET_TO_GRID 0.4101049868766404
#define GRID_SUBDIVISION 256.0
#define GRID_FRACTION 0.00390625

static ef_addr32 part_record(ef_addr32 node, uint8_t part)
{
	return EF_U32(node + NODE_PARTS) + (uint32_t)part * PART_SIZE;
}

static int16_t part_target(ef_addr32 part)
{
	return EF_S16(part + PART_TARGET);
}

static int32_t frames(int32_t span)
{
	return span / (int32_t)FRAME_STEP;
}

/* Whether one roll in SPAN / FRAME_STEP + 1 came up zero. */
static int roll_hits(int32_t span)
{
	int32_t sides = frames(span) + 1;

	return (int32_t)(uint16_t)half_word_9c960() % sides == 0;
}

/* Count the timer up to LIMIT; returns whether it was already there. */
static int timer_ready(ef_addr32 part, int32_t limit)
{
	if ((int32_t)EF_U8(part + PART_TIMER) < limit) {
		EF_U8(part + PART_TIMER)++;
		return 0;
	}
	return 1;
}

static int32_t scatter(void)
{
	return (int32_t)(uint16_t)step_generator_a45b3() % 30;
}

static int32_t to_grid(double feet)
{
	return (int32_t)truncate_9d72c(feet * FEET_TO_GRID * GRID_SUBDIVISION);
}

/* Aim a missile at where the target will be, with some scatter. */
static void aim_missile(ef_addr32 node, ef_addr32 part)
{
	double lead[3];
	int32_t point[3];
	int32_t distance;

	distance = unit_vector_distance_8bf58(part_target(part), node);
	predict_unit_position_72f68(part_target(part), (double)distance * GRID_TO_FEET * LEAD_SCALE,
	                            (ef_addr32)(uintptr_t)lead);
	point[0] = to_grid((double)scatter() + lead[1] + -15.0);
	point[1] = to_grid(lead[2] - (double)scatter());
	point[2] = to_grid((double)scatter() + lead[0] + -15.0);
	direction_angles_dc91c(part + PART_AIM, (ef_addr32)(uintptr_t)point, part);
}

static int32_t rotate(ef_addr32 part, const int32_t *row)
{
	return (EF_S32(part + PART_MOUNT) * row[0] >> 15) + (EF_S32(part + PART_MOUNT + 4u) * row[1] >> 15) +
	       (EF_S32(part + PART_MOUNT + 8u) * row[2] >> 15);
}

/* Place the muzzle of the part from its mount offset and the node angles. */
static void place_muzzle(ef_addr32 node, ef_addr32 part)
{
	int32_t matrix[9];

	init_bounds_d0b68((ef_addr32)(uintptr_t)matrix);
	update_scene_angle_first((ef_addr32)(uintptr_t)matrix, EF_U16(node + NODE_YAW));
	update_scene_angle_second((ef_addr32)(uintptr_t)matrix, EF_U16(node + NODE_PITCH));
	update_scene_angle_third((ef_addr32)(uintptr_t)matrix, EF_U16(node + NODE_ROLL));
	EF_S32(part + PART_X) = EF_S32(node + NODE_X) + rotate(part, &matrix[0]);
	EF_S32(part + PART_Y) = EF_S32(node + NODE_Y) + rotate(part, &matrix[3]);
	EF_S32(part + PART_Z) = EF_S32(node + NODE_Z) + rotate(part, &matrix[6]);
}

/* Whether the line from the muzzle to the target is blocked. */
static int line_blocked(ef_addr32 part, ef_addr32 target)
{
	double muzzle[3];

	muzzle[0] = (double)EF_S32(part + PART_Z) * GRID_TO_FEET * GRID_FRACTION;
	muzzle[1] = (double)EF_S32(part + PART_X) * GRID_TO_FEET * GRID_FRACTION;
	muzzle[2] = (double)EF_S32(part + PART_Y) * GRID_TO_FEET * GRID_FRACTION + -10.0;
	return (uint8_t)store_scaled_vectors_7b08c((ef_addr32)(uintptr_t)muzzle, target + UNIT_SHADOW) != 0u;
}

/* The reload time of a part. */
static int32_t reload_frames(ef_addr32 part)
{
	if (EF_U8(part + PART_KIND) == KIND_MISSILE)
		return frames(100);
	switch (SKILL) {
	case 1:
		return frames(1200);
	case 2:
		return frames(800);
	default:
		return frames(400);
	}
}

/* 0x26b60, 1390 bytes. Update weapon PART (DL) of scene object INDEX (AX).
 * A part with rounds left (missiles only on a rare frame) looks for a
 * target every 400 / (FRAME_STEP + 1) frames while it has none. A target
 * that is alive, not yet engaged by another round (missiles always) and in
 * range is fired on unless a roll in 500 / FRAME_STEP + 1 says to wait;
 * otherwise the part picks its next target every 400 / FRAME_STEP frames
 * (keeping the old one most of the time). Once reloaded (skill dependent)
 * the part aims (missiles at the predicted position with scatter), places
 * its muzzle, checks the line of fire for guns, fires a round (0x87db8)
 * and in a network game sends the part. */
void update_scene_weapon_26b60(int16_t index, uint8_t part_index)
{
	ef_addr32 node;
	ef_addr32 part;
	ef_addr32 target;
	uint8_t flags;

	node = lookup_scene_node(index);
	if (node == 0u)
		return;
	part = part_record(node, part_index);
	if (EF_U16(part + PART_ROUNDS) == 0u)
		return;
	if (EF_U8(part + PART_KIND) == KIND_MISSILE && RARE_FRAME == 0u)
		return;

	if (part_target(part) == NO_TARGET) {
		if ((int32_t)EF_U8(part + PART_TIMER) < 400 / ((int32_t)FRAME_STEP + 1)) {
			EF_U8(part + PART_TIMER)++;
			return;
		}
		EF_U8(part + PART_TIMER) = 0;
		select_scene_child_target_270d0(index, part_index);
	}
	target = lookup_filtered_indexed_object(part_target(part));
	if (target == 0u)
		return;

	flags = EF_U8(target + UNIT_FLAGS);
	if ((flags & FLAG_DYING) != 0u || (flags & FLAG_DEAD) != 0u ||
	    (EF_S32(target + UNIT_ROUND) != 0 && EF_U8(part + PART_KIND) != KIND_MISSILE) || roll_hits(500) ||
	    unit_vector_distance_8bf58(part_target(part), node) > WEAPON_RANGE(EF_U8(part + PART_KIND))) {
		if (!timer_ready(part, frames(400)))
			return;
		EF_U8(part + PART_TIMER) = 0;
		select_scene_child_target_270d0(index, part_index);
		if (EF_U16(part + PART_TARGET) == EF_U16(target + UNIT_ID) && !roll_hits(800))
			return;
		target = lookup_filtered_indexed_object(part_target(part));
		if (target == 0u)
			return;
	}

	if (NETWORK_HOST != 0u)
		return;
	if (!timer_ready(part, reload_frames(part)))
		return;

	if (EF_U8(part + PART_KIND) == KIND_MISSILE)
		aim_missile(node, part);
	else
		direction_angles_dc91c(part + PART_AIM, target, part);
	if (EF_S16(part + PART_AIM) < EF_S16(part + PART_MIN_AIM))
		EF_U16(part + PART_AIM) = EF_U16(part + PART_MIN_AIM);
	if (EF_S16(part + PART_AIM) > EF_S16(part + PART_MAX_AIM))
		EF_U16(part + PART_AIM) = EF_U16(part + PART_MAX_AIM);
	if (EF_U8(part + PART_FIXED) == 0u)
		EF_U16(part + PART_HEADING) = EF_U16(part + PART_REST);
	place_muzzle(node, part);

	if (EF_U8(part + PART_KIND) != KIND_MISSILE && line_blocked(part, target))
		return;
	if (EF_U8(part + PART_KIND) == KIND_MISSILE)
		target = 0;
	else if (EF_S32(target + UNIT_ROUND) != 0)
		return;
	create_unit_87db8(EF_U32(part + PART_X), EF_U32(part + PART_Y), EF_U32(part + PART_Z),
	                  (uint32_t)(int32_t)EF_S16(part + PART_AIM), (uint32_t)(int32_t)EF_S16(part + PART_HEADING), 0u,
	                  0u, EF_U8(part + PART_KIND), target, node);
	if (EF_U8(part + PART_KIND) == KIND_MISSILE)
		EF_U8(part + PART_FLAGS) |= FLAG_FIRED;
	if (NETWORK_GAME != 0u)
		send_object_part_54784(EF_S16(node + NODE_ID), (int16_t)part_index);
	EF_U16(part + PART_ROUNDS)--;
}
