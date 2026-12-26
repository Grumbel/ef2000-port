/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Packets sent to the other players. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_structs/map_entry.h"
#include "ef_mem.h"

/* 0x54688, 53 bytes. Mark the unit as pending (0xfe) and send command 0x0d. */
void send_unit_pending_54688(int16_t unit_id, uint8_t value)
{
    ef_addr32 unit = lookup_filtered_indexed_object((int32_t)unit_id);
    ef_packet_unit_grant packet;

    if (unit == 0)
        return;
    EF_UNIT(unit)->owner = 0xfe;
    packet.opcode = EF_PACKET_UNIT_GRANT;
    packet.unit = unit_id;
    packet.player = value;
    EF_SEND_PACKET(packet);
}

/* 0x546e8, 56 bytes. Mark the owner record as pending (0xfe) and send command 0x17. */
void send_owner_pending_546e8(int16_t owner, uint8_t value)
{
    ef_packet_flight_player packet;

    EF_FLIGHT_GROUP(owner)->owner = 0xfe;
    packet.opcode = EF_PACKET_FLIGHT_GRANT;
    packet.flight = owner;
    packet.player = value;
    EF_SEND_PACKET(packet);
}

/* 0x54720, 100 bytes. Send the position block of object id (command 0x21). */
void send_object_block_54720(int16_t object_id)
{
    ef_addr32 object = guest_lookup_object_8ffe8((int32_t)object_id);
    const ef_scene_node *node;
    ef_packet_scene_node packet;

    if (object == 0)
        return;
    node = EF_SCENE_NODE(object);
    packet.opcode = EF_PACKET_SCENE_NODE;
    packet.node = node->number;
    packet.position[0] = node->position[0];
    packet.position[1] = node->position[1];
    packet.position[2] = node->position[2];
    packet.pitch = node->pitch;
    packet.heading = node->heading;
    packet.roll = node->roll;
    packet.speed = node->speed;
    EF_SEND_PACKET(packet);
}

/* 0x54784, 125 bytes. Send one 0x44-byte sub-record of the object (command 0x22). */
void send_object_part_54784(int16_t object_id, int16_t part)
{
    ef_addr32 object = guest_lookup_object_8ffe8((int32_t)object_id);
    const ef_scene_child *turret;
    ef_packet_turret packet;

    if (object == 0)
        return;
    turret = (const ef_scene_child *)ef_guest_memory_ptr(EF_SCENE_NODE(object)->turrets) + part;
    packet.opcode = EF_PACKET_TURRET;
    packet.node = object_id;
    packet.turret = part;
    packet.aim = turret->aim;
    packet.heading = turret->heading;
    packet.fired = (uint8_t)((turret->flags >> 2) & 1u);
    packet.target = turret->target_index;
    EF_SEND_PACKET(packet);
}

/* 0x55aac, 152 bytes. Send the full state of a record (command 0x0e). */
void send_record_state_55aac(ef_addr32 record)
{
    ef_packet_missile_state packet = {0};
    const ef_projectile *round = EF_PROJECTILE(record);
    uint8_t kind = round->type;

    packet.opcode = EF_PACKET_MISSILE_STATE;
    packet.weapon = kind;
    packet.x = round->x;
    packet.y = round->y;
    packet.z = round->z;
    packet.pitch = (uint16_t)round->pitch;
    packet.heading = (uint16_t)round->heading;
    packet.roll = (uint16_t)round->roll;
    packet.player = g_local_player;
    packet.number = round->pool_slot;
    if (kind == EF_ROUND_CHAFF || kind == EF_ROUND_FLARE) {
        ef_addr32 linked = round->owner;

        if (linked != 0)
            packet.target = EF_UNIT(linked)->id;
    } else {
        packet.target = round->target_index;
    }
    packet.speed = round->speed;
    packet.smoke_active = round->smoke_active;
    EF_SEND_PACKET(packet);
}

/* 0x55dac, 62 bytes. Send a position vector and a word (command 0x0f). */
void send_vector_55dac(ef_addr32 vector, uint16_t value)
{
    ef_packet_effect packet = {0};

    packet.opcode = EF_PACKET_EFFECT;
    packet.position[0] = EF_U32(vector);
    packet.position[1] = EF_U32(vector + 4u);
    packet.position[2] = EF_U32(vector + 8u);
    packet.player = g_local_player;
    packet.kind = (int16_t)value;
    EF_SEND_PACKET(packet);
}

