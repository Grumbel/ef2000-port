/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_key_wait.h"
#include "ef_mem.h"

/* Confirmation dialog, command broadcast and owner checks, 0x277d8..0x2c6dc. */

/* Indexed by the command byte. Only modes 1..4 and 14 are looked up;
 * mode 14 sends command 0x0f. */
static const uint8_t strike_kind_by_mode[15] = {
    0, 1, 2, 3, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x0f
};

/* 0x277d8, 127 bytes. Show the confirm dialog; Enter (0x15) marks the slot record. */
void confirm_dialog_277d8(int16_t slot)
{
    uint8_t key;

    guest_fn_dd370(0, 0x6b, 0x87, 0x0018217cu);
    guest_fn_dd370(0x9c, 0x6a, 0x86, 0x001821b4u);
    toggle_page_dc250();
    g_key_scancode = 0;
    do {
        key = poll_key_scancode();
    } while (key != 0x15 && key != 0x31);
    if (key == 0x15)
        EF_U8(0x0019b438u + (uint32_t)((int32_t)slot * 0x73)) = 1;
    g_key_scancode = 0x2d;
}

/* 0x2b3b0, 147 bytes. Send a command to each of the owner's seven linked units that accept it. */
void command_linked_units_2b3b0(int16_t owner, uint8_t kind)
{
    int16_t i;

    for (i = 0; i < 7; i++) {
        ef_flight_group *record = EF_FLIGHT_GROUP(owner);
        int16_t id = record->units[i];
        ef_addr32 unit = lookup_filtered_indexed_object((int32_t)id);

        if (unit == 0)
            continue;
        if (EF_U8(unit + 0x18du) == 0 || kind == 1 || kind == 7)
            transition_indexed_object_state((int32_t)id, kind);
    }
}

/* 0x2b1f4, 443 bytes. Apply a strike-group command (DL) to grid cell AX.
 * Modes 0, 10 and 12 only record the mode. Modes 1..4 and 14 send a fixed
 * command id (14 sends 0x0f) to the object named by the high word at +0x4e;
 * mode 4 also sets byte +0x48 to 3. Mode 5 does the same and then, when the
 * pointer at +0xb5 is set, turns that pair into a bearing (plus pi) stored
 * on the owner; a null pointer reports the missing-target message. Mode 6
 * returns immediately when the high word at +0xb7 is 0xff, and otherwise
 * marks +0xbb and stores the bearing of that index. Every other mode sends
 * the mode byte itself. The mode byte at +0x1a is written on every path
 * except that early return. */
#pragma aux set_grid_link_state modify exact [eax edx gs]
void set_grid_link_state(int16_t cell, int16_t mode_word)
{
    uint8_t mode = (uint8_t)mode_word;
    ef_flight_group *row = EF_FLIGHT_GROUP(cell);
    int16_t peer;
    int32_t link;
    union { double value; uint32_t word[2]; } bits;
    uint8_t unpacked[0x18];

    detach_grid_link_on_mode_change(cell, mode);
    row = EF_FLIGHT_GROUP(cell);
    if (mode > 14u) {
        peer = row->units[0];
        command_unit_and_peers_2b444(peer, mode);
    } else if (mode == 1u || mode == 2u || mode == 3u || mode == 4u || mode == 14u) {
        peer = row->units[0];
        command_unit_and_peers_2b444(peer, strike_kind_by_mode[mode]);
        if (mode == 4u) {
            row = EF_FLIGHT_GROUP(cell);
            row->search_timer = 3;
        }
    } else if (mode == 5u) {
        peer = row->units[0];
        command_unit_and_peers_2b444(peer, 5);
        row = EF_FLIGHT_GROUP(cell);
        link = (int32_t)row->target_points;
        if (link == 0) {
            guest_fatal_arg(0x001824e4u, (uint32_t)(int32_t)cell);
        } else {
            unpack_pair_2aa08(ef_guest_address(unpacked), ef_guest_address(link));
            bits.value = wrap_angle_b42f0(grid_distance_to_point(ef_guest_address(unpacked), cell)
                                          + 3.1415926536);
            set_owner_pair_2d894(cell, bits.word[0], bits.word[1]);
        }
    } else if (mode == 6u) {
        link = row->target;
        if (link == 0xff)
            return;
        row->target_kind = EF_TARGET_SITE;
        peer = row->units[0];
        command_unit_and_peers_2b444(peer, 6);
        row = EF_FLIGHT_GROUP(cell);
        link = row->target;
        bits.value = wrap_angle_b42f0(report_point_offset_37c0c(ef_guest_address(row->position),
                                                                (int16_t)link));
        set_owner_pair_2d894(cell, bits.word[0], bits.word[1]);
    } else if (mode != 0u && mode != 10u && mode != 12u) {
        peer = row->units[0];
        command_unit_and_peers_2b444(peer, mode);
    }
    row = EF_FLIGHT_GROUP(cell);
    row->mode = mode;
}

/* 0x2b444, 194 bytes. Send a command to a unit, then pair it with each accepting unit of its owner. */
void command_unit_and_peers_2b444(int16_t unit_id, uint8_t kind)
{
    ef_addr32 unit = lookup_filtered_indexed_object((int32_t)unit_id);
    int16_t i;

    if (unit == 0)
        return;
    transition_indexed_object_state((int32_t)unit_id, kind);
    for (i = 0; i < 7; i++) {
        ef_flight_group *record = EF_FLIGHT_GROUP(EF_S16(unit + 0x28u));
        int16_t peer_id = record->units[i];
        ef_addr32 peer = lookup_filtered_indexed_object((int32_t)peer_id);

        if (peer == 0 || peer == unit)
            continue;
        if (EF_U8(peer + 0x18du) == 0 || kind == 1 || kind == 7)
            report_unit_contact_474b8((int32_t)unit_id, (int32_t)peer_id, kind);
    }
}

/* 0x2c6dc, 127 bytes. Nonzero (1) when the owner fails the check selected by its record type. */
uint8_t owner_check_fails_2c6dc(int16_t owner)
{
    uint8_t type = EF_FLIGHT_GROUP(owner)->mission;

    if (type == EF_FLIGHT_MISSION_PATROL || type == EF_FLIGHT_MISSION_SCRAMBLE) {
        if (grid_has_cross_object_relation((int32_t)owner) & 0xffu)
            return 0;
    } else if (type == EF_FLIGHT_MISSION_ESCORT) {
        int16_t mapped = (int16_t)find_grid_neighbor_with_detail((int32_t)owner);

        if (row_has_active_unit_2bfcc((int32_t)mapped) & 0xffu)
            return 0;
        if (row_has_active_unit_2bfcc((int32_t)owner) & 0xffu)
            return 0;
    } else if (type == EF_FLIGHT_MISSION_HUNT_SUPPORT) {
        if (has_enemy_link_2c17c((int32_t)owner) & 0xffu)
            return 0;
    } else {
        if (row_has_active_unit_2bfcc((int32_t)owner) & 0xffu)
            return 0;
    }
    return 1;
}
