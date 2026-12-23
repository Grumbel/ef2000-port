/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

enum {
    text_entry_pending,
    text_entry_confirmed,
    text_entry_cancelled
};

static void draw_tactical_text_caret(int16_t x, int16_t y, ef_addr32 text)
{
    char prefix[44];
    ef_addr32 prefix_address = ef_guest_address(prefix);
    unsigned scale;
    int16_t left;
    int32_t top;
    int32_t bottom;
    int32_t right;
    int height;

    if (g_tactical_text_caret != 0)
        memcpy_dc832(prefix_address, text, g_tactical_text_caret);
    prefix[g_tactical_text_caret] = '\0';
    scale = g_tactical_display_mode & 31u;
    left = (int16_t)((uint32_t)(int32_t)x << scale);
    left = (int16_t)(left + formatted_width_48da0(prefix_address));

    if (g_tactical_text_caret_ticks > 20) {
        height = g_tactical_text_insert_mode == 0 ? 2 : 5;
        scale = g_tactical_display_mode & 31u;
        right = (int32_t)((uint32_t)left + (3u << scale));
        top = (int32_t)((uint32_t)(int32_t)y << scale);
        bottom = (int32_t)((uint32_t)(y + height) << scale);
        fill_rect_ceccc(15, left, top, right, bottom);
    }
    g_tactical_text_caret_ticks = (int16_t)(g_tactical_text_caret_ticks + g_simulation_tick_step);
    if (g_tactical_text_caret_ticks > 40)
        g_tactical_text_caret_ticks -= 40;
}

/* 0x48e7c, 464 bytes. Process one frame of the tactical text entry. */
uint8_t update_tactical_text_entry_48e7c(void)
{
    ef_addr32 text = ef_guest_address(g_tactical_text_entry.text);
    uint8_t result = text_entry_pending;
    int32_t key;
    int16_t x;
    int16_t y;

    if (g_tactical_text_entry.active == 0)
        return 0;

    store_four_dwords_17cf9c(0, g_video_width - 1, 0, g_video_height - 1);
    latch_values_ce328(0, g_video_width - 1, 0, g_video_height - 1);
    x = g_tactical_text_entry.x;
    y = g_tactical_text_entry.y;

    if (g_tactical_text_entry.prompt_pointer != 0) {
        g_tactical_text_shadow = 1;
        draw_shadowed_text_48c90(12, x, y, EF_U32(g_tactical_text_entry.prompt_pointer));
        y = (int16_t)(y + 5);
    }
    if (g_tactical_text_entry.destination == 0)
        return g_tactical_text_entry.active;

    draw_tactical_text_caret(x, y, text);
    g_tactical_text_shadow = 1;
    draw_shadowed_text_48c90(15, x, y, text);

    /* A terminal edit key still leaves one final queue read. */
    while ((key = (int16_t)queue_pop_cd5f4()) != -1 && result == text_entry_pending)
        result = (uint8_t)edit_buffer_key_e6144((uint32_t)key);
    g_key_scancode = 0;

    if (result == text_entry_confirmed) {
        copy_string_9d749(g_tactical_text_entry.destination, text);
        if (g_tactical_text_entry.submit_callback != 0)
            guest_callptr0_x(g_tactical_text_entry.submit_callback);
    }
    if (result == text_entry_confirmed || result == text_entry_cancelled)
        clear_tactical_accumulators();

    return g_tactical_text_entry.active;
}

/* 0x4904c, 6 bytes. Whether a tactical text is being typed. */
uint8_t tactical_text_entry_is_active(void)
{
    return g_tactical_text_entry.active;
}

/* 0x49054, 0x3d bytes. Zero only these known fields, not surrounding bytes. */
void clear_tactical_accumulators(void)
{
    g_tactical_text_entry.destination = 0;
    g_tactical_text_entry.prompt_pointer = 0;
    g_tactical_text_entry.active = 0;
    g_tactical_text_entry.submit_callback = 0;
    g_tactical_text_entry.y = 0;
    g_tactical_text_caret = 0;
    g_tactical_text_entry.x = 0;
}
