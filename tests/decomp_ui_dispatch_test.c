/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception */

#include "ef_abi.h"
#include "ef_globals.h"
#include <assert.h>
#include <string.h>

static uint8_t guest[0x220000];
uint8_t g_effects_available, g_sound_effects_on;
int32_t g_effect_sample_limit;
ef_addr32 g_effect_samples;
uint8_t g_voice_kinds[10];
uint8_t g_samples_paused;
ef_addr32 g_menu_animation_sample;
uint8_t g_planner_mode;

static uint32_t activated[32], deactivated[32], released[48];
static unsigned activates, deactivates, releases, updates, panel_resets, reports, messages;
static struct { uint32_t a, d, b, c; } last_update;
static ef_addr32 last_address;
static int32_t last_invalid;

void *ef_guest_memory_ptr(ef_addr32 addr)
{
    assert(addr < sizeof(guest));
    return guest + addr;
}

void stop_sample_channel(uint32_t index) { activated[activates++] = index; }
void end_sample_channel(uint32_t index) { released[releases++] = index; }
void resume_sample_channel(uint32_t index) { deactivated[deactivates++] = index; }
void play_sample_channel(uint32_t a, uint32_t d, uint32_t b, uint32_t c)
{
    last_update.a = a; last_update.d = d;
    last_update.b = b; last_update.c = c;
    ++updates;
}
void free_samples_of_list(ef_addr32 address) { last_address = address; ++panel_resets; }
void report_bad_effect(int32_t index) { last_invalid = index; ++reports; }
void ui_show_message(ef_addr32 address) { last_address = address; ++messages; }

static void test_array_release(void)
{
    unsigned i;
    g_effects_available = 0;
    pause_all_samples();
    end_all_samples();
    assert(!activates && !releases);
    g_effects_available = 1;
    pause_all_samples();
    assert(activates == 14 && g_samples_paused == 1);
    for (i = 0; i < 14; ++i) { assert(activated[i] == i); }
    pause_all_samples();
    assert(activates == 14);
    end_all_samples();
    assert(releases == 14);
    for (i = 0; i < 14; ++i) { assert(released[i] == i); }
    g_sound_effects_on = 0;
    resume_all_samples();
    assert(!deactivates && g_samples_paused == 1);
    g_sound_effects_on = 1;
    resume_all_samples();
    assert(deactivates == 14 && g_samples_paused == 0);
    for (i = 0; i < 14; ++i) { assert(deactivated[i] == i); }
    resume_all_samples();
    assert(deactivates == 14);
}

static void test_matching_release(void)
{
    unsigned old = releases;
    memset(g_voice_kinds, 0x33, sizeof(g_voice_kinds));
    g_voice_kinds[2] = 0x41;
    g_voice_kinds[8] = 0x41;
    g_sound_effects_on = 1;
    end_effect_sample(0x41);
    assert(releases == old + 2);
    assert(released[old] == 2 && released[old + 1] == 8);
    end_effect_sample(0x0141);
    assert(releases == old + 2);
    g_sound_effects_on = 0;
    end_effect_sample(0x41);
    assert(releases == old + 2);
}

static void test_dispatch(void)
{
    g_effect_sample_limit = 4;
    g_effect_samples = 0x21000;
    g_sound_effects_on = 1;
    guest[g_effect_samples + 8] = 0xcd;
    guest[g_effect_samples + 9] = 0xab;
    play_effect_sample(0x55, 2, -4, 27);
    assert(updates == 1);
    assert(last_update.a == 0x55 && last_update.d == 0xfffffffcu);
    assert(last_update.b == 0xabcd && last_update.c == 27);
    play_effect_sample(0x55, 4, 0, 0);
    assert(updates == 1 && reports == 0);
    play_effect_sample(0x55, 5, 0, 0);
    assert(reports == 1 && last_invalid == 5);
    g_sound_effects_on = 0;
    play_effect_sample(0x55, 2, 0, 0);
    assert(updates == 1);
    play_effect_sample(0x55, 8, 0, 0);
    assert(reports == 2);
}

static void test_reset_and_text(void)
{
    g_sound_effects_on = 0;
    play_menu_animation_sample();
    assert(updates == 1);
    g_sound_effects_on = 1;
    g_menu_animation_sample = 0x22000;
    play_menu_animation_sample();
    assert(updates == 2);
    assert(last_update.a == 0 && last_update.d == 1);
    assert(last_update.b == 0x22000 && last_update.c == 0);
    g_effects_available = 1;
    unsigned before = releases;
    close_menu_animation_sounds();
    assert(releases == before + 14 && panel_resets == 1);
    assert(last_address == 0x1f9020);
    g_planner_mode = 0;
    ui_emit_selected_message();
    assert(messages == 1 && last_address == 0x1843f0);
    g_planner_mode = 9;
    ui_emit_selected_message();
    assert(messages == 2 && last_address == 0x1843f4);
}

int main(void)
{
    test_array_release();
    test_matching_release();
    test_dispatch();
    test_reset_and_text();
    return 0;
}
