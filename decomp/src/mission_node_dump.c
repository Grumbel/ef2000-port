/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Text dump of one mission node (0xb2b00): the MISSION line and, per
 * flight, the flight record and its pilots, or the supply/target table of
 * missions that have no flights. */

#include "ef_abi.h"
#include "ef_globals.h"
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


static ef_addr32 name_of(ef_addr32 table, uint32_t index)
{
	return EF_U32(table + index * 4u);
}

/* Pad the pilot list of FLIGHT up to its pilot count with empty pilots;
 * FOUND pilots were printed already. */
static void pad_pilots(const ef_mission_flight *flight, uint32_t out, uint32_t found)
{
	while ((int16_t)found < (int16_t)flight->count) {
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

	switch (EF_MISSION(node)->kind) {
	case 0: fmt = FMT_MISSION_PLANE; break;
	case 1: fmt = FMT_MISSION_SHIP; break;
	case 2: fmt = FMT_MISSION_GBASED; break;
	default: fmt = 0u; break;
	}
	if (fmt != 0u)
		print_to_handle_b1bb0(out, fmt,
		                      name_of(SIDE_NAMES, EF_MISSION(node)->side),
		                      name_of(MISSION_NAMES, EF_MISSION(node)->type),
		                      name_of(STATUS_NAMES, EF_MISSION(node)->status),
		                      (int32_t)EF_MISSION(node)->base,
		                      (int32_t)EF_MISSION(node)->number,
		                      (uint32_t)EF_MISSION(node)->flight_count);

	if (EF_MISSION(node)->flights != 0u) {
		for (i = 0; i < EF_MISSION(node)->flight_count; i++) {
			ef_mission_flight *flight = EF_MISSION_FLIGHT(node, i);
			uint32_t found;

			switch (EF_MISSION(node)->type) {
			case EF_MISSION_INTC:
			case EF_MISSION_CAP:
			case EF_MISSION_CAS:
			case EF_MISSION_RESCAP:
			case EF_MISSION_AWACS_KILL:
			case EF_MISSION_AF_KILL:
			case EF_MISSION_SEAD:
			case EF_MISSION_NCONV_KILL:
			case EF_MISSION_INTERD:
			case EF_MISSION_ANTI_ARMOUR:
			case EF_MISSION_BATTLEFIELD_AIR_INTERD:
			case EF_MISSION_AWACS_PATROL:
			case EF_MISSION_REFUELLER_PATROL:
			case EF_MISSION_JSTARS_PATROL:
			case EF_MISSION_JSTARS_KILL:
			case EF_MISSION_REFUELLER_KILL:
			case EF_MISSION_CAPTURE_BASE:
			case EF_MISSION_FERRY:
			case EF_MISSION_ANTI_PLAYER_AA:
				write_flight_record_b2560(ef_guest_address(flight), out);
				found = print_matching_records_b2758((uint32_t)(int32_t)EF_MISSION(node)->number,
				                                     (uint32_t)(int32_t)i,
				                                     flight->count,
				                                     pilot_list, out);
				pad_pilots(flight, out, found);
				break;
			case EF_MISSION_LAND_SUPPLY:
			case EF_MISSION_AIR_DEFENSE:
			case EF_MISSION_LAND_KILL:
			case EF_MISSION_ANTI_PLAYER_SA:
				dump_table_a_b2810(ef_guest_address(flight), out);
				break;
			case EF_MISSION_SEA_SUPPLY:
			case EF_MISSION_CARRIER:
			case EF_MISSION_SEA_KILL:
			case EF_MISSION_ANTI_PLAYER_SAS:
				dump_table_b_b28b8(ef_guest_address(flight), out);
				break;
			default:
				break;
			}
		}
	}
	print_to_handle_b1bb0(out, FMT_BLANK_LINE);
}
