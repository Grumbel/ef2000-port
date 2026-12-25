/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Packets received from the other players. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_structs/map_entry.h"
#include "ef_mem.h"

/* 0x54804, 159 bytes. Apply a part-update message to the object. */
void apply_part_message_54804(ef_addr32 message)
{
    const ef_packet_turret *packet = EF_PACKET(turret, message);
    ef_addr32 object = guest_lookup_object_8ffe8(packet->node);
    ef_scene_child *turret;

    if (object == 0)
        return;
    turret = (ef_scene_child *)ef_guest_memory_ptr(EF_SCENE_NODE(object)->turrets) + packet->turret;
    turret->aim = packet->aim;
    turret->heading = packet->heading;
    turret->flags &= 0xfbu;
    turret->flags |= (uint8_t)((packet->fired & 1u) << 2);
    turret->target_index = packet->target;
}

/* 0x54e80, 26 bytes. */
void request_name_54e80(uint32_t value)
{
    guest_fn_a7a1c(EF_U32(0x001a5d18u), 0x100, value + 1u);
}

/* 0x54eb4, 69 bytes. Mark slot b[ptr+1] in table 0x1a5d10 if the sender matches. */
void mark_slot_54eb4(ef_addr32 message)
{
    uint8_t slot = EF_PACKET(player, message)->value;

    if (g_net_sender != slot) {
        g_net_stop = 1;
        return;
    }
    if (EF_U8(0x001a5d10u + slot) == 0) {
        EF_U8(0x001a5d10u + slot) = 1;
        EF_U8(0x001a5d1du) = (uint8_t)(EF_U8(0x001a5d1du) + 1u);
    }
}

/* 0x54f04, 69 bytes. As above for table 0x1a5d08 / counter 0x1a5d1e. */
void mark_slot_54f04(ef_addr32 message)
{
    uint8_t slot = EF_PACKET(player, message)->value;

    if (g_net_sender != slot) {
        g_net_stop = 1;
        return;
    }
    if (EF_U8(0x001a5d08u + slot) == 0) {
        EF_U8(0x001a5d08u + slot) = 1;
        EF_U8(0x001a5d1eu) = (uint8_t)(EF_U8(0x001a5d1eu) + 1u);
    }
}

/* 0x54f4c, 168 bytes. Apply a unit-state message when it concerns the local player or is open. */
void apply_unit_message_54f4c(ef_addr32 message)
{
    const ef_packet_unit_request *packet = EF_PACKET(unit_request, message);
    ef_addr32 unit = lookup_filtered_indexed_object(packet->unit);
    int16_t id;
    int16_t owner;

    if (unit == 0 || g_time_skip_running != 0)
        return;
    id = EF_UNIT(unit)->id;
    owner = (int16_t)EF_UNIT(unit)->owner;
    if ((uint16_t)g_local_player == (uint16_t)owner && packet->granted == 0) {
        send_word_byte_packet_24(id, packet->player);
        return;
    }
    if ((uint16_t)g_local_player != (uint16_t)owner && owner != 0xff && owner != 0xfe)
        return;
    if (owner != 0xfe)
        send_unit_state_548e0(id);
    send_unit_pending_54688(id, packet->player);
}

/* 0x55050, 52 bytes. Packet 0x24: when it names this player and the object
 * it wants to take over, give the takeover up. */
void receive_takeover_refusal(ef_addr32 message)
{
    const ef_packet_unit_refused *packet = EF_PACKET(unit_refused, message);
    if (packet->player == g_local_player && (uint16_t)g_takeover_object == packet->unit) {
        g_takeover_pending = 0;
        g_takeover_object = 0xff;
    }
}

/* 0x550d8, 67 bytes. Packet 0x21: copy position, angles and speed (0x16
 * bytes) into the scene node in word +1. */
void receive_scene_node_position(ef_addr32 message)
{
    const ef_packet_scene_node *packet = EF_PACKET(scene_node, message);
    ef_addr32 object = guest_lookup_object_8ffe8((int32_t)packet->node);
    ef_scene_node *node;

    if (object == 0)
        return;
    node = EF_SCENE_NODE(object);
    node->position[0] = packet->position[0];
    node->position[1] = packet->position[1];
    node->position[2] = packet->position[2];
    node->pitch = packet->pitch;
    node->heading = packet->heading;
    node->roll = packet->roll;
    node->speed = packet->speed;
}

