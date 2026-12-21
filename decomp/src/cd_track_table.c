/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Track start table of the audio CD. The requests go through the
 * multiplex call 0x2f, function 0x1510 (CD-ROM device driver request);
 * 0xdde80 returns the start of one track as a sector number
 * (4500 * minutes + 75 * seconds + frames - 150). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define TRACK_STARTS      0x00425fd0u /* dword per table slot */
#define TRACK_SLOTS       50
#define FIRST_TRACK       0x0042611cu /* word, from the disk info request */
#define TRACK_COUNT       0x00426122u /* word, last - first + 1 */

/* 0xddcf4, 84 bytes plus the loop tail behind 0xddd48 at 0xdde68. Slots 1 .. count-1 get the starts
 * of the tracks from the first one on, the slots after them up to 49 are
 * set to -1. */
void fill_cd_track_starts(void)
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
	fill_cd_track_starts();
}

/* 0xde1bc, 154 bytes. Media check request (code 9). Returns 0xff after
 * the disc was changed and 1 when it was not. */
uint32_t cd_media_check(void)
{
	ef_addr32 block = EF_U32(0x004260a4u);
	ef_addr32 request = EF_U32(0x00426098u);
	uint32_t address = encode_runtime_segment_offset(block);

	EF_U8(block) = 9u;
	EF_U8(request) = 0x1au;
	EF_U8(request + 1u) = EF_U8(0x0015ee98u);
	EF_U8(request + 2u) = 3u;
	EF_U16(request + 0x0eu) = (uint16_t)address;
	EF_U16(request + 0x10u) = (uint16_t)(address >> 16);
	EF_U16(request + 0x12u) = 11u;
	address = encode_runtime_segment_offset(request);
	EF_U16(0x004260d6u) = (uint16_t)(address >> 16);
	EF_U32(0x004260c4u) = address & 0xffffu;
	EF_U32(0x004260c8u) = 0u;
	EF_U32(0x004260ccu) = (uint32_t)(int32_t)EF_S16(0x00426120u);
	EF_U32(0x004260d0u) = 0x1510u;
	guest_fn_8b8(0x2fu, 0x004260b4u);
	return EF_U8(EF_U32(0x004260a4u) + 1u);
}

enum { MUSIC_CD = 2, DISC_CHANGED = 0xff };

static int cd_music_playing(void)
{
	return g_sound_slot_mode == MUSIC_CD && g_ui_status_flag_c != 0;
}

/* Restart from the first track when the disc was changed. */
static int restarted_changed_disc(void)
{
	if (cd_media_check() != DISC_CHANGED)
		return 0;
	read_cd_track_table_ddce8();
	(void)cd_media_check();
	g_cd_track = 0;
	send_mouse_requests_de3b4(0u);
	g_cd_playing_track = g_cd_track;
	return 1;
}

/* 0x98350, 168 bytes. */
void play_next_cd_track(void)
{
	if (!cd_music_playing() || restarted_changed_disc())
		return;
	if (EF_S16(TRACK_COUNT) > g_cd_track) {
		g_cd_track++;
		send_mouse_requests_de3b4((uint32_t)(int32_t)(int16_t)g_cd_track);
		g_cd_playing_track = g_cd_track;
	} else {
		/* Track 1 plays, but the position restarts at 0. */
		send_mouse_requests_de3b4(1u);
		g_cd_track = 0;
		g_cd_playing_track = 0;
	}
}

/* 0x983f8, 157 bytes. */
void play_previous_cd_track(void)
{
	if (!cd_music_playing() || restarted_changed_disc())
		return;
	if (g_cd_track > 1) {
		g_cd_track--;
		send_mouse_requests_de3b4((uint32_t)(int32_t)(int16_t)g_cd_track);
	} else {
		send_mouse_requests_de3b4((uint32_t)(int32_t)EF_S16(TRACK_COUNT));
		g_cd_track = EF_S16(TRACK_COUNT);
	}
	g_cd_playing_track = g_cd_track;
}

/* 0x98498, 26 bytes. */
void refresh_cd_track_starts(void)
{
	if (cd_music_playing())
		fill_cd_track_starts();
}
