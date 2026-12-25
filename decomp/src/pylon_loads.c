/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The stores that each type of aircraft carries for each kind of target
 * (EF_LOAD_...). Pylons come in pairs, left and right; single ones are under
 * the fuselage. NONE leaves a pylon as it was, which is empty, because
 * load_plane_pylons clears all of them first. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define ONE(store)  EF_WEAPON_##store
#define PAIR(store) EF_WEAPON_##store, EF_WEAPON_##store

static void put_stores(ef_addr32 pylons, const uint8_t *stores, uint32_t count)
{
	uint32_t i;

	for (i = 0; i < count; ++i)
		if (stores[i] != EF_WEAPON_NONE)
			EF_U8(pylons + i) = stores[i];
}

static uint32_t load_row(uint8_t kind)
{
	return kind < EF_LOAD_KINDS ? kind : EF_LOAD_STANDARD;
}

/* 0xba13c, 359 bytes. EF2000. Half of the anti-radar loads have rockets in place of
 * the cluster bombs. */
void load_ef2000_pylons(ef_addr32 pylons, uint8_t kind)
{
	static const uint8_t loads[EF_LOAD_KINDS][13] = {
		/* standard */ { PAIR(ASRAAM), PAIR(MK_82), PAIR(MK_83), PAIR(AMRAAM), ONE(S225), ONE(AMRAAM), ONE(S225), ONE(AMRAAM), ONE(CENTRE_FUEL) },
		/* bombs */ { PAIR(ASRAAM), PAIR(MK_82), PAIR(MK_83), PAIR(AMRAAM), ONE(S225), ONE(AMRAAM), ONE(S225), ONE(AMRAAM), ONE(CENTRE_FUEL) },
		/* rockets */ { PAIR(ASRAAM), PAIR(MK_82), PAIR(MAVERICK), PAIR(MAVERICK), ONE(NONE), ONE(S225), ONE(NONE), ONE(S225), ONE(CENTRE_FUEL) },
		/* guided bombs */ { PAIR(ASRAAM), PAIR(GBU_12), PAIR(GBU_16), PAIR(AMRAAM), ONE(S225), ONE(TIALD_POD), ONE(S225), ONE(AMRAAM), ONE(CENTRE_FUEL) },
		/* air */ { PAIR(ASRAAM), PAIR(ASRAAM), PAIR(AMRAAM), PAIR(AMRAAM), ONE(S225), ONE(AMRAAM), ONE(S225), ONE(AMRAAM), ONE(CENTRE_FUEL) },
		/* sea */ { PAIR(ASRAAM), PAIR(ASRAAM), PAIR(SEA_EAGLE), PAIR(AMRAAM), ONE(S225), ONE(AMRAAM), ONE(S225), ONE(AMRAAM), ONE(CENTRE_FUEL) },
		/* anti radar */ { PAIR(ASRAAM), PAIR(ALARM), PAIR(ALARM), PAIR(BL_755), ONE(S225), ONE(AMRAAM), ONE(S225), ONE(AMRAAM), ONE(CENTRE_FUEL) },
		/* runway */ { PAIR(ASRAAM), PAIR(DURANDAL), PAIR(DURANDAL), PAIR(AMRAAM), ONE(S225), ONE(AMRAAM), ONE(S225), ONE(AMRAAM), ONE(CENTRE_FUEL) }
	};
	static const uint8_t anti_radar_with_rockets[13] = {
		PAIR(ASRAAM), PAIR(CRV_7), PAIR(ALARM), PAIR(ALARM), ONE(S225), ONE(AMRAAM), ONE(S225), ONE(AMRAAM), ONE(CENTRE_FUEL)
	};

	if (kind == EF_LOAD_ANTI_RADAR && (step_generator_a45b3() & 1u) != 0u)
		put_stores(pylons, anti_radar_with_rockets, sizeof anti_radar_with_rockets);
	else
		put_stores(pylons, loads[load_row(kind)], sizeof loads[0]);
}

