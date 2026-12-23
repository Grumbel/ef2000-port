/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Widgets and prompts of the menus. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_key_wait.h"
#include "ef_mem.h"

/* 0x7a194, 251 bytes. Full-screen choice prompt: clip to the screen (0xce328, 0xcdf48), draw the page chosen by byte 0x125846 (1: 0x12aeb8, 2: 0x12aef0, else 0x12af28) with 0x79ff0, then wait for a key code in byte 0x41f833 (reset to 0 before every wait): 0x01 or 0x2e gives 0, 0x10 gives 1, 0x12 gives 3 unless 0x125846 is 1, 0x1e gives 3 only when 0x125846 is 1; any other key is ignored. Returns the choice in AL. */
uint32_t run_choice_prompt_7a194(void)
{
    uint8_t result = 0u;
    uint8_t done = 0u;
    uint32_t w = g_video_width - 1u;
    uint32_t h = g_video_height - 1u;
    uint32_t page;
    uint8_t key;
    latch_values_ce328(0u, w, 0u, h);
    store_four_dwords_17cf9c(0u, w, 0u, h);
    if (g_frontend_connection_mode == 1u)
        page = 0x0012aeb8u;
    else if (g_frontend_connection_mode == 2u)
        page = 0x0012aef0u;
    else
        page = 0x0012af28u;
    (void)draw_menu_box_79ff0(page);
    while (!done) {
        g_key_scancode = 0u;
        do {
            key = poll_key_scancode();
        } while (key == 0u);
        switch (key) {
        case 0x01: case 0x2e:
            done = 1u;
            result = 0u;
            break;
        case 0x12:
            if (g_frontend_connection_mode != 1u) {
                done = 1u;
                result = 3u;
            }
            break;
        case 0x1e:
            if (g_frontend_connection_mode == 1u) {
                done = 1u;
                result = 3u;
            }
            break;
        case 0x10:
            done = 1u;
            result = 1u;
            break;
        default:
            break;
        }
    }
    return result;
}

/* 0x7ca78, 92 bytes. Walk the widget chain (next at +0x21) starting at the widget found under 0x187f38/0x187dfc; the first n entries (n = 0x12b054 >> 16) are shown with the 0x4c-byte record at 0x1f8f74 + 0x4c * i, the rest get state 1. */
void update_widget_chain_7ca78(void)
{
    uint32_t node = find_widget_checked_a78bc(find_named_or_abort_a46cc(0x00187f38u), 0x00187dfcu);
    uint32_t i = 0u;
    uint32_t off = 0u;
    while (node != 0u) {
        if ((int32_t)i < g_mission_list_count)
            show_widget_a7588(node, g_training_row_pool + off);
        else
            set_widget_bit6(node, 1u);
        off += 0x4cu;
        node = EF_U32(node + 0x21u);
        i++;
    }
}

/* 0x7cc5c, 114 bytes. Show the main widget set: release the parser buffers, activate the widget stored at "0x187f74" when the mode byte at 0x125839 is 1, run 0x7bee8 on 0x1f8f74, position the "0x187f38" widget at row 0x18 + 20 * [0x12b056] and refresh the widget chain. */
void show_main_widgets_7cc5c(void)
{
    ef_addr32 w;
    g_animation_step_due = 1u;
    release_parser_buffers();
    if (g_custom_player_mode == 1u) {
        w = find_named_or_abort_a46cc(0x00187f74u);
        activate_widget_a4cb4((uint16_t)EF_U8(w + 0x10u));
    }
    g_flight_world_active = 1u;
    guest_fn_7bee8_x(0x001f8f74u);
    w = find_named_or_abort_a46cc(0x00187f38u);
    resize_widget_a520c(w, (int16_t)EF_U16(w + 0x45u), (uint32_t)(int16_t)((uint16_t)g_mission_list_count * 0x14u + 0x18u), 0u);
    update_widget_chain_7ca78();
}

