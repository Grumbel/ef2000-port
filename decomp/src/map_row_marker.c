/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))
#define EF_U8(a)  (*(uint8_t *)ef_guest_memory_ptr((ef_addr32)(a)))

#define ROW_STRIDE   0x45
#define ROW_X        0x07   /* int32, 1/2048 map pixels */
#define ROW_Y        0x0f   /* int32, 1/2048 map pixels, north up */
#define ROW_HEADING  0x14   /* int16 */
#define ROW_TYPE     0x1c   /* uint8, vehicle or ship */
#define ROW_SIDE     0x1d   /* int16 */

#define MAP_SIZE     400

#define HEADING_SCALE EF_F64(0x0018448au)
#define HEADING_MUL_A EF_F64(0x00184492u)
#define HEADING_MUL_B EF_F64(0x0018449au)

enum {
	COLOR_IDLE = 4,
	COLOR_COMMAND = 5,
	COLOR_COMMAND_OTHER = 6,
	IDLE_FLAGS = 0x1fff
};

static int16_t clamp_map(int16_t value)
{
	if (value < 0)
		value = 0;
	if (value > MAP_SIZE - 1)
		value = MAP_SIZE - 1;
	return value;
}

/* 0x41b98. Draw the campaign map marker of ground site ROW. The colour shows
 * whether it carries a group command, the symbol its side. */
void draw_map_site(int16_t row)
{
	ef_addr32 rec = g_ground_sites + (uint32_t)((int32_t)row * ROW_STRIDE);
	int16_t x = clamp_map((int16_t)(EF_S32(rec + ROW_X) >> 11));
	int16_t y = clamp_map((int16_t)(MAP_SIZE - (EF_S32(rec + ROW_Y) >> 11)));
	int16_t symbol;
	int32_t color;
	uint32_t flags;

	/* ORIGINAL: the heading is converted and then never used. */
	(void)truncate_9d72c(((double)EF_S16(rec + ROW_HEADING) * HEADING_SCALE + 1.0)
		* HEADING_MUL_A * HEADING_MUL_B);

	if (site_is_ship(EF_U8(rec + ROW_TYPE)) != 0u) {
		color = site_is_supply_ship(EF_U8(rec + ROW_TYPE)) == 0u
			? COLOR_COMMAND_OTHER : COLOR_COMMAND;
		flags = 0;
	} else {
		color = COLOR_IDLE;
		flags = IDLE_FLAGS;
	}

	switch (EF_S16(rec + ROW_SIDE)) {
	case 1:
		symbol = 3;
		break;
	case 2:
		symbol = 5;
		break;
	default:
		symbol = 1;
		break;
	}
	guest_fn_4110c(color, symbol, x, y, flags);
}

/* 0x41ec8, 54 bytes. A destroyer, frigate, cruiser or submarine. */
uint32_t ship_is_warship(uint32_t type)
{
    type &= 0xffu;
    return type >= EF_SHIP_TYPE_42 && type <= EF_SHIP_VANGUARD;
}

/* 0x41f24, 63 bytes. Clear the 20 seven-byte slots and rebuild the screen buffer. */
void clear_slots_41f24(void)
{
    int16_t i;

    for (i = 0; i < 0x14; i++) {
        uint32_t record = (uint32_t)i * 7u;

        EF_U8(0x001a4a0cu + record) = 0;
        EF_U16(0x001a4a0du + record) = 0;
        EF_U16(0x001a4a0fu + record) = 0;
        EF_U8(0x001a4a12u + record) = 0;
    }
    g_tactical_ring_cursor = 0;
    guest_fn_413b0();
}

/* 0x41df4, 24 bytes. An oil tanker or supply ship. */
uint32_t ship_is_supply_ship(uint8_t type)
{
    return type == EF_SHIP_OIL_TANKER || type == EF_SHIP_SUPPLY_SHIP;
}

/* 0x41e0c, 24 bytes. ship_is_supply_ship for the type of a site. */
uint32_t site_is_supply_ship(uint8_t type)
{
    return type == EF_SITE_SHIPS + EF_SHIP_OIL_TANKER || type == EF_SITE_SHIPS + EF_SHIP_SUPPLY_SHIP;
}

/* 0x41e84, 28 bytes. A carrier. ORIGINAL: asks for 0x16, which is
 * no ship, where the Nimitz (1) belongs. */
uint32_t ship_is_carrier(uint8_t type)
{
    return type == EF_SHIP_INVINCIBLE || type == 0x16 || type == EF_SHIP_KUZNETSOV;
}

/* 0x41ea0, 38 bytes. A truck or transporter. */
uint32_t vehicle_is_truck(uint8_t type)
{
    return type == EF_VEHICLE_BEDFORD_1 || type == EF_VEHICLE_BEDFORD_2
        || type == EF_VEHICLE_JUG_1 || type == EF_VEHICLE_JUG_2 || type == EF_VEHICLE_JUG_3;
}

/* 0x41f00, 34 bytes. A tank or an armoured carrier. */
uint32_t vehicle_is_armour(uint8_t type)
{
    return type == EF_VEHICLE_CHALLENGER || type == EF_VEHICLE_T80 || type == EF_VEHICLE_BMP_1
        || type == EF_VEHICLE_WARRIOR;
}

/* 0x41da4, 0x4f bytes. Whether the type of a site is a ship. */
uint32_t site_is_ship(uint8_t type)
{
    return type >= EF_SITE_SHIPS + EF_SHIP_INVINCIBLE && type <= EF_SITE_SHIPS + EF_SHIP_SUPPLY_SHIP;
}

/* 0x41e24, 93 bytes. A gun, a rocket launcher, an air defence system or a
 * radar. */
uint32_t vehicle_is_air_defence(uint32_t type)
{
    switch (type & 0xffu) {
    case EF_VEHICLE_VULCAN:
    case EF_VEHICLE_M198:
    case EF_VEHICLE_MLRS:
    case EF_VEHICLE_M110:
    case EF_VEHICLE_M1973:
    case EF_VEHICLE_PATRIOT_1:
    case EF_VEHICLE_PATRIOT_2:
    case EF_VEHICLE_RAPIER:
    case EF_VEHICLE_RM70:
    case EF_VEHICLE_ROLAND:
    case EF_VEHICLE_MARCONI_S373:
    case EF_VEHICLE_MARCONI_S723:
    case EF_VEHICLE_SA_6:
    case EF_VEHICLE_SA_11:
    case EF_VEHICLE_SHILKA:
        return 1;
    default:
        return 0;
    }
}
