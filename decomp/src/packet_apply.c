/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Packets received from the other players. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x54804, 159 bytes. Apply a part-update message to the object. */
void apply_part_message_54804(ef_addr32 message)
{
    ef_addr32 object = guest_lookup_object_8ffe8((int16_t)EF_U16(message + 1u));
    ef_addr32 part;
    uint16_t flags;

    if (object == 0)
        return;
    part = EF_U32(object + 0x48u) + (uint32_t)((int32_t)(int16_t)EF_U16(message + 3u) * 0x44);
    EF_U16(part + 0xcu) = EF_U16(message + 5u);
    EF_U16(part + 0xeu) = EF_U16(message + 7u);
    EF_U8(part + 0x16u) &= 0xfbu;
    flags = EF_U16(part + 0x16u);
    EF_U16(part + 0x16u) = (uint16_t)(flags | ((EF_U8(message + 9u) & 1u) << 2));
    EF_U16(part + 0x42u) = EF_U16(message + 0xau);
}

/* 0x54e80, 26 bytes. */
void request_name_54e80(uint32_t value)
{
    guest_fn_a7a1c(EF_U32(0x001a5d18u), 0x100, value + 1u);
}

/* 0x54eb4, 69 bytes. Mark slot b[ptr+1] in table 0x1a5d10 if the sender matches. */
void mark_slot_54eb4(ef_addr32 message)
{
    uint8_t slot = EF_U8(message + 1u);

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
    uint8_t slot = EF_U8(message + 1u);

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
    ef_addr32 unit = lookup_filtered_indexed_object((int16_t)EF_U16(message + 1u));
    int16_t id;
    int16_t owner;

    if (unit == 0 || g_time_skip_running != 0)
        return;
    id = EF_UNIT(unit)->id;
    owner = (int16_t)EF_UNIT(unit)->owner;
    if ((uint16_t)g_local_player == (uint16_t)owner && EF_U8(message + 4u) == 0) {
        send_word_byte_packet_24(id, EF_U8(message + 3u));
        return;
    }
    if ((uint16_t)g_local_player != (uint16_t)owner && owner != 0xff && owner != 0xfe)
        return;
    if (owner != 0xfe)
        send_unit_state_548e0(id);
    send_unit_pending_54688(id, EF_U8(message + 3u));
}

/* 0x55050, 52 bytes. Packet 0x24: when it names this player and the object
 * it wants to take over, give the takeover up. */
void receive_takeover_refusal(ef_addr32 message)
{
    if (EF_U8(message + 3u) == g_local_player && (uint16_t)g_takeover_object == EF_U16(message + 1u)) {
        g_takeover_pending = 0;
        g_takeover_object = 0xff;
    }
}

/* 0x550d8, 67 bytes. Packet 0x21: copy position, angles and speed (0x16
 * bytes) into the scene node in word +1. */
void receive_scene_node_position(ef_addr32 message)
{
    ef_addr32 object = guest_lookup_object_8ffe8((int32_t)EF_S16(message + 1u));

    if (object == 0)
        return;
    EF_U32(object) = EF_U32(message + 3u);
    EF_U32(object + 4u) = EF_U32(message + 7u);
    EF_U32(object + 8u) = EF_U32(message + 0xbu);
    EF_U16(object + 0xcu) = EF_U16(message + 0xfu);
    EF_U16(object + 0xeu) = EF_U16(message + 0x11u);
    EF_U16(object + 0x10u) = EF_U16(message + 0x13u);
    EF_U32(object + 0x12u) = EF_U32(message + 0x15u);
}

/* 0x55784, 97 bytes. Release a unit's slot if it still refers to the unit's target. */
void release_slot_55784(ef_addr32 message)
{
    ef_addr32 unit = lookup_filtered_indexed_object(EF_S16(message + 3u));
    ef_flight_group *flight;
    uint8_t member;
    int32_t target;

    if (unit == 0)
        return;
    flight = EF_FLIGHT_GROUP(EF_S16(message + 1u));
    member = EF_UNIT(unit)->member;
    target = EF_UNIT(unit)->id;
    if (!EF_FLIGHT_MEMBER_IS(flight, member, target))
        return;
    flight->units[member] = 0xff;
    EF_FLIGHT_GROUP(EF_S16(message + 1u))->count -= 1u;
    close_up_flight_units(EF_S16(message + 1u));
}