/* 0xba77c, 105 bytes. F-14. */
void load_f14_pylons(ef_addr32 pylons, uint8_t kind)
{
	static const uint8_t loads[EF_LOAD_KINDS][6] = {
		/* standard */ { PAIR(MK_83), PAIR(S225), PAIR(S225) },
		/* bombs */ { PAIR(MK_83), PAIR(S225), PAIR(S225) },
		/* rockets */ { PAIR(MK_83), PAIR(S225), PAIR(S225) },
		/* guided bombs */ { PAIR(GBU_16), PAIR(S225), PAIR(S225) },
		/* air */ { PAIR(AMRAAM), PAIR(S225), PAIR(S225) },
		/* sea */ { PAIR(SEA_EAGLE), PAIR(S225), PAIR(S225) },
		/* anti radar */ { PAIR(ALARM), PAIR(ALARM), PAIR(ALARM) },
		/* runway */ { PAIR(DURANDAL), PAIR(S225), PAIR(S225) }
	};

	put_stores(pylons, loads[load_row(kind)], sizeof loads[0]);
}

/* 0xba6a0, 189 bytes. F-15. */
void load_f15_pylons(ef_addr32 pylons, uint8_t kind)
{
	static const uint8_t loads[EF_LOAD_KINDS][7] = {
		/* standard */ { PAIR(ASRAAM), PAIR(MK_83), PAIR(NONE), ONE(MK_83) },
		/* bombs */ { PAIR(ASRAAM), PAIR(MK_83), PAIR(NONE), ONE(MK_83) },
		/* rockets */ { PAIR(CRV_7), PAIR(CRV_7), PAIR(AMRAAM), ONE(NONE) },
		/* guided bombs */ { PAIR(ASRAAM), PAIR(GBU_16), PAIR(NONE), ONE(LASER_POD) },
		/* air */ { PAIR(ASRAAM), PAIR(AMRAAM), PAIR(AMRAAM), ONE(NONE) },
		/* sea */ { PAIR(ASRAAM), PAIR(SEA_EAGLE), PAIR(NONE), ONE(ECM_POD) },
		/* anti radar */ { PAIR(ASRAAM), PAIR(ALARM), PAIR(AMRAAM), ONE(AMRAAM) },
		/* runway */ { PAIR(DURANDAL), PAIR(DURANDAL), PAIR(AMRAAM), ONE(DURANDAL) }
	};

	put_stores(pylons, loads[load_row(kind)], sizeof loads[0]);
}

/* 0xba580, 257 bytes. F-16. */
void load_f16_pylons(ef_addr32 pylons, uint8_t kind)
{
	static const uint8_t loads[EF_LOAD_KINDS][9] = {
		/* standard */ { PAIR(ASRAAM), PAIR(ASRAAM), PAIR(MK_82), PAIR(MK_82), ONE(MK_82) },
		/* bombs */ { PAIR(ASRAAM), PAIR(ASRAAM), PAIR(MK_82), PAIR(MK_82), ONE(MK_82) },
		/* rockets */ { PAIR(ASRAAM), PAIR(ASRAAM), PAIR(CRV_7), PAIR(CRV_7), ONE(NONE) },
		/* guided bombs */ { PAIR(ASRAAM), PAIR(ASRAAM), PAIR(GBU_12), PAIR(GBU_12), ONE(GBU_12) },
		/* air */ { PAIR(ASRAAM), PAIR(AMRAAM), PAIR(AMRAAM), PAIR(AMRAAM), ONE(NONE) },
		/* sea */ { PAIR(ASRAAM), PAIR(AMRAAM), PAIR(SEA_EAGLE), PAIR(NONE), ONE(NONE) },
		/* anti radar */ { PAIR(ASRAAM), PAIR(BL_755), PAIR(ALARM), PAIR(ALARM), ONE(ECM_POD) },
		/* runway */ { PAIR(ASRAAM), PAIR(ASRAAM), PAIR(DURANDAL), PAIR(DURANDAL), ONE(DURANDAL) }
	};

	put_stores(pylons, loads[load_row(kind)], sizeof loads[0]);
}

