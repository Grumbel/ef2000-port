/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"

/* 0x548a4, 60 bytes. EAX AX, EDX DX, EBX BL, ECX dword, then two
 * caller-stack dwords in that order. All eighteen packet bytes are defined. */
void send_packet_15(int16_t ax, int16_t dx, uint8_t tag, uint32_t value,
                    uint32_t stack_a, uint32_t stack_b)
{
    ef_packet_unit_event packet;

    packet.opcode = EF_PACKET_UNIT_EVENT;
    packet.source = ax;
    packet.target = dx;
    packet.kind = tag;
    packet.value = value;
    packet.extra_a = stack_a;
    packet.extra_b = stack_b;
    EF_SEND_PACKET(packet);
}

/* 0x55b44, 58 bytes. The stack argument contributes its low word; the
 * final byte is the global grid marker. Original callee cleans four bytes. */
void send_packet_41(int16_t dx, int16_t bx, uint8_t code, uint16_t stack_index)
{
    ef_packet_decoy packet;

    packet.opcode = EF_PACKET_DECOY;
    packet.unit = dx;
    packet.value = bx;
    packet.code = code;
    packet.number = (int16_t)stack_index;
    packet.player = g_local_player;
    EF_SEND_PACKET(packet);
}

/* 0x56974, 61 bytes. Three signed/raw AX/BX/DX words, one word and one
 * byte of game state. Note AX,BX,DX packet order (different from ABI). */
void send_packet_2b(int16_t ax, int16_t dx, int16_t bx)
{
    ef_packet_unit_result packet;

    packet.opcode = EF_PACKET_UNIT_RESULT;
    packet.unit = ax;
    packet.percent = bx;
    packet.state = dx;
    packet.shooter = (int16_t)g_hit_shooter;
    packet.weapon = g_hit_weapon;
    EF_SEND_PACKET(packet);
}

/* 0x82790, 35 bytes. Write the "SOUNDFX=" line of the settings file: on or
 * off and the volume. */
void write_effects_setting(ef_addr32 destination)
{
    sprintf_pair(destination, 0x00188b58,
                          g_effects_available, g_effects_volume);
}

/* 0x827d0, 35 bytes. Write the "MUSIC=" line of the settings file: the
 * highest mode and the volume. */
void write_music_setting(ef_addr32 destination)
{
    sprintf_pair(destination, 0x00188b74,
                          g_music_available, g_music_volume);
}

/* 0x82bd4, 27 bytes. Write the "JOYSCALE=" line of the settings file. */
void write_joystick_scale_setting(ef_addr32 destination)
{
    sprintf_double(destination, 0x00188bfc, (double)g_joystick_scale);
}

/* 0x59484, 30 bytes. Mode byte 1 maps to 0; all others map to 1.
 * The input item is a full 32-bit guest pointer. */
void draw_tactical_item_mode(ef_addr32 item)
{
    draw_tactical_mode_item(g_tactical_display_mode == 1 ? 0u : 1u, item);
}

/* 0x5331c, 17 bytes. The indirect callback runs before sampling the byte. */
void refresh_tactical_indicator(void)
{
    read_tactical_indicator_callback();
    g_tactical_indicator_latch = g_tactical_indicator_source;
}
