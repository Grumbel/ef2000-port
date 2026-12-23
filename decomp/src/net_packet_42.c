/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Network packet 0x42: a grid record slot changed remotely. */

#define UNIT_STRIDE 0xca
#define UNIT_SLOT 0x8e
#define NO_SLOT_VALUE (-304.8)

static ef_addr32 record_slot(int16_t record)
{
	return g_group_table + (int32_t)record * UNIT_STRIDE + UNIT_SLOT;
}

void net_packet_42_55bf8(ef_addr32 data)
{
	int16_t unit = (int16_t)g_player_unit;
	int16_t record;
	double value;

	if (lookup_filtered_indexed_object(unit) == 0)
		return;
	record = g_watched_group;
	if (EF_S16(data + 1) != record)
		return;
	EF_U8(record_slot(record)) = EF_U8(data + 3);

	if (EF_U8(data + 5) != 0) {
		/* Only follow the change when the previous slot still shows the
		   remembered value (or none). */
		double previous = g_grid_remembered_slot_height;
		value = unit_slot_value_84f60(unit, (uint8_t)(EF_U8(record_slot(record)) - 1));
		if (!(value == previous) && value != 0.0)
			return;
	}

	value = unit_slot_value_84f60(unit, EF_U8(record_slot(record)));
	g_grid_remembered_slot_height = value == 0.0 ? NO_SLOT_VALUE : value;
	if (g_autopilot_mode == 0)
		g_grid_displayed_slot_height = g_grid_remembered_slot_height;
}