/* 0xba460, 257 bytes. F/A-18. */
void load_f18_pylons(ef_addr32 pylons, uint8_t kind)
{
	static const uint8_t loads[EF_LOAD_KINDS][9] = {
		/* standard */ { PAIR(MK_82), PAIR(MK_82), PAIR(MK_83), PAIR(AMRAAM), ONE(NONE) },
		/* bombs */ { PAIR(MK_82), PAIR(MK_82), PAIR(MK_83), PAIR(AMRAAM), ONE(NONE) },
		/* rockets */ { PAIR(ASRAAM), PAIR(CRV_7), PAIR(CRV_7), PAIR(AMRAAM), ONE(NONE) },
		/* guided bombs */ { PAIR(GBU_12), PAIR(GBU_12), PAIR(GBU_16), PAIR(AMRAAM), ONE(LASER_POD) },
		/* air */ { PAIR(ASRAAM), PAIR(AMRAAM), PAIR(AMRAAM), PAIR(AMRAAM), ONE(NONE) },
		/* sea */ { PAIR(ASRAAM), PAIR(ASRAAM), PAIR(SEA_EAGLE), PAIR(AMRAAM), ONE(NONE) },
		/* anti radar */ { PAIR(ASRAAM), PAIR(ALARM), PAIR(ALARM), PAIR(AMRAAM), ONE(ECM_POD) },
		/* runway */ { PAIR(DURANDAL), PAIR(DURANDAL), PAIR(DURANDAL), PAIR(AMRAAM), ONE(NONE) }
	};

	put_stores(pylons, loads[load_row(kind)], sizeof loads[0]);
}

/* 0xba40c, 56 bytes. F-22. */
void load_f22_pylons(ef_addr32 pylons, uint8_t kind)
{
	static const uint8_t standard[8] = { PAIR(S225), PAIR(AMRAAM), PAIR(AMRAAM), PAIR(ASRAAM) };
	static const uint8_t with_guided_bombs[8] = { PAIR(GBU_12), PAIR(GBU_12), PAIR(AMRAAM), PAIR(ASRAAM) };

	put_stores(pylons, kind == EF_LOAD_GUIDED_BOMBS ? with_guided_bombs : standard, sizeof standard);
}

/* 0xbad70, 193 bytes. JAS 39. */
void load_jas39_pylons(ef_addr32 pylons, uint8_t kind)
{
	static const uint8_t loads[EF_LOAD_KINDS][6] = {
		/* standard */ { PAIR(MK_82), PAIR(MK_82), PAIR(MK_82) },
		/* bombs */ { PAIR(MK_82), PAIR(MK_82), PAIR(MK_82) },
		/* rockets */ { PAIR(CRV_7), PAIR(MAVERICK), PAIR(AMRAAM) },
		/* guided bombs */ { PAIR(GBU_16), PAIR(GBU_16), PAIR(GBU_16) },
		/* air */ { PAIR(ASRAAM), PAIR(AMRAAM), PAIR(S225) },
		/* sea */ { PAIR(ASRAAM), PAIR(SEA_EAGLE), PAIR(AMRAAM) },
		/* anti radar */ { PAIR(ALARM), PAIR(ALARM), PAIR(AMRAAM) },
		/* runway */ { PAIR(DURANDAL), PAIR(DURANDAL), PAIR(DURANDAL) }
	};

	put_stores(pylons, loads[load_row(kind)], sizeof loads[0]);
}

/* 0xba804, 185 bytes. Harrier. */
void load_harrier_pylons(ef_addr32 pylons, uint8_t kind)
{
	static const uint8_t loads[EF_LOAD_KINDS][7] = {
		/* standard */ { PAIR(MK_82), PAIR(MK_82), PAIR(MK_82), ONE(MK_82) },
		/* bombs */ { PAIR(MK_82), PAIR(MK_82), PAIR(MK_82), ONE(MK_82) },
		/* rockets */ { PAIR(CRV_7), PAIR(CRV_7), PAIR(CRV_7), ONE(CRV_7) },
		/* guided bombs */ { PAIR(GBU_12), PAIR(GBU_12), PAIR(GBU_12), ONE(GBU_12) },
		/* air */ { PAIR(ASRAAM), PAIR(ASRAAM), PAIR(AMRAAM), ONE(NONE) },
		/* sea */ { PAIR(MK_82), PAIR(MK_82), PAIR(MK_82), ONE(MK_82) },
		/* anti radar */ { PAIR(ASRAAM), PAIR(ALARM), PAIR(ALARM), ONE(NONE) },
		/* runway */ { PAIR(ASRAAM), PAIR(DURANDAL), PAIR(DURANDAL), ONE(DURANDAL) }
	};

	put_stores(pylons, loads[load_row(kind)], sizeof loads[0]);
}

