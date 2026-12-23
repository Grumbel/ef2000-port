/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Lists, settings and states of the network menus. */

#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x34298, 237 bytes. Update the item-list dialog: without a name match (0xa4380 of 0x125937 against 0x182b34) just activate and redraw the widget 0x182dd0. Otherwise, unless one of the bytes 0x19f5ae, 0x125902, 0x1357c8 is set, query 0xe1758 and then either lay out the list widget 0x182dc4 for dword 0x429210 rows (rows * 20 height at word +0x67; fewer than 5 rows show the children and resize to rows * 20 + 0x18 high, otherwise hide them and use the fixed size 0x7c) and activate it, or (no rows) activate and redraw the widget 0x182de0. */
void update_item_dialog_34298(void)
{
    uint32_t w;
    if (guest_strcmp(0x00125937u, 0x00182b34u) == 0u) {
        w = find_named_or_abort_a46cc(0x00182dd0u);
        activate_widget_a4cb4(EF_U8(w + 0x10u));
        redraw_widget_ac9a0(w);
        return;
    }
    if (g_session_activity_flag != 0u || g_network_service_clear_gate != 0u || g_network_host != 0u)
        return;
    (void)unsupported_query_e1758();
    if ((uint32_t)g_directplay_row_count == 0u) {
        w = find_named_or_abort_a46cc(0x00182de0u);
        activate_widget_a4cb4(EF_U8(w + 0x10u));
        redraw_widget_ac9a0(w);
        return;
    }
    w = find_named_or_abort_a46cc(0x00182dc4u);
    EF_U16(w + 0x67u) = (uint16_t)(EF_U16(0x00429210u) * 0x14u);
    if (g_directplay_row_count < 5) {
        int16_t h;
        toggle_children_a570c(w, 0u);
        h = (int16_t)((int16_t)EF_U16(0x00429210u) * 0x14 + 0x18);
        resize_widget_a520c(w, 0x11c, (uint32_t)(int32_t)h, 0u);
    } else {
        toggle_children_a570c(w, 1u);
        resize_widget_a520c(w, 0x12c, 0x7cu, 0u);
    }
    activate_widget_a4cb4(EF_U8(w + 0x10u));
}

/* 0x348e4, 264 bytes. Refresh the 8-row list widget (when byte 0x13578c is set): walk the two parallel widget chains (found under 0xa46cc with the names 0x182e5c / 0x182e60; link dword +0x21) over the 8 entries of the table 0x1368bc; an entry with bit 0 of byte +0x1c set is shown (0xa7588) and both rows are activated with state 0 (counted), the others get state 1. Then resize the list button when its height (signed word +0x47) is below 18 * word 0x1357b0 + 0x1e, and remember the selection (byte 0x1357b0 into 0x19f59b) when the number of active rows equals word 0x1357b0. */
void refresh_list_widget_348e4(void)
{
    uint32_t root, a, b, item, i;
    uint8_t active = 0u;
    int32_t limit;
    if (g_comms_initialized == 0u)
        return;
    root = find_named_or_abort_a46cc(0x00182d48u);
    a = find_widget_checked_a78bc(root, 0x00182e5cu);
    b = find_widget_checked_a78bc(root, 0x00182e60u);
    for (i = 0; i < 8u; i++) {
        item = EF_U32(0x001368bcu + i * 4u);
        if (EF_U8(item + 0x1cu) & 1u) {
            show_widget_a7588(a, item);
            set_widget_bit6(a, 0u);
            set_widget_bit6(b, 0u);
            active++;
        } else {
            set_widget_bit6(a, 1u);
            set_widget_bit6(b, 1u);
        }
        a = EF_U32(a + 0x21u);
        b = EF_U32(b + 0x21u);
    }
    limit = (int32_t)g_tactical_lookup_count * 18 + 0x1e;
    if (((int32_t)EF_U32(root + 0x45u) >> 16) < limit) {
        int16_t h = (int16_t)(g_tactical_lookup_count * 0x12 + 0x1e);
        resize_widget_a520c(root, (int32_t)EF_U32(root + 0x43u) >> 16, (uint32_t)(int32_t)h, 1u);
    }
    if ((uint16_t)active == (uint16_t)g_tactical_lookup_count)
        g_session_state_byte = EF_U8(0x001357b0u);
}

