/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Network packet 0x14: the full state of a remote unit's grid record. */

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define UNIT_LINKS 7

#define POSITION_SCALE 0x185c0cu  /* 2.4384: packet units to world units */
#define ANGLE_PI 0x185c14u        /* pi */
#define ANGLE_WORD_SCALE 0x185c1cu /* 2^-15 */
#define ANGLE_TWO_PI 0x185c24u    /* 2 pi */
#define ANGLE_PER_DEGREE 0x185c2cu /* 1/180 */
#define ANGLE_MINUS_PI 0x185c34u  /* -pi */

void net_packet_14_554b0(ef_addr32 data)
{
	const ef_packet_flight_state *packet = EF_PACKET(flight_state, data);
	uint8_t i;
	uint8_t side;
	int32_t target;
	ef_addr32 object;

	EF_FLIGHT_GROUP(packet->flight)->mode = packet->mode;
	EF_FLIGHT_GROUP(packet->flight)->position[0] = EF_F64(POSITION_SCALE) * (double)packet->position_x;
	EF_FLIGHT_GROUP(packet->flight)->position[1] = EF_F64(POSITION_SCALE) * (double)packet->position_y;
	EF_FLIGHT_GROUP(packet->flight)->position[2] = EF_F64(POSITION_SCALE) * (double)packet->position_z;
	EF_FLIGHT_GROUP(packet->flight)->owner = g_net_sender;

	for (i = 0; i < UNIT_LINKS; i++) {
		EF_FLIGHT_GROUP(packet->flight)->units[i] = packet->units[i];
		object = lookup_filtered_indexed_object(EF_FLIGHT_GROUP(packet->flight)->units[i]);
		if (object != 0)
			EF_UNIT(object)->member = i;
	}

	EF_FLIGHT_GROUP(packet->flight)->base = packet->base;
	EF_FLIGHT_GROUP(packet->flight)->runway = packet->runway;
	EF_FLIGHT_GROUP(packet->flight)->intercept_target = packet->intercept_target;
	side = packet->intercept_kind;
	EF_FLIGHT_GROUP(packet->flight)->intercept_kind = side;

	/* Claim the target record for this unit when it is in range. */
	target = packet->intercept_target;
	if (side == 0) {
		if (target != 0xff && g_flight_count > packet->intercept_target)
			EF_FLIGHT_GROUP(target)->intercepted_by = packet->flight;
	} else if (side == 1) {
		if (target != 0xff && g_ground_site_count > packet->intercept_target)
			EF_GROUND_SITE(target)->intercepted_by = (uint8_t)packet->flight;
	}

	EF_FLIGHT_GROUP(packet->flight)->target = packet->target;
	EF_FLIGHT_GROUP(packet->flight)->target_kind = packet->target_kind;
	EF_FLIGHT_GROUP(packet->flight)->active = packet->active;
	EF_FLIGHT_GROUP(packet->flight)->waypoint = packet->waypoint;
	EF_FLIGHT_GROUP(packet->flight)->formation = packet->formation;
	EF_FLIGHT_GROUP(packet->flight)->intercept_position[0] = EF_F64(POSITION_SCALE) * (double)packet->intercept_position[0];
	EF_FLIGHT_GROUP(packet->flight)->intercept_position[1] = EF_F64(POSITION_SCALE) * (double)packet->intercept_position[1];
	EF_FLIGHT_GROUP(packet->flight)->intercept_position[2] = EF_F64(POSITION_SCALE) * (double)packet->intercept_position[2];
	EF_FLIGHT_GROUP(packet->flight)->attack_heading =
		(double)packet->attack_heading * EF_F64(ANGLE_PI) * EF_F64(ANGLE_WORD_SCALE);
	EF_FLIGHT_GROUP(packet->flight)->attack_weapon = packet->attack_weapon;
	/* Degrees to radians in -pi..pi, truncated and kept as a byte. */
	EF_FLIGHT_GROUP(packet->flight)->heading = (double)(uint8_t)(int32_t)truncate_9d72c(
		(double)packet->heading * EF_F64(ANGLE_TWO_PI) * EF_F64(ANGLE_PER_DEGREE)
		+ EF_F64(ANGLE_MINUS_PI));
}
