/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Text dumps of the campaign's nodes and lists. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xa3dc, 477 bytes. Write a text report of the selected group (index 0x125833) and member (byte 0x125837) of the list at 0x137960 to the stream opened by 0xbc36a: group number, position words, a name looked up from the object type byte, member number, the member's name from table 0x13315c (or a placeholder), its first byte, whether any of its records has state 5, and whether the group's word at +0x17 is set, then close the stream. */
void dump_selected_group_a3dc(void)
{
    int16_t member = (int16_t)g_player_mission_flight;
    uint32_t stream = open_stream(0x00180660u, 0x0018065cu);
    uint16_t found = 0u;
    ef_addr32 node;
    const ef_mission_flight *picked;
    const ef_mission_waypoint *waypoint;
    int16_t i;

    if (stream == 0u)
        return;
    node = list_nth(0x00137960u, (uint32_t)g_player_mission_group);
    if (node == 0u)
        return;
    guest_fn_bc400(stream, 0x0018066cu, (int32_t)(int16_t)(uint16_t)g_player_mission_group + 1);
    picked = EF_MISSION_FLIGHT(node, member);
    waypoint = EF_MISSION_WAYPOINT(picked, 0);
    guest_fn_bc400(stream, 0x00180690u, (int32_t)waypoint->hour, (int32_t)waypoint->minute,
                   (int32_t)waypoint->second);
    guest_fn_bc400(stream, 0x001806acu, EF_U32(0x00132ee4u + (uint32_t)EF_MISSION(node)->type * 4u));
    guest_fn_bc400(stream, 0x001806b8u, (uint32_t)g_player_mission_flight + 1u);
    picked = EF_MISSION_FLIGHT(node, member);
    if (picked->targets != 0u)
        guest_fn_bc400(stream, 0x001806c4u, EF_U32(0x0013315cu + (uint32_t)EF_MISSION_TARGET(picked, 0)->kind * 4u));
    else
        guest_fn_bc400(stream, 0x001806d0u);
    guest_fn_bc400(stream, 0x001806f8u,
                   (uint32_t)EF_MISSION_FLIGHT(node, member)->count);
    for (i = 0;; i++) {
        const ef_mission_flight *flight = EF_MISSION_FLIGHT(node, member);

        if (i >= flight->waypoint_count)
            break;
        if (EF_MISSION_WAYPOINT(flight, i)->action == EF_ACTION_REFUEL)
            found++;
    }
    guest_fn_bc400(stream, 0x00180708u);
    guest_fn_bc400(stream, found != 0u ? 0x00180714u : 0x0018071cu);
    guest_fn_bc400(stream, 0x00180720u);
    guest_fn_bc400(stream, EF_MISSION(node)->has_awacs != 0u ? 0x00180714u : 0x0018071cu);
    guest_fn_bc421_w(stream);
}

/* Original 0xca5c: write the per-page entry listing to stream `fp`. */
void print_page_entries_ca5c(ef_addr32 fp)
{
	uint16_t i = 0;
	int32_t j;
	int16_t cnt;

	guest_fn_bc400(fp, 0x001809bcu);
	g_debrief_player_slot = 0;
	if ((int16_t)g_match_group_count <= 0)
		return;
	do {
		j = 0;
		while ((int16_t)j < (int16_t)EF_U16(0x001a53b0u + (uint32_t)(int16_t)i * 2u)) {
			uint32_t pg = (uint32_t)(int32_t)(int16_t)i;
			uint32_t j2 = (uint32_t)((int32_t)(int16_t)j * 2);
			int16_t k = (int16_t)EF_U16(0x001a52b0u + pg * 16u + j2);

			tally_unit_records_11560((int32_t)(int16_t)g_runtime_input_word_a, (int32_t)EF_S16(0x001a5280u + pg * 2u),
			                 (int32_t)k, 0x00197330u + j2, 0x00197300u + j2, 0x00197340u + j2,
			                 0x00197360u + j2, 0x00197350u + j2);
			guest_fn_bc400(fp, 0x001809d8u, (uint32_t)(int32_t)(int16_t)g_runtime_input_word_a,
			               (uint32_t)(int32_t)EF_S16(0x001a5280u + pg * 2u), (uint32_t)(int32_t)k);
			if (g_custom_player_mode == 1u) {
				cnt = (int16_t)g_debrief_player_slot;
				if (EF_U16(0x001a5290u + (uint32_t)((int32_t)cnt * 2)) != 0u) {
					int32_t v = (int32_t)EF_S16(0x001a5290u + (uint32_t)((int32_t)cnt * 2));

					guest_fn_bc400(fp, 0x00180a14u, (uint32_t)((v - 1) * 0x11 + 0x001a62f0));
				} else {
					guest_fn_bc400(fp, 0x001809fcu);
				}
			} else if (i == g_debrief_player_group && (int16_t)j == 0) {
				guest_fn_bc400(fp, 0x00180a20u);
			} else {
				guest_fn_bc400(fp, 0x001809fcu);
			}
			guest_fn_bc400(fp, 0x00180a30u,
			               EF_U32(0x00132dd0u + (uint32_t)((int32_t)EF_S16(0x00197310u + pg * 2u) * 4)));
			guest_fn_bc400(fp, 0x00180a48u,
			               EF_U32(0x00133338u + (uint32_t)((int32_t)EF_S16(0x00197320u + pg * 2u) * 4)));
			guest_fn_bc400(fp, 0x00180a60u, (uint32_t)(int32_t)EF_S16(0x00197330u + j2));
			guest_fn_bc400(fp, 0x00180a78u, (uint32_t)(int32_t)EF_S16(0x00197340u + j2));
			guest_fn_bc400(fp, 0x00180a90u, (uint32_t)(int32_t)EF_S16(0x00197360u + j2));
			if (EF_S16(0x00197350u + j2) == 1)
				guest_fn_bc400(fp, 0x00180aa8u);
			else
				guest_fn_bc400(fp, 0x00180accu);
			guest_fn_bc400(fp, 0x00180ae8u);
			g_debrief_player_slot = (uint16_t)(g_debrief_player_slot + 1u);
			j++;
		}
		i++;
	} while ((int16_t)i < (int16_t)g_match_group_count);
}

