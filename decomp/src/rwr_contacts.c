/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Adding a threat to the radar warning receiver's contact list (0x65030). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define RWR_MAX_CONTACTS     100
#define NO_SIDE              4

/* Contact record (0x653d8 finds one by kind and id). */
#define CONTACT_POSITION     0x00u   /* three dwords */
#define CONTACT_EMITTER      0x11u   /* byte */
#define CONTACT_AGE          0x1au   /* word */
#define NO_EMITTER           0xffu

/* Source object fields. */
#define UNIT_TYPE            0x28u   /* int16 */
#define TAG_OWNER_SLOT       0x56u   /* word */

enum { KIND_PLANE = 1, KIND_NODE = 2, KIND_TAG_A = 3, KIND_TAG_B = 4 };

#define MSG_NO_PLANE         0x001860b4u  /* "AddToRWR()1 - could not find plane %hd" */
#define MSG_UNKNOWN_KIND_1   0x001860dcu  /* "AddToRWR()1 - Unknown type" */
#define MSG_UNKNOWN_KIND_2   0x001860f8u  /* "AddToRWR()2 - Unknown type" */

/* Kinds 3 and 4: the tag (high four bits of ID, low twelve bits the value)
 * linked to the player's slot, or 0. */
static ef_addr32 player_tag(int16_t id)
{
	ef_addr32 tag = find_ui_linked_tag((uint8_t)(id >> 12), (int16_t)(id & 0xfff));

	if (tag == 0u || EF_U16(tag + TAG_OWNER_SLOT) != (uint16_t)g_watched_unit)
		return 0;
	return tag;
}

/* Refresh a known contact from SOURCE's position. */
static void refresh_contact(ef_addr32 contact, ef_addr32 source, uint8_t emitter)
{
	EF_U32(contact + CONTACT_POSITION) = EF_U32(source);
	EF_U32(contact + CONTACT_POSITION + 4u) = EF_U32(source + 4u);
	EF_U32(contact + CONTACT_POSITION + 8u) = EF_U32(source + 8u);
	if (emitter != NO_EMITTER)
		EF_U8(contact + CONTACT_EMITTER) = emitter;
	EF_U16(contact + CONTACT_AGE) = 0;
}

static void add_contact(ef_addr32 source, uint8_t kind, int16_t id, uint8_t friendly, uint8_t emitter)
{
	activate_node_65410(EF_U32(source), EF_U32(source + 4u), EF_U32(source + 8u), kind, (uint16_t)id,
	                    friendly, emitter);
}

/* 0x65030, 813 bytes. Report the emitter of KIND and ID to the RWR: a
 * plane (indexed object), a scene node or a player-linked tag. A known
 * contact gets the source's position, the EMITTER byte unless it is 0xff,
 * and its age reset; otherwise, while fewer than 100 contacts are listed,
 * a new one is taken from the free list. A new plane contact records
 * whether it is on the player's side, and tag contacts carry no emitter. */
void add_to_rwr_65030(uint8_t kind, int16_t id, uint8_t emitter)
{
	ef_addr32 contact = find_node_653d8(kind, (uint16_t)id);
	ef_addr32 source;
	uint8_t friendly;

	if (contact != 0u) {
		switch (kind) {
		case KIND_PLANE:
			source = lookup_filtered_indexed_object(id);
			if (source == 0u) {
				guest_callptr2_x(g_gui_error_hook, MSG_NO_PLANE, (uint32_t)(int32_t)id);
				return;
			}
			break;
		case KIND_NODE:
			source = lookup_scene_node(id);
			break;
		case KIND_TAG_A:
		case KIND_TAG_B:
			source = player_tag(id);
			break;
		default:
			guest_callptr1_x(g_gui_error_hook, MSG_UNKNOWN_KIND_1);
			return;
		}
		if (source != 0u)
			refresh_contact(contact, source, emitter);
		return;
	}

	if ((int16_t)g_rwr_contact_count >= RWR_MAX_CONTACTS)
		return;
	switch (kind) {
	case KIND_PLANE:
		source = lookup_filtered_indexed_object(id);
		if (source == 0u)
			return;
		friendly = (int16_t)g_watched_side == EF_FLIGHT_GROUP(EF_S16(source + UNIT_TYPE))->side &&
		           (int16_t)g_watched_side != NO_SIDE;
		add_contact(source, kind, id, friendly, emitter);
		break;
	case KIND_NODE:
		/* The original tests the caller's EDI here instead of the lookup. */
		source = lookup_scene_node(id);
		if (source != 0u)
			add_contact(source, KIND_NODE, id, 0, emitter);
		break;
	case KIND_TAG_A:
	case KIND_TAG_B:
		source = player_tag(id);
		if (source != 0u)
			add_contact(source, kind, id, 0, 0);
		break;
	default:
		guest_callptr1_x(g_gui_error_hook, MSG_UNKNOWN_KIND_2);
		break;
	}
}