/* 0xba8dc, 201 bytes. Sea Harrier. */
void load_sea_harrier_pylons(ef_addr32 pylons, uint8_t kind)
{
	static const uint8_t loads[EF_LOAD_KINDS][7] = {
		/* standard */ { PAIR(MK_82), PAIR(MK_82), PAIR(MK_82), ONE(MK_82) },
		/* bombs */ { PAIR(MK_82), PAIR(MK_82), PAIR(MK_82), ONE(MK_82) },
		/* rockets */ { PAIR(CRV_7), PAIR(CRV_7), PAIR(CRV_7), ONE(CRV_7) },
		/* guided bombs */ { PAIR(GBU_12), PAIR(GBU_12), PAIR(GBU_12), ONE(GBU_12) },
		/* air */ { PAIR(ASRAAM), PAIR(ASRAAM), PAIR(AMRAAM), ONE(NONE) },
		/* sea */ { PAIR(ASRAAM), PAIR(SEA_EAGLE), PAIR(NONE), ONE(NONE) },
		/* anti radar */ { PAIR(ASRAAM), PAIR(ALARM), PAIR(ALARM), ONE(NONE) },
		/* runway */ { PAIR(ASRAAM), PAIR(DURANDAL), PAIR(DURANDAL), ONE(DURANDAL) }
	};

	put_stores(pylons, loads[load_row(kind)], sizeof loads[0]);
}

/* The loads of the Su-27, Su-33 and Su-35. */
static void load_su27_family_pylons(ef_addr32 pylons, uint8_t kind)
{
	static const uint8_t loads[EF_LOAD_KINDS][8] = {
		/* standard */ { PAIR(APHID), PAIR(FAB_500), PAIR(ARCHER), PAIR(ARCHER) },
		/* bombs */ { PAIR(APHID), PAIR(FAB_500), PAIR(ARCHER), PAIR(ARCHER) },
		/* rockets */ { PAIR(APHID), PAIR(S_5), PAIR(ARCHER), PAIR(ARCHER) },
		/* guided bombs */ { PAIR(APHID), PAIR(KAB_500), PAIR(ARCHER), PAIR(ARCHER) },
		/* air */ { PAIR(APHID), PAIR(ALAMO), PAIR(ARCHER), PAIR(ARCHER) },
		/* sea */ { PAIR(APHID), PAIR(MOSKIT), PAIR(ARCHER), PAIR(ARCHER) },
		/* anti radar */ { PAIR(APHID), PAIR(KILTER), PAIR(ARCHER), PAIR(ARCHER) },
		/* runway */ { PAIR(APHID), PAIR(FAB_250_HD), PAIR(ARCHER), PAIR(ARCHER) }
	};

	put_stores(pylons, loads[load_row(kind)], sizeof loads[0]);
}

/* 0xba9c4, 107 bytes. Su-27. */
void load_su27_pylons(ef_addr32 pylons, uint8_t kind)
{
	load_su27_family_pylons(pylons, kind);
}

/* 0xbaa4c, 107 bytes. Su-33. The loads of the Su-27. */
void load_su33_pylons(ef_addr32 pylons, uint8_t kind)
{
	load_su27_family_pylons(pylons, kind);
}

/* 0xbaad4, 107 bytes. Su-35. The loads of the Su-27. */
void load_su35_pylons(ef_addr32 pylons, uint8_t kind)
{
	load_su27_family_pylons(pylons, kind);
}

