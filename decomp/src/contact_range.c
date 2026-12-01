/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Range bands for a contact check. Each kind of contact (by its byte
 * +0xb, or mode 0x19 of the checker) has a near limit and a far limit:
 * within the near limit the contact always counts; between the two it
 * counts only when the reference list holds a matching kind-0x10 entry,
 * and then it is flagged as a far contact. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Checker state. */
#define CHECK_MODE        0x01u /* byte */
#define CHECK_FAR         0x04u /* byte: set when the contact counted beyond the near limit */
#define MODE_LONG_RANGE   0x19

/* Contact. */
#define CONTACT_KIND      0x0bu /* byte */
#define CONTACT_X         0x11u /* int32 */
#define CONTACT_Y         0x15u /* int32 */

/* 0xbd39c  size 0xf3  Whether CONTACT at distance from (X, Y) counts for
 * the checker CHECK; LIST holds the reference entries. */
uint32_t contact_in_range_bd39c(ef_addr32 check, ef_addr32 contact, int32_t x, int32_t y, ef_addr32 list)
{
	double distance;
	double near_limit, far_limit;

	EF_U8(check + CHECK_FAR) = 0;
	distance = int_distance_2d_f83d0((int32_t)EF_U32(contact + CONTACT_X), x,
			(int32_t)EF_U32(contact + CONTACT_Y), y);
	if (EF_U8(check + CHECK_MODE) == MODE_LONG_RANGE) {
		near_limit = 200.0;
		far_limit = 500.0;
	} else {
		switch (EF_U8(contact + CONTACT_KIND)) {
		case 0:
		case 2:
		case 5:
			near_limit = 100.0;
			far_limit = 150.0;
			break;
		case 1:
		case 3:
		case 4:
			near_limit = 120.0;
			far_limit = 200.0;
			break;
		default:
			return 0;
		}
	}

	if ((uint16_t)find_kind10_bd344(contact, list) != 0
			&& distance > near_limit && distance <= far_limit) {
		EF_U8(check + CHECK_FAR) = 1;
		return 1;
	}
	if (distance <= near_limit) {
		EF_U8(check + CHECK_FAR) = 0;
		return 1;
	}
	return 0;
}