/* 0x62454, 160 bytes. Refresh the flight timers and run the per-frame entry updates. */
void update_flight(void)
{
    ef_addr32 unit = lookup_filtered_indexed_object(g_watched_unit);

    if (unit != 0 && g_local_paused == 0)
        g_radar_jammed = EF_UNIT(unit)->jammed;
    else
        g_radar_jammed = 0;
    if (g_local_paused == 0) {
        int16_t value = (int16_t)(EF_U16(0x001282aeu) - g_simulation_tick_step);

        EF_U16(0x001282aeu) = (uint16_t)value;
        if (value < 0)
            EF_U16(0x001282aeu) = 0x1964;
    }
    if (g_radar_jammed != 0 && (int16_t)EF_U16(0x001282aeu) < 0x1388)
        g_radar_jammed = 0;
    g_hostile_contact_count = 0;
    collect_radar_contacts_625d8();
    collect_view_contacts_62b84();
    step_damage_level_6322c();
    process_entries_62504();
}

/* 0x624f4, 16 bytes. Collect the contacts and add them to the warning display. The original runs on into 0x62504. */
void collect_and_show_contacts(void)
{
    apply_runtime_word_forward();
    collect_node_contacts_62edc();
    collect_view_contacts_62b84();
    process_entries_62504();
}

/* 0x62504, 67 bytes. Process every entry of the 0x17-byte table at 0x1a7d32. */
void process_entries_62504(void)
{
    int16_t i;

    for (i = 0; i < (int16_t)g_active_unit_record_count; i++) {
        uint32_t record = (uint32_t)(int32_t)i * 0x17u;

        add_to_rwr_65030(EF_U8(0x001a7d33u + record), EF_S16(0x001a7d34u + record), 0xff);
    }
}

/* 0x6319c, 32 bytes. Append a word to the 100-entry history ring. */
void push_history_6319c(uint16_t value)
{
    int32_t count = g_round_robin_count;

    if (count < 0x64) {
        EF_U16(0x001a78e0u + (uint32_t)(count * 2)) = value;
        g_round_robin_count = (uint16_t)((uint16_t)g_round_robin_count + 1u);
    }
}

/* 0x631fc, 45 bytes. True when a value is present in the history ring. */
uint8_t history_contains_631fc(uint16_t value)
{
    uint16_t i = (uint16_t)g_round_robin_count;
    uint8_t found = 0;

    if (i != 0) {
        do {
            i--;
            if (value == EF_U16(0x001a78e0u + (uint32_t)((int32_t)(int16_t)i * 2)))
                found = 1;
        } while (i != 0);
    }
    return found;
}

/* 0x64fa4, 107 bytes. Empty the RWR contact list and link its 100 28-byte
 * entries at 0x1a6d60 into the free list. */
void init_rwr_contact_list(void)
{
    int16_t i;
    g_rwr_contact_count = 0;
    g_notice_free_list = 0x001a6d60u;
    g_notice_list = 0;
    for (i = 0; i < 100; ++i) {
        uint32_t entry = (uint32_t)(int32_t)i * 0x1cu;
        EF_U8(entry + 0x001a6d6cu) = 0;
        if (i != 0) {
            uint32_t previous = (uint32_t)(int32_t)(i - 1) * 0x1cu;
            EF_U32(previous + 0x001a6d76u) = 0x001a6d60u + entry;
            EF_U32(entry + 0x001a6d72u) = previous + 0x001a6d60u;
        }
    }
    EF_U32(0x001a784au) = 0;
    EF_U32(0x001a6d72u) = 0;
}

/* 0x65360, 118 bytes. Find the active entry with type AL and id DX, unlink it and return it to the free list. */
void release_entry_65360(uint8_t type, uint16_t id)
{
    ef_addr32 node = g_notice_list;
    ef_addr32 next;
    ef_addr32 previous;
    while (node != 0) {
        if (EF_U8(node + 0xcu) == type && EF_U16(node + 0xeu) == id)
            break;
        node = EF_U32(node + 0x16u);
    }
    if (node == 0)
        return;
    EF_U8(node + 0xcu) = 0;
    next = EF_U32(node + 0x16u);
    previous = EF_U32(node + 0x12u);
    if (next != 0)
        EF_U32(next + 0x12u) = previous;
    if (previous != 0)
        EF_U32(previous + 0x16u) = next;
    else
        g_notice_list = next;
    EF_U32(node + 0x16u) = g_notice_free_list;
    EF_U32(node + 0x12u) = 0;
    g_notice_free_list = node;
    EF_U32(0x001a81aau) = g_rwr_contact_count - 1u;
}