/* 0xbab5c, 85 bytes. MiG-21. */
void load_mig21_pylons(ef_addr32 pylons, uint8_t kind)
{
	static const uint8_t loads[EF_LOAD_KINDS][4] = {
		/* standard */ { PAIR(FAB_250), PAIR(FAB_250) },
		/* bombs */ { PAIR(FAB_250), PAIR(FAB_250) },
		/* rockets */ { PAIR(S_5), PAIR(S_5) },
		/* guided bombs */ { PAIR(FAB_250), PAIR(FAB_250) },
		/* air */ { PAIR(ALAMO), PAIR(ALAMO) },
		/* sea */ { PAIR(FAB_250), PAIR(FAB_250) },
		/* anti radar */ { PAIR(FAB_250), PAIR(FAB_250) },
		/* runway */ { PAIR(FAB_250_HD), PAIR(FAB_250_HD) }
	};

	put_stores(pylons, loads[load_row(kind)], sizeof loads[0]);
}

/* 0xbabd0, 162 bytes. MiG-27. */
void load_mig27_pylons(ef_addr32 pylons, uint8_t kind)
{
	static const uint8_t loads[EF_LOAD_KINDS][6] = {
		/* standard */ { PAIR(FAB_500), PAIR(FAB_250), PAIR(FAB_250) },
		/* bombs */ { PAIR(FAB_500), PAIR(FAB_250), PAIR(FAB_250) },
		/* rockets */ { PAIR(S_5), ONE(KERRY), ONE(ALAMO), ONE(KERRY), ONE(ALAMO) },
		/* guided bombs */ { PAIR(KAB_500), PAIR(KAB_500), PAIR(KAB_500) },
		/* air */ { PAIR(APHID), PAIR(ALAMO), PAIR(ALAMO) },
		/* sea */ { PAIR(FAB_500), PAIR(FAB_250), PAIR(FAB_250) },
		/* anti radar */ { PAIR(KILTER), PAIR(ALAMO), PAIR(ALAMO) },
		/* runway */ { PAIR(NONE), PAIR(FAB_250_HD), PAIR(FAB_250_HD) }
	};

	put_stores(pylons, loads[load_row(kind)], sizeof loads[0]);
}

/* 0xbac90, 193 bytes. MiG-29. */
void load_mig29_pylons(ef_addr32 pylons, uint8_t kind)
{
	static const uint8_t loads[EF_LOAD_KINDS][6] = {
		/* standard */ { PAIR(FAB_250), PAIR(FAB_250), PAIR(FAB_250) },
		/* bombs */ { PAIR(FAB_250), PAIR(FAB_250), PAIR(FAB_250) },
		/* rockets */ { PAIR(S_5), PAIR(KERRY), PAIR(ALAMO) },
		/* guided bombs */ { PAIR(KAB_500), PAIR(KAB_500), PAIR(KAB_500) },
		/* air */ { PAIR(APHID), PAIR(ALAMO), PAIR(ARCHER) },
		/* sea */ { PAIR(APHID), PAIR(MOSKIT), PAIR(ALAMO) },
		/* anti radar */ { PAIR(KILTER), PAIR(KILTER), PAIR(ALAMO) },
		/* runway */ { PAIR(FAB_250_HD), PAIR(FAB_250_HD), PAIR(FAB_250_HD) }
	};

	put_stores(pylons, loads[load_row(kind)], sizeof loads[0]);
}

/* 0xba2c0, 249 bytes. MiG-31. */
void load_mig31_pylons(ef_addr32 pylons, uint8_t kind)
{
	static const uint8_t loads[EF_LOAD_KINDS][8] = {
		/* standard */ { PAIR(ALAMO), PAIR(ARCHER), PAIR(KAB_500), PAIR(KAB_500) },
		/* bombs */ { PAIR(ALAMO), PAIR(FAB_250), PAIR(FAB_250), PAIR(FAB_250) },
		/* rockets */ { PAIR(S_5), PAIR(S_5), PAIR(KERRY), PAIR(ALAMO) },
		/* guided bombs */ { PAIR(ALAMO), PAIR(ARCHER), PAIR(KAB_500), PAIR(KAB_500) },
		/* air */ { PAIR(ALAMO), PAIR(ARCHER), PAIR(ARCHER), PAIR(ARCHER) },
		/* sea */ { PAIR(APHID), PAIR(MOSKIT), PAIR(MOSKIT), PAIR(ALAMO) },
		/* anti radar */ { PAIR(KILTER), PAIR(KILTER), PAIR(KILTER), PAIR(ALAMO) },
		/* runway */ { PAIR(ALAMO), PAIR(FAB_250_HD), PAIR(FAB_250_HD), PAIR(FAB_250_HD) }
	};

	put_stores(pylons, loads[load_row(kind)], sizeof loads[0]);
}