/* 0x55dec, 45 bytes. Retire the local projectile slot (command 0x10). */
void send_record_word_55dec(ef_addr32 record)
{
    ef_packet_missile_gone packet = {0};

    packet.opcode = EF_PACKET_MISSILE_GONE;
    packet.player = g_local_player;
    packet.number = EF_PROJECTILE(record)->pool_slot;
    EF_SEND_PACKET(packet);
}

/* 0x55e1c, 120 bytes. Send the parameter block for an object (command 0x28). */
void send_object_params_55e1c(int16_t object_id, uint8_t kind, uint16_t extra)
{
    ef_packet_node_hit packet;

    if (guest_lookup_object_8ffe8((int32_t)object_id) == 0)
        return;
    packet.opcode = EF_PACKET_NODE_HIT;
    packet.node = object_id;
    packet.code = kind;
    packet.shooter = g_hit_shooter;
    packet.x = g_hit_x;
    packet.z = g_hit_z;
    packet.residual_x = g_runtime_residual_x;
    packet.residual_y = g_runtime_residual_y;
    packet.on_mapped_object = g_hit_on_mapped_object;
    packet.weapon = (int16_t)extra;
    EF_SEND_PACKET(packet);
}

/* 0x55e94, 119 bytes. Send the parameter block for a unit (command 0x23). */
void send_unit_params_55e94(int16_t unit_id, uint8_t kind)
{
    ef_packet_unit_hit packet;

    if (lookup_filtered_indexed_object((int32_t)unit_id) == 0)
        return;
    packet.opcode = EF_PACKET_UNIT_HIT;
    packet.unit = unit_id;
    packet.weapon = kind;
    packet.player = g_local_player;
    packet.shooter = g_hit_shooter;
    packet.x = g_hit_x;
    packet.z = g_hit_z;
    packet.residual_x = g_runtime_residual_x;
    packet.residual_y = g_runtime_residual_y;
    packet.on_mapped_object = g_hit_on_mapped_object;
    EF_SEND_PACKET(packet);
}

/* 0x55f0c, 69 bytes. Send an object's parameters with four caller words (command 0x27). */
void send_object_words_55f0c(int16_t object_id, uint16_t b, uint16_t c, uint16_t d)
{
    ef_packet_node_damage packet = {0};

    if (guest_lookup_object_8ffe8((int32_t)object_id) == 0)
        return;
    packet.opcode = EF_PACKET_NODE_DAMAGE;
    packet.node = object_id;
    packet.percent = (int16_t)b;
    packet.state = (int16_t)c;
    packet.shooter = (int16_t)g_hit_shooter;
    packet.weapon = d;
    EF_SEND_PACKET(packet);
}

/* 0x56444, 175 bytes. Send the unit's twelve option bytes and flag bits (command 0x11). */
void send_unit_options_56444(int16_t unit_id, uint16_t word_a, uint16_t word_b)
{
    ef_addr32 unit = lookup_filtered_indexed_object((int32_t)unit_id);
    ef_packet_unit_damage packet;
    uint8_t flags;
    uint8_t i;

    if (unit == 0)
        return;
    packet.opcode = EF_PACKET_UNIT_DAMAGE;
    packet.unit = unit_id;
    packet.percent = word_a;
    for (i = 0; i < 12; i++)
        packet.damage[i] = EF_UNIT(unit)->damage[i];
    flags = (uint8_t)(EF_UNIT(unit)->text_variant & 1u);
    if (EF_UNIT(unit)->flags & EF_UNIT_DYING)
        flags |= 2u;
    if (EF_UNIT(unit)->flags & EF_UNIT_CRIPPLED)
        flags |= 4u;
    if (EF_UNIT(unit)->flags & EF_UNIT_FREE)
        flags |= 8u;
    packet.flags = flags;
    packet.shooter = word_b;
    EF_SEND_PACKET(packet);
}

