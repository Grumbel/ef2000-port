/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Joystick button actions from the repeat tables at 0x122ca4/0x122d34. */

#define VIEW_NUDGE_FLAGS EF_U8(0x002144aau)
#define FLIGHT_INPUT_BLOCKED_A EF_U8(0x001a363au)
#define FLIGHT_INPUT_BLOCKED_B EF_U8(0x00127d42u)
#define MODE_REFRESH_FROM_BUTTON EF_U8(0x001a8246u)

enum {
    NUDGE_SCENE_PLUS = 1u,   /* scratch matrix 0x21439c by +0x800 */
    NUDGE_SCENE_MINUS = 2u,  /* by -0x800 */
    NUDGE_CAMERA_PLUS = 4u,  /* camera matrix 0x12dbec by +0x200 */
    NUDGE_CAMERA_MINUS = 8u  /* by -0x200 */
};

/* Replace the low nibble of the nudge flags by DIRECTION and apply it. */
static void nudge_view(uint8_t direction)
{
    VIEW_NUDGE_FLAGS = (uint8_t)((VIEW_NUDGE_FLAGS & 0xf0u) | direction);
    nudge_view_orientation_91df4();
}

/* 0x1c6e0, button 0 on the primary table. */
void nudge_camera_plus_1c6e0(void) { nudge_view(NUDGE_CAMERA_PLUS); }

/* 0x1c704, button 1. */
void nudge_camera_minus_1c704(void) { nudge_view(NUDGE_CAMERA_MINUS); }

/* 0x1c728, button 3. */
void nudge_scene_plus_1c728(void) { nudge_view(NUDGE_SCENE_PLUS); }

/* 0x1c74c, button 2. */
void nudge_scene_minus_1c74c(void) { nudge_view(NUDGE_SCENE_MINUS); }

/* 0x18d08, button 14. Refresh the display mode as a button press while
 * flight input is live. The flag stays set after the call. */
void refresh_mode_button_18d08(void)
{
    if (g_campaign_ended != 0u || FLIGHT_INPUT_BLOCKED_A != 0u
        || FLIGHT_INPUT_BLOCKED_B != 0u || g_aid_reference_override != 0u)
        return;
    MODE_REFRESH_FROM_BUTTON = 1u;
    refresh_for_mode_65a50();
    MODE_REFRESH_FROM_BUTTON = 1u;
}