/* 0x55b80, 79 bytes. */
void apply_action_55b80(ef_addr32 message)
{
    ef_addr32 unit;
    ef_addr32 target;

    if (EF_S16(message + 1u) == 0xff)
        return;
    unit = lookup_filtered_indexed_object(EF_S16(message + 1u));
    if (unit == 0)
        return;
    target = find_ui_linked_tag(EF_U8(message + 8u), EF_S16(message + 6u));
    if (target == 0)
        return;
    relink_random_objects_8873c(EF_S16(message + 3u), unit, EF_U8(message + 5u), target);
}

/* 0x566b4, 136 bytes. Load the parameter block from a message and apply it for the local player. */
void apply_params_message_566b4(ef_addr32 message)
{
    ef_addr32 object = guest_lookup_object_8ffe8((int16_t)EF_U16(message + 1u));

    if (object == 0)
        return;
    g_hit_shooter = EF_U16(message + 5u);
    g_hit_x = EF_U16(message + 7u);
    g_hit_z = EF_U16(message + 9u);
    g_runtime_residual_x = EF_U16(message + 0xbu);
    g_runtime_residual_y = EF_U16(message + 0xdu);
    g_hit_on_mapped_object = EF_U8(message + 0xfu);
    g_hit_weapon = EF_U8(message + 0x10u);
    if ((uint16_t)g_local_player == EF_U16(object + 0x18u))
        dispatch_scene_node_event((int16_t)EF_U16(message + 1u), (int16_t)EF_U16(message + 0x10u), EF_U8(message + 3u));
}

/* 0x5674c, 321 bytes: apply a 0x14-byte unit status packet. PACKET holds
 * the unit id (word +1), twelve status bytes (+3), flags (+0x0f: bit 0
 * selects the second message set, bit 3 marks the unit) and the remote
 * progress word (+0x10). The progress difference to the local cursor is
 * added, and the resulting state class decides the outcome: class 1
 * releases the unit, 2 destroys it and classes 2..4 show a message unless
 * the unit is muted (+0xe9). The state selection was a CS-prefixed jump
 * table. */