/* 0x7cf64, 465 bytes. Read six button states from the dialog named 0x187f94 (bit 0 of byte +0x1d of the widgets named 0x188048 = A, 0x187fac = B, 0x188054 = C, 0x18805c = D, 0x188064 = E, 0x187fb0 = F), derive the selection byte 0x12583b from the pairs (last matching pair wins: A+D 9, A+E 7, A+F 8, B+D 3, B+E 1, B+F 2, C+D 6, C+E 4, C+F 5), store it in the entry returned by 0xa7ec4 for key 0x187ee0 and copy the flags to bytes 0x1f9000 (A), 0x1f9001 (B), 0x1f9002 (C), 0x1f9005 (D), 0x1f9003 (E) and 0x1f8fff (F). */
void read_button_selection_7cf64(void)
{
	static const uint32_t names[6] = { 0x00188048u, 0x00187facu, 0x00188054u, 0x0018805cu, 0x00188064u, 0x00187fb0u };
	uint32_t dlg = find_named_or_abort_a46cc(0x00187f94u);
	uint16_t f[6];
	int i;

	for (i = 0; i < 6; i++)
		f[i] = (EF_U8(find_widget_checked_a78bc(dlg, names[i]) + 0x1du) & 1u) ? 1u : 0u;
	if (f[0] && f[3]) g_marker_selection_value = 9u;
	if (f[0] && f[4]) g_marker_selection_value = 7u;
	if (f[0] && f[5]) g_marker_selection_value = 8u;
	if (f[1] && f[3]) g_marker_selection_value = 3u;
	if (f[1] && f[4]) g_marker_selection_value = 1u;
	if (f[1] && f[5]) g_marker_selection_value = 2u;
	if (f[2] && f[3]) g_marker_selection_value = 6u;
	if (f[2] && f[4]) g_marker_selection_value = 4u;
	if (f[2] && f[5]) g_marker_selection_value = 5u;
	EF_U32(lookup_key_a7ec4(0x00187ee0u)) = g_marker_selection_value;
	EF_U8(0x001f9005u) = (uint8_t)f[3];
	EF_U8(0x001f8fffu) = (uint8_t)f[5];
	EF_U8(0x001f9000u) = (uint8_t)f[0];
	EF_U8(0x001f9001u) = (uint8_t)f[1];
	EF_U8(0x001f9003u) = (uint8_t)f[4];
	EF_U8(0x001f9002u) = (uint8_t)f[2];
}

/* 0x801e4, 198 bytes. Claim a UI control slot for the object INDEX: when the feature byte 0x12b070 is set and the count (0x12b07c when FLAG, else the byte 0x12b078) is non-zero, give up if the object is already shown in one of the ten slots (0x1f9088) in an active state; otherwise take a device slot for its class (0xd70a0) and dispatch the control (0x7fbec). */
void claim_ui_slot_801e4(int32_t index, uint32_t arg, uint32_t flag)
{
    uint32_t count = 0u;
    uint32_t slot;
    uint8_t i;
    if (g_sound_effects_on == 0u)
        return;
    if ((flag & 0xffu) != 0u)
        count = g_view_sound_volume;
    else
        count = EF_U8(0x0012b078u);
    if (count == 0u)
        return;
    if (sample_plays_alone(EF_U32(g_effect_samples + (uint32_t)(int32_t)(int16_t)index * 4u)) != 0u) {
        for (i = 0u; i < 10u; i++) {
            if ((uint16_t)EF_U8(0x001f9088u + i) == (uint16_t)index && (sample_channel_is_done(i) & 0xffu) == 0u)
                return;
        }
    }
    if ((flag & 0xffu) != 0u) {
        count = g_view_sound_volume;
        if (count == 0u)
            return;
    } else {
        count = 0u;
        if (EF_U8(0x0012b078u) == 0u)
            return;
    }
    slot = claim_sample_channel((uint8_t)get_sample_priority(EF_U32(g_effect_samples + (uint32_t)(int32_t)(int16_t)index * 4u)));
    if ((slot & 0xffu) == 0xeu)
        return;
    EF_U8(0x001f9088u + (slot & 0xffu)) = (uint8_t)index;
    ui_dispatch_indexed_control(slot & 0xffu, (int16_t)index, arg & 0xffu, count);
}

/* Original 0x79ff0 (420 bytes). Draw a centred ten-pixel-per-row text menu:
 * MENU holds a word count at +0 followed by 9-byte entries whose first dword
 * (+2) is the string pointer. Latch the full-screen clip, measure the widest
 * string, fill the ten 256-byte background rows at 0x1f77e0, fill in the box
 * rectangle words at 0x12afaa..0x12afb8 (doubled in 8 slots when 0x12b369 is
 * set), render the background through 0xc4b95 with block 0x12af98, draw each
 * string with 0x48c90 and flip the page. */
