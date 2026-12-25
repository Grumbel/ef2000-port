/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Network packet 0x29: a projectile launched by another player. */

#define NET_PROJECTILE_RECORD 0x1a663cu /* 43-byte copy of the last packet */

void net_packet_29_56084(ef_addr32 data)
{
	const ef_packet_projectile *packet = EF_PACKET(projectile, data);
	uint8_t saved_updates = g_animation_step_due;
	int16_t target = packet->player;
	uint32_t i;

	if (target != -1 && (uint16_t)target != (uint16_t)g_local_player)
		return;
	if (remember_value_56018(packet->id) != 0)
		return;

	g_projectile_new_x = packet->new_position[0];
	g_projectile_new_y = packet->new_position[1];
	g_projectile_new_z = packet->new_position[2];
	g_projectile_old_x = packet->old_position[0];
	g_projectile_old_y = packet->old_position[1];
	g_projectile_old_z = packet->old_position[2];
	g_projectile_segment[0] = (int16_t)packet->new_position[0];
	g_projectile_segment[1] = (int16_t)packet->new_position[1];
	g_projectile_segment[2] = (int16_t)packet->new_position[2];
	g_projectile_segment[3] = (int16_t)packet->old_position[0];
	g_projectile_segment[4] = (int16_t)packet->old_position[1];
	g_projectile_segment[5] = (int16_t)packet->old_position[2];

	if (lookup_plane_cell_7ae88((uint32_t)(int32_t)packet->plane,
	                            packet->old_position[0], packet->cell_y,
	                            packet->old_position[2]) != 0) {
		g_impact_cursor = cursor_word_at_2();
		g_animation_step_due = 1;
		pack_runtime_position(packet->heading, packet->old_position[0],
		                      packet->old_position[2], 0);
		record_area_result((uint32_t)(int32_t)packet->turn,
		                 (uint32_t)(int32_t)packet->progress);
		add_progress_cd2e8((uint32_t)(int32_t)packet->progress);
		for (i = 0; i < sizeof(*packet); i++)
			EF_U8(NET_PROJECTILE_RECORD + i) = EF_U8(data + i);
		g_animation_step_due = saved_updates;
	}
	send_dword_marker_packet_2a(packet->id);
}