void apply_unit_status_packet_5674c(ef_addr32 packet)
{
	ef_addr32 unit = lookup_filtered_indexed_object(EF_S16(packet + 1u));
	uint8_t flags;
	uint8_t i;
	uint16_t cursor;

	if (unit == 0)
		return;
	for (i = 0; i < 12u; ++i)
		EF_U8(unit + 0x18eu + i) = EF_U8(packet + 3u + i);
	flags = EF_U8(packet + 0x0fu);
	EF_U8(unit + 0x19au) = (uint8_t)(flags & 1u);

	open_entry_cd150(EF_UNIT(unit)->page);
	cursor = cursor_table_word();
	add_progress_cd2e8((uint32_t)(int32_t)(int16_t)(EF_U16(packet + 0x10u) - cursor));
	switch ((uint8_t)classify_object_percentage((uint8_t)cursor_table_word())) {
	case 1:
		EF_UNIT(unit)->flags |= EF_UNIT_EXPLODED;
		release_object_74584(EF_S16(packet + 1u));
		break;
	case 2:
		if (EF_UNIT(unit)->aircraft == 0)
			run_page_text_9e508(EF_UNIT(unit)->page, (flags & 1u) ? 0x29u : 0x2cu);
		destroy_unit_74718((uint32_t)(int32_t)EF_S16(packet + 1u));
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
	if (EF_U8(packet + 0x0fu) & 8u)
		EF_UNIT(unit)->flags |= EF_UNIT_FREE;
}

/* 0x569b4, 96 bytes. Apply a queued position record to its unit and forward the update. */
void apply_position_record_569b4(ef_addr32 rec)
{
    ef_addr32 obj = lookup_filtered_indexed_object((int16_t)EF_U16(rec + 1u));

    if (obj == 0)
        return;
    if ((EF_S32(rec + 3u) >> 16) == 1)
        EF_UNIT(obj)->flags = (uint8_t)(EF_UNIT(obj)->flags | 0x10u);
    guest_fn_106b0_x((uint32_t)(EF_S32(rec + 5u) >> 16), (uint32_t)(EF_UNIT(obj)->x >> 8),
                     (uint32_t)(EF_UNIT(obj)->y >> 8), (uint32_t)(EF_UNIT(obj)->z >> 8), EF_U8(rec + 9u));
    record_plane_result((int16_t)EF_U16(rec + 1u), EF_S32(rec + 3u) >> 16, EF_S32(rec + 1u) >> 16);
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
    if (EF_U8(message + 0x7au) == 0 ||
        EF_U8(0x0012584cu + g_local_player) == EF_U8(0x0012584cu + EF_U8(message + 1u)))
        show_player_text(EF_U8(message + 1u), message + 2u);
    send_marker_word_packet_33();
}

/* 0x56f30, 60 bytes. Packet 0x32: a station of a unit ran out; update its
 * shape part (0x8f22c). */
void receive_station_empty(ef_addr32 message)
{
    ef_addr32 unit = lookup_filtered_indexed_object((int16_t)EF_U16(message + 1u));
    uint32_t slot;

    if (unit == 0)
        return;
    slot = EF_U8(message + 3u);
    if (EF_U16(unit + slot * 3u + 0x19cu) == 0)
        return;
    update_station_part((int16_t)EF_U16(message + 1u), (uint8_t)slot);
}

/* 0x57218, 116 bytes. */
void handle_owner_message_57218(ef_addr32 message)
{
    ef_addr32 unit;
    ef_flight_group *record;

    if (EF_U8(message + 1u) != g_local_player || EF_S16(message + 2u) == 0xff)
        return;
    unit = lookup_filtered_indexed_object(EF_S16(message + 2u));
    if (unit == 0)
        return;
    record = EF_FLIGHT_GROUP(EF_UNIT(unit)->flight);
    record->unknown_c9 = EF_U8(message + 4u);
    draw_object_entries_46168(EF_UNIT(unit)->id, 0x23, record->unknown_c9, 0, 0);
}

/* 0x572b4, 148 bytes. Forward a command message as packet 0x48/0x49/0x47 plus a closing 0x4a. */
void forward_command_message_572b4(ef_addr32 message)
{
    int16_t id = (int16_t)EF_U16(message + 1u);
    int16_t extra = (int16_t)EF_U16(message + 3u);
    ef_addr32 unit = lookup_filtered_indexed_object((int32_t)id);
    uint8_t kind;

    if (unit == 0)
        return;
    if ((uint16_t)g_local_player != EF_UNIT(unit)->owner && (int16_t)EF_UNIT(unit)->owner != 0xff)
        return;
    kind = EF_U8(message + 5u);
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
    uint8_t slot = EF_U8(message + 3u);
    ef_addr32 unit = lookup_filtered_indexed_object(EF_S16(message + 1u));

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
    ef_addr32 e = 0x00211af0u + (uint32_t)(EF_S32(src + 0x13u) >> 16) * 0x30u;

    EF_U32(e) = EF_U32(src + 1u);
    EF_U32(e + 4u) = EF_U32(src + 5u);
    EF_U32(e + 8u) = EF_U32(src + 9u);
    EF_U16(e + 0xcu) = EF_U16(src + 0xdu);
    EF_U16(e + 0xeu) = EF_U16(src + 0xfu);
    EF_U16(e + 0x10u) = EF_U16(src + 0x11u);
    EF_U8(e + 0x24u) = (uint8_t)(EF_U8(e + 0x24u) & 0xfeu);
    EF_U16(e + 0x24u) = (uint16_t)(EF_U16(e + 0x24u) | (EF_U8(src + 0x13u) & 1u));
    EF_U8(e + 0x24u) = (uint8_t)(EF_U8(e + 0x24u) & 0xfdu);
    EF_U16(e + 0x24u) = (uint16_t)(EF_U16(e + 0x24u) | ((EF_U8(src + 0x14u) & 1u) * 2u));
    EF_U16(e + 0x2eu) = EF_U16(src + 0x17u);
    EF_U16(e + 0x18u) = EF_U16(src + 0x19u);
    if (EF_U8(src + 0x1bu) != 0) {
        open_entry_cd150(EF_S32(e + 0x1eu) >> 16);
        guest_fn_cd20c_w(0);
    }
}

/* 0x57620, 48 bytes. Packet 0x40: add the damage in word +3 to the map entry
 * in word +1. */
void receive_map_entry_damage(ef_addr32 message)
{
    int32_t index = EF_S16(message + 1u);

    open_entry_cd150((int16_t)EF_S16(0x00211b10u + (uint32_t)(index * 48)));
    guest_fn_cd2e8(EF_S16(message + 3u));
}

/* 0x57714, 150 bytes. Clear the names and scores of the eight players, then
 * store this player's name in upper case. */
void reset_player_names(void)
{
    int16_t i;
    uint32_t slot;

    for (i = 0; i < 8; i++) {
        EF_U8((uint32_t)((int32_t)i * 0x11) + 0x001a62f0u) = 0;
        EF_U16((uint32_t)i * 2u + 0x001a6378u) = 0;
        EF_U16((uint32_t)i * 2u + 0x001a6388u) = 0;
        EF_U16((uint32_t)i * 2u + 0x001a6398u) = 0;
        EF_U8((uint32_t)i + 0x001a63a8u) = 0;
    }
    if (g_local_machine_id >= 8)
        return;
    if (guest_string_length(0x0013579bu) >= 0x11u)
        return;
    slot = (uint32_t)g_local_machine_id * 17u + 0x001a62f0u;
    copy_string_9d749(slot, 0x0013579bu);
    uppercase_string((ef_addr32)((uint32_t)g_local_machine_id * 17u + 0x001a62f0u));
}

/* 0x577e8, 56 bytes. Count a local-owner message, then hand the message on. */
void count_and_forward_577e8(ef_addr32 message)
{
    if (EF_U8(message + 3u) == 0 && EF_U8(message + 4u) == 0 && EF_U8(message + 5u) == 0) {
        uint8_t owner = g_local_player;

        if (owner == EF_U8(message + 1u) && owner < 8)
            EF_U16(0x001a6388u + (uint32_t)owner * 2u) = (uint16_t)(EF_U16(0x001a6388u + (uint32_t)owner * 2u) + 1u);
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
    ef_addr32 object = lookup_filtered_indexed_object(EF_S16(record + 1u));
    if (object != 0 && g_local_player == EF_U8(record + 3u))
        EF_UNIT(object)->owner = g_local_player;
}

/* 0x5511c, 38 bytes. Marshal record fields to 0x46454 (callee pops the two
 * stack dwords): EAX signed word +1, EDX signed high word of dword +1,
 * EBX byte +5, ECX dword +6, then dwords +0xa and +0xe on the stack. */
void receive_unit_event(ef_addr32 record)
{
    apply_unit_event_46454(EF_S16(record + 1u), EF_S32(record + 1u) >> 16, EF_U8(record + 5u),
                   EF_U32(record + 6u), EF_U32(record + 0xau), EF_U32(record + 0xeu));
}

/* 0x55884, 43 bytes. When byte 0x1f9012 is zero set byte 0 of the 27-byte
 * activity record chosen by record byte +1; always call 0x544c0. */
void set_activity_record_flag(ef_addr32 record)
{
    if (g_time_skip_running == 0)
        EF_U8(0x001a5c32u + (uint32_t)EF_U8(record + 1u) * 27u) = 1;
    guest_refresh_activity_records();
}

/* 0x54ff4, 91 bytes. Packet 0x16: unless time is being skipped, answer with
 * the state of flight +1 when it is this player's or nobody's. */
void receive_flight_state_request(ef_addr32 message)
{
    int16_t unit;
    uint8_t owner;
    if (g_time_skip_running != 0)
        return;
    unit = (int16_t)EF_U16(message + 1u);
    owner = EF_FLIGHT_GROUP(unit)->owner;
    if (owner == g_local_player || owner == 0xffu || owner == 0xfeu) {
        send_unit_state_packet_54c10((int32_t)unit);
        send_owner_pending_546e8((int32_t)unit, EF_U8(message + 3u));
    }
}
