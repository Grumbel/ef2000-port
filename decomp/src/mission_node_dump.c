/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Text dump of one mission node (0xb2b00): the MISSION line and, per
 * flight, the flight record and its pilots, or the supply/target table of
 * missions that have no flights. */

#include "ef_abi.h"
#include "ef_mem.h"

/* Name tables. */
#define SIDE_NAMES            0x00132f5cu /* NATO, RUSSIAN, ... */
#define MISSION_NAMES         0x00132e6cu /* NO_MISSION, INTC, CAP, ... */
#define STATUS_NAMES          0x0013336cu /* OK, DEAD, CRIPPLED, ... */

#define FMT_MISSION_PLANE     0x0018e310u /* "MISSION PLANE %s %s %s %hd %hd %hd\r\n" */
#define FMT_MISSION_SHIP      0x0018e338u /* "MISSION SHIP ..." */
#define FMT_MISSION_GBASED    0x0018e35cu /* "MISSION GBASED ..." */
#define FMT_EMPTY_PILOT       0x0018e040u /* "PIL \"\" 0 0 0 0 0 0 0 0 0 0 0" */
#define FMT_BLANK_LINE        0x0018e060u /* "\r\n" */

/* Mission node fields. */
#define NODE_KIND             0x09u /* 0 plane, 1 ship, 2 ground based */
#define NODE_MISSION          0x0au
#define NODE_SIDE             0x0bu
#define NODE_STATUS           0x0cu
#define NODE_VALUE_A          0x0eu /* signed words */
#define NODE_VALUE_B          0x10u
#define NODE_FLIGHT_COUNT     0x12u
#define NODE_FLIGHTS          0x13u /* array of 0x7c-byte flight records */

#define FLIGHT_SIZE           0x7cu
#define FLIGHT_PILOTS         0x01u

static ef_addr32 name_of(ef_addr32 table, uint32_t index)
{
	return EF_U32(table + index * 4u);
}

/* Pad the pilot list of FLIGHT up to its pilot count with empty pilots;
 * FOUND pilots were printed already. */
static void pad_pilots(ef_addr32 flight, uint32_t out, uint32_t found)
{
	while ((int16_t)found < (int16_t)EF_U8(flight + FLIGHT_PILOTS)) {
		print_to_handle_b1bb0(out, FMT_EMPTY_PILOT);
		print_to_handle_b1bb0(out, FMT_BLANK_LINE);
		found++;
		print_to_handle_b1bb0(out, FMT_BLANK_LINE);
	}
}

/* 0xb2b00, 515 bytes. EAX mission node, EDX pilot list head pointer,
 * EBX output handle. Nodes of kind 3 and above get no MISSION line;
 * mission types 0, 8 (WILD_WEASEL), 26 (SCRAMBLE) and above 29 dump no
 * flights. Ends with a blank line. EAX, EDX and EBX are clobbered. */
void dump_mission_node_b2b00(ef_addr32 node, uint32_t pilot_list, uint32_t out)
{
	ef_addr32 fmt;
	int16_t i;

	switch (EF_U8(node + NODE_KIND)) {
	case 0: fmt = FMT_MISSION_PLANE; break;
	case 1: fmt = FMT_MISSION_SHIP; break;
	case 2: fmt = FMT_MISSION_GBASED; break;
	default: fmt = 0u; break;
	}
	if (fmt != 0u)
		print_to_handle_b1bb0(out, fmt,
		                      name_of(SIDE_NAMES, EF_U8(node + NODE_SIDE)),
		                      name_of(MISSION_NAMES, EF_U8(node + NODE_MISSION)),
		                      name_of(STATUS_NAMES, EF_U8(node + NODE_STATUS)),
		                      (int32_t)EF_S16(node + NODE_VALUE_A),
		                      (int32_t)EF_S16(node + NODE_VALUE_B),
		                      (uint32_t)EF_U8(node + NODE_FLIGHT_COUNT));

	if (EF_U32(node + NODE_FLIGHTS) != 0u) {
		for (i = 0; i < (int16_t)EF_U8(node + NODE_FLIGHT_COUNT); i++) {
			ef_addr32 flight = EF_U32(node + NODE_FLIGHTS) + (uint32_t)((int32_t)i * (int32_t)FLIGHT_SIZE);
			uint32_t found;

			switch (EF_U8(node + NODE_MISSION)) {
			case 1: case 2: case 3: case 4: case 5: case 6: case 7:
			case 9: case 10: case 11: case 12: case 15: case 16:
			case 17: case 18: case 19: case 21: case 25: case 27:
				write_flight_record_b2560(flight, out);
				found = print_matching_records_b2758((uint32_t)(int32_t)EF_S16(node + NODE_VALUE_B),
				                                     (uint32_t)(int32_t)i,
				                                     EF_U8(flight + FLIGHT_PILOTS),
				                                     pilot_list, out);
				pad_pilots(flight, out, found);
				break;
			case 13: /* LAND_SUPPLY */
			case 20: /* AIR_DEFENSE */
			case 24: /* LAND_KILL */
			case 28: /* ANTI_PLAYER_SA */
				dump_table_a_b2810(flight, out);
				break;
			case 14: /* SEA_SUPPLY */
			case 22: /* CARRIER */
			case 23: /* SEA_KILL */
			case 29: /* ANTI_PLAYER_SAS */
				dump_table_b_b28b8(flight, out);
				break;
			default:
				break;
			}
		}
	}
	print_to_handle_b1bb0(out, FMT_BLANK_LINE);
}
