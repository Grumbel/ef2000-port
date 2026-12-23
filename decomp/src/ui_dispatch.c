/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"
#include "ef_mem.h"
#ifdef EF_DECOMP_NATIVE
#include "ef_native_menu.h"
#endif

static uint32_t read32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

/* 0x7fbec, 71 bytes. Play effect INDEX on channel CODE, VALUE times (0 = for
 * ever), at the volume EXTRA, when the effects are on. An index above the
 * number of effects is reported; the number itself, the empty last effect,
 * does nothing. The limit is signed. */
void play_effect_sample(uint8_t code, int32_t index,
                                  int32_t value, int32_t extra)
{
    if (index < g_effect_sample_limit) {
        if (g_sound_effects_on != 0) {
            ef_addr32 slot = g_effect_samples + (uint32_t)index * 4u;
            uint32_t control = read32((const uint8_t *)ef_guest_memory_ptr(slot));
            play_sample_channel(code, (uint32_t)value, control, (uint32_t)extra);
        }
    } else if (index > g_effect_sample_limit) {
        report_bad_effect(index);
    }
}

/* 0x7fe18, 51 bytes. Pause the 14 sample channels, unless they are paused
 * already. */
void pause_all_samples(void)
{
    unsigned i;
    if (g_effects_available == 0 || g_samples_paused != 0) { return; }
    for (i = 0; i < 14; ++i) { stop_sample_channel(i); }
    g_samples_paused = 1;
}

/* 0x7fe4c, 62 bytes. Let the 14 paused sample channels go on, when the
 * effects are on. */
void resume_all_samples(void)
{
    unsigned i;
    if (g_effects_available == 0 || g_sound_effects_on == 0 ||
        g_samples_paused == 0) { return; }
    for (i = 0; i < 14; ++i) { resume_sample_channel(i); }
    g_samples_paused = 0;
}

/* 0x7fe8c, 34 bytes. End the samples on all 14 channels. */
void end_all_samples(void)
{
    unsigned i;
    if (g_effects_available == 0) { return; }
    for (i = 0; i < 14; ++i) { end_sample_channel(i); }
}

/* 0x802ac, 49 bytes. End effect CODE on every one of the ten effect channels
 * that plays it. */
void end_effect_sample(uint16_t code)
{
    unsigned i;
    if (g_sound_effects_on == 0) { return; }
    for (i = 0; i < 10; ++i) {
        if (g_voice_kinds[i] == code) { end_sample_channel(i); }
    }
}

/* 0x803c4, 36 bytes. Play the sample of the menu animation once on channel
 * 0. */
void play_menu_animation_sample(void)
{
    if (g_sound_effects_on != 0) { play_sample_channel(0, 1, g_menu_animation_sample, 0); }
}

/* 0x80400, 15 bytes. End all samples and free those of the menu animation. */
void close_menu_animation_sounds(void)
{
    end_all_samples();
    free_samples_of_list(0x001f9020);
}

/* 0x42548, 29 bytes. Two constant strings selected by a global byte. */
void ui_emit_selected_message(void)
{
    ui_show_message(g_planner_mode ? 0x001843f4u : 0x001843f0u);
}

/* 0x803e8, 21 bytes. Wait until the sample on channel 0 is done, when
 * effects are available. */
void wait_for_menu_animation_sample(void)
{
    if (g_effects_available != 0) {
        do {
#ifdef EF_DECOMP_NATIVE
            native_busy_wait(); /* the DOS driver progresses on interrupts */
#endif
        } while ((guest_fn_d7594(0) & 0xffu) == 0);
    }
}

/* 0x84c84, 120 bytes. Play the queued message strings, then wait for a key. */
void play_queued_messages_84c84(void)
{
    guest_fn_ac7c0_w();
    guest_fn_ac0e0_w();
    if (g_queued_message_count == 0) {
        guest_fn_ac408_w(0x00189b5cu);
    } else {
        for (;;) {
            uint16_t n = (uint16_t)(g_queued_message_count - 1);
            g_queued_message_count = n;
            if (n == 0xffff)
                break;
            guest_fn_ac408_w(EF_U32(g_queued_messages));
            g_queued_messages += 4;
        }
    }
    do {
        EF_U32(0x0012b4c8u) = guest_fn_ac5f8_w(1);
    } while (EF_U32(0x0012b4c8u) == 0);
    guest_fn_ac7c0_w();
}
