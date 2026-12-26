/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Network packet reader state. */
#define NET_SLOTS        0x00135878u /* 32-byte slots: +0 header, +4 packet data */
#define NET_LOST_MESSAGE EF_LOCALIZED(0x001327b7u) /* "Multiplay-Verbindung abgebrochen" */

/* Handle the packet at DATA from SLOT and return its length; 0 for an
 * unknown packet type. */
static uint32_t handle_net_packet_581b0(ef_addr32 data, uint8_t slot)
{
    switch (EF_U8(data)) {
    case EF_PACKET_UNIT_STATE:
        net_packet_0b_55144(data, slot);
        return sizeof(ef_packet_unit_state);
    case EF_PACKET_UNIT_REQUEST:
        apply_unit_message_54f4c(data);
        return sizeof(ef_packet_unit_request);
    case EF_PACKET_UNIT_GRANT:
        mark_filtered_object(data);
        return sizeof(ef_packet_unit_grant);
    case EF_PACKET_MISSILE_STATE:
        build_unit_from_record_55928(data, slot);
        return sizeof(ef_packet_missile_state);
    case EF_PACKET_EFFECT:
        dispatch_event_triple(data);
        return sizeof(ef_packet_effect);
    case EF_PACKET_MISSILE_GONE:
        notify_if_scene_pair(data);
        return sizeof(ef_packet_missile_gone);
    case EF_PACKET_UNIT_DAMAGE:
        apply_unit_status_packet_5674c(data);
        return sizeof(ef_packet_unit_damage);
    case EF_PACKET_SCORE:
        apply_owner_summary_56af4(data);
        return sizeof(ef_packet_score);
    case EF_PACKET_FLIGHT_STATE:
        net_packet_14_554b0(data);
        return sizeof(ef_packet_flight_state);
    case EF_PACKET_UNIT_EVENT:
        receive_unit_event(data);
        return sizeof(ef_packet_unit_event);
    case EF_PACKET_FLIGHT_REQUEST:
        receive_flight_state_request(data);
        return sizeof(ef_packet_flight_player);
    case EF_PACKET_FLIGHT_GRANT:
        take_over_granted_flight(data);
        return sizeof(ef_packet_flight_player);
    case EF_PACKET_SETUP:
        request_name_54e80(data);
        return 0x101;
    case EF_PACKET_SETUP_READY:
        mark_slot_54eb4(data);
        return sizeof(ef_packet_player);
    case EF_PACKET_SETUP_DONE:
        set_flag_54efc();
        return sizeof(ef_packet_plain);
    case EF_PACKET_SETTING_RECEIVED:
        mark_slot_54f04(data);
        return sizeof(ef_packet_player);
    case EF_PACKET_SETTING:
        commit_marker_selection(data);
        return sizeof(ef_packet_player);
    case EF_PACKET_END_ROUND:
        finish_client_round();
        return sizeof(ef_packet_plain);
    case EF_PACKET_PLAYER_READY:
        set_activity_record_flag(data);
        return sizeof(ef_packet_player);
    case EF_PACKET_START_ROUND:
        finish_marker_round_558b0();
        return sizeof(ef_packet_plain);
    case EF_PACKET_SCENE_NODE:
        receive_scene_node_position(data);
        return sizeof(ef_packet_scene_node);
    case EF_PACKET_TURRET:
        apply_part_message_54804(data);
        return sizeof(ef_packet_turret);
    case EF_PACKET_UNIT_HIT:
        handle_unit_state_packet_564f4(data);
        return sizeof(ef_packet_unit_hit);
    case EF_PACKET_UNIT_REFUSED:
        receive_takeover_refusal(data);
        return sizeof(ef_packet_unit_refused);
    case EF_PACKET_GROUND_SITE:
        receive_ground_site_position(data);
        return sizeof(ef_packet_ground_site);
    case EF_PACKET_PLAYER_NOT_READY:
        clear_activity_record_flag(data);
        return sizeof(ef_packet_player);
    case EF_PACKET_NODE_DAMAGE:
        apply_order_record_56890(data);
        return sizeof(ef_packet_node_damage);
    case EF_PACKET_NODE_HIT:
        apply_params_message_566b4(data);
        return sizeof(ef_packet_node_hit);
    case EF_PACKET_PROJECTILE:
        net_packet_29_56084(data);
        return sizeof(ef_packet_projectile);
    case EF_PACKET_PROJECTILE_ACK:
        receive_player_marker_update(data);
        return sizeof(ef_packet_projectile_ack);
    case EF_PACKET_UNIT_RESULT:
        apply_position_record_569b4(data);
        return sizeof(ef_packet_unit_result);
    case EF_PACKET_KILL:
        count_and_forward_577e8(data);
        return sizeof(ef_packet_kill);
    case EF_PACKET_FADING_EFFECT:
        receive_ring_record(data);
        return 0x19;
    case EF_PACKET_UNIT_ACTION:
        receive_object_action(data);
        return sizeof(ef_packet_unit);
    case EF_PACKET_PENDING_TEXT:
        set_name_56d18(data);
        return sizeof(ef_packet_pending_text);
    case EF_PACKET_PLAYER_LEFT:
        receive_player_left(data);
        return sizeof(ef_packet_unit);
    case EF_PACKET_TEXT:
        receive_player_text(data);
        return sizeof(ef_packet_text);
    case EF_PACKET_STATION_EMPTY:
        receive_station_empty(data);
        return sizeof(ef_packet_station_empty);
    case EF_PACKET_TEXT_RECEIVED:
        mark_text_received(data);
        return sizeof(ef_packet_unit);
    case EF_PACKET_MISSION_CLOCK:
        receive_mission_clock(data);
        return sizeof(ef_packet_mission_clock);
    case EF_PACKET_SKIP_TIME:
        flag_marker_zero();
        return sizeof(ef_packet_plain);
    case EF_PACKET_QUERY_READY:
        send_player_57_570c8();
        return sizeof(ef_packet_plain);
    case EF_PACKET_ANSWER_READY:
        mark_ready_570fc(data);
        return sizeof(ef_packet_player);
    case EF_PACKET_TIME_ACCELERATION:
        receive_time_acceleration(data);
        return sizeof(ef_packet_player);
    case EF_PACKET_TANKER_TEXT_29:
        notify_unit_57160(data);
        return sizeof(ef_packet_unit);
    case EF_PACKET_TANKER_TEXT_28:
        notify_unit_571b8(data);
        return sizeof(ef_packet_unit);
    case EF_PACKET_TANKER_CONTACT:
        forward_command_message_572b4(data);
        return sizeof(ef_packet_tanker_contact);
    case EF_PACKET_TANKER_LEAVE:
        clear_owner_slot_5736c(data);
        return sizeof(ef_packet_tanker_leave);
    case EF_PACKET_FLIGHT_ORDER:
        handle_owner_message_57218(data);
        return sizeof(ef_packet_flight_order);
    case EF_PACKET_MAP_ENTRY:
        receive_map_entry(data);
        return sizeof(ef_packet_map_entry);
    case EF_PACKET_MAP_ENTRY_DAMAGE:
        receive_map_entry_damage(data);
        return sizeof(ef_packet_map_entry_damage);
    case EF_PACKET_DECOY:
        apply_action_55b80(data);
        return sizeof(ef_packet_decoy);
    case EF_PACKET_WAYPOINT:
        net_packet_42_55bf8(data);
        return sizeof(ef_packet_waypoint);
    case 0x43: case 0x44: case 0x45: case 0x46: case 0x47: case 0x48:
        /* End of this slot's packets. */
        g_net_stop = 1;
        return 0x13;
    case EF_PACKET_GUN_FIRED:
        bump_counter_19b960(data);
        return sizeof(ef_packet_unit);
    case EF_PACKET_BOMB_DROPPED:
        bump_counter_19b96c(data);
        return sizeof(ef_packet_unit);
    case EF_PACKET_MISSILE_FIRED:
        bump_counter_19b966(data);
        return sizeof(ef_packet_unit);
    case EF_PACKET_END_FLIGHT:
        run_mode_one_56c7c(data);
        return sizeof(ef_packet_plain);
    case EF_PACKET_END_FLIGHT_RECEIVED:
        mark_ready_56cbc(data);
        return sizeof(ef_packet_unit);
    case EF_PACKET_UNIT_LEFT:
        release_slot_55784(data);
        return sizeof(ef_packet_unit_left);
    default:
        return 0;
    }
}