/* 0xbae34, 23 bytes. F-117. */
void load_f117_pylons(ef_addr32 pylons, uint8_t kind)
{
	static const uint8_t standard[2] = { PAIR(GBU_16) };
	static const uint8_t with_bombs[2] = { PAIR(MK_82) };

	put_stores(pylons, kind == EF_LOAD_BOMBS ? with_bombs : standard, sizeof standard);
}

/* 0xbae4c, 16 bytes. F-111. The same load for every target. */
void load_f111_pylons(ef_addr32 pylons, uint8_t kind)
{
	static const uint8_t stores[4] = { PAIR(ASRAAM), PAIR(AMRAAM) };

	(void)kind;
	put_stores(pylons, stores, sizeof stores);
}

/* 0xbae78, 169 bytes. Tornado. */
void load_tornado_pylons(ef_addr32 pylons, uint8_t kind)
{
	static const uint8_t loads[EF_LOAD_KINDS][6] = {
		/* standard */ { PAIR(MK_83), PAIR(MK_83), PAIR(MK_83) },
		/* bombs */ { PAIR(MK_83), PAIR(MK_83), PAIR(MK_83) },
		/* rockets */ { PAIR(CRV_7), PAIR(CRV_7), PAIR(CRV_7) },
		/* guided bombs */ { PAIR(GBU_16), PAIR(GBU_16), ONE(GBU_16), ONE(TIALD_POD) },
		/* air */ { PAIR(MK_83), PAIR(MK_83), PAIR(MK_83) },
		/* sea */ { PAIR(SEA_EAGLE), PAIR(AMRAAM), PAIR(AMRAAM) },
		/* anti radar */ { PAIR(ALARM), PAIR(ALARM), ONE(ALARM), ONE(ECM_POD) },
		/* runway */ { PAIR(DURANDAL), PAIR(DURANDAL), PAIR(DURANDAL) }
	};

	put_stores(pylons, loads[load_row(kind)], sizeof loads[0]);
}

/* 0xbaf24, 8 bytes. Tu-16. It carries nothing. */
void load_tu16_pylons(ef_addr32 pylons, uint8_t kind)
{
	(void)kind;
	EF_U8(pylons) = EF_WEAPON_NONE;
	EF_U8(pylons + 1u) = EF_WEAPON_NONE;
}

/* 0xbaf48, 125 bytes. Tu-26. */
void load_tu26_pylons(ef_addr32 pylons, uint8_t kind)
{
	static const uint8_t loads[EF_LOAD_KINDS][8] = {
		/* standard */ { PAIR(FAB_500), PAIR(FAB_500), PAIR(FAB_500), PAIR(FAB_500) },
		/* bombs */ { PAIR(FAB_500), PAIR(FAB_500), PAIR(FAB_500), PAIR(FAB_500) },
		/* rockets */ { PAIR(FAB_500), PAIR(FAB_500), PAIR(FAB_500), PAIR(FAB_500) },
		/* guided bombs */ { PAIR(KAB_500), PAIR(KAB_500), PAIR(KAB_500), PAIR(KAB_500) },
		/* air */ { PAIR(FAB_500), PAIR(FAB_500), PAIR(FAB_500), PAIR(FAB_500) },
		/* sea */ { PAIR(MOSKIT), PAIR(NONE), PAIR(NONE), PAIR(NONE) },
		/* anti radar */ { PAIR(FAB_500), PAIR(FAB_500), PAIR(FAB_500), PAIR(FAB_500) },
		/* runway */ { PAIR(FAB_250_HD), PAIR(FAB_250_HD), PAIR(FAB_250_HD), PAIR(FAB_250_HD) }
	};

	put_stores(pylons, loads[load_row(kind)], sizeof loads[0]);
}