/* 0x55784, 97 bytes. Release a unit's slot if it still refers to the unit's target. */
void release_slot_55784(ef_addr32 message)
{
    const ef_packet_unit_left *packet = EF_PACKET(unit_left, message);
    ef_addr32 unit = lookup_filtered_indexed_object(packet->unit);
    ef_flight_group *flight;
    uint8_t member;
    int32_t target;

    if (unit == 0)
        return;
    flight = EF_FLIGHT_GROUP(packet->flight);
    member = EF_UNIT(unit)->member;
    target = EF_UNIT(unit)->id;
    if (!EF_FLIGHT_MEMBER_IS(flight, member, target))
        return;
    flight->units[member] = 0xff;
    EF_FLIGHT_GROUP(packet->flight)->count -= 1u;
    close_up_flight_units(packet->flight);
}

/* 0x55b80, 79 bytes. */
void apply_action_55b80(ef_addr32 message)
{
    const ef_packet_decoy *packet = EF_PACKET(decoy, message);
    ef_addr32 unit;
    ef_addr32 target;

    if (packet->unit == 0xff)
        return;
    unit = lookup_filtered_indexed_object(packet->unit);
    if (unit == 0)
        return;
    target = find_ui_linked_tag(packet->player, packet->number);
    if (target == 0)
        return;
    relink_random_objects_8873c(packet->value, unit, packet->code, target);
}

/* 0x566b4, 136 bytes. Load the parameter block from a message and apply it for the local player. */
void apply_params_message_566b4(ef_addr32 message)
{
    const ef_packet_node_hit *packet = EF_PACKET(node_hit, message);
    ef_addr32 object = guest_lookup_object_8ffe8(packet->node);

    if (object == 0)
        return;
    g_hit_shooter = packet->shooter;
    g_hit_x = packet->x;
    g_hit_z = packet->z;
    g_runtime_residual_x = packet->residual_x;
    g_runtime_residual_y = packet->residual_y;
    g_hit_on_mapped_object = packet->on_mapped_object;
    g_hit_weapon = (uint8_t)packet->weapon;
    if ((uint16_t)g_local_player == EF_SCENE_NODE(object)->owner)
        dispatch_scene_node_event(packet->node, packet->weapon, (uint8_t)packet->code);
}

/* 0x5674c, 321 bytes. Packet 0x11: take over the damage of a unit. The
 * difference between its percentage and the local one is added, and the
 * resulting state class decides the outcome: class 1 releases the unit, 2
 * destroys it, and the classes 2 to 4 show a text for an EF2000 (aircraft
 * 0), another one with bit 0 of the flags. */
void apply_unit_status_packet_5674c(ef_addr32 message)
{
	const ef_packet_unit_damage *packet = EF_PACKET(unit_damage, message);
	ef_addr32 unit = lookup_filtered_indexed_object(packet->unit);
	uint8_t flags;
	uint8_t i;
	uint16_t cursor;

	if (unit == 0)
		return;
	for (i = 0; i < 12u; ++i)
		EF_UNIT(unit)->damage[i] = packet->damage[i];
	flags = packet->flags;
	EF_UNIT(unit)->text_variant = (uint8_t)(flags & 1u);

	open_entry_cd150(EF_UNIT(unit)->page);
	cursor = cursor_table_word();
	add_progress_cd2e8((uint32_t)(int32_t)(int16_t)(packet->percent - cursor));
	switch ((uint8_t)classify_object_percentage((uint8_t)cursor_table_word())) {
	case 1:
		EF_UNIT(unit)->flags |= EF_UNIT_EXPLODED;
		release_object_74584(packet->unit);
		break;
	case 2:
		if (EF_UNIT(unit)->aircraft == 0)
			run_page_text_9e508(EF_UNIT(unit)->page, (flags & 1u) ? 0x29u : 0x2cu);
		destroy_unit_74718((uint32_t)(int32_t)packet->unit);
		break;
	case 3:
		if (EF_UNIT(unit)->aircraft == 0)
			run_page_text_9e508(EF_UNIT(unit)->page, (flags & 1u) ? 0x28u : 0x2bu);
		break;
	case 4:
		if (EF_UNIT(unit)->aircraft == 0)
			run_page_text_9e508(EF_UNIT(unit)->page, (flags & 1u) ? 0x27u : 0x2au);
		break;
	}
	if (packet->flags & 8u)
		EF_UNIT(unit)->flags |= EF_UNIT_FREE;
}

/* 0x569b4, 96 bytes. Apply a queued position record to its unit and forward the update. */
void apply_position_record_569b4(ef_addr32 rec)
{
    const ef_packet_unit_result *packet = EF_PACKET(unit_result, rec);
    ef_addr32 obj = lookup_filtered_indexed_object(packet->unit);

    if (obj == 0)
        return;
    if (packet->state == 1)
        EF_UNIT(obj)->flags = (uint8_t)(EF_UNIT(obj)->flags | EF_UNIT_EXPLODED);
    guest_fn_106b0_x((uint32_t)(int32_t)packet->shooter, (uint32_t)(EF_UNIT(obj)->x >> 8),
                     (uint32_t)(EF_UNIT(obj)->y >> 8), (uint32_t)(EF_UNIT(obj)->z >> 8), packet->weapon);
    record_plane_result(packet->unit, packet->state, packet->percent);
}

