/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Track start table of the audio CD. The requests go through the
 * multiplex call 0x2f, function 0x1510 (CD-ROM device driver request);
 * 0xdde80 returns the start of one track as a sector number
 * (4500 * minutes + 75 * seconds + frames - 150). */

#include "ef_abi.h"
#include "ef_mem.h"

#define TRACK_STARTS      0x00425fd0u /* dword per table slot */
#define TRACK_SLOTS       50
#define FIRST_TRACK       0x0042611cu /* word, from the disk info request */
#define TRACK_COUNT       0x00426122u /* word, last - first + 1 */

/* Original entry 0xddcf4 (also reached by the jump at 0x984ad; its loop
 * tail sits behind 0xddd48 at 0xdde68). Slots 1 .. count-1 get the starts
 * of the tracks from the first one on, the slots after them up to 49 are
 * set to -1. */
static void fill_track_starts(void)
{
	int16_t slot = 1;
	int16_t track = (int16_t)EF_U16(FIRST_TRACK);

	if ((int16_t)EF_U16(TRACK_COUNT) > 1) {
		do {
			EF_U32(TRACK_STARTS + (uint32_t)((int32_t)slot * 4)) =
				(uint32_t)dos_date_request_dde80((uint32_t)(int32_t)track);
			slot++;
			track++;
		} while (slot < (int16_t)EF_U16(TRACK_COUNT));
	}
	for (; slot < TRACK_SLOTS; slot++)
		EF_U32(TRACK_STARTS + (uint32_t)((int32_t)slot * 4)) = 0xffffffffu;
}

/* 0xddce8, 12 bytes plus the fall-through into 0xddcf4. Run the request
 * 0xde12c, read the disk info (0xddd48: first track, track count) and
 * fill the track start table. */
void read_cd_track_table_ddce8(void)
{
	mouse_request_de12c();
	setup_disk_request_ddd48();
	fill_track_starts();
}
