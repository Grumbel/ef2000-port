/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"

static void pack16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static void pack32(uint8_t *p, uint32_t v)
{
    pack16(p, (uint16_t)v);
    pack16(p + 2, (uint16_t)(v >> 16));
}

/* 0x548a4, 60 bytes. EAX AX, EDX DX, EBX BL, ECX dword, then two
 * caller-stack dwords in that order. All eighteen packet bytes are defined. */
void send_packet_15(int16_t ax, int16_t dx, uint8_t tag, uint32_t value,
                    uint32_t stack_a, uint32_t stack_b)
{
    uint8_t bytes[18];
    bytes[0] = 0x15;
    pack16(bytes + 1, (uint16_t)ax);
    pack16(bytes + 3, (uint16_t)dx);
    bytes[5] = tag;
    pack32(bytes + 6, value);
    pack32(bytes + 10, stack_a);
    pack32(bytes + 14, stack_b);
    emit_command_packet(bytes, sizeof(bytes));
}

/* 0x55b44, 58 bytes. The stack argument contributes its low word; the
 * final byte is the global grid marker. Original callee cleans four bytes. */
void send_packet_41(int16_t dx, int16_t bx, uint8_t code, uint16_t stack_index)
{
    uint8_t bytes[9];
    bytes[0] = 0x41;
    pack16(bytes + 1, (uint16_t)dx);
    pack16(bytes + 3, (uint16_t)bx);
    bytes[5] = code;
    pack16(bytes + 6, stack_index);
    bytes[8] = g_local_player;
    emit_command_packet(bytes, sizeof(bytes));
}

/* 0x56974, 61 bytes. Three signed/raw AX/BX/DX words, one word and one
 * byte of game state. Note AX,BX,DX packet order (different from ABI). */
void send_packet_2b(int16_t ax, int16_t dx, int16_t bx)
{
    uint8_t bytes[10];
    bytes[0] = 0x2b;
    pack16(bytes + 1, (uint16_t)ax);
    pack16(bytes + 3, (uint16_t)bx);
    pack16(bytes + 5, (uint16_t)dx);
    pack16(bytes + 7, g_hit_shooter);
    bytes[9] = g_hit_weapon;
    emit_command_packet(bytes, sizeof(bytes));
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