/* 0x34b2c, 158 bytes. Dispatch on the state byte 0x13578e (3..19): rebuild the child dialog for the matching label, update the buttons (states 4 and 13), clear 0x15f07f and run 0xa2bdc (state 5); any other state reports an error through 0x132a74. */
void dispatch_dialog_state_34b2c(void)
{
    uint8_t idx = (uint8_t)(g_comms_initialize_status - 3u);
    uint32_t label = 0u;
    if (idx > 16u) {
        guest_callptr2_x(g_gui_error_hook, 0x00182ed4u, g_comms_status_message);
        return;
    }
    switch (idx) {
    case 0: label = 0x00182e80u; break;
    case 1:
    case 10:
        update_buttons_33e78();
        return;
    case 2:
        g_serial_port_index = 0u;
        write_settings_file_a2bdc();
        return;
    case 3: label = 0x00182e8cu; break;
    case 4: label = 0x00182e9cu; break;
    case 12: label = 0x00182ea8u; break;
    case 13: label = 0x00182ebcu; break;
    case 15: label = 0x00182ec8u; break;
    case 16: label = 0x00182eb0u; break;
    default:
        guest_callptr2_x(g_gui_error_hook, 0x00182ed4u, g_comms_status_message);
        return;
    }
    rebuild_child_dialog_34a98(label);
}

/* 0x3519c, 122 bytes. Unpack the settings record at SRC into the game globals: copy the first 44 bytes to 0x125828, scatter the bytes/words at +0x2c..+0x3d to 0x15b7e6, 0x1f88fa, 0x1f88f0, 0x1f88ee, 0x1f88fb, 0x1a3636, 0x1a3640 and 0x15b7e4, convert the double at +0x33 to a single float stored at 0x128550 and copy the 18 bytes at +0x3e to 0x19bbf0. */
void unpack_settings_3519c(ef_addr32 src)
{
    uint32_t i;
    double d;
    float f;
    for (i = 0u; i < 0x2cu; i += 4u)
        EF_U32(0x00125828u + i) = EF_U32(src + i);
    g_auto_level_enabled = EF_U8(src + 0x2cu);
    g_palette_flash_level = EF_U8(src + 0x2du);
    g_vision_fade[1] = EF_U16(src + 0x2eu);
    g_vision_fade[0] = EF_U16(src + 0x30u);
    d = *(double *)ef_guest_memory_ptr(src + 0x33u);
    g_vision_fade_mode = EF_U8(src + 0x32u);
    g_realism_option_3 = EF_U8(src + 0x3bu);
    g_gear_damage_enabled = EF_U8(src + 0x3cu);
    f = (float)d;
    g_g_stress = f;
    g_detail_level = EF_U8(src + 0x3du);
    for (i = 0u; i < 0x10u; i += 4u)
        EF_U32(0x0019bbf0u + i) = EF_U32(src + 0x3eu + i);
    EF_U16(0x0019bc00u) = EF_U16(src + 0x4eu);
}

