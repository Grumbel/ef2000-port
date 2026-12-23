/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Creating the air-defence site records for each source unit: a record per
 * open entry and variant, its crew record and, for half of them, the
 * site's missile or gun system (0xafc5c). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define ALLOC_FAILED         0x0018dc94u  /* "CG Unable to alloc" */
#define CREW_NAME            0x0018dca8u  /* "biggles" */
#define CREW_ALLOC_FAILED    0x0018dcb0u  /* "Unable to alloc pilot" */

#define SOURCE_NEXT          0x04u   /* pointer */
#define SOURCE_SIDE          0x09u   /* byte; 0 and 2 western, 1, 3 and 4 eastern */
#define SOURCE_VARIANT       0x0bu   /* byte */
#define SOURCE_POSITION      0x16u   /* 18 bytes */
#define POSITION_SIZE        18u


enum { SIDE_WEST_A = 0, SIDE_EAST_A = 1, SIDE_WEST_B = 2, SIDE_EAST_B = 3, SIDE_EAST_C = 4 };

/* Allocate a copy of the guest string TEXT. */
static ef_addr32 duplicate_text(ef_addr32 text, ef_addr32 failure)
{
	ef_addr32 copy = guest_fn_cc6c0_x(strlen_ds(text) + 1u, failure);
	uint32_t i = 0;

	do
		EF_U8(copy + i) = EF_U8(text + i);
	while (EF_U8(text + i++) != 0u);
	return copy;
}

static void set_system(ef_addr32 site, uint8_t system, ef_addr32 name)
{
	EF_MOBILE(site)->type = system;
	EF_MOBILE(site)->name = duplicate_text(name, ALLOC_FAILED);
}

/* ROLL is 0..9: 0-4 the long-range system, 5-7 the medium one, 8-9 guns. */
static void choose_system(ef_addr32 site, uint8_t side, uint16_t roll)
{
	switch (side) {
	case SIDE_EAST_A:
	case SIDE_EAST_B:
	case SIDE_EAST_C:
		if (roll < 5u)
			set_system(site, 0x17, 0x0018dcd0u);       /* "SA 11" */
		else if (roll < 8u)
			set_system(site, 0x16, 0x0018dcd8u);       /* "SA 6" */
		else
			set_system(site, 0x1a, 0x0018dce0u);       /* "ZSU 23 4 Shilka" */
		break;
	case SIDE_WEST_A:
	case SIDE_WEST_B:
		if (roll < 5u)
			set_system(site, 0x0e, 0x0018dcf0u);       /* "Patriot" */
		else if (roll < 8u)
			set_system(site, 0x11, 0x0018dcf8u);       /* "Rapier" */
		else
			set_system(site, 0x08, 0x0018dd00u);       /* "M163 Vulcan" */
		break;
	}
}

static void init_crew(ef_addr32 site, ef_addr32 source)
{
	ef_addr32 crew = EF_MOBILE(site)->pilot;
	uint32_t i;

	EF_PILOT(crew)->name = duplicate_text(CREW_NAME, CREW_ALLOC_FAILED);
	EF_PILOT(crew)->position = 0;
	fill_bytes_b3fb0(ef_guest_address(EF_PILOT(EF_MOBILE(site)->pilot)->reserved_5), 0, 4);
	EF_MOBILE(site)->weapon_load = 0;
	EF_MOBILE(site)->reserved_53 = 0;
	for (i = 0; i < POSITION_SIZE; i++)
		EF_U8(ef_guest_address(&EF_MOBILE(site)->position) + i) = EF_U8(source + SOURCE_POSITION + i);
	EF_PILOT(EF_MOBILE(site)->pilot)->missions = 0;
}

static ef_addr32 create_site(ef_addr32 source, uint16_t index)
{
	ef_addr32 site = guest_fn_cc6c0_x((uint32_t)sizeof(ef_campaign_mobile), ALLOC_FAILED);
	ef_addr32 crew;

	fill_bytes_b3fb0(site, 0, (uint32_t)sizeof(ef_campaign_mobile));
	crew = guest_fn_cc6c0_x((uint32_t)sizeof(ef_campaign_pilot), ALLOC_FAILED);
	EF_MOBILE(site)->pilot = crew;
	fill_bytes_b3fb0(crew, 0, (uint32_t)sizeof(ef_campaign_pilot));
	EF_MOBILE(site)->assigned = 0;
	EF_MOBILE(site)->kind = EF_MISSION_KIND_GROUND;
	EF_MOBILE(site)->status = EF_STATUS_OK;
	EF_MOBILE(site)->side = EF_U8(source + SOURCE_SIDE);
	fill_bytes_b3fb0(ef_guest_address(EF_MOBILE(site)->missions), 0xff, 4);
	fill_bytes_b3fb0(ef_guest_address(EF_MOBILE(site)->flights), 0xff, 4);
	fill_bytes_b3fb0(ef_guest_address(EF_MOBILE(site)->positions), 0xff, 4);
	EF_MOBILE(site)->base = -1;
	EF_MOBILE(site)->mission_count = 0;
	EF_MOBILE(site)->repair = 0;
	EF_MOBILE(site)->health = 100;
	EF_MOBILE(site)->reserved_33[0] = -1;
	EF_MOBILE(site)->reserved_33[1] = -1;
	EF_MOBILE(site)->reserved_33[2] = -1;
	EF_MOBILE(site)->reserved_33[3] = -1;
	EF_MOBILE(site)->number = index;
	if (EF_MOBILE(site)->pilot != 0u)
		init_crew(site, source);
	return site;
}

/* 0xafc5c, 902 bytes. For every unit in the list whose first node is at
 * *SOURCES, create a site record per open entry (0xcc840) and variant
 * (0xcc894 of its variant byte), numbered on from the index of the record
 * at *TAIL. Half of them (generator bit) get a system by the unit's side;
 * each is inserted at the head of the HEAD/TAIL list. With TAIL 0 the
 * original numbers from an uninitialised stack word; this starts at 0. */
void create_defence_sites_afc5c(ef_addr32 head, ef_addr32 tail, ef_addr32 sources)
{
	ef_addr32 source, site;
	uint16_t index = 0, roll;
	int16_t entries, variants, entry, variant;

	if (tail != 0u)
		index = (uint16_t)(EF_MOBILE(EF_U32(tail))->number + 1u);
	for (source = EF_U32(sources); source != 0u; source = EF_U32(source + SOURCE_NEXT)) {
		entries = (int16_t)count_open_entries_cc840(source);
		if (entries == 0)
			continue;
		variants = (int16_t)pick_variant_cc894(EF_U8(source + SOURCE_VARIANT));
		for (entry = 0; entry < entries; entry++) {
			roll = (uint16_t)((uint16_t)step_generator_a45b3() % 10u);
			for (variant = 0; variant < variants; variant++) {
				site = create_site(source, index++);
				if ((uint16_t)step_generator_a45b3() % 2u != 0u)
					choose_system(site, EF_U8(source + SOURCE_SIDE), roll);
				list_insert_head(site, head, tail);
			}
		}
	}
}
