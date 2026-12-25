/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Labels of the cockpit buttons. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x14c5c, 224 bytes. Set the state byte of the 19-byte record IDX at 0x1225d4 to STATE; when it changed and the current object is not locked (flag 0x10 at +0x24), run 0x14d58 for the record and, for states 9 and 10, claim the UI slots (the record's own control byte at +0x12 with arg 8, then control 0x1f for state 9 or 0x1d for state 10 with arg 0x14) and push the event stored at +0xe. */
void set_warning_lamp(int32_t idx, uint32_t state)
{
    uint32_t rec = 0x001225d4u + (uint32_t)(int32_t)(int16_t)idx * 0x13u;
    uint8_t old = EF_U8(rec);
    uint8_t st = (uint8_t)state;
    uint32_t obj;
    uint32_t ev;
    EF_U8(rec) = st;
    if (old == st)
        return;
    obj = lookup_filtered_indexed_object(g_watched_unit);
    if (obj != 0u && (EF_UNIT(obj)->flags & EF_UNIT_EXPLODED) != 0u)
        return;
    draw_framed_box_14d58((int16_t)idx);
    if (st != 9u && st != 10u)
        return;
    if (EF_U8(rec + 0x12u) != 0u)
        play_effect_sound(EF_U8(rec + 0x12u), 8u, 0u);
    play_effect_sound((st == 9u) ? 0x1f : 0x1d, 0x14u, 0u);
    ev = EF_U32(rec + 0xeu);
    if (ev != 0u)
        push_event_1f878(ev);
}

/* 0x150d4, 196 bytes. Draw the 0x22 label entries of the table at 0x1225d4 (19 bytes each: kind byte +1, box words +2/+4/+6, height word +8, text at +0xa): for each entry whose kind has a text slot (0xcd7f0) enter scroll mode with the text pointer, measure the text (0x48c34) and draw it in colour 0xe centred in the box (x = box x + (box width - text width) / 2, y = box y + height / 2 - 2) with 0x48bb0; finally leave scroll mode (0xc39ac). Scroll mode is entered with EDX = 0x100 and EBX = 0xc0 (not modelled by the one-argument declaration). */
void draw_label_entries_150d4(void)
{
    int16_t i;
    for (i = 0; i < 0x22; i++) {
        uint32_t ent = 0x001225d4u + (uint32_t)i * 0x13u;
        int16_t bx = (int16_t)EF_U16(ent + 2u);
        int16_t by = (int16_t)EF_U16(ent + 4u);
        int16_t bw = (int16_t)EF_U16(ent + 6u);
        int16_t bh = (int16_t)EF_U16(ent + 8u);
        uint32_t text = ent + 0xau;
        int32_t width, x, y;
        uint32_t resource = get_texture_slot((int16_t)EF_U8(ent + 1u));
        if (resource == 0u)
            continue;
        enter_scroll_mode_c39f0(resource, 0x100u, 0xc0u);
        width = (int16_t)formatted_text_width_48c34(1u, text);
        y = (int16_t)(by + (bh >> 1) - 2);
        x = (int16_t)(bx + (((int32_t)bw - width) >> 1));
        draw_formatted_text_mode_48bb0(0xeu, 1u, x, y, text);
    }
    leave_scroll_mode_c39ac();
}

/* 0x14d3c, 26 bytes. Byte at 0x1225d4 + 19*signed index. */
uint8_t read_event_slot_byte(int16_t index)
{
    return EF_U8(0x001225d4u + (uint32_t)((int32_t)index * 19));
}

/* 0x151a0, 36 bytes. Byte 0x12289e = 1, 0x12289f = 0, 0x1228a0 = 0 and the
 * constant byte 0x181730 copied to 0x197c50. */
void reset_dialog_latches(void)
{
    g_full_screen_map_latched = 1;
    EF_U8(0x0012289fu) = 0;
    g_ticker_repeat = 0;
    EF_U8(0x00197c50u) = EF_U8(0x00181730u);
}

/* 0x151c8, 8 bytes. Show the ticker line again. */
void repeat_ticker(void)
{
    g_ticker_repeat = 1;
}

/* 0x14ef4, 29 bytes: walk indices zero through 33 inclusive, with
 * each call receiving the current signed index in EAX. */
void refresh_all_event_slots(void)
{
    for (int16_t i = 0; i < 34; ++i) {
        guest_refresh_event_slot(i);
    }
}