/* 0x581b0, 1380 bytes ("GetNetData"): read the received packets of every
 * slot in the slot list (re-reading the count after each slot). A slot whose
 * header word +7 is set is skipped; otherwise its header byte +6 becomes the
 * sender and its packets are handled in order until a type outside
 * 0x0b..0x4f or an end packet. An unknown type ("Duff structure seen") stops
 * the reading of every remaining slot as well: the original's hex dump of
 * the packet reuses the slot counter and leaves it past the list. Packet
 * handlers may call back in; the nesting depth is counted. A lost link
 * (0x13581e) is reported first. The debug log 0xe7a30 the original calls
 * ("To deeeeeeep man", the dump) is a no-op and left out. */
void get_net_data_581b0(void)
{
    uint16_t index;
    uint8_t slot;
    ef_addr32 header;
    ef_addr32 data;
    uint32_t length;

    g_net_read_depth = (uint16_t)(g_net_read_depth + 1u);
    if (g_comms_initialize_flag_2 != 0u)
        ui_report_missing_record(NET_LOST_MESSAGE);
    recompute_total_a4030();

    for (index = 0; (int16_t)index < (int16_t)EF_U8(g_session_id_count_ptr); index++) {
        slot = EF_U8(g_session_id_list + (uint32_t)(int32_t)(int16_t)index);
        header = EF_U32(NET_SLOTS + 32u * slot);
        if (EF_U16(header + 7u) != 0u)
            continue;
        g_net_stop = 0;
        g_net_sender = EF_U8(header + 6u);
        data = EF_U32(NET_SLOTS + 4u + 32u * slot);
        while (EF_U8(data) > 0x0au && EF_U8(data) < 0x50u && g_net_stop == 0u) {
            length = handle_net_packet_581b0(data, slot);
            if (length == 0) {
                g_net_stop = 1;
                index = 0x400;
                break;
            }
            data += length;
        }
    }
    g_net_read_depth = (uint16_t)(g_net_read_depth - 1u);
}