void draw_menu_box_79ff0(ef_addr32 menu)
{
    int16_t count, i, x0, n;
    int32_t edi;
    uint32_t edx = 0, v;
    ef_addr32 ptr;

    latch_values_ce328(0u, g_video_width - 1u, 0u, g_video_height - 1u);
    store_four_dwords_17cf9c(0u, g_video_width - 1u, 0u, g_video_height - 1u);
    count = (int16_t)EF_U16(menu);
    if (count > 0) {
        i = 0;
        do {
            uint32_t len = guest_string_length(EF_U32(menu + 2u + (uint32_t)((int32_t)i * 9)));

            if ((int16_t)len > (int16_t)edx)
                edx = len;
            i++;
        } while (i < (int16_t)EF_U16(menu));
    }
    edi = ((0xc8 - 10 * (int32_t)(int16_t)EF_U16(menu)) >> 1) - 4;
    edx <<= 2;
    x0 = (int16_t)((0x140 - (int32_t)(int16_t)edx) >> 1);
    EF_U16(0x0012afb0u) = (uint16_t)(edi - 4);
    EF_U16(0x0012afacu) = (uint16_t)(edi - 4);
    v = (uint32_t)(edi + 4 + 10 * (int32_t)(int16_t)EF_U16(menu));
    EF_U16(0x0012afb8u) = (uint16_t)v;
    EF_U16(0x0012afb4u) = (uint16_t)v;
    EF_U16(0x0012afb6u) = (uint16_t)(x0 - 4);
    edx += (uint32_t)(int32_t)(x0 - 4);
    EF_U16(0x0012afaau) = (uint16_t)(x0 - 4);
    edx += 8u;
    EF_U16(0x0012afb2u) = (uint16_t)edx;
    EF_U16(0x0012afaeu) = (uint16_t)edx;
    ptr = 0x001f77e0u;
    n = 10;
    do {
        fill_bytes_b3fb0(ptr, 6u, 10u);
        n--;
        ptr += 0x100u;
    } while (n > 0);
    if (g_tactical_display_mode != 0u) {
        for (i = 0; i < 8; i++)
            EF_U16(0x0012afaau + 2u * (uint32_t)i) = (uint16_t)(EF_U16(0x0012afaau + 2u * (uint32_t)i) << 1);
    }
    edi += 2;
    g_renderer_texture_source = 0x001f77e0u;
    guest_fn_c4b95_x(0x0012af98u);
    count = (int16_t)EF_U16(menu);
    i = 0;
    if (count > 0) {
        do {
            g_tactical_text_shadow = 1;
            draw_shadowed_text_48c90(0xfu, (int32_t)x0, (int32_t)(int16_t)edi,
                                     EF_U32(menu + 2u + (uint32_t)((int32_t)i * 9)));
            i++;
            edi += 10;
        } while (i < (int16_t)EF_U16(menu));
    }
    cycle_page_dc280();
}

/* 0x277d8, 127 bytes. Show the confirm dialog; Enter (0x15) marks the slot record. */
void confirm_dialog_277d8(int16_t slot)
{
    uint8_t key;

    guest_fn_dd370(0, 0x6b, 0x87, 0x0018217cu);
    guest_fn_dd370(0x9c, 0x6a, 0x86, 0x001821b4u);
    flip_video_page();
    g_key_scancode = 0;
    do {
        key = poll_key_scancode();
    } while (key != 0x15 && key != 0x31);
    if (key == 0x15)
        EF_U8(0x0019b438u + (uint32_t)((int32_t)slot * 0x73)) = 1;
    g_key_scancode = 0x2d;
}

/* 0x27544, 96 bytes. Draw a null-terminated list of 6-byte text entries, centered at x=160. */
void draw_centered_entries_27544(ef_addr32 list, int16_t y, int32_t step)
{
    int16_t i = 0;
    int32_t row = y;

    for (;;) {
        ef_addr32 entry = list + (uint32_t)((int32_t)i * 6);
        ef_addr32 text = EF_U32(entry);
        int32_t width;
        int32_t half;

        if (text == 0)
            break;
        width = (int16_t)guest_callptr_eax_ret_x(EF_U32(0x0019b430u), (uint32_t)text);
        half = (width - (width >> 31)) >> 1;
        guest_callptr4_x(EF_U32(0x0019b434u), (uint32_t)(EF_U8(entry + 4u)), (uint32_t)((int16_t)(0xa0 - half)), (uint32_t)((int16_t)row), (uint32_t)text);
        i++;
        row += step;
    }
}

/* 0x27538, 12 bytes. Set the functions that draw (EAX) and measure (EDX) the
 * lines of a fixed text list. */
void set_list_text_functions(uint32_t first, uint32_t second)
{
    EF_U32(0x0019b430u) = second;
    EF_U32(0x0019b434u) = first;
}

/* 0x27858, 104 bytes. Show two panels and wait for key 0x15 or 0x31; true for 0x15. */
uint8_t confirm_dialog_27858(void)
{
    uint8_t key;

    guest_fn_dd370(0, 0x6b, 0x87, 0x001821ecu);
    guest_fn_dd370(0x9c, 0x6a, 0x86, 0x00182224u);
    flip_video_page();
    g_key_scancode = 0;
    do {
        key = poll_key_scancode();
    } while (key != 0x15u && key != 0x31u);
    return key == 0x15u;
}