/* 0x35590, 438 bytes. Menu-screen state machine in byte 0x19f5a7, the client twin of 0x36f84. Stores word 0x1357ac - 3 in word 0x125900, updates the frame delta (0xa4138) and clears bytes 0x19f598 and 0x19f599, then runs 0x36ad8 when byte 0x19f5a1 is 1, the connection step 0x367f0 when it is 2 and otherwise steps the state: 0 -> 1 and shows the status (0x34a38); 1 arms timer 0x45 for 6 ticks with flag 2 (0x35748); 2 unpacks the settings at dword 0x19f340 (0x3519c), commits the mode selection (0x35b2c), mirrors the reference state (0x37294), sets byte 0x19f5ab and goes to 3 (byte 0x125846 equal to 3), 4 (name 0x125828 equals the text 0x182f7c) or 5; 3 opens stream 0x182f88 (mode 4) and 4 opens the stream named at 0x125828 (mode 5) with 0x369fc; 5 refreshes the widgets (0xaca88, 0xa4c84), applies the text 0x182f94 or 0x182fa0 (0xa4d90), sets byte 0x41f2e8 and runs 0xabe44 on 0x182f2c. When the state changed the label widget (key 0x182fa8 in the dialog named 0x182fb0) is bound to the state text (0x130f5c, 0x130f78, 0x131030, 0x130f92, 0x130fa8 for states 1..5). */
void step_menu_screen_35590(void)
{
	uint8_t saved = g_menu_screen_state;
	uint32_t dlg, widget, text;

	g_packet_payload_limit = (int16_t)(g_packet_size_limit - 3u);
	update_frame_delta_a4138();
	g_packet_received = 0u;
	EF_U8(0x0019f599u) = 0u;
	if (g_incoming_transfer_kind == 1u) {
		step_transfer_36ad8();
	} else if (g_incoming_transfer_kind == 2u) {
		step_connection_367f0();
	} else {
		switch (g_menu_screen_state) {
		case 0:
			g_menu_screen_state = 1u;
			show_status_34a38();
			break;
		case 1:
			arm_timer_record_35748(0x45u, 6u, 2u);
			break;
		case 2:
			unpack_settings_3519c(g_received_settings);
			commit_mode_selection_35b2c();
			mirror_reference_state();
			EF_U8(0x0019f5abu) = 1u;
			if (g_frontend_connection_mode == 3u)
				g_menu_screen_state = 3u;
			else if (guest_strcmp(0x00125828u, 0x00182f7cu) == 0u)
				g_menu_screen_state = 4u;
			else
				g_menu_screen_state = 5u;
			break;
		case 3:
			open_stream_369fc(0x00182f88u, 4u);
			break;
		case 4:
			open_stream_369fc(0x00125828u, 5u);
			break;
		case 5:
			clear_word_41eeda();
			refresh_all_widgets_a4c84();
			apply_a4cb4_a4d90(g_frontend_connection_mode == 3u ? 0x00182f94u : 0x00182fa0u);
			g_frontend_pending_latch = 1u;
			copy_last_token_abe44(0x00182f2cu);
			break;
		default:
			break;
		}
	}
	if (saved != g_menu_screen_state) {
		dlg = find_named_or_abort_a46cc(0x00182fb0u);
		widget = find_widget_checked_a78bc(dlg, 0x00182fa8u);
		if (widget != 0u) {
			switch (g_menu_screen_state) {
			case 1: text = 0x00130f5cu; break;
			case 2: text = 0x00130f78u; break;
			case 3: text = 0x00131030u; break;
			case 4: text = 0x00130f92u; break;
			case 5: text = 0x00130fa8u; break;
			default: return;
			}
			guest_bind_dialog_widget(widget, text);
		}
	}
}

/* 0x35c08, 189 bytes. Pack the game settings into the outgoing record at 0x19f370 (inverse of 0x3519c): copy the first 44 bytes from 0x125828, gather the bytes/words from 0x15b7e6, 0x1f88fa, 0x1f88f0, 0x1f88ee, 0x1f88fb, 0x1a3636, 0x1a3640 and 0x15b7e4 to +0x2c..+0x3d, widen the float at 0x128550 to a double at +0x33, copy the 18 bytes at 0x19bbf0 to +0x3e and queue the record as request 0x45 (0x36100, stack 3 and 1) with the high word of 0x1258fe. */
void pack_settings_record_35c08(void)
{
    double d;
    memcpy_dc832(0x0019f370u, 0x00125828u, 44u);
    EF_U8(0x0019f39cu) = g_auto_level_enabled;
    EF_U8(0x0019f39du) = g_palette_flash_level;
    EF_U16(0x0019f39eu) = (uint16_t)g_vision_fade[1];
    EF_U16(0x0019f3a0u) = (uint16_t)g_vision_fade[0];
    EF_U8(0x0019f3a2u) = g_vision_fade_mode;
    d = (double)g_g_stress;
    memcpy(ef_guest_memory_ptr(0x0019f3a3u), &d, sizeof d);
    EF_U8(0x0019f3abu) = g_realism_option_3;
    EF_U8(0x0019f3acu) = g_gear_damage_enabled;
    EF_U8(0x0019f3adu) = g_detail_level;
    memcpy_dc832(0x0019f3aeu, 0x0019bbf0u, 18u);
    queue_request_36100(0x0019f370u, (uint32_t)g_packet_payload_limit, 0x45u, 6u, 3u, 1u);
}

