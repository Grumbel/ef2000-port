/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Packets sent to the other players. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

static void put16(uint8_t *bytes, uint32_t offset, uint16_t value)
{
    bytes[offset] = (uint8_t)value;
    bytes[offset + 1] = (uint8_t)(value >> 8);
}

/* 0x54688, 53 bytes. Mark the unit as pending (0xfe) and send command 0x0d. */
void send_unit_pending_54688(int16_t unit_id, uint8_t value)
{
    ef_addr32 unit = lookup_filtered_indexed_object((int32_t)unit_id);
    uint8_t bytes[4] = {0};

    if (unit == 0)
        return;
    EF_UNIT(unit)->owner = 0xfe;
    bytes[0] = 0x0d;
    put16(bytes, 1, (uint16_t)unit_id);
    bytes[3] = value;
    emit_command_packet(bytes, sizeof(bytes));
}

/* 0x546e8, 56 bytes. Mark the owner record as pending (0xfe) and send command 0x17. */
void send_owner_pending_546e8(int16_t owner, uint8_t value)
{
    uint8_t bytes[4] = {0};

    EF_FLIGHT_GROUP(owner)->owner = 0xfe;
    bytes[0] = 0x17;
    put16(bytes, 1, (uint16_t)owner);
    bytes[3] = value;
    emit_command_packet(bytes, sizeof(bytes));
}

static void put32(uint8_t *bytes, uint32_t offset, uint32_t value)
{
    put16(bytes, offset, (uint16_t)value);
    put16(bytes, offset + 2, (uint16_t)(value >> 16));
}

/* 0x54720, 100 bytes. Send the position block of object id (command 0x21). */
void send_object_block_54720(int16_t object_id)
{
    ef_addr32 object = guest_lookup_object_8ffe8((int32_t)object_id);
    uint8_t bytes[0x19] = {0};

    if (object == 0)
        return;
    bytes[0] = 0x21;
    put16(bytes, 1, EF_U16(object + 0x16u));
    put32(bytes, 3, EF_U32(object));
    put32(bytes, 7, EF_U32(object + 4u));
    put32(bytes, 0xb, EF_U32(object + 8u));
    put16(bytes, 0xf, EF_U16(object + 0xcu));
    put16(bytes, 0x11, EF_U16(object + 0xeu));
    put16(bytes, 0x13, EF_U16(object + 0x10u));
    put32(bytes, 0x15, EF_U32(object + 0x12u));
    emit_command_packet(bytes, sizeof(bytes));
}

/* 0x54784, 125 bytes. Send one 0x44-byte sub-record of the object (command 0x22). */
void send_object_part_54784(int16_t object_id, int16_t part)
{
    ef_addr32 object = guest_lookup_object_8ffe8((int32_t)object_id);
    uint8_t bytes[0xc] = {0};
    uint32_t offset;

    if (object == 0)
        return;
    offset = (uint32_t)((int32_t)part * 0x44);
    bytes[0] = 0x22;
    put16(bytes, 1, (uint16_t)object_id);
    put16(bytes, 3, (uint16_t)part);
    put16(bytes, 5, EF_U16(EF_U32(object + 0x48u) + offset + 0xcu));
    put16(bytes, 7, EF_U16(EF_U32(object + 0x48u) + offset + 0xeu));
    bytes[9] = (uint8_t)((EF_U16(EF_U32(object + 0x48u) + offset + 0x16u) >> 2) & 1u);
    put16(bytes, 0xa, EF_U16(EF_U32(object + 0x48u) + offset + 0x42u));
    emit_command_packet(bytes, sizeof(bytes));
}

/* 0x55aac, 152 bytes. Send the full state of a record (command 0x0e). */
void send_record_state_55aac(ef_addr32 record)
{
    uint8_t bytes[0x1e] = {0};
    uint8_t kind = EF_U8(record + 0x18u);

    bytes[0] = 0x0e;
    bytes[0x18] = kind;
    put32(bytes, 1, EF_U32(record));
    put32(bytes, 5, EF_U32(record + 4u));
    put32(bytes, 9, EF_U32(record + 8u));
    put16(bytes, 0xd, EF_U16(record + 0xcu));
    put16(bytes, 0xf, EF_U16(record + 0xeu));
    put16(bytes, 0x11, EF_U16(record + 0x10u));
    bytes[0x13] = g_local_player;
    put16(bytes, 0x14, EF_U16(record + 0x54u));
    if (kind == 0x20 || kind == 0x1f) {
        ef_addr32 linked = EF_U32(record + 0x4bu);

        if (linked != 0)
            put16(bytes, 0x16, EF_U16(linked + 0x16u));
    } else {
        put16(bytes, 0x16, EF_U16(record + 0x56u));
    }
    put32(bytes, 0x19, EF_U32(record + 0x26u));
    bytes[0x1d] = EF_U8(record + 0x58u);
    emit_command_packet(bytes, sizeof(bytes));
}