/* 0x56ccc, 73 bytes. Send the stored chat line as packet 0x2f when chat is allowed. */
void send_chat_line_56ccc(void)
{
    ef_packet_pending_text packet = {0};
    uint32_t i;

    if (g_network_host == 0)
        return;
    if (strlen_ds(0x001971b4u) == 0)
        return;
    if (g_player_slot_mask == 0)
        return;
    packet.opcode = EF_PACKET_PENDING_TEXT;
    for (i = 0; i < sizeof(packet.text); i++) {
        packet.text[i] = (char)EF_U8(0x001971b4u + i);
        if (packet.text[i] == 0)
            break;
    }
    EF_SEND_PACKET(packet);
}

/* 0x56f6c, 58 bytes. Send the three words at 0x12583c (command 0x34). */
void send_triple_56f6c(void)
{
    ef_packet_mission_clock packet;

    packet.opcode = EF_PACKET_MISSION_CLOCK;
    packet.hour = g_mission_hour;
    packet.minute = g_mission_minute;
    packet.second = g_mission_second;
    EF_SEND_PACKET(packet);
}

/* 0x57160, 55 bytes. */
void notify_unit_57160(ef_addr32 message)
{
    ef_addr32 unit = lookup_filtered_indexed_object((int32_t)EF_PACKET(unit, message)->index);
    uint32_t kind;

    if (unit == 0)
        return;
    kind = EF_UNIT(unit)->aircraft;
    if (kind == 0x20 || kind == 0x21)
        run_page_text_9e508(EF_UNIT(unit)->page, 0x29);
}

/* 0x571b8, 55 bytes. */
void notify_unit_571b8(ef_addr32 message)
{
    ef_addr32 unit = lookup_filtered_indexed_object((int32_t)EF_PACKET(unit, message)->index);
    uint32_t kind;

    if (unit == 0)
        return;
    kind = EF_UNIT(unit)->aircraft;
    if (kind == 0x20 || kind == 0x21)
        run_page_text_9e508(EF_UNIT(unit)->page, 0x28);
}

/* 0x573d0, 176 bytes. Send entry idx of the 48-byte table at 0x211af0 (command 0x3f). */
void send_table_entry_573d0(int16_t index, uint8_t value)
{
    const ef_map_entry *entry = (const ef_map_entry *)ef_guest_memory_ptr(EF_MAP_ENTRY_TABLE) + index;
    ef_packet_map_entry packet;

    packet.opcode = EF_PACKET_MAP_ENTRY;
    packet.position[0] = entry->x;
    packet.position[1] = entry->z;
    packet.position[2] = entry->y;
    packet.words[0] = entry->words[0];
    packet.words[1] = entry->words[1];
    packet.words[2] = entry->words[2];
    packet.flag_0 = (uint8_t)(entry->flags & 1u);
    packet.flag_1 = (uint8_t)((entry->flags >> 1) & 1u);
    packet.entry = index;
    packet.player = g_local_player;
    packet.id = entry->id;
    packet.placed = value;
    EF_SEND_PACKET(packet);
}

/* 0x748f4, 107 bytes. Send unit parameters when a remote unit is selected, otherwise defer to 0x74970. */
void send_or_defer_748f4(int16_t unit_id, uint32_t b, uint32_t c, uint8_t kind)
{
    ef_addr32 unit = lookup_filtered_indexed_object((int32_t)unit_id);

    if (unit == 0)
        return;
    if (g_network_game != 0 &&
        EF_UNIT(unit)->owner != (uint16_t)g_local_player &&
        (int16_t)EF_UNIT(unit)->owner != 0xff) {
        send_unit_params_55e94(unit_id, kind);
        return;
    }
    apply_unit_damage_74970(unit_id, b, c, kind);
}

/* 0x77034, 81 bytes. Send command 0x44/0x45/0x43 for kind 0/1/2. */
void send_slot_command_77034(int16_t unit_id, int16_t value, uint8_t kind)
{
    uint32_t command;

    if (kind == 0)
        command = 0x44;
    else if (kind == 1)
        command = 0x45;
    else if (kind == 2)
        command = 0x43;
    else
        return;
    dispatch_unit_event_46254((uint32_t)(int32_t)unit_id, (int32_t)value, command, kind, 0, 0);
}