/* Original 0xb1f80 (618 bytes). Dump a record to HANDLE: the record type byte
 * at +0xb (0..2) picks one of three format strings/name tables and prints the
 * header fields, then the trailing records via 0xb21ec / 0xb2a2c. */
void dump_record_b1f80(ef_addr32 rec, uint32_t handle)
{
    uint8_t type = EF_MOBILE(rec)->kind;
    uint32_t nameC, nameD, nameE, extra;
    ef_addr32 fmt;

    if (type <= 2u) {
        nameD = EF_U32(0x0013336cu + (uint32_t)EF_MOBILE(rec)->status * 4u);
        nameE = EF_U32(0x00132f5cu + (uint32_t)EF_MOBILE(rec)->side * 4u);
        extra = EF_MOBILE(rec)->name;
        if (type == 0u) {
            fmt = 0x0018dee4u;
            nameC = EF_U32(0x00132d34u + (uint32_t)EF_MOBILE(rec)->type * 4u);
        } else if (type == 1u) {
            fmt = 0x0018df44u;
            nameC = EF_U32(0x001333f8u + (uint32_t)EF_MOBILE(rec)->type * 4u);
        } else {
            fmt = 0x0018dfa4u;
            nameC = EF_U32(0x00133488u + (uint32_t)EF_MOBILE(rec)->type * 4u);
        }
        print_to_handle_b1bb0(handle, fmt, nameC, nameD, nameE, extra,
                       (uint32_t)(int16_t)EF_MOBILE(rec)->number,
                       (uint32_t)EF_MOBILE(rec)->health, (uint32_t)EF_MOBILE(rec)->repair,
                       (uint32_t)(int16_t)EF_MOBILE(rec)->mission_count,
                       (uint32_t)EF_MOBILE(rec)->positions[0], (uint32_t)EF_MOBILE(rec)->positions[1],
                       (uint32_t)EF_MOBILE(rec)->positions[2], (uint32_t)EF_MOBILE(rec)->positions[3],
                       (uint32_t)EF_MOBILE(rec)->missions[0], (uint32_t)EF_MOBILE(rec)->missions[1],
                       (uint32_t)EF_MOBILE(rec)->missions[2], (uint32_t)EF_MOBILE(rec)->missions[3],
                       (uint32_t)EF_MOBILE(rec)->flights[0], (uint32_t)EF_MOBILE(rec)->flights[1],
                       (uint32_t)EF_MOBILE(rec)->flights[2], (uint32_t)EF_MOBILE(rec)->flights[3],
                       (uint32_t)EF_MOBILE(rec)->base, (uint32_t)EF_MOBILE(rec)->weapon_load);
    }
    print_record_b21ec(EF_MOBILE(rec)->pilot, handle);
    print_to_handle_b1bb0(handle, 0x0018e004u);
    print_coordinate_record_b2a2c(ef_guest_address(&EF_MOBILE(rec)->position), handle);
}

