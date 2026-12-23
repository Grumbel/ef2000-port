/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Pending keys, their commands and the demo script. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x11de0, 155 bytes. Look the key KEY up in the letter table of the current mode (mode byte 0x122c53: 1, 2 and 4 select table 0, 1 and 2): scan up to 18 entries (stride 0x1d from 0x121fcc, starting at the table's base word 0x121ec8[table]) for a first byte equal to KEY, and on a hit call 0x12d90 with the entry and table numbers, set the word 0x12288a and step the letter table (0x11d44). */
void find_letter_entry_11de0(uint32_t key)
{
    uint8_t mode = g_scene_transition_flags;
    int16_t table;
    int16_t i = 0;
    int found = 0;
    if (mode == 1u)
        table = 0;
    else if (mode == 2u)
        table = 1;
    else if (mode == 4u)
        table = 2;
    else
        table = -1;
    if (table < 0 || table >= 3)
        return;
    while (i < 0x12 && !found) {
        int32_t base = (int16_t)EF_U16(0x00121ec8u + (uint32_t)(int32_t)table * 2u);
        if ((uint16_t)key == EF_U8(0x00121fccu + (uint32_t)((i + base) * 0x1d)))
            found = 1;
        else
            i++;
    }
    if (!found)
        return;
    toggle_page_button((int16_t)i, (int16_t)table);
    g_runtime_slot_generation = 1u;
    step_letter_table_11d44();
}

/* 0x1a3cc, 176 bytes. Step the demo script at 0x122c80: when the expected key code 0x41f833 matches the current script byte, clear it and advance the script position (word 0x122c7e); at the script end toggle the mode word 0x198438 and push the matching event (0x18188c or 0x18189c), otherwise a mismatch rewinds to the start. Only runs while 0x41f7c8 and 0x41f833 are non-zero. */
void step_demo_script_1a3cc(void)
{
    if (g_keyboard_held_keys[56] == 0u || g_key_scancode == 0u)
        return;
    if (g_key_scancode == EF_U8(0x00122c80u + (uint32_t)(int32_t)(int16_t)g_demo_script_position)) {
        g_key_scancode = 0u;
        g_demo_script_position = (uint16_t)(g_demo_script_position + 1u);
        if (EF_U8(0x00122c80u + (uint32_t)(int32_t)(int16_t)g_demo_script_position) != 0u)
            return;
        if (g_tactical_full_picture != 1) {
            g_demo_script_position = 0u;
            g_tactical_full_picture = 1u;
            push_event_1f878(0x0018188cu);
        } else {
            g_tactical_full_picture = 0u;
            g_demo_script_position = 0u;
            push_event_1f878(0x0018189cu);
        }
    } else {
        g_demo_script_position = 0u;
    }
}

/* 0x1a47c, 259 bytes. Dispatch the pending key byte 0x41f833: refresh the flag words 0x19843c (0x41f7ba | 0x41f7c6), 0x198420 (0x41f7c8) and 0x198422 (0x41f7ad), then, if a key is pending, either (word 0x12288a set) forward it to 0x11de0 when the mode byte 0x122c53 is 1..4, or call the handler for it from the table 0x198000 (flag 0x19843c), 0x197e00 (flag 0x198420) or 0x198200, if present. The pending key is cleared in every case. */
void dispatch_pending_key_1a47c(void)
{
    uint32_t key;
    uint32_t fn;
    g_shift_held = (uint16_t)(g_keyboard_held_keys[42] | g_keyboard_held_keys[54]);
    g_alt_held = g_keyboard_held_keys[56];
    g_control_held = g_keyboard_held_keys[29];
    if (g_key_scancode == 0u)
        return;
    key = g_key_scancode;
    if (g_runtime_slot_generation != 0u) {
        int32_t mode = (int8_t)g_scene_transition_flags;
        if (mode >= 1 && mode <= 4)
            find_letter_entry_11de0(key);
    } else if (g_shift_held != 0u) {
        fn = EF_U32(0x00198000u + key * 4u);
        if (fn != 0u)
            guest_callptr0_x(fn);
    } else if (g_alt_held != 0u) {
        fn = EF_U32(0x00197e00u + key * 4u);
        if (fn != 0u)
            guest_callptr0_x(fn);
    } else {
        fn = EF_U32(0x00198200u + key * 4u);
        if (fn != 0u)
            guest_callptr0_x(fn);
    }
    g_key_scancode = 0u;
}

/* 0x1c16c, 609 bytes. Pack the low bits of two groups of key-state bytes into the bit sets at 0x2144aa and 0x2144ab. Byte 0x2144aa takes bit 0 of the bytes 0x41f805, 0x41f808, 0x41f809, 0x41f801, 0x41f7d7, 0x41f7df, 0x41f7d9 and 0x41f7e1 (bits 0..7) when word 0x19843c is nonzero and the pair probe 0x913dc (0xff, 2) fails, otherwise it is cleared. When byte 0x41f7ad is set the low six bits of 0x2144ab are replaced by bit 0 of 0x41f7db, 0x41f7dd, 0x41f7e1, 0x41f7d9, 0x41f7d8 and 0x41f7e0, otherwise they are cleared; bits 6 and 7 are kept. */
void pack_key_state_bits_1c16c(void)
{
	static const uint32_t a[8] = { 0x0041f805u, 0x0041f808u, 0x0041f809u, 0x0041f801u,
		0x0041f7d7u, 0x0041f7dfu, 0x0041f7d9u, 0x0041f7e1u };
	static const uint32_t b[6] = { 0x0041f7dbu, 0x0041f7ddu, 0x0041f7e1u, 0x0041f7d9u, 0x0041f7d8u, 0x0041f7e0u };
	uint8_t v;
	int i;

	if (g_shift_held != 0u && step_view_transition_913dc(0xff, 2) == 0u) {	/* EBX/ECX are not set by the original */
		v = EF_U8(0x002144aau);
		for (i = 0; i < 8; i++)
			v = (uint8_t)((v & ~(1u << i)) | ((EF_U8(a[i]) & 1u) << i));
		EF_U8(0x002144aau) = v;
	} else {
		EF_U8(0x002144aau) = 0u;
	}
	v = EF_U8(0x002144abu);
	if (g_keyboard_held_keys[29] != 0u) {
		for (i = 0; i < 6; i++)
			v = (uint8_t)((v & ~(1u << i)) | ((EF_U8(b[i]) & 1u) << i));
	} else {
		v = (uint8_t)(v & 0xc0u);
	}
	EF_U8(0x002144abu) = v;
}

/* 0x84788, 342 bytes. Latch the control bits of the flight record REC into the global control word 0x1fcbe2: clear bits 0 and 7 of its low byte, clear word 0x1fcbe0, then copy REC dword +0x22 bit 1 to bit 0, bits 3:2 to bits 2:1, bit 7 to bit 6 and bits 6:4 to bits 5:3 (clearing bits 6:4 in the record); the field in bits 10:9 steps the byte 0x1fcc42 by +2 (value 1) or -2 (value 2), clamped to 6..10, and bits 9 and 10 are cleared in the record. Finally copy the words +0x26/+0x2a to 0x1fcbd0/0x1fcbd2, zero both dwords and latch dword 0x197c14 into 0x1fcbbc. */
void latch_control_bits_84788(uint32_t rec)
{
    uint32_t d, g, v;
    g_designator_view_flags &= 0x7eu;
    EF_U16(0x001fcbe0u) = 0u;
    d = EF_U32(rec + 0x22u);
    g = EF_U16(0x001fcbe2u);
    g |= (d >> 1) & 1u;
    EF_U16(0x001fcbe2u) = (uint16_t)g;
    d = EF_U32(rec + 0x22u);
    g = EF_U16(0x001fcbe2u) & ~6u;
    g |= ((d >> 2) & 3u) * 2u;
    EF_U16(0x001fcbe2u) = (uint16_t)g;
    d = EF_U32(rec + 0x22u);
    g = EF_U16(0x001fcbe2u) & ~0x40u;
    g |= ((d >> 7) & 1u) << 6;
    EF_U16(0x001fcbe2u) = (uint16_t)g;
    d = EF_U32(rec + 0x22u);
    g = EF_U16(0x001fcbe2u) & ~0x38u;
    g |= ((d >> 4) & 7u) << 3;
    EF_U8(rec + 0x22u) &= 0x8fu;
    EF_U16(0x001fcbe2u) = (uint16_t)g;
    v = (EF_U32(rec + 0x22u) >> 9) & 3u;
    if (v == 1u)
        g_designator_box_radius = (uint8_t)(g_designator_box_radius + 2u);
    else if (v == 2u)
        g_designator_box_radius = (uint8_t)(g_designator_box_radius - 2u);
    EF_U8(rec + 0x23u) &= 0xf9u;
    if (g_designator_box_radius < 6u)
        g_designator_box_radius = 6u;
    if (g_designator_box_radius > 10u)
        g_designator_box_radius = 10u;
    g_cursor_screen_shift_x = EF_U16(rec + 0x26u);
    g_cursor_screen_shift_y = EF_U16(rec + 0x2au);
    EF_U32(rec + 0x2au) = 0u;
    EF_U32(rec + 0x26u) = 0u;
    EF_U32(0x001fcbbcu) = g_runtime_current_tick;
}

/* 0x8ae6c, 251 bytes. Map the key code 1..36 to its command number through a jump table (0 and anything above 36 report 0x18a7a4 through the error hook 0x132a74 and give 0). */
uint32_t map_key_to_command_8ae6c(uint32_t key)
{
    static const uint8_t map[37] = {
        0, 2, 3, 4, 5, 17, 18, 19, 6, 7, 8, 9, 21, 20, 22, 23, 10, 11,
        12, 13, 14, 15, 24, 25, 26, 27, 28, 1, 29, 30, 33, 34, 35, 42, 41, 38, 39
    };
    if (key <= 0x24u)
        return map[key]; /* key 0 means an empty pylon: 0, no diagnostic */
    guest_callptr2_x(g_gui_error_hook, 0x0018a7a4u, key);
    return 0u;
}
