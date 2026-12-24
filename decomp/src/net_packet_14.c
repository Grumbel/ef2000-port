/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Network packet 0x14: the full state of a remote unit's grid record. */

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define EXTERNAL_STRIDE 0x45
#define UNIT_LINKS 7

#define POSITION_SCALE 0x185c0cu  /* 2.4384: packet units to world units */
#define ANGLE_PI 0x185c14u        /* pi */
#define ANGLE_WORD_SCALE 0x185c1cu /* 2^-15 */
#define ANGLE_TWO_PI 0x185c24u    /* 2 pi */
#define ANGLE_PER_DEGREE 0x185c2cu /* 1/180 */
#define ANGLE_MINUS_PI 0x185c34u  /* -pi */

void net_packet_14_554b0(ef_addr32 data)
{
	uint8_t i;
	uint8_t side;
	int32_t target;
	ef_addr32 object;

	EF_FLIGHT_GROUP(EF_S16(data + 1))->mode = EF_U8(data + 0x0f);
	EF_FLIGHT_GROUP(EF_S16(data + 1))->position[0] = EF_F64(POSITION_SCALE) * (double)EF_S32(data + 0x0b);
	EF_FLIGHT_GROUP(EF_S16(data + 1))->position[1] = EF_F64(POSITION_SCALE) * (double)EF_S32(data + 0x03);
	EF_FLIGHT_GROUP(EF_S16(data + 1))->position[2] = EF_F64(POSITION_SCALE) * (double)EF_S32(data + 0x07);
	EF_FLIGHT_GROUP(EF_S16(data + 1))->owner = g_net_sender;

	for (i = 0; i < UNIT_LINKS; i++) {
		EF_FLIGHT_GROUP(EF_S16(data + 1))->units[i] = EF_U16(data + 0x10 + 2 * i);
		object = lookup_filtered_indexed_object(EF_FLIGHT_GROUP(EF_S16(data + 1))->units[i]);
		if (object != 0)
			EF_U8(object + 0x2a) = i;
	}

	EF_FLIGHT_GROUP(EF_S16(data + 1))->base = EF_U8(data + 0x1e);
	EF_FLIGHT_GROUP(EF_S16(data + 1))->runway = EF_U8(data + 0x1f);
	EF_FLIGHT_GROUP(EF_S16(data + 1))->intercept_target = EF_U16(data + 0x20);
	side = EF_U8(data + 0x22);
	EF_FLIGHT_GROUP(EF_S16(data + 1))->intercept_kind = side;

	/* Claim the target record for this unit when it is in range. */
	target = EF_S16(data + 0x20);
	if (side == 0) {
		if (target != 0xff && g_flight_count > EF_S16(data + 0x20))
			EF_FLIGHT_GROUP(target)->intercepted_by = EF_U16(data + 1);
	} else if (side == 1) {
		if (target != 0xff && g_ground_site_count > EF_S16(data + 0x20))
			EF_U8(g_ground_sites + target * EXTERNAL_STRIDE + 1) = EF_U8(data + 1);
	}

	EF_FLIGHT_GROUP(EF_S16(data + 1))->target = EF_U16(data + 0x23);
	EF_FLIGHT_GROUP(EF_S16(data + 1))->target_kind = EF_U8(data + 0x25);
	EF_FLIGHT_GROUP(EF_S16(data + 1))->active = EF_U8(data + 0x26);
	EF_FLIGHT_GROUP(EF_S16(data + 1))->waypoint = EF_U8(data + 0x27);
	EF_FLIGHT_GROUP(EF_S16(data + 1))->formation = EF_U8(data + 0x28);
	EF_FLIGHT_GROUP(EF_S16(data + 1))->intercept_position[0] = EF_F64(POSITION_SCALE) * (double)EF_S32(data + 0x29);
	EF_FLIGHT_GROUP(EF_S16(data + 1))->intercept_position[1] = EF_F64(POSITION_SCALE) * (double)EF_S32(data + 0x2d);
	EF_FLIGHT_GROUP(EF_S16(data + 1))->intercept_position[2] = EF_F64(POSITION_SCALE) * (double)EF_S32(data + 0x31);
	EF_FLIGHT_GROUP(EF_S16(data + 1))->attack_heading =
		(double)EF_S16(data + 0x35) * EF_F64(ANGLE_PI) * EF_F64(ANGLE_WORD_SCALE);
	EF_FLIGHT_GROUP(EF_S16(data + 1))->attack_weapon = EF_U8(data + 0x37);
	/* Degrees to radians in -pi..pi, truncated and kept as a byte. */
	EF_FLIGHT_GROUP(EF_S16(data + 1))->heading = (double)(uint8_t)(int32_t)truncate_9d72c(
		(double)EF_U8(data + 0x38) * EF_F64(ANGLE_TWO_PI) * EF_F64(ANGLE_PER_DEGREE)
		+ EF_F64(ANGLE_MINUS_PI));
}
