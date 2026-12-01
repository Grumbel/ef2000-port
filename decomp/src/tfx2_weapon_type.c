/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Mapping from the game's weapon types to the TFX2 contact generator's
 * weapon numbers. Countermeasures and a few weapons have no TFX2
 * counterpart; asking for one reports it through the error hook and
 * yields 0, as does type 0 (no weapon) without a report. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define WEAPON_TYPES 45

/* Error texts for the weapon types TFX2 does not know. */
#define TEXT_FLARE_INVALID    0x0018a660u /* "weapons: Weapons type FLARE is invalid." */
#define TEXT_CHAFF_INVALID    0x0018a688u
#define TEXT_DART_INVALID     0x0018a6b0u
#define TEXT_HARPOON_INVALID  0x0018a6d8u
#define TEXT_ROLAND_INVALID   0x0018a704u
#define TEXT_SAN6_INVALID     0x0018a730u
#define TEXT_SAN9_INVALID     0x0018a758u
#define TEXT_UNKNOWN_TYPE     0x0018a780u /* "TFX2ConGen - Unknown weapon type %d" */

typedef void (EF_CDECL *error_hook_fn)(ef_addr32 format, ...);

struct tfx2_weapon {
	uint8_t number;      /* TFX2 weapon number */
	ef_addr32 invalid;   /* nonzero: report this text instead */
};

static const struct tfx2_weapon tfx2_weapons[WEAPON_TYPES] = {
	{ 0x00, 0 },                    /* 0: no weapon */
	{ 0x1b, 0 }, { 0x01, 0 }, { 0x02, 0 }, { 0x03, 0 },
	{ 0x04, 0 }, { 0x08, 0 }, { 0x09, 0 }, { 0x0a, 0 },
	{ 0x0b, 0 }, { 0x10, 0 }, { 0x11, 0 }, { 0x12, 0 },
	{ 0x13, 0 }, { 0x14, 0 }, { 0x15, 0 }, { 0x15, 0 },
	{ 0x05, 0 }, { 0x06, 0 }, { 0x07, 0 }, { 0x0d, 0 },
	{ 0x0c, 0 }, { 0x0e, 0 }, { 0x0f, 0 }, { 0x16, 0 },
	{ 0x17, 0 }, { 0x18, 0 }, { 0x19, 0 }, { 0x1a, 0 },
	{ 0x1c, 0 }, { 0x1d, 0 },
	{ 0, TEXT_FLARE_INVALID },      /* 31 */
	{ 0, TEXT_CHAFF_INVALID },      /* 32 */
	{ 0x1e, 0 }, { 0x1f, 0 }, { 0x20, 0 },
	{ 0, TEXT_DART_INVALID },       /* 36 */
	{ 0, TEXT_HARPOON_INVALID },    /* 37 */
	{ 0x23, 0 }, { 0x24, 0 },
	{ 0, TEXT_ROLAND_INVALID },     /* 40 */
	{ 0x22, 0 }, { 0x21, 0 },
	{ 0, TEXT_SAN6_INVALID },       /* 43 */
	{ 0, TEXT_SAN9_INVALID },       /* 44 */
};

static error_hook_fn error_hook(void)
{
	return (error_hook_fn)(uintptr_t)g_gui_error_hook;
}

/* 0x8ac64  size 0x172  Return the TFX2 weapon number of weapon TYPE. */
uint8_t tfx2_weapon_type_8ac64(int32_t type)
{
	const struct tfx2_weapon *weapon;

	if ((uint32_t)type >= WEAPON_TYPES) {
		error_hook()(TEXT_UNKNOWN_TYPE, type);
		return 0;
	}
	weapon = &tfx2_weapons[type];
	if (weapon->invalid != 0) {
		error_hook()(weapon->invalid);
		return 0;
	}
	return weapon->number;
}
