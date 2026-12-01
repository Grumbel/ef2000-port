/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Contact search for a slot record. Depending on the record's kind one of
 * two contact lists is walked (kinds 0, 2, 5 the first, linked at +4;
 * kinds 1, 3, 4 the second, linked at +0); the first ready contact in
 * range that is not already at the record's point and that the record
 * fits is returned. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Slot record. */
#define RECORD_KIND        0x00u /* byte */

/* Contact. */
#define CONTACT_SIDE       0x0bu /* byte, index into the group flags */
#define CONTACT_TYPE       0x0cu /* byte */
#define CONTACT_X          0x11u
#define CONTACT_Y          0x15u
#define CONTACT_STRENGTH   0x32u /* byte */
#define CONTACT_STATE      0x50u /* int16 */

#define TYPE_SEARCHED      0x31
#define MIN_STRENGTH       4
#define STATE_READY        1

#define FIRST_LIST_NEXT    0x04u
#define SECOND_LIST_NEXT   0x00u

/* Whether CONTACT is a candidate for RECORD at (X, Y). */
static int contact_matches(ef_addr32 record, ef_addr32 contact, int32_t x, int32_t y,
		int16_t limit, ef_addr32 requirements, ef_addr32 group, ef_addr32 references)
{
	if (EF_U8(contact + CONTACT_TYPE) != TYPE_SEARCHED
			|| EF_U8(contact + CONTACT_STRENGTH) <= MIN_STRENGTH)
		return 0;
	if ((uint16_t)group_flag_positive_cc22c(EF_U8(record + RECORD_KIND),
			EF_U8(contact + CONTACT_SIDE), group) == 0)
		return 0;
	if ((int16_t)EF_U16(contact + CONTACT_STATE) != STATE_READY)
		return 0;
	if ((uint16_t)contact_in_range_bd39c(record, contact, x, y, references) == 0)
		return 0;
	if ((int32_t)EF_U32(contact + CONTACT_X) == x && (int32_t)EF_U32(contact + CONTACT_Y) == y)
		return 0;
	return (uint16_t)fit_slot_record_bdbf8(record, contact, limit, requirements, group) != 0;
}

static ef_addr32 search_list(ef_addr32 head, uint32_t next, ef_addr32 record, int32_t x, int32_t y,
		int16_t limit, ef_addr32 requirements, ef_addr32 group, ef_addr32 references)
{
	ef_addr32 contact;

	for (contact = EF_U32(head); contact != 0; contact = EF_U32(contact + next))
		if (contact_matches(record, contact, x, y, limit, requirements, group, references))
			return contact;
	return 0;
}

/* 0xbdd64  size 0x185  Find a contact for RECORD near (X, Y) in FIRST or
 * SECOND by the record's kind; REFERENCES goes to the range check 0xbd39c,
 * LIMIT and REQUIREMENTS to the fit check 0xbdbf8, GROUP to both the group
 * flags 0xcc22c and the fit check. */
ef_addr32 find_contact_bdd64(ef_addr32 record, ef_addr32 first, ef_addr32 second, int32_t x, int32_t y,
		int16_t limit, ef_addr32 requirements, ef_addr32 group, ef_addr32 references)
{
	switch (EF_U8(record + RECORD_KIND)) {
	case 0:
	case 2:
	case 5:
		return search_list(first, FIRST_LIST_NEXT, record, x, y, limit, requirements, group, references);
	case 1:
	case 3:
	case 4:
		return search_list(second, SECOND_LIST_NEXT, record, x, y, limit, requirements, group, references);
	default:
		return 0;
	}
}