/* 0xb3084, 226 bytes. (ret 0x1c) Write CAMPAIGN.CG: the difficulty and
 * performance, the WORLD_STATUS line, then the target areas, the mobiles, the
 * sides and the territory map, each under a header from 0xb3374. */
void dump_state_b3084(ef_addr32 name, ef_addr32 targets, ef_addr32 mobiles, uint32_t sides,
                      ef_addr32 territory, uint32_t day, uint32_t hour, uint32_t minute,
                      uint32_t orientation_kind, uint32_t orientation_spread,
                      uint32_t orientation_heading)
{
    int32_t handle = open_slot_a7948(name);
    ef_addr32 header;

    print_status_lines_b1bf8((uint32_t)handle);
    print_to_handle_b1bb0((uint32_t)handle, 0x0018e4fcu, (int32_t)(int16_t)day, (int32_t)(int16_t)hour,
                          (int32_t)(int16_t)minute, (int32_t)(int16_t)orientation_kind,
                          (int32_t)(int16_t)orientation_spread, (int32_t)(int16_t)orientation_heading);
    header = report_message_b3374(0x0018e524u);
    dump_group_list_b3038(targets, (uint32_t)handle, header);
    guest_fn_cc768(header);
    header = report_message_b3374(0x0018e534u);
    dump_entry_list_b1c34(mobiles, (uint32_t)handle, header);
    guest_fn_cc768(header);
    header = report_message_b3374(0x0018e544u);
    guest_fn_b3648(sides, (uint32_t)handle, header);
    guest_fn_cc768(header);
    header = report_message_b3374(0x0018e558u);
    dump_buffer_b3580(territory, (uint32_t)handle, header);
    guest_fn_cc768(header);
    close_handle_a7990((uint32_t)handle);
}

/* 0xb3168, 136 bytes. (ret 0x14) Write a debug dump to the file NAME (EAX): the list LIST (EDX; first node at +0, links at +4) with header text from 0xb3374, the window words S1..S4 (low halves, signed) and the word S0 for the point list POINTS (ECX), then the area list of LIST; EDX/EBX of 0xb2d04 are passed through. The file is closed afterwards. */
void dump_lists_to_file_b3168(ef_addr32 name, ef_addr32 list, uint32_t e, ef_addr32 points,
                              uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4)
{
    int32_t handle = open_slot_a7948(name);
    ef_addr32 header = report_message_b3374(0x0018e56cu);

    dump_list_b2d04(list, e, (uint32_t)handle, header, (uint32_t)(int32_t)(int16_t)s1,
                    (uint32_t)(int32_t)(int16_t)s2, (uint32_t)(int32_t)(int16_t)s3,
                    (uint32_t)(int32_t)(int16_t)s4);
    guest_fn_cc768(header);
    dump_point_list_b2e28((uint32_t)handle, points, (int16_t)s0, 0x0018e590u);
    dump_area_list_b31f0(list, (uint32_t)handle);
    close_handle_a7990((uint32_t)handle);
}

/* Clamp a coordinate to 0..0x18f. */
static int32_t clamp_screen_b31f0(int32_t v)
{
    if (v > 0x18f)
        v = 0x18f;
    if (v < 0)
        v = 0;
    return v;
}

/* 0xb31f0, 388 bytes. Dump the area list: the number of matching entries (type 0x14 whose first byte pairs with the entry's kind), then each match's clamped box (x-12, y+12, x+12, y-12) from the extent record behind +0x13. */
void dump_area_list_b31f0(ef_addr32 list_holder, uint32_t handle)
{
    ef_addr32 node;
    int16_t count = 0;

    for (node = EF_U32(list_holder); node != 0; node = EF_MISSION(node)->next) {
        if (EF_MISSION(node)->type == EF_MISSION_AIR_DEFENSE
            && (uint16_t)pair_matches_cc81c(EF_MISSION(node)->kind, EF_MISSION_FLIGHT(node, 0)->type) != 0)
            count++;
    }
    print_to_handle_b1bb0(handle, 0x0018e5b0u, (int32_t)count);
    for (node = EF_U32(list_holder); node != 0; node = EF_MISSION(node)->next) {
        if (EF_MISSION(node)->type == EF_MISSION_AIR_DEFENSE
            && (uint16_t)pair_matches_cc81c(EF_MISSION(node)->kind, EF_MISSION_FLIGHT(node, 0)->type) != 0) {
            const ef_mission_waypoint *centre = EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT(node, 0), 0);
            int32_t x = (int32_t)centre->x;
            int32_t y = (int32_t)centre->y;
            print_to_handle_b1bb0(handle, 0x0018e5bcu, clamp_screen_b31f0(x - 0xc), clamp_screen_b31f0(y + 0xc),
                                  clamp_screen_b31f0(x + 0xc), clamp_screen_b31f0(y - 0xc));
        }
    }
}

