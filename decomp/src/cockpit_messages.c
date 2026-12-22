/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The status lines drawn over the cockpit view. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define MESSAGE_TIMER 0x001f8d50u   /* seconds within the minute */
#define MISSILE_WARNING 0x0012d7aau
#define WARNING_INFRARED 0x0012d7acu
#define WARNING_RADAR 0x0012d7abu
#define LEADER_SHOWN 0x00197253u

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
    return (int16_t)(0x136 - ((int16_t)formatted_width_48da0(text) >> g_tactical_display_mode));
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
    ef_addr32 text = ef_guest_address(buffer);

    if (lookup_filtered_indexed_object(g_watched_unit) == 0u)
        return;
    if (EF_U8(MISSILE_WARNING) != 0u && EF_S16(MESSAGE_TIMER) < MESSAGE_SECONDS) {
        guest_sprintf_a4342(text, TEXT_MISSILE);
        if (EF_U8(WARNING_INFRARED) != 0u)
            strcat_9ca57(text, TEXT_INFRARED);
        if (EF_U8(WARNING_RADAR) != 0u)
            strcat_9ca57(text, TEXT_RADAR);
        g_tactical_text_shadow = 1u;
        draw_shadowed_text_48c90(0xcu, centered_x(text), 0xbe, text);
    }
    if (g_autopilot_engaged != 0u && EF_S16(MESSAGE_TIMER) < MESSAGE_SECONDS &&
        g_campaign_ended == 0u) {
        guest_sprintf_a4342(text, g_autopilot_mode == APPROACH_MODE ? TEXT_APPROACH : TEXT_AUTOPILOT);
        g_tactical_text_shadow = 1u;
        draw_shadowed_text_48c90(0xcu, centered_x(TEXT_AUTOPILOT), 0xb6, text);
    }
    if (g_network_game != 0u && g_linked_session == 0u && EF_U8(LEADER_SHOWN) != 0u) {
        g_tactical_text_shadow = 1u;
        draw_shadowed_text_48c90(0xfu, right_x(TEXT_LEADER), 0xb4, TEXT_LEADER);
    }
    g_tactical_text_shadow = 1u;
    if (!(0.0 >= g_player_afterburner) && EF_S16(MESSAGE_TIMER) < MESSAGE_SECONDS &&
        g_campaign_ended == 0u) {
        draw_shadowed_text_48c90(0xfu, right_x(TEXT_AFTERBURNER), 0xbe, TEXT_AFTERBURNER,
                                 g_player_afterburner * EF_F64(PERCENT));
    } else if (g_campaign_ended == 0u) {
        guest_sprintf_a4342(text, FORMAT_SHORT, (int32_t)g_info_percent);
        draw_shadowed_text_48c90(0xfu, right_x(text), 0xbe, text);
    }
    EF_U16(MESSAGE_TIMER) = (uint16_t)(EF_U16(MESSAGE_TIMER) + g_simulation_tick_step);
    if (EF_S16(MESSAGE_TIMER) > 60)
        EF_U16(MESSAGE_TIMER) = (uint16_t)(EF_U16(MESSAGE_TIMER) - 60u);
    if (g_linked_session == 0u)
        draw_mission_clock_78e1c();
    if (g_frontend_connection_mode == 1u && g_network_game == 0u) {
        guest_sprintf_a4342(text, FORMAT_SCORE, (uint32_t)g_hiscore_current);
        g_tactical_text_shadow = 1u;
        draw_shadowed_text_48c90(0xfu, 0x82, 0x14, text);
    }
}
