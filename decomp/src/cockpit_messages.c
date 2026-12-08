/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The status lines drawn over the cockpit view. */

#include "ef_abi.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define PLAYER_OBJECT_ID 0x001f71cau
#define MESSAGE_TIMER 0x001f8d50u   /* seconds within the minute */
#define FRAME_SECONDS 0x00127d92u
#define TEXT_SHADOW 0x00127b1au
#define WIDTH_SHIFT 0x0012b369u
#define MISSILE_WARNING 0x0012d7aau
#define WARNING_INFRARED 0x0012d7acu
#define WARNING_RADAR 0x0012d7abu
#define AUTOPILOT_ON 0x001a363bu
#define AUTOPILOT_MODE 0x001a363cu
#define MESSAGES_HIDDEN 0x00132ac2u
#define WINGMAN_VIEW 0x00127da9u
#define REPLAY 0x00127da8u
#define LEADER_SHOWN 0x00197253u
#define AFTERBURNER 0x001a3100u
#define THRUST_PERCENT 0x0019724eu
#define CONNECTION_MODE 0x00125846u
#define SCORE 0x001970a0u

#define TEXT_MISSILE 0x0012f4b1u    /* "RAKETE" */
#define TEXT_INFRARED 0x00187b24u   /* " (I)" */
#define TEXT_RADAR 0x00187b2cu      /* " (R)" */
#define TEXT_APPROACH 0x0012f8b5u   /* "LANDEANFLUG EINGELEITET" */
#define TEXT_AUTOPILOT 0x00130b88u  /* "AUTOPILOT AKTIVIERT" */
#define TEXT_LEADER 0x0012f44du     /* "ANFUEHRER" */
#define TEXT_AFTERBURNER 0x0012f4b8u /* "NACHBRENNER EIN" */
#define FORMAT_SHORT 0x00187b34u    /* "%hd" */
#define FORMAT_SCORE 0x0012f587u    /* "PUNKTESTAND %0.8d" */
#define PERCENT 0x00187b38u         /* 100.0 */

#define MESSAGE_SECONDS 30
#define APPROACH_MODE 4u

static int32_t centered_x(ef_addr32 text)
{
    return (int16_t)(0xa0 - ((int16_t)formatted_width_48d5c(text) >> 1));
}

static int32_t right_x(ef_addr32 text)
{
    return (int16_t)(0x136 - ((int16_t)formatted_width_48da0(text) >> EF_U8(WIDTH_SHIFT)));
}

/* 0x00078b4c, 717 bytes. Draw the missile warning and the autopilot
 * message during the first 30 seconds of each minute, the leader tag in
 * the wingman view, the afterburner note or the thrust percentage, the
 * mission clock and (in network mode 1) the score; advance the message
 * timer. The autopilot line is always centred for the width of
 * "AUTOPILOT AKTIVIERT", also when it shows the approach message. */
void draw_cockpit_messages_78b4c(void)
{
    /* The original's buffer is 0x14 bytes; the approach message and the
     * score (24 bytes with the NUL) overrun it into the saved EDX. */
    char buffer[0x20];
    ef_addr32 text = (ef_addr32)(uintptr_t)buffer;

    if (lookup_filtered_indexed_object(EF_S16(PLAYER_OBJECT_ID)) == 0u)
        return;
    if (EF_U8(MISSILE_WARNING) != 0u && EF_S16(MESSAGE_TIMER) < MESSAGE_SECONDS) {
        guest_sprintf_a4342(text, TEXT_MISSILE);
        if (EF_U8(WARNING_INFRARED) != 0u)
            strcat_9ca57(text, TEXT_INFRARED);
        if (EF_U8(WARNING_RADAR) != 0u)
            strcat_9ca57(text, TEXT_RADAR);
        EF_U8(TEXT_SHADOW) = 1u;
        draw_shadowed_text_48c90(0xcu, centered_x(text), 0xbe, text);
    }
    if (EF_U8(AUTOPILOT_ON) != 0u && EF_S16(MESSAGE_TIMER) < MESSAGE_SECONDS &&
        EF_U8(MESSAGES_HIDDEN) == 0u) {
        guest_sprintf_a4342(text, EF_U8(AUTOPILOT_MODE) == APPROACH_MODE ? TEXT_APPROACH : TEXT_AUTOPILOT);
        EF_U8(TEXT_SHADOW) = 1u;
        draw_shadowed_text_48c90(0xcu, centered_x(TEXT_AUTOPILOT), 0xb6, text);
    }
    if (EF_U8(WINGMAN_VIEW) != 0u && EF_U8(REPLAY) == 0u && EF_U8(LEADER_SHOWN) != 0u) {
        EF_U8(TEXT_SHADOW) = 1u;
        draw_shadowed_text_48c90(0xfu, right_x(TEXT_LEADER), 0xb4, TEXT_LEADER);
    }
    EF_U8(TEXT_SHADOW) = 1u;
    if (!(0.0 >= EF_F64(AFTERBURNER)) && EF_S16(MESSAGE_TIMER) < MESSAGE_SECONDS &&
        EF_U8(MESSAGES_HIDDEN) == 0u) {
        draw_shadowed_text_48c90(0xfu, right_x(TEXT_AFTERBURNER), 0xbe, TEXT_AFTERBURNER,
                                 EF_F64(AFTERBURNER) * EF_F64(PERCENT));
    } else if (EF_U8(MESSAGES_HIDDEN) == 0u) {
        guest_sprintf_a4342(text, FORMAT_SHORT, (int32_t)EF_S16(THRUST_PERCENT));
        draw_shadowed_text_48c90(0xfu, right_x(text), 0xbe, text);
    }
    EF_U16(MESSAGE_TIMER) = (uint16_t)(EF_U16(MESSAGE_TIMER) + EF_U16(FRAME_SECONDS));
    if (EF_S16(MESSAGE_TIMER) > 60)
        EF_U16(MESSAGE_TIMER) = (uint16_t)(EF_U16(MESSAGE_TIMER) - 60u);
    if (EF_U8(REPLAY) == 0u)
        draw_mission_clock_78e1c();
    if (EF_U8(CONNECTION_MODE) == 1u && EF_U8(WINGMAN_VIEW) == 0u) {
        guest_sprintf_a4342(text, FORMAT_SCORE, EF_U32(SCORE));
        EF_U8(TEXT_SHADOW) = 1u;
        draw_shadowed_text_48c90(0xfu, 0x82, 0x14, text);
    }
}