/* 0x55dac, 62 bytes. Send a position vector and a word (command 0x0f). */
void send_vector_55dac(ef_addr32 vector, uint16_t value)
{
    uint8_t bytes[0x11] = {0};

    bytes[0] = 0x0f;
    put32(bytes, 1, EF_U32(vector));
    put32(bytes, 5, EF_U32(vector + 4u));
    put32(bytes, 9, EF_U32(vector + 8u));
    bytes[0xd] = g_local_player;
    put16(bytes, 0xf, value);
    emit_command_packet(bytes, sizeof(bytes));
}

/* 0x55dec, 45 bytes. Send the word at +0x54 of the record (command 0x10). */
void send_record_word_55dec(ef_addr32 record)
{
    uint8_t bytes[0x10] = {0};

    bytes[0] = 0x10;
    bytes[0xd] = g_local_player;
    put16(bytes, 0xe, EF_U16(record + 0x54u));
    emit_command_packet(bytes, sizeof(bytes));
}

/* 0x55e1c, 120 bytes. Send the parameter block for an object (command 0x28). */
void send_object_params_55e1c(int16_t object_id, uint8_t kind, uint16_t extra)
{
    uint8_t bytes[0x12] = {0};

    if (guest_lookup_object_8ffe8((int32_t)object_id) == 0)
        return;
    bytes[0] = 0x28;
    put16(bytes, 1, (uint16_t)object_id);
    put16(bytes, 3, kind);
    put16(bytes, 5, g_hit_shooter);
    put16(bytes, 7, (uint16_t)g_hit_x);
    put16(bytes, 9, (uint16_t)g_hit_z);
    put16(bytes, 0xb, (uint16_t)g_runtime_residual_x);
    put16(bytes, 0xd, (uint16_t)g_runtime_residual_y);
    bytes[0xf] = g_hit_on_mapped_object;
    put16(bytes, 0x10, extra);
    emit_command_packet(bytes, sizeof(bytes));
}

/* Shared tail of the 0x197c24 parameter block, bytes 0x5..0xf (or 0x4..0xe). */
static void put_params(uint8_t *bytes, uint32_t offset)
{
    put16(bytes, offset, g_hit_shooter);
    put16(bytes, offset + 2, (uint16_t)g_hit_x);
    put16(bytes, offset + 4, (uint16_t)g_hit_z);
    put16(bytes, offset + 6, (uint16_t)g_runtime_residual_x);
    put16(bytes, offset + 8, (uint16_t)g_runtime_residual_y);
    bytes[offset + 10] = g_hit_on_mapped_object;
}

/* 0x55e94, 119 bytes. Send the parameter block for a unit (command 0x23). */
void send_unit_params_55e94(int16_t unit_id, uint8_t kind)
{
    uint8_t bytes[0x10] = {0};

    if (lookup_filtered_indexed_object((int32_t)unit_id) == 0)
        return;
    bytes[0] = 0x23;
    put16(bytes, 1, (uint16_t)unit_id);
    bytes[3] = kind;
    bytes[4] = g_local_player;
    put_params(bytes, 5);
    emit_command_packet(bytes, sizeof(bytes));
}

/* 0x55f0c, 69 bytes. Send an object's parameters with four caller words (command 0x27). */
void send_object_words_55f0c(int16_t object_id, uint16_t b, uint16_t c, uint16_t d)
{
    uint8_t bytes[0xe] = {0};

    if (guest_lookup_object_8ffe8((int32_t)object_id) == 0)
        return;
    bytes[0] = 0x27;
    put16(bytes, 1, (uint16_t)object_id);
    put16(bytes, 6, b);
    put16(bytes, 8, c);
    put16(bytes, 0xa, g_hit_shooter);
    put16(bytes, 0xc, d);
    emit_command_packet(bytes, sizeof(bytes));
}