/* 0x35cfc, 227 bytes. Prepare the briefing/mission screen: clear bytes 0x19f5aa and 0x19f5af, apply the key string 0x182f4c, refresh the status (0x34a68), counts (0x35bb8) and 0xa42c4, set byte 0x127da9, then open the data file named at 0x125828 into dword 0x19f364. When byte 0x125846 is 3 a random variant (0xa45b3 modulo 3, stored in word 0x125844) is chosen and the 12-byte name template at 0x183094 is copied in; otherwise the name is built by 0xa4380 from 0x182f7c, and a zero result skips opening. Open failures are reported through the pointer at 0x132a74. Finally clear byte 0x19f5a8. */
void prepare_briefing_file_35cfc(void)
{
    uint32_t i;
    g_outgoing_transfer_state = 0u;
    g_outgoing_transfer_kind = 0u;
    apply_a4cb4_a4d90(0x00182f4cu);
    show_status_34a68();
    copy_counts_35bb8();
    poll_device_ready_a42c4();
    g_network_game = 1u;
    if (g_frontend_connection_mode == 3u) {
        uint32_t r = step_generator_a45b3() & 0xffffu;
        EF_U16(0x00125844u) = (uint16_t)(r % 3u);
        for (i = 0; i < 12u; i++)
            EF_U8(0x00125828u + i) = EF_U8(0x00183094u + i);
        g_briefing_file_handle = guest_fn_a7b3c(0x00125828u);
        if (g_briefing_file_handle == 0u)
            guest_callptr2_x(g_gui_error_hook, 0x001830a0u, 0x00125828u);
    } else if (guest_strcmp(0x00125828u, 0x00182f7cu) == 0u) {
        g_briefing_file_handle = guest_fn_a7b3c(0x00125828u);
        if (g_briefing_file_handle == 0u)
            guest_callptr2_x(g_gui_error_hook, 0x001830ccu, 0x00125828u);
    } else {
        g_briefing_file_handle = 0u;
    }
    g_setup_screen_state = 0u;
}

/* 0x35de0, 136 bytes. Rescale a pair of widgets of the dialog (name chosen by byte 0x1357c8: 0x1830f8 or 0x182fb0). The word at +4 of child 0x183104 times SCALE (stack double, ret 8), rounded, becomes the x position of child 0x18310c (y kept from its high word); finally redraw the item whose id is the byte at +0x10 of the dialog. */
void rescale_dialog_widgets_35de0(double scale)
{
    ef_addr32 root = find_named_or_abort_a46cc(g_network_host != 0u ? 0x001830f8u : 0x00182fb0u);
    if (root != 0u) {
        ef_addr32 w = find_widget_checked_a78bc(root, 0x00183104u);
        if (w != 0u) {
            int32_t x = (int32_t)truncate_9d72c((double)EF_U16(w + 4u) * scale);
            ef_addr32 w2 = find_widget_checked_a78bc(root, 0x0018310cu);
            if (w2 != 0u)
                move_widget_a74bc(w2, (int16_t)x, (int16_t)((int32_t)EF_U32(w2 + 4u) >> 16));
        }
    }
    /* ORIGINAL BUG: ROOT is dereferenced even when it is NULL. */
    redraw_item_a5ef8(EF_U8(root + 0x10u));
}

/* 0x362c4, 86 bytes. Look up the widget named 0x1830f8 and enable it with a label chosen by the state byte 0x19f5aa (2..7); other states clear the children dirty flags instead. */
void enable_state_widget_362c4(void)
{
    static const uint32_t labels[6] = { 0x1831c0u, 0x1831d0u, 0x1831c8u, 0x1831c0u, 0x1831c8u, 0x1831d0u };
    ef_addr32 widget = find_named_or_abort_a46cc(0x001830f8u);
    uint8_t idx;
    if (widget == 0u)
        return;
    idx = (uint8_t)(g_outgoing_transfer_state - 2u);
    if (idx > 5u) {
        clear_children_dirty(widget);
        return;
    }
    guest_fn_a7318_2_x(widget, labels[idx]);
}

