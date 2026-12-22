/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The text message a player types on the map page (packet 0x31). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define PLAYER_COUNT      EF_S16(0x001357b0u)
#define QUIT_REQUEST      EF_U16(0x00126518u)
#define MESSAGE_CHANNEL   EF_U8(0x001a666au)
#define RECEIVED_BY(i)    EF_U16(0x001a5dc0u + (uint32_t)((int32_t)(i) * 2))
#define PLAYER_NAME(i)    (0x001a62f0u + (uint32_t)(i) * 0x11u)

#define MESSAGE_TEXT      0x001a65e6u
#define MESSAGE_FORMAT    0x00185c60u /* "%s: %s" */

#define PACKET_MESSAGE    0x31u
#define PACKET_PLAYER     1u
#define PACKET_TEXT       2u
#define PACKET_CHANNEL    0x7au
#define PACKET_SIZE       0x7bu

#define ANSWER_TICKS      100u
#define RESEND_TICKS      2u

/* 0x56d94, 52 bytes. Whether every player has confirmed the message. */
uint8_t message_received_by_all_56d94(void)
{
	int16_t count = PLAYER_COUNT;
	int16_t i;

	for (i = 0; i < count; i++)
		if (RECEIVED_BY(i) == 0)
			return 0;
	return 1;
}

/* 0x56dc8, 202 bytes. Send the typed message, with the player's name in
 * front, again and again until everyone has confirmed it, the mission ends
 * or 100 ticks have passed. */
void send_map_message_56dc8(void)
{
	uint8_t packet[PACKET_SIZE + 1u];
	int16_t i;
	uint32_t deadline;

	for (i = 0; i < PLAYER_COUNT; i++)
		RECEIVED_BY(i) = 0;
	RECEIVED_BY(g_world_grid_marker) = 1;

	packet[0] = PACKET_MESSAGE;
	packet[PACKET_PLAYER] = g_world_grid_marker;
	packet[PACKET_CHANNEL] = MESSAGE_CHANNEL;
	guest_sprintf_a4342(ef_guest_address(packet + PACKET_TEXT), MESSAGE_FORMAT,
	                    PLAYER_NAME(packet[PACKET_PLAYER]), MESSAGE_TEXT);

	deadline = guest_callptr0_ret_x(g_clock_callback) + ANSWER_TICKS;
	while (!message_received_by_all_56d94() && QUIT_REQUEST == 0 &&
	       guest_callptr0_ret_x(g_clock_callback) < deadline) {
		append_packet_a3f74(ef_guest_address(packet), PACKET_SIZE);
		flush_pending_bytes_a3f30();
		wait_for_counter_15f748(RESEND_TICKS);
		get_net_data_581b0();
	}
}