/* 0x56d18, 40 bytes. */
void set_name_56d18(uint32_t value)
{
    guest_fn_56d40(value);
    if (strlen_ds(0x001971b4u) == 0) {
        copy_string_9d749(0x001971b4u, value + 1u);
        copy_pending_name_6b50();
    }
}

/* 0x56e94, 59 bytes. Packet 0x31: show the text of the player in byte +1
 * when it is for everyone (byte +0x7a clear) or comes from this player's own
 * side, and confirm it. */
void receive_player_text(ef_addr32 message)
{
    const ef_packet_text *packet = EF_PACKET(text, message);
    if (packet->own_side_only == 0 ||
        EF_U8(0x0012584cu + g_local_player) == EF_U8(0x0012584cu + packet->player))
        show_player_text(packet->player, message + 2u);
    send_marker_word_packet_33();
}

/* 0x56f30, 60 bytes. Packet 0x32: a station of a unit ran out; update its
 * shape part (0x8f22c). */
void receive_station_empty(ef_addr32 message)
{
    const ef_packet_station_empty *packet = EF_PACKET(station_empty, message);
    ef_addr32 unit = lookup_filtered_indexed_object(packet->unit);
    uint32_t slot;

    if (unit == 0)
        return;
    slot = packet->store;
    if (EF_UNIT(unit)->stores[slot].count == 0)
        return;
    update_station_part(packet->unit, (uint8_t)slot);
}

/* 0x57218, 116 bytes. */
void handle_owner_message_57218(ef_addr32 message)
{
    const ef_packet_flight_order *packet = EF_PACKET(flight_order, message);
    ef_addr32 unit;
    ef_flight_group *record;

    if (packet->player != g_local_player || packet->unit == 0xff)
        return;
    unit = lookup_filtered_indexed_object(packet->unit);
    if (unit == 0)
        return;
    record = EF_FLIGHT_GROUP(EF_UNIT(unit)->flight);
    record->unknown_c9 = packet->value;
    draw_object_entries_46168(EF_UNIT(unit)->id, 0x23, record->unknown_c9, 0, 0);
}

/* 0x572b4, 148 bytes. Forward a command message as packet 0x48/0x49/0x47 plus a closing 0x4a. */
void forward_command_message_572b4(ef_addr32 message)
{
    const ef_packet_tanker_contact *packet = EF_PACKET(tanker_contact, message);
    int16_t id = packet->tanker;
    int16_t extra = packet->unit;
    ef_addr32 unit = lookup_filtered_indexed_object((int32_t)id);
    uint8_t kind;

    if (unit == 0)
        return;
    if ((uint16_t)g_local_player != EF_UNIT(unit)->owner && (int16_t)EF_UNIT(unit)->owner != 0xff)
        return;
    kind = packet->hose;
    if (kind == 0)
        send_packet_15(id, extra, 0x48, 0, 0, 0);
    else if (kind == 1)
        send_packet_15(id, extra, 0x49, 0, 0, 0);
    else if (kind == 2)
        send_packet_15(id, extra, 0x47, 0, 0, 0);
    send_packet_15(id, extra, 0x4a, 0, 0, 0);
}

/* 0x5736c, 100 bytes. Clear slot message[3] of the owner's table. */
void clear_owner_slot_5736c(ef_addr32 message)
{
    const ef_packet_tanker_leave *packet = EF_PACKET(tanker_leave, message);
    uint8_t slot = packet->slot;
    ef_addr32 unit = lookup_filtered_indexed_object(packet->tanker);

    if (unit == 0)
        return;
    if ((uint16_t)g_local_player != EF_UNIT(unit)->owner && EF_S16(unit + 0x18u) != 0xff)
        return;
    EF_U16(g_object_link_record_base + (uint32_t)EF_UNIT(unit)->tanker_row * 25u + (uint32_t)slot * 2u + 0x13u) = 0xff;
}

/* 0x57480, 380 bytes. Packet 0x3f: copy a map entry into the table 0x211af0
 * (0x30 bytes each). */
