/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Steering a formation member towards its slot. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

/* Formation layouts: 70 bytes per formation, ten 7-byte slots of x, y, z
 * offsets (words) and the anchor (byte: 0 leader, 1 the member ahead). */
#define SLOT(formation, slot) (0x00125990u + (uint32_t)(formation) * 70u + (uint32_t)(slot) * 7u)

/* 0x38284, 743 bytes. For the scene node INDEX of the player's side that
 * flies in an active formation (controller +0x34 with byte 0 == 1, not
 * held by 0x126518, flags +0x30 bits 0-1 clear), compute its slot target:
 * slot 0 takes the controller's waypoint (+0x18, scaled by 256); other
 * slots rotate their layout offset by the anchor's heading (+0xe), store it
 * at +0x54..+0x5c and add it to the anchor's position. The target goes to
 * 0x26670 (and 0x1a1500/0x1a14fc). In a network game the node's position
 * is then sent (0x54720). Nodes of other sides are only detached (0x27348)
 * in a network game. */
void steer_formation_member_38284(int16_t index)
{
    ef_addr32 node = lookup_scene_node(index);
    ef_addr32 ctrl;
    ef_addr32 leader;
    ef_addr32 ahead;
    ef_addr32 waypoint;
    int32_t m[9];
    int16_t formation;
    uint8_t slot;
    uint16_t heading;
    int32_t ox, oy, oz;
    int32_t x = 0, y = 0, z = 0;

    if (node == 0u)
        return;
    if ((uint16_t)g_local_player != EF_U16(node + 0x18u)) {
        if (g_network_game != 0u)
            detach_parts_27348(node);
        return;
    }
    ctrl = EF_U32(node + 0x34u);
    if (ctrl == 0u || EF_U8(ctrl) != 1u || g_flight_finished != 0u)
        return;
    if ((EF_U8(node + 0x30u) & 3u) == 0u) {
        formation = (int16_t)EF_U8(ctrl + 0x25u);
        slot = EF_U8(node + 0x3bu);
        if (slot != 0u) {
            leader = lookup_scene_node((int16_t)EF_U16(ctrl + 0x28u));
            if (leader == 0u)
                return;
            ahead = lookup_scene_node((int16_t)EF_U16(ctrl + 0x26u + (uint32_t)slot * 2u));
            if (ahead == 0u)
                return;
            set_identity_matrix(ef_guest_address(m));
            heading = EF_U8(SLOT(formation, slot) + 6u) == 0u ? EF_U16(leader + 0xeu) : EF_U16(ahead + 0xeu);
            update_scene_angle_first(ef_guest_address(m), (uint16_t)-heading);
            ox = (int16_t)EF_U16(SLOT(formation, slot));
            oy = (int16_t)EF_U16(SLOT(formation, slot) + 2u);
            oz = (int16_t)EF_U16(SLOT(formation, slot) + 4u);
            x = (ox * m[0] + oy * m[3] + oz * m[6]) >> 7;
            y = (ox * m[1] + oy * m[4] + oz * m[7]) >> 7;
            z = (ox * m[2] + oy * m[5] + oz * m[8]) >> 7;
            EF_S32(node + 0x54u) = x;
            EF_S32(node + 0x58u) = y;
            EF_S32(node + 0x5cu) = z;
            switch (EF_U8(SLOT(formation, EF_U8(node + 0x3bu)) + 6u)) {
            case 0:
                x += EF_S32(leader);
                y += EF_S32(leader + 4u);
                z += EF_S32(leader + 8u);
                break;
            case 1:
                x += EF_S32(ahead);
                y += EF_S32(ahead + 4u);
                z += EF_S32(ahead + 8u);
                break;
            default:
                guest_callptr3_x(g_gui_error_hook, 0x00183400u, (uint32_t)(int32_t)formation,
                                 EF_U8(node + 0x3bu));
                break;
            }
        } else {
            waypoint = EF_U32(ctrl + 0x18u);
            x = EF_S32(waypoint) << 8;
            y = EF_S32(waypoint + 4u) << 8;
            z = EF_S32(waypoint + 8u) << 8;
        }
        g_formation_target_x = x;
        g_formation_target_z = z;
        set_object_target_26670((uint32_t)(int32_t)(int16_t)EF_U16(node + 0x16u), (uint32_t)x, (uint32_t)y,
                                (uint32_t)z);
    }
    if (g_network_game == 1u && EF_U32(node + 0x12u) != 0u)
        send_object_block_54720((int16_t)EF_U16(node + 0x16u));
}

/* 0x8fcec, 130 bytes. Name the units of a player's formation from the name table. */
void name_formation_units_8fcec(int16_t player)
{
    ef_flight_group *owner;
    uint32_t i;
    uint32_t table_offset = 0;

    if (player == 0xff)
        return;
    owner = EF_FLIGHT_GROUP(player);
    for (i = 0; (int32_t)i < (int32_t)owner->count; i++) {
        ef_addr32 unit = lookup_filtered_indexed_object(owner->units[i]);

        if (unit == 0)
            ui_report_missing_record(0x0018aa48u);
        copy_string_9d749(unit + 0x2bu, EF_U32(0x0012b1a8u + table_offset));
        table_offset += 8u;
        EF_U32(unit + 0x3fu) = find_named_entry_81354(unit + 0x2bu);
    }
}