/* 0x56444, 175 bytes. Send the unit's twelve option bytes and flag bits (command 0x11). */
void send_unit_options_56444(int16_t unit_id, uint16_t word_a, uint16_t word_b)
{
    ef_addr32 unit = lookup_filtered_indexed_object((int32_t)unit_id);
    uint8_t bytes[0x14] = {0};
    uint8_t flags;
    uint8_t i;

    if (unit == 0)
        return;
    bytes[0] = 0x11;
    put16(bytes, 1, (uint16_t)unit_id);
    put16(bytes, 0x10, word_a);
    for (i = 0; i < 0xc; i++)
        bytes[3 + i] = EF_U8(unit + 0x18eu + i);
    flags = (uint8_t)((bytes[0xf] & 0xfeu) | (EF_U8(unit + 0x19au) & 1u));
    flags = (EF_UNIT(unit)->flags & EF_UNIT_DYING) ? (uint8_t)(flags | 2u) : (uint8_t)(flags & 0xfdu);
    flags = (EF_UNIT(unit)->flags & EF_UNIT_CRIPPLED) ? (uint8_t)(flags | 4u) : (uint8_t)(flags & 0xfbu);
    flags = (EF_UNIT(unit)->flags & EF_UNIT_FREE) ? (uint8_t)(flags | 8u) : (uint8_t)(flags & 0xf7u);
    bytes[0xf] = flags;
    put16(bytes, 0x12, word_b);
    emit_command_packet(bytes, sizeof(bytes));
}

/* 0x56ccc, 73 bytes. Send the stored chat line as packet 0x2f when chat is allowed. */
void send_chat_line_56ccc(void)
{
    uint8_t packet[0x68];
    uint32_t i;

    if (g_network_host == 0)
        return;
    if (strlen_ds(0x001971b4u) == 0)
        return;
    if (g_player_slot_mask == 0)
        return;
    for (i = 0; i < sizeof(packet); i++)
        packet[i] = 0;
    packet[0] = 0x2f;
    for (i = 0; i < 0x64; i++) {
        uint8_t c = EF_U8(0x001971b4u + i);

        packet[1 + i] = c;
        if (c == 0)
            break;
    }
    emit_command_packet(packet, 0x65);
}

/* 0x56f6c, 58 bytes. Send the three words at 0x12583c (command 0x34). */
void send_triple_56f6c(void)
{
    uint8_t bytes[7] = {0};

    bytes[0] = 0x34;
    put16(bytes, 1, g_mission_hour);
    put16(bytes, 3, g_mission_minute);
    put16(bytes, 5, g_mission_second);
    emit_command_packet(bytes, sizeof(bytes));
}

/* 0x57160, 55 bytes. */
void notify_unit_57160(ef_addr32 message)
{
    ef_addr32 unit = lookup_filtered_indexed_object((int32_t)EF_S16(message + 1u));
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
    ef_addr32 unit = lookup_filtered_indexed_object((int32_t)EF_S16(message + 1u));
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
    ef_addr32 entry = 0x00211af0u + (uint32_t)((int32_t)index * 48);
    uint8_t bytes[0x1c] = {0};

    bytes[0] = 0x3f;
    put32(bytes, 1, EF_U32(entry));
    put32(bytes, 5, EF_U32(entry + 4u));
    put32(bytes, 9, EF_U32(entry + 8u));
    put16(bytes, 0xd, EF_U16(entry + 0xcu));
    put16(bytes, 0xf, EF_U16(entry + 0xeu));
    put16(bytes, 0x11, EF_U16(entry + 0x10u));
    bytes[0x13] = (uint8_t)(EF_U16(entry + 0x24u) & 1u);
    bytes[0x14] = (uint8_t)((EF_U16(entry + 0x24u) >> 1) & 1u);
    put16(bytes, 0x15, (uint16_t)index);
    put16(bytes, 0x19, g_local_player);
    put16(bytes, 0x17, EF_U16(entry + 0x2eu));
    bytes[0x1b] = value;
    emit_command_packet(bytes, sizeof(bytes));
}

/* 0x748f4, 107 bytes. Send unit parameters when a remote unit is selected, otherwise defer to 0x74970. */
void send_or_defer_748f4(int16_t unit_id, uint32_t b, uint32_t c, uint8_t kind)
{
    ef_addr32 unit = lookup_filtered_indexed_object((int32_t)unit_id);

    if (unit == 0)
        return;
    if (g_network_game != 0 &&
        EF_UNIT(unit)->owner != (uint16_t)g_local_player &&
        ((int32_t)EF_U32(unit + 0x16u) >> 16) != 0xff) {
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