/* 0xbafe4, 169 bytes. Su-34. */
void load_su34_pylons(ef_addr32 pylons, uint8_t kind)
{
	static const uint8_t loads[EF_LOAD_KINDS][6] = {
		/* standard */ { PAIR(FAB_500), PAIR(FAB_500), PAIR(FAB_500) },
		/* bombs */ { PAIR(FAB_500), PAIR(FAB_500), PAIR(FAB_500) },
		/* rockets */ { PAIR(S_5), PAIR(S_5), PAIR(S_5) },
		/* guided bombs */ { PAIR(KAB_500), PAIR(KAB_500), PAIR(KAB_500) },
		/* air */ { PAIR(FAB_500), PAIR(FAB_500), PAIR(FAB_500) },
		/* sea */ { PAIR(MOSKIT), PAIR(MOSKIT), PAIR(MOSKIT) },
		/* anti radar */ { PAIR(KILTER), PAIR(KILTER), PAIR(KILTER) },
		/* runway */ { PAIR(FAB_250_HD), PAIR(FAB_250_HD), PAIR(FAB_250_HD) }
	};

	put_stores(pylons, loads[load_row(kind)], sizeof loads[0]);
}

/* 0xbb1ac, 225 bytes. A-10. */
void load_a10_pylons(ef_addr32 pylons, uint8_t kind)
{
	static const uint8_t loads[EF_LOAD_KINDS][10] = {
		/* standard */ { PAIR(MK_83), PAIR(MK_83), PAIR(MK_83), PAIR(MK_83), PAIR(MK_83) },
		/* bombs */ { PAIR(MK_83), PAIR(MK_83), PAIR(MK_83), PAIR(MK_83), PAIR(MK_83) },
		/* rockets */ { PAIR(CRV_7), PAIR(CRV_7), PAIR(CRV_7), PAIR(CRV_7), PAIR(CRV_7) },
		/* guided bombs */ { PAIR(GBU_16), PAIR(GBU_16), PAIR(GBU_16), PAIR(GBU_16), PAIR(GBU_16) },
		/* air */ { PAIR(MK_83), PAIR(MK_83), PAIR(MK_83), PAIR(MK_83), PAIR(MK_83) },
		/* sea */ { PAIR(MK_83), PAIR(MK_83), PAIR(MK_83), PAIR(MK_83), PAIR(MK_83) },
		/* anti radar */ { PAIR(ALARM), PAIR(ALARM), PAIR(ALARM), PAIR(ALARM), PAIR(ALARM) },
		/* runway */ { PAIR(DURANDAL), PAIR(DURANDAL), PAIR(DURANDAL), PAIR(DURANDAL), PAIR(DURANDAL) }
	};

	put_stores(pylons, loads[load_row(kind)], sizeof loads[0]);
}

/* 0xbb0ac, 225 bytes. Su-25. */
void load_su25_pylons(ef_addr32 pylons, uint8_t kind)
{
	static const uint8_t loads[EF_LOAD_KINDS][10] = {
		/* standard */ { PAIR(FAB_500), PAIR(FAB_500), PAIR(FAB_500), PAIR(FAB_500), PAIR(FAB_500) },
		/* bombs */ { PAIR(FAB_500), PAIR(FAB_500), PAIR(FAB_500), PAIR(FAB_500), PAIR(FAB_500) },
		/* rockets */ { PAIR(S_5), PAIR(S_5), PAIR(S_5), PAIR(S_5), PAIR(S_5) },
		/* guided bombs */ { PAIR(KAB_500), PAIR(KAB_500), PAIR(KAB_500), PAIR(KAB_500), PAIR(KAB_500) },
		/* air */ { PAIR(FAB_500), PAIR(FAB_500), PAIR(FAB_500), PAIR(FAB_500), PAIR(FAB_500) },
		/* sea */ { PAIR(FAB_500), PAIR(FAB_500), PAIR(FAB_500), PAIR(FAB_500), PAIR(FAB_500) },
		/* anti radar */ { PAIR(KILTER), PAIR(KILTER), PAIR(KILTER), PAIR(KILTER), PAIR(KILTER) },
		/* runway */ { PAIR(FAB_250_HD), PAIR(FAB_250_HD), PAIR(FAB_250_HD), PAIR(FAB_250_HD), PAIR(FAB_250_HD) }
	};

	put_stores(pylons, loads[load_row(kind)], sizeof loads[0]);
}