/* 0xb3648, 486 bytes. Print every node of the list whose head pointer is stored at LIST_HEAD to STREAM: a header with TAG and the list count, then per node its type byte, three signed byte arrays (+0xc/+0x10/+0x14, one entry per count), the 24 words of its block at +0x18 and a second line with 9 words at +0x1c.. and the bytes at +0x2e..+0x30. */
void dump_node_list_b3648(ef_addr32 list_head, uint32_t stream, uint32_t tag)
{
    ef_addr32 node = EF_U32(list_head);
    int16_t count = (int16_t)list_count(list_head);
    int16_t i;

    print_to_handle_b1bb0(stream, 0x0018e678u, tag);
    print_to_handle_b1bb0(stream, 0x0018e680u, (int32_t)count);
    while (node != 0u) {
        ef_addr32 extra;

        print_to_handle_b1bb0(stream, 0x0018e698u, (uint32_t)EF_U8(node + 0xbu));
        if (count > 0) {
            i = 0;
            do {
                print_to_handle_b1bb0(stream, 0x0018e4b0u, (int32_t)(int8_t)EF_U8(EF_U32(node + 0xcu) + (uint32_t)i));
                i++;
            } while (i < count);
        }
        if (count > 0) {
            i = 0;
            do {
                print_to_handle_b1bb0(stream, 0x0018e4b0u, (int32_t)(int8_t)EF_U8(EF_U32(node + 0x10u) + (uint32_t)i));
                i++;
            } while (i < count);
        }
        if (count > 0) {
            i = 0;
            do {
                print_to_handle_b1bb0(stream, 0x0018e4b0u, (int32_t)(int8_t)EF_U8(EF_U32(node + 0x14u) + (uint32_t)i));
                i++;
            } while (i < count);
        }
        extra = EF_U32(node + 0x18u);
        print_to_handle_b1bb0(stream, 0x0018e69cu,
                           (int32_t)EF_S16(extra + 0x0u),
                           (int32_t)EF_S16(extra + 0x2u),
                           (int32_t)EF_S16(extra + 0x4u),
                           (int32_t)EF_S16(extra + 0x6u),
                           (int32_t)EF_S16(extra + 0x8u),
                           (int32_t)EF_S16(extra + 0xau),
                           (int32_t)EF_S16(extra + 0xcu),
                           (int32_t)EF_S16(extra + 0xeu),
                           (int32_t)EF_S16(extra + 0x10u),
                           (int32_t)EF_S16(extra + 0x12u),
                           (int32_t)EF_S16(extra + 0x14u),
                           (int32_t)EF_S16(extra + 0x16u),
                           (int32_t)EF_S16(extra + 0x18u),
                           (int32_t)EF_S16(extra + 0x1au),
                           (int32_t)EF_S16(extra + 0x1cu),
                           (int32_t)EF_S16(extra + 0x1eu),
                           (int32_t)EF_S16(extra + 0x20u),
                           (int32_t)EF_S16(extra + 0x22u),
                           (int32_t)EF_S16(extra + 0x24u),
                           (int32_t)EF_S16(extra + 0x26u),
                           (int32_t)EF_S16(extra + 0x28u),
                           (int32_t)EF_S16(extra + 0x2au),
                           (int32_t)EF_S16(extra + 0x2cu),
                           (int32_t)EF_S16(extra + 0x2eu));
        print_to_handle_b1bb0(stream, 0x0018e700u,
                       (int32_t)EF_S16(node + 0x1cu), (int32_t)EF_S16(node + 0x1eu),
                       (int32_t)EF_S16(node + 0x20u), (int32_t)EF_S16(node + 0x22u),
                       (int32_t)EF_S16(node + 0x24u), (int32_t)EF_S16(node + 0x26u),
                       (int32_t)EF_S16(node + 0x28u), (int32_t)EF_S16(node + 0x2au),
                       (int32_t)EF_S16(node + 0x2cu), (uint32_t)EF_U8(node + 0x2eu),
                       (uint32_t)EF_U8(node + 0x2fu), (uint32_t)EF_U8(node + 0x30u));
        node = EF_U32(node + 4u);
    }
}