/* 0x36340, 132 bytes. Enable the widget named 0x182fb0 with a label picked from the state byte 0x19f5a9 (2..10): 0x1831dc/0x1831e8 (by 0x19f598), 0x1831f4, or clear the children dirty flags. */
void enable_state_widget_36340(void)
{
    ef_addr32 widget = find_named_or_abort_a46cc(0x00182fb0u);
    uint8_t idx;
    if (widget == 0u)
        return;
    idx = (uint8_t)(g_incoming_transfer_state - 2u);
    switch (idx <= 8u ? idx : 3u) {
    case 0: case 2: case 4: case 6:
        guest_fn_a7318_2_x(widget, g_packet_received != 0u ? 0x001831dcu : 0x001831e8u);
        return;
    case 1: case 5:
        guest_fn_a7318_2_x(widget, 0x001831f4u);
        return;
    case 8:
        if (EF_U8(0x0019f599u) != 0u) {
            guest_fn_a7318_2_x(widget, 0x001831f4u);
            return;
        }
        clear_children_dirty(widget);
        return;
    default:
        clear_children_dirty(widget);
        return;
    }
}

/* 0x36d30, 543 bytes. Host-lobby state machine in byte 0x19f5aa (states 1..9 through a jump table; 2, 3 and 4 do nothing). 1 -> 5; 5 marks the slot (0x35cc8), moves to 6 and issues the request in dword 0x19f34c with the size in word 0x19f350 (0xa3eac between idle callbacks 0xa41a0) and stamps the clock into dword 0x19f338; 6 recomputes the total (0xa4030), marks the matching slots (0x35f04) and, while the count word 0x19f58e is below the high half of dword 0x1357ae, waits 16 ticks before incrementing dword 0x19f358 and moving to 7, otherwise syncs the list (0x363c4) and moves to 8; 7 re-issues the request, stamps the clock, syncs the list and returns to 6; 8 with byte 0x19f5ad set sends the 11-byte request at 0x125903 (word 0x1357b2 = 4, byte 0x19f5a6 = 0x46, counter word 0x19f596 cleared) and moves to 9, otherwise ends the lobby (state 0, byte 0x19f5af cleared, byte 0x19f5a8 = byte 0x19f5ac); 9 resends the request every 16 ticks until byte 0x12583a players have joined or the counter exceeds 30, then ends the lobby the same way. When the state changed the state widget is refreshed (0x362c4). */
void step_lobby_36d30(void)
{
	uint8_t state = g_outgoing_transfer_state;
	int32_t limit;

	switch (state) {
	case 1:
		g_outgoing_transfer_state = 5u;
		break;
	case 5:
		mark_slot_35cc8();
		g_outgoing_transfer_state = 6u;
		run_idle_callback_a41a0();
		guest_fn_a3eac_args(g_outgoing_buffer, EF_U16(0x0019f350u));
		run_idle_callback_a41a0();
		g_transfer_clock = guest_read_runtime_tick();
		break;
	case 6:
		recompute_total_a4030();
		mark_matching_slots_35f04();
		limit = g_dialog_active_index_count;
		if ((int32_t)g_transfer_counter < limit) {
			if (guest_read_runtime_tick() - g_transfer_clock > 0xfu) {
				EF_U32(0x0019f358u) += 1u;
				g_outgoing_transfer_state = 7u;
			}
		} else {
			sync_list_363c4();
			g_outgoing_transfer_state = 8u;
		}
		break;
	case 7:
		run_idle_callback_a41a0();
		guest_fn_a3eac_args(g_outgoing_buffer, EF_U16(0x0019f350u));
		run_idle_callback_a41a0();
		g_transfer_clock = guest_read_runtime_tick();
		sync_list_363c4();
		g_outgoing_transfer_state = 6u;
		break;
	case 8:
		if (EF_U8(0x0019f5adu) != 0u) {
			mark_slot_35cc8();
			g_outgoing_packet_type = 4u;
			g_outgoing_packet_key = 0x46u;
			run_idle_callback_a41a0();
			guest_fn_a3eac_args(0x00125903u, 0xbu);
			run_idle_callback_a41a0();
			g_transfer_clock = guest_read_runtime_tick();
			g_transfer_announce_count = 0u;
			g_outgoing_transfer_state = 9u;
		} else {
			g_outgoing_transfer_state = 0u;
			g_outgoing_transfer_kind = 0u;
			g_setup_screen_state = g_setup_screen_next_state;
		}
		break;
	case 9:
		recompute_total_a4030();
		mark_matching_slots_35f04();
		if ((int32_t)g_transfer_counter < (int32_t)g_network_player_count) {
			if (guest_read_runtime_tick() - g_transfer_clock > 0xfu) {
				uint16_t old;
				run_idle_callback_a41a0();
				guest_fn_a3eac_args(0x00125903u, 0xbu);
				run_idle_callback_a41a0();
				g_transfer_clock = guest_read_runtime_tick();
				old = g_transfer_announce_count;
				g_transfer_announce_count = (uint16_t)(old + 1u);
				if (old > 0x1eu) {
					g_outgoing_transfer_state = 0u;
					g_outgoing_transfer_kind = 0u;
					g_setup_screen_state = g_setup_screen_next_state;
				}
			}
		} else {
			g_outgoing_transfer_state = 0u;
			g_outgoing_transfer_kind = 0u;
			g_setup_screen_state = g_setup_screen_next_state;
		}
		break;
	default:
		break;
	}
	if (state != g_outgoing_transfer_state)
		enable_state_widget_362c4();
}

