/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The in-flight end menu: resume, quit the program, end the mission or
 * pick the REDO setting. Every choice closes the menu view through the
 * view transition 0x913dc. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define NETWORK_GAME      g_world_grid_mode         /* 0x127da9 */
#define QUIT_REQUEST      EF_U16(0x00126518u)
#define MISSION_ENDED     EF_U8(0x001a364du)

#define TEXT_QUIT_PROGRAM 0x00181848u /* "Quit Program" */
#define KEY_REDO          0x00181858u /* "REDO" */

#define VIEW_MENU_SLOT    0xffu
#define VIEW_CLOSE        3u

enum flight_menu_choice {
	CHOICE_RESUME,
	CHOICE_QUIT_PROGRAM,
	CHOICE_END_MISSION,
	CHOICE_REDO_OFF,
	CHOICE_REDO_ON
};

typedef void (EF_CDECL *error_hook_fn)(ef_addr32 format, ...);

/* In a network game everyone has to agree first; alone the main loop
 * just sees the quit request. */
static void request_quit(void)
{
	if (NETWORK_GAME != 0)
		announce_ready_56bdc();
	else
		QUIT_REQUEST = 1;
}

/* 0x19a80  size 0x138  Run the in-flight menu and act on the choice. */
void run_flight_menu_19a80(void)
{
	ui_initialize_releases();
	switch (low_byte_7a290()) {
	case CHOICE_RESUME:
		ui_finalize_releases();
		break;
	case CHOICE_QUIT_PROGRAM:
		request_quit();
		ui_release_all_controls();
		reset_sound_state_984b4();
		rewrite_settings_830b8();
		((error_hook_fn)(uintptr_t)g_gui_error_hook)(TEXT_QUIT_PROGRAM);
		break;
	case CHOICE_END_MISSION:
		set_latches_1371fc();
		ui_release_all_controls();
		request_quit();
		MISSION_ENDED = 1;
		break;
	case CHOICE_REDO_OFF:
		request_quit();
		ui_release_all_controls();
		EF_U32(lookup_key_a7ec4(KEY_REDO)) = 0;
		break;
	case CHOICE_REDO_ON:
		request_quit();
		ui_release_all_controls();
		EF_U32(lookup_key_a7ec4(KEY_REDO)) = 1;
		break;
	}
	step_view_transition_913dc(VIEW_MENU_SLOT, VIEW_CLOSE);
}