/* 0xba3bc, 40 bytes. AH-1. The same load for every target. */
void load_ah1_pylons(ef_addr32 pylons, uint8_t kind)
{
	static const uint8_t stores[10] = { PAIR(S225), PAIR(S225), PAIR(S225), PAIR(S225), PAIR(S225) };

	(void)kind;
	put_stores(pylons, stores, sizeof stores);
}

/* 0xba3e4, 40 bytes. Mi-24. The same load for every target. */
void load_mi24_pylons(ef_addr32 pylons, uint8_t kind)
{
	static const uint8_t stores[10] = { PAIR(S_5), PAIR(S_5), PAIR(S_5), PAIR(S_5), PAIR(S_5) };

	(void)kind;
	put_stores(pylons, stores, sizeof stores);
}

/* 0xbb324, 353 bytes. Load the 20 PYLONS of an aircraft of type PLANE for a
 * target of KIND. Transports, tankers, the CH-47 and the Mi-26 carry nothing. */
void load_plane_pylons(uint32_t pylons, uint32_t plane, uint32_t kind)
{
	uint8_t load = (uint8_t)kind;

	fill_bytes_b3fb0(pylons, EF_WEAPON_NONE, 20u);
	switch ((uint8_t)plane) {
	case EF_PLANE_EF2000: load_ef2000_pylons(pylons, load); break;
	case EF_PLANE_F14: load_f14_pylons(pylons, load); break;
	case EF_PLANE_F15: load_f15_pylons(pylons, load); break;
	case EF_PLANE_F16: load_f16_pylons(pylons, load); break;
	case EF_PLANE_F18: load_f18_pylons(pylons, load); break;
	case EF_PLANE_F22: load_f22_pylons(pylons, load); break;
	case EF_PLANE_JAS39: load_jas39_pylons(pylons, load); break;
	case EF_PLANE_HARRIER: load_harrier_pylons(pylons, load); break;
	case EF_PLANE_SEA_HARRIER: load_sea_harrier_pylons(pylons, load); break;
	case EF_PLANE_SU27: load_su27_pylons(pylons, load); break;
	case EF_PLANE_SU33: load_su33_pylons(pylons, load); break;
	case EF_PLANE_SU35: load_su35_pylons(pylons, load); break;
	case EF_PLANE_MIG21: load_mig21_pylons(pylons, load); break;
	case EF_PLANE_MIG27: load_mig27_pylons(pylons, load); break;
	case EF_PLANE_MIG29: load_mig29_pylons(pylons, load); break;
	case EF_PLANE_MIG31: load_mig31_pylons(pylons, load); break;
	case EF_PLANE_F117: load_f117_pylons(pylons, load); break;
	case EF_PLANE_F111: load_f111_pylons(pylons, load); break;
	case EF_PLANE_TORNADO: load_tornado_pylons(pylons, load); break;
	case EF_PLANE_TU16: load_tu16_pylons(pylons, load); break;
	case EF_PLANE_TU26: load_tu26_pylons(pylons, load); break;
	case EF_PLANE_SU34: load_su34_pylons(pylons, load); break;
	case EF_PLANE_A10: load_a10_pylons(pylons, load); break;
	case EF_PLANE_SU25: load_su25_pylons(pylons, load); break;
	case EF_PLANE_AH1: load_ah1_pylons(pylons, load); break;
	case EF_PLANE_MI24: load_mi24_pylons(pylons, load); break;
	default: break;
	}
}