/* 0x36f84, 406 bytes. Setup-screen state machine in byte 0x19f5a8. Updates the frame delta (0xa4138), stores word 0x1357ac - 3 in word 0x125900, then runs 0x36438 when byte 0x19f5af is 1, 0x36d30 when it is 2 and otherwise steps the state: 0 -> 1; 1 queues request 0x36100 (0x12590e, 0x13, 0x44, 5, 2, 0); 2 packs the settings record (0x35c08); 3 goes to 4 when byte 0x125846 is 3, to 5 when the name at 0x125828 equals the text 0x182f7c and to 6 otherwise; 4 opens the stream 0x183260 (volume 5); 5 opens the stream named at 0x125828 (volume 6); 6 refreshes the widgets (0xaca88, 0xa4c84), applies the text 0x182f94 (byte 0x125846 equal to 3) or 0x182fa0 (0xa4d90) and sets byte 0x41f2e8. When the state changed the label widget (key 0x182fa8 in the dialog named 0x1830f8) is bound to the state text (0x130fde, 0x130ff1, none, 0x13101f, 0x13100a, 0x130fa8 for states 1..6). */
void step_setup_screen_36f84(void)
{
	uint8_t saved = g_setup_screen_state;
	uint32_t dlg, widget, text;

	update_frame_delta_a4138();
	g_packet_payload_limit = (int16_t)(g_packet_size_limit - 3u);
	if (g_outgoing_transfer_kind == 1u) {
		step_host_transfer_36438();
	} else if (g_outgoing_transfer_kind == 2u) {
		step_lobby_36d30();
	} else {
		switch (g_setup_screen_state) {
		case 0:
			g_setup_screen_state = 1u;
			break;
		case 1:
			queue_request_36100(0x0012590eu, 0x13u, 0x44u, 5u, 2u, 0u);
			break;
		case 2:
			pack_settings_record_35c08();
			break;
		case 3:
			if (g_frontend_connection_mode == 3u)
				g_setup_screen_state = 4u;
			else if (guest_strcmp(0x00125828u, 0x00182f7cu) == 0u)
				g_setup_screen_state = 5u;
			else
				g_setup_screen_state = 6u;
			break;
		case 4:
			open_stream_36054(0x00183260u, 5u);
			break;
		case 5:
			open_stream_36054(0x00125828u, 6u);
			break;
		case 6:
			clear_word_41eeda();
			refresh_all_widgets_a4c84();
			apply_a4cb4_a4d90(g_frontend_connection_mode == 3u ? 0x00182f94u : 0x00182fa0u);
			g_frontend_pending_latch = 1u;
			break;
		default:
			break;
		}
	}
	if (saved != g_setup_screen_state) {
		dlg = find_named_or_abort_a46cc(0x001830f8u);
		widget = find_widget_checked_a78bc(dlg, 0x00182fa8u);
		if (widget != 0u) {
			switch (g_setup_screen_state) {
			case 1: text = 0x00130fdeu; break;
			case 2: text = 0x00130ff1u; break;
			case 4: text = 0x0013101fu; break;
			case 5: text = 0x0013100au; break;
			case 6: text = 0x00130fa8u; break;
			default: return;
			}
			guest_bind_dialog_widget(widget, text);
		}
	}
}
