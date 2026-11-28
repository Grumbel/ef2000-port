/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Adding a threat to the radar warning receiver's contact list (0x65030). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

typedef void (EF_CDECL *ef_rwr_error)(ef_addr32, ...);
#define ERROR_HOOK           EF_U32(0x00132a74u)
#define REPORT_ERROR         ((ef_rwr_error)(uintptr_t)ERROR_HOOK)

#define RWR_CONTACT_COUNT    EF_S16(0x001a81aau)
#define RWR_MAX_CONTACTS     100
#define PLAYER_SLOT          EF_U16(0x001f71cau)
#define PLAYER_SIDE          EF_S16(0x00197250u)
#define NO_SIDE              4
#define UNIT_TYPES           EF_U32(0x0019bb58u)
#define UNIT_TYPE_SIZE       0xca
#define TYPE_SIDE            0x15u   /* word */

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

	if (tag == 0u || EF_U16(tag + TAG_OWNER_SLOT) != PLAYER_SLOT)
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
				REPORT_ERROR(MSG_NO_PLANE, (int32_t)id);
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
			REPORT_ERROR(MSG_UNKNOWN_KIND_1);
			return;
		}
		if (source != 0u)
			refresh_contact(contact, source, emitter);
		return;
	}

	if (RWR_CONTACT_COUNT >= RWR_MAX_CONTACTS)
		return;
	switch (kind) {
	case KIND_PLANE:
		source = lookup_filtered_indexed_object(id);
		if (source == 0u)
			return;
		friendly = PLAYER_SIDE == (int16_t)EF_U16(UNIT_TYPES + (uint32_t)((int32_t)EF_S16(source + UNIT_TYPE) *
		                                                              UNIT_TYPE_SIZE) + TYPE_SIDE) &&
		           PLAYER_SIDE != NO_SIDE;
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
		REPORT_ERROR(MSG_UNKNOWN_KIND_2);
		break;
	}
}
