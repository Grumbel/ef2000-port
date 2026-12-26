/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The status lines drawn over the cockpit view. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_autopilot.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define MESSAGE_TIMER 0x001f8d50u   /* seconds within the minute */

#define TEXT_MISSILE EF_LOCALIZED(0x0012f4b1u)    /* "RAKETE" */
#define TEXT_INFRARED 0x00187b24u   /* " (I)" */
#define TEXT_RADAR 0x00187b2cu      /* " (R)" */
#define TEXT_AUTO_LEVEL EF_LOCALIZED(0x0012f8b5u)   /* "LANDEANFLUG EINGELEITET" */
#define TEXT_AUTOPILOT EF_LOCALIZED(0x00130b88u)  /* "AUTOPILOT AKTIVIERT" */
#define TEXT_LEADER EF_LOCALIZED(0x0012f44du)     /* "ANFUEHRER" */
#define TEXT_AFTERBURNER EF_LOCALIZED(0x0012f4b8u) /* "NACHBRENNER EIN" */
#define FORMAT_SHORT 0x00187b34u    /* "%hd" */
#define FORMAT_SCORE EF_LOCALIZED(0x0012f587u)    /* "PUNKTESTAND %0.8d" */
#define PERCENT 0x00187b38u         /* 100.0 */

#define MESSAGE_SECONDS 30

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
 * "AUTOPILOT AKTIVIERT", also when it shows the auto level message. */
void draw_cockpit_messages_78b4c(void)
{
    /* The original's buffer is 0x14 bytes; the auto level message and the
     * score (24 bytes with the NUL) overrun it into the saved EDX. */
    char buffer[0x20];
    ef_addr32 text = ef_guest_address(buffer);

    if (lookup_filtered_indexed_object(g_watched_unit) == 0u)
        return;
    if (g_missile_warning != 0u && EF_S16(MESSAGE_TIMER) < MESSAGE_SECONDS) {
        guest_sprintf_a4342(text, TEXT_MISSILE);
        if (g_missile_warning_infrared != 0u)
            strcat_9ca57(text, TEXT_INFRARED);
        if (g_missile_warning_radar != 0u)
            strcat_9ca57(text, TEXT_RADAR);
        g_tactical_text_shadow = 1u;
        draw_shadowed_text_48c90(0xcu, centered_x(text), 0xbe, text);
    }
    if (g_autopilot_engaged != 0u && EF_S16(MESSAGE_TIMER) < MESSAGE_SECONDS &&
        g_campaign_ended == 0u) {
        guest_sprintf_a4342(text, g_autopilot_mode == AUTOPILOT_AUTO_LEVEL ? TEXT_AUTO_LEVEL : TEXT_AUTOPILOT);
        g_tactical_text_shadow = 1u;
        draw_shadowed_text_48c90(0xcu, centered_x(TEXT_AUTOPILOT), 0xb6, text);
    }
    if (g_network_game != 0u && g_linked_session == 0u && g_player_leads_flight != 0u) {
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

/* 0x11d44, 156 bytes. Advance the letter table walk; emits up to 18 letters per step for the active mode. */
void step_letter_table_11d44(void)
{
    int32_t mode;
    uint8_t code = g_scene_transition_flags;

    if (code == 1)
        mode = 0;
    else if (code == 2)
        mode = 1;
    else if (code == 4)
        mode = 2;
    else
        mode = -1;
    if (g_runtime_slot_generation == 0)
        return;
    if ((int16_t)g_runtime_slot_generation == 1) {
        if ((int16_t)mode >= 0 && mode < 4) {
            int16_t bx = (int16_t)EF_U16(0x00121ec8u + (uint32_t)mode * 2u);
            int16_t i;

            for (i = 0; i < 0x12; i++) {
                EF_U8(0x0012288cu) = (uint8_t)(i + 0x41);
                guest_fn_11e7c_x(bx);
                bx++;
            }
        }
        g_runtime_slot_generation = (uint16_t)(g_runtime_slot_generation + 1);
        return;
    }
    if (g_keyboard_held_keys[29] == 0) {
        guest_fn_12140_x();
        g_runtime_slot_generation = 0;
    }
}