void receive_map_entry(ef_addr32 src)
{
    const ef_packet_map_entry *packet = EF_PACKET(map_entry, src);
    ef_map_entry *entry = (ef_map_entry *)ef_guest_memory_ptr(EF_MAP_ENTRY_TABLE) + packet->entry;

    entry->x = packet->position[0];
    entry->z = packet->position[1];
    entry->y = packet->position[2];
    entry->words[0] = packet->words[0];
    entry->words[1] = packet->words[1];
    entry->words[2] = packet->words[2];
    entry->flags &= 0xfeu;
    entry->flags |= (uint8_t)(packet->flag_0 & 1u);
    entry->flags &= 0xfdu;
    entry->flags |= (uint8_t)((packet->flag_1 & 1u) * 2u);
    entry->id = packet->id;
    entry->marker = packet->player;
    if (packet->placed != 0) {
        open_entry_cd150(entry->kind);
        guest_fn_cd20c_w(0);
    }
}

/* 0x57620, 48 bytes. Packet 0x40: add the damage in word +3 to the map entry
 * in word +1. */
void receive_map_entry_damage(ef_addr32 message)
{
    const ef_packet_map_entry_damage *packet = EF_PACKET(map_entry_damage, message);

    open_entry_cd150(((const ef_map_entry *)ef_guest_memory_ptr(EF_MAP_ENTRY_TABLE) + packet->entry)->kind);
    guest_fn_cd2e8(packet->damage);
}

/* 0x57714, 150 bytes. Clear the names and scores of the eight players, then
 * store this player's name in upper case. */
void reset_player_names(void)
{
    int16_t i;

    for (i = 0; i < 8; i++) {
        g_custom_player_names[i][0] = 0;
        g_scoreboard_losses[i] = 0;
        g_scoreboard_kills[i] = 0;
        g_scoreboard_bonus[i] = 0;
        g_player_pause_timer[i] = 0;
    }
    if (g_local_machine_id >= 8)
        return;
    if (guest_string_length(0x0013579bu) >= 0x11u)
        return;
    copy_string_9d749(ef_guest_address(g_custom_player_names[g_local_machine_id]), 0x0013579bu);
    uppercase_string(ef_guest_address(g_custom_player_names[g_local_machine_id]));
}

/* 0x577e8, 56 bytes. Count a local-owner message, then hand the message on. */
void count_and_forward_577e8(ef_addr32 message)
{
    const ef_packet_kill *packet = EF_PACKET(kill, message);

    if (packet->crashed == 0 && packet->target_destroyed == 0 && packet->base_reached == 0) {
        uint8_t owner = g_local_player;

        if (owner == packet->player && owner < 8)
            g_scoreboard_kills[owner]++;
    }
    guest_fn_57820(message);
}

/* 0x54efc, 8 bytes. */
void set_flag_54efc(void)
{
    EF_U8(0x001a5d1fu) = 1;
}

/* 0x55084, 43 bytes. If the filtered object at signed word +1 exists and
 * byte +3 equals the grid marker, set the object's word +0x18 to the marker. */
void mark_filtered_object(ef_addr32 record)
{
    const ef_packet_unit_grant *packet = EF_PACKET(unit_grant, record);
    ef_addr32 object = lookup_filtered_indexed_object(packet->unit);
    if (object != 0 && g_local_player == packet->player)
        EF_UNIT(object)->owner = g_local_player;
}

/* 0x5511c, 38 bytes. Marshal record fields to 0x46454 (callee pops the two
 * stack dwords): EAX signed word +1, EDX signed high word of dword +1,
 * EBX byte +5, ECX dword +6, then dwords +0xa and +0xe on the stack. */
void receive_unit_event(ef_addr32 record)
{
    const ef_packet_unit_event *packet = EF_PACKET(unit_event, record);
    apply_unit_event_46454(packet->source, packet->target, packet->kind,
                           packet->value, packet->extra_a, packet->extra_b);
}

/* 0x55884, 43 bytes. When byte 0x1f9012 is zero set byte 0 of the 27-byte
 * activity record chosen by record byte +1; always call 0x544c0. */
void set_activity_record_flag(ef_addr32 record)
{
    if (g_time_skip_running == 0)
        g_network_players[EF_PACKET(player, record)->value].ready = 1;
    guest_refresh_activity_records();
}

/* 0x54ff4, 91 bytes. Packet 0x16: unless time is being skipped, answer with
 * the state of flight +1 when it is this player's or nobody's. */
void receive_flight_state_request(ef_addr32 message)
{
    const ef_packet_flight_player *packet = EF_PACKET(flight_player, message);
    int16_t unit;
    uint8_t owner;
    if (g_time_skip_running != 0)
        return;
    unit = packet->flight;
    owner = EF_FLIGHT_GROUP(unit)->owner;
    if (owner == g_local_player || owner == 0xffu || owner == 0xfeu) {
        send_unit_state_packet_54c10((int32_t)unit);
        send_owner_pending_546e8((int32_t)unit, packet->player);
    }
}
