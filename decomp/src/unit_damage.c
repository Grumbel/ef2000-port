/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define LOCAL_OWNER 0x1a666bu        /* byte */
#define WATCHED_OBJECT 0x1f71cau     /* word */
#define NETWORK_GAME 0x127da9u       /* byte */
#define PAGE_TEXT_ENABLED 0x125847u  /* byte */
#define WATCHED_DAMAGE 0x1a3110u     /* double, damage percentage / 100 */
#define OPTION_WORD 0x197c28u        /* word */

#define O_OWNER 0x18u        /* word, 0xff = nobody */
#define O_ENTRY 0x20u        /* word, damage table entry */
#define O_FLAGS 0x24u        /* byte: 4 = immune, 0x10 = hit credited */
#define O_NO_TEXT 0xe9u      /* byte */
#define O_TEXT_ODD 0x19au    /* byte */
#define O_SEEN_STATE 0x16du  /* byte */
#define O_SEEN 0x16eu        /* byte */

static int object_is_local(ef_addr32 object)
{
	return EF_U16(object + O_OWNER) == (uint16_t)EF_U8(LOCAL_OWNER) || EF_S16(object + O_OWNER) == 0xff;
}

static void damage_page_text(ef_addr32 object, uint32_t odd_page, uint32_t even_page)
{
	if (EF_U8(object + O_NO_TEXT) == 0 && EF_U8(PAGE_TEXT_ENABLED) != 0)
		run_page_text_9e508(EF_S16(object + O_ENTRY), EF_U8(object + O_TEXT_ODD) != 0 ? odd_page : even_page);
}

static void credit_hit(ef_addr32 object, int16_t id)
{
	if ((EF_U8(object + O_FLAGS) & 0x10) == 0)
		credit_hit_74480(id);
	EF_U8(object + O_FLAGS) |= 0x10;
}

static void report_state(int16_t id, int16_t state, uint8_t weapon)
{
	record_combat_result_10750(id, state, weapon);
	if (EF_U8(NETWORK_GAME) != 0)
		send_packet_2b(id, state, weapon);
}

/* Apply a hit by WEAPON to object ID: read the damage percentage from the
   object's damage entry, classify it, then report, credit, destroy or
   page the result, raise the counters for heavy damage and push the
   object by the impulse vectors VA/VB. */
void apply_unit_damage_74970(int16_t id, ef_addr32 va, ef_addr32 vb, uint8_t weapon)
{
	ef_addr32 object = lookup_filtered_indexed_object(id);
	uint16_t words[3];
	double damage;
	uint16_t entry;
	uint8_t kind;

	if (object == 0 || !object_is_local(object))
		return;
	if (EF_U8(object + O_SEEN_STATE) == 1 || EF_U8(object + O_SEEN_STATE) == 2)
		EF_U8(object + O_SEEN) = 0;
	if ((EF_U8(object + O_FLAGS) & 4) != 0)
		return;

	open_entry_cd150(EF_S16(object + O_ENTRY));
	entry = cursor_table_word();
	if ((int16_t)entry == 0) {
		EF_U8(object + O_TEXT_ODD) = 0;
		if ((half_word_9c960() & 1u) != 0)
			EF_U8(object + O_TEXT_ODD) = 1;
	}
	if (add_progress_cd2e8(weapon) == 0) {
		entry = cursor_table_word();
		damage = (double)(int16_t)entry;
		kind = (uint8_t)classify_object_percentage((uint8_t)entry);
	} else {
		damage = 100.0;
		kind = 1;
	}
	if (id == EF_S16(WATCHED_OBJECT))
		EF_F64(WATCHED_DAMAGE) = damage * 0.01;

	switch (kind) {
	case 1:
		report_state(id, 1, weapon);
		credit_hit(object, id);
		release_object_74584(id);
		break;
	case 2:
		if ((EF_U8(object + O_FLAGS) & 0x10) == 0) {
			draw_object_entries_46168((uint32_t)(int32_t)id, 0x27, 0, 0, 0);
			words[0] = (uint16_t)(EF_S32(object) >> 8);
			words[1] = (uint16_t)(EF_S32(object + 4u) >> 8);
			words[2] = (uint16_t)(EF_S32(object + 8u) >> 8);
			start_positional_sound_7fcdc(8, (ef_addr32)(uintptr_t)words);
			if (id != EF_S16(WATCHED_OBJECT))
				draw_object_entries_46168((uint32_t)(int32_t)id, 0x11, 0, 0, 0);
		}
		if (object_uses_secondary_grid(id)) {
			report_state(id, 2, weapon);
		} else {
			report_state(id, 1, weapon);
			credit_hit(object, id);
		}
		damage_page_text(object, 0x29, 0x2c);
		destroy_unit_74718((uint32_t)(int32_t)id);
		break;
	case 3:
		damage_page_text(object, 0x28, 0x2b);
		draw_object_entries_46168((uint32_t)(int32_t)id, 0x27, 0, 0, 0);
		report_state(id, 3, weapon);
		break;
	case 4:
		damage_page_text(object, 0x27, 0x2a);
		draw_object_entries_46168((uint32_t)(int32_t)id, 0x27, 0, 0, 0);
		report_state(id, 3, weapon);
		break;
	}

	if (damage > 25.0)
		raise_random_counters_74ed8((uint32_t)(int32_t)id, (uint32_t)weapon + 1u);
	if (EF_U8(NETWORK_GAME) != 0 && object_is_local(object))
		send_unit_options_56444(id, (uint16_t)(int32_t)truncate_9d72c(damage), EF_U16(OPTION_WORD));
	apply_impulse_74d98((uint32_t)(int32_t)id, va, vb);
}
