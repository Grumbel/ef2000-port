/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Requests, packets and connection states of the network menus. */

#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x35220, 92 bytes. Build a 3-byte request (the key byte plus a word: 0x19f592 - 1 for key 0x48, else 0xffff), mirror the word to 0x19f58c, set 0x1357b2 to 3, send it with 0xa3eac (size 0x13) and set 0x19f599. */
void send_key_request_35220(uint32_t key)
{
    uint8_t req[0x14];
    uint16_t word;
    g_outgoing_packet_type = 3u;
    if ((key & 0xffu) == 0x48u)
        word = (uint16_t)(g_incoming_block_number - 1u);
    else
        word = 0xffffu;
    EF_U16(0x0019f58cu) = word;
    req[0] = (uint8_t)key;
    req[1] = (uint8_t)word;
    req[2] = (uint8_t)(word >> 8);
    issue_request_ready_a3eac((uint32_t)(uintptr_t)req, 0x13u);
    EF_U8(0x0019f599u) = 1u;
}

/* 0x3527c, 682 bytes. Process the received packet list: the byte at [0x136b78] gives the packet count and the bytes at [0x136b74] index 32-byte descriptors (header pointer at 0x135878, payload pointer at 0x13587c, header word +7 is the type and word +9 the payload length). Byte 0x19f598 is set for each packet. Type 5 runs 0x35218, type 7 runs 0x34d94(0); type 4 with state byte 0x19f5a1 equal to 1 or 2 and byte 0x19f5a5 set sets byte 0x19f5a9 to 9. In state 2 a packet of the expected type (word 0x19f586) copies its payload to the buffer 0x19f370 (more than 0x1f6 bytes reports the error text 0x182f54), sets 0x19f5a5 and 0x19f5a9 = 7. In state 1 type 1 with expected type 1 sets 0x19f5a9 = 3, dword 0x19f344 from the payload and byte 0x19f59f; expected type 2 also sets 0x19f5a9 = 3; a type 2 packet with expected type 2 and a destination buffer at 0x19f354 is a numbered fragment: the payload byte 0 holds the fragment number (bits 0..5), a first-fragment flag (bit 6) and a last flag (bit 7), the sequence word is at payload +1 and compared with word 0x19f592; a matching fragment not yet seen (flag bytes at 0x19f310) is copied to destination + number * (high half of dword 0x1258fe), counters 0x19f584 and 0x19f33c are updated and, when all fragments have arrived, 0x19f592 advances and 0x19f59f (and, for the last-flag, 0x19f5a5) are set; an older sequence with the first-fragment flag sets 0x19f5a9 = 7. */
void process_packets_3527c(void)
{
	uint32_t esi, count, idx, hdr, pay, type, st, b0, n, bit6, last, seq, e, off, len, dst;

	count = EF_U8(g_session_id_count_ptr);
	for (esi = 0; (int32_t)esi < (int32_t)count; esi++) {
		g_packet_received = 1u;
		idx = EF_U8(g_session_id_list + esi);
		hdr = EF_U32(0x00135878u + idx * 32u);
		pay = EF_U32(0x0013587cu + idx * 32u);
		type = EF_U16(hdr + 7u);
		if (type == 5u) {
			send_request_44_35218();
			continue;
		}
		if (type == 7u) {
			guest_fn_34d94(0u);
			continue;
		}
		st = g_incoming_transfer_kind;
		if (type == 4u) {
			if ((st == 2u || st == 1u) && g_transfer_last_block != 0u)
				g_incoming_transfer_state = 9u;
			continue;
		}
		if (st == 2u) {
			if ((uint16_t)type != g_expected_packet_type)
				continue;
			if (g_received_settings == 0u) {
				g_incoming_settings_size = EF_U16(hdr + 9u);
				g_received_settings = 0x0019f370u;
				if (g_incoming_settings_size > 0x1f6u)
					guest_callptr1_x(g_gui_error_hook, 0x00182f54u);
				memcpy_dc832(g_received_settings, pay, g_incoming_settings_size);
				g_transfer_last_block = 1u;
			}
			g_incoming_transfer_state = 7u;
		} else if (st == 1u) {
			if (type == 1u) {
				if (g_expected_packet_type == 1u) {
					g_incoming_transfer_state = 3u;
					g_incoming_total_size = EF_U32(pay);
					g_transfer_block_complete = 1u;
				}
				if (g_expected_packet_type == 2u)
					g_incoming_transfer_state = 3u;
			}
			if (type != 2u || g_expected_packet_type != 2u || g_incoming_buffer == 0u)
				continue;
			b0 = EF_U8(pay);
			n = b0 & 0x3fu;
			bit6 = (b0 >> 6) & 1u;
			last = b0 >> 7;
			seq = EF_U16(pay + 1u);
			EF_U16(0x0019f590u) = (uint16_t)seq;
			if (seq != g_incoming_block_number) {
				if (seq < g_incoming_block_number && bit6 != 0u)
					g_incoming_transfer_state = 7u;
				continue;
			}
			if (bit6 != 0u)
				g_fragments_expected = (uint16_t)(n + 1u);
			if (EF_U8(0x0019f310u + n) == 1u)
				continue;
			e = (uint32_t)g_packet_payload_limit;
			EF_U8(0x0019f310u + n) = 1u;
			off = n * e;
			len = EF_U16(hdr + 9u) - 3u;
			dst = off + g_incoming_buffer;
			g_fragments_received = (uint16_t)(g_fragments_received + 1u);
			memcpy_dc832(dst, pay + 3u, len);
			g_incoming_block_size += (uint32_t)(EF_U16(hdr + 9u) - 3u);
			if (g_fragments_received < g_fragments_expected)
				continue;
			g_incoming_block_number = (uint16_t)(g_incoming_block_number + 1u);
			g_transfer_block_complete = 1u;
			if (last != 0u)
				g_transfer_last_block = 1u;
		}
	}
}

/* 0x35f04, 184 bytes. Walk the byte list at [0x136b74] (length byte at [[0x136b78]]): for every entry whose descriptor (32-byte records at 0x135878) has type 3 and whose key byte equals [0x19f5a6] (for key 0x48 also the word at +1 must equal [0x19f594]), set the per-slot flag 0x19f318 + slot (slot = byte at descriptor +6) and count newly set flags in the word 0x19f58e. */
void mark_matching_slots_35f04(void)
{
    uint16_t found = g_transfer_counter;
    uint32_t list = g_session_id_list;
    int32_t i;
    for (i = 0; i < (int32_t)EF_U8(g_session_id_count_ptr); i++) {
        uint32_t id = EF_U8(list + (uint32_t)i);
        uint32_t desc = EF_U32(0x00135878u + (id << 5));
        uint32_t key = EF_U32(0x0013587cu + (id << 5));
        uint32_t slot;
        if (EF_U16(desc + 7u) != 3u)
            continue;
        if (EF_U8(key) != g_outgoing_packet_key)
            continue;
        /* The original compares the key against 0x48 and then edx with itself, so the word test below is always taken for key 0x48. */
        if (g_outgoing_packet_key == 0x48u && EF_U16(key + 1u) != g_outgoing_block_number)
            continue;
        slot = EF_U8(EF_U32(0x00135878u + (id << 5)) + 6u);
        if (EF_U8(0x0019f318u + slot) == 0u) {
            EF_U8(0x0019f318u + slot) = 1u;
            found++;
        }
    }
    g_session_id_list = list;
    g_transfer_counter = found;
}

/* 0x36100, 124 bytes. (ret 8) Store a request block (0x19f34c.., flag 0x19f5aa) and run 0x35de0; reports errors through the 0x132a74 handler if a request is already pending or dx is above 0x1f6. */
void queue_request_36100(uint32_t eax, uint32_t edx, uint32_t ebx, uint32_t ecx, uint32_t s0, uint32_t s1)
{
    int32_t v = (int32_t)(int16_t)edx;
    if (g_outgoing_transfer_state != 0u)
        guest_callptr1_x(g_gui_error_hook, 0x00183178u);
    if ((uint32_t)v > 0x1f6u)
        guest_callptr1_x(g_gui_error_hook, 0x0018319cu);
    g_outgoing_packet_type = (uint16_t)ecx;
    g_outgoing_buffer = eax;
    g_outgoing_transfer_kind = 2u;
    g_outgoing_length = (uint32_t)v;
    g_outgoing_packet_key = (uint8_t)ebx;
    g_setup_screen_next_state = (uint8_t)s0;
    g_outgoing_transfer_state = 1u;
    EF_U8(0x0019f5adu) = (uint8_t)s1;
    guest_fn_35de0_x(0u, 0u);
}

/* 0x3617c, 303 bytes. Send TOTAL (EAX) bytes from the buffer at dword 0x19f34c to the link in packets: set word 0x1357b2 = 2 and byte 0x19f5a6 = 0x48, then for every packet number (chunk size = high half of dword 0x1258fe) build a 3-byte header (packet number in the low six bits of byte 0, bit 0x40 on the last packet, bit 0x80 when FLAG (EDX) is not positive, word 0x19f594 at +1) followed by the chunk, issue the request (0xa3eac) between idle callbacks (0xa41a0) and after every fourth packet recompute the totals (0xa4030) and mark slots (0x35f04). Finally set byte 0x19f5aa = 6, flush the same way and store the clock (hook 0x15b620) in dword 0x19f338. */
void send_packets_3617c(uint32_t total, uint32_t flag)
{
    uint8_t buf[0x1fc];
    uint32_t b = (uint32_t)(uintptr_t)buf;
    int32_t left = (int32_t)total;
    uint32_t idx = 0u;
    int32_t csz;
    int32_t chunk;
    memset(buf, 0, sizeof(buf));
    g_outgoing_packet_type = 2u;
    g_outgoing_packet_key = 0x48u;
    while (left > 0) {
        csz = g_packet_payload_limit;
        chunk = (left > csz) ? csz : left;
        buf[0] = (uint8_t)((buf[0] & 0xc0u) | (idx & 0x3fu));
        {
            uint16_t w = g_outgoing_block_number;
            memcpy(&buf[1], &w, 2);
        }
        if (left - csz <= 0)
            buf[0] |= 0x40u;
        else
            buf[0] &= 0xbfu;
        if ((int32_t)flag <= 0)
            buf[0] |= 0x80u;
        else
            buf[0] &= 0x7fu;
        (void)memcpy_dc832(b + 3u, g_outgoing_buffer + (uint32_t)(csz * (int32_t)idx), (uint32_t)chunk);
        run_idle_callback_a41a0();
        issue_request_ready_a3eac(b, (uint16_t)(chunk + 3));
        run_idle_callback_a41a0();
        if ((idx & 3u) == 3u) {
            recompute_total_a4030();
            mark_matching_slots_35f04();
        }
        idx++;
        left -= csz;
    }
    g_outgoing_transfer_state = 6u;
    recompute_total_a4030();
    mark_matching_slots_35f04();
    run_idle_callback_a41a0();
    g_transfer_clock = guest_callptr0_ret_x(g_clock_callback);
}

/* 0x36438, 905 bytes. Host-side transfer state machine in byte 0x19f5aa (states 2..9 through a jump table). 2 saves dword 0x19f350 in 0x19f324, marks the slot (0x35cc8), sets word 0x1357b2 = 1 and byte 0x19f5a6 = 0x47, sends the 4-byte request at 0x19f324 (0xa3eac between idle callbacks 0xa41a0), stamps the clock into 0x19f338 and moves to 4; 4 recomputes the total (0xa4030) and marks the matching slots (0x35f04) and, while word 0x19f58e is below byte 0x12583a, waits 16 ticks and moves to 3 (else syncs the list 0x363c4 and moves to 5); 3 resends the request, syncs the list and returns to 4; 5 reads the next block from the handle in dword 0x19f360 (0xa79d4, size = high half of dword 0x1258fe * 8, buffer dword 0x19f34c), keeps the length in dword 0x19f368, subtracts it from the remaining count 0x19f350 and sends the packets (0x3617c); 6 waits for the receivers as in 0x36d30 and then either, with nothing left, closes the handle (0xa7990), clears byte 0x19f5a3, frees the buffer (0xe2af4), clears the progress and moves to 8 or increments word 0x19f594, shows the progress (0x35de0, (total - remaining) / total) and returns to 5; 7 resends the packets and syncs; 8 and 9 end the transfer like the lobby states 8 and 9 of 0x36d30 (state 9 also refreshes the buttons 0x36004 when it ends). The state widget is refreshed (0x362c4) when the state changed. */
void step_host_transfer_36438(void)
{
	uint8_t state = g_outgoing_transfer_state;
	int32_t remaining;
	uint32_t n;
	uint16_t old;
	double ratio;

	switch (state) {
	case 2:
		EF_U32(0x0019f324u) = g_outgoing_length;
		mark_slot_35cc8();
		g_outgoing_packet_type = 1u;
		g_outgoing_packet_key = 0x47u;
		g_outgoing_transfer_state = 4u;
		run_idle_callback_a41a0();
		guest_fn_a3eac_args(0x0019f324u, 4u);
		run_idle_callback_a41a0();
		g_transfer_clock = guest_read_runtime_tick();
		break;
	case 4:
		recompute_total_a4030();
		mark_matching_slots_35f04();
		if ((int32_t)g_transfer_counter < (int32_t)g_network_player_count) {
			if (guest_read_runtime_tick() - g_transfer_clock > 0xfu)
				g_outgoing_transfer_state = 3u;
		} else {
			sync_list_363c4();
			g_outgoing_transfer_state = 5u;
		}
		break;
	case 3:
		run_idle_callback_a41a0();
		guest_fn_a3eac_args(0x0019f324u, 4u);
		run_idle_callback_a41a0();
		g_transfer_clock = guest_read_runtime_tick();
		sync_list_363c4();
		g_outgoing_transfer_state = 4u;
		break;
	case 5:
		g_outgoing_packet_type = 2u;
		n = guest_fn_a79d4_ret(g_session_second_handle, (uint32_t)(g_packet_payload_limit << 3), g_outgoing_buffer);
		EF_U32(0x0019f368u) = n;
		g_outgoing_length = g_outgoing_length - n;
		recompute_total_a4030();
		mark_slot_35cc8();
		send_packets_3617c(EF_U32(0x0019f368u), g_outgoing_length);
		g_transfer_clock = guest_read_runtime_tick();
		break;
	case 6:
		recompute_total_a4030();
		mark_matching_slots_35f04();
		if ((int32_t)g_transfer_counter < g_dialog_active_index_count) {
			if (guest_read_runtime_tick() - g_transfer_clock > 0xfu) {
				g_outgoing_transfer_state = 7u;
				EF_U32(0x0019f358u) += 1u;
			}
			break;
		}
		sync_list_363c4();
		remaining = (int32_t)g_outgoing_length;
		if (remaining <= 0) {
			close_handle_a7990(g_session_second_handle);
			g_session_second_handle_owned = 0u;
			arena_free_e2af4(g_outgoing_buffer);
			g_outgoing_transfer_state = 8u;
			rescale_dialog_widgets_35de0(0.0);
		} else {
			ratio = (double)(uint32_t)(EF_U32(0x0019f348u) - (uint32_t)remaining) / (double)EF_U32(0x0019f348u);
			g_outgoing_transfer_state = 5u;
			g_outgoing_block_number = (uint16_t)(g_outgoing_block_number + 1u);
			rescale_dialog_widgets_35de0(ratio);
		}
		break;
	case 7:
		send_packets_3617c(EF_U32(0x0019f368u), g_outgoing_length);
		sync_list_363c4();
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
					set_buttons_36004();
				}
			}
		} else {
			g_outgoing_transfer_state = 0u;
			g_outgoing_transfer_kind = 0u;
			g_setup_screen_state = g_setup_screen_next_state;
			set_buttons_36004();
		}
		break;
	default:
		break;
	}
	if (state != g_outgoing_transfer_state)
		enable_state_widget_362c4();
}

/* 0x367f0, 369 bytes. One step of the connection state machine in byte 0x19f5a9 (states 1..11, the dispatch is a jump table in the code segment). 1 sets state 4; 4 and 8 recompute the total (0xa4030) and process the received packets (0x3527c); 6 does the same and moves to state 8; 7 sends the key request for byte 0x19f5a2 (0x35220) and moves to 6; 9 starts the retry timer (state 10, ten retries in word 0x19f58e, clock into dword 0x19f338, random delay 18 + random % 10 in dword 0x19f328) and sends request 0x46; 10 recomputes the total and, once the delay has elapsed, restarts the timer, sends request 0x46 again and counts the retries down to state 11; 11 resets state, byte 0x19f5a1 and copies byte 0x19f5a0 to 0x19f5a7. When the state or byte 0x19f598 changed the state widget is refreshed (0x36340). */
void step_connection_367f0(void)
{
	uint8_t state = g_incoming_transfer_state;
	uint8_t flag = g_packet_received;
	uint32_t r;

	switch (state) {
	case 1:
		g_incoming_transfer_state = 4u;
		break;
	case 4:
	case 8:
		recompute_total_a4030();
		process_packets_3527c();
		break;
	case 6:
		recompute_total_a4030();
		process_packets_3527c();
		g_incoming_transfer_state = 8u;
		break;
	case 7:
		send_key_request_35220(EF_U8(0x0019f5a2u));
		g_incoming_transfer_state = 6u;
		break;
	case 9:
		g_incoming_transfer_state = 0xau;
		g_transfer_counter = 10u;
		g_transfer_clock = guest_read_runtime_tick();
		r = step_generator_a45b3() & 0xffffu;
		g_transfer_retry_delay = r % 10u + 0x12u;
		send_key_request_35220(0x46u);
		break;
	case 10:
		recompute_total_a4030();
		if (guest_read_runtime_tick() - g_transfer_clock > g_transfer_retry_delay) {
			g_transfer_clock = guest_read_runtime_tick();
			r = step_generator_a45b3() & 0xffffu;
			g_transfer_retry_delay = r % 10u + 0x12u;
			send_key_request_35220(0x46u);
			g_transfer_counter = (uint16_t)(g_transfer_counter - 1u);
			if (g_transfer_counter == 0u)
				g_incoming_transfer_state = 0xbu;
		}
		break;
	case 11:
		g_incoming_transfer_state = 0u;
		g_incoming_transfer_kind = 0u;
		g_menu_screen_state = g_menu_screen_next_state;
		break;
	default:
		break;
	}
	if (state != g_incoming_transfer_state || flag != g_packet_received)
		enable_state_widget_36340();
}

/* 0x369fc, 180 bytes. Open the stream file NAME for the player (flag byte MODE goes to 0x19f5a0): complain through the callback at 0x132a74 when one is already open (byte 0x19f5a9), reset the buttons (0x36964), initialise the stream state (bytes 0x19f5a1 = 1, 0x19f5a2 = 0x48, 0x19f5a5 = 0, 0x19f59f = 0, 0x19f59e = 1, word 0x19f586 = 1, state 0x19f5a9 = 2, name 0x19f330), run the setup 0x35de0 (its result goes to 0x19f32c), open the file (0xa7948 -> 0x19f35c, error 0x183220 on -1) and allocate the buffer of (signed word 0x125900) * 8 bytes into 0x19f354. */
void open_stream_369fc(uint32_t name, uint32_t mode)
{
    if (g_incoming_transfer_state != 0u)
        guest_callptr1_x(g_gui_error_hook, 0x001831fcu);
    set_buttons_36964();
    g_incoming_file_name = name;
    g_incoming_transfer_kind = 1u;
    EF_U8(0x0019f5a2u) = 0x48u;
    g_menu_screen_next_state = (uint8_t)mode;
    g_transfer_last_block = 0u;
    g_expected_packet_type = 1u;
    g_incoming_transfer_state = 2u;
    guest_fn_35de0_x(0u, 0u); /* result in EDX is stored in 0x19f32c */
    g_transfer_block_complete = 0u;
    g_session_first_handle = (uint32_t)open_slot_a7948(g_incoming_file_name);
    if (g_session_first_handle == 0xffffffffu)
        guest_callptr1_x(g_gui_error_hook, 0x00183220u);
    g_session_first_handle_owned = 1u;
    g_incoming_buffer = arena_alloc_e2a94((uint32_t)((int32_t)g_packet_payload_limit << 3));
}

/* 0x36ad8, 564 bytes. Transfer-side connection state machine in byte 0x19f5a9 (states 2..11 through a jump table; 6 and 8 do nothing). 2 recomputes the total (0xa4030), processes the packets (0x3527c) and moves to 3 once byte 0x19f59f is set; 3 sends request 0x47 and moves to 5; 4 recomputes, processes the packets and, when byte 0x19f59f is exactly 1, moves to 7, writes the received block to the handle in dword 0x19f35c (0xa7a1c; length dword 0x19f33c, buffer dword 0x19f354), adds the length to dword 0x19f32c, resets the transfer state (0x35528) and rescales the progress widgets (0x35de0) by 0x19f32c / dword 0x19f344; 5 resets the transfer state, clears word 0x19f592, goes to 4 and sets word 0x19f586 = 2; 7 sends request 0x48 and moves to 4; 9 clears the progress (0x35de0 with 0), closes the handle in dword 0x19f35c (0xa7990) when byte 0x19f59e is set, then starts the retry timer exactly as 0x367f0; 10 is the retry step of 0x367f0; 11 resets the state, byte 0x19f5a1, copies 0x19f5a0 to 0x19f5a7 and refreshes the buttons (0x369ac). The state widget is refreshed (0x36340) when the state or byte 0x19f598 changed. */
void step_transfer_36ad8(void)
{
	uint8_t state = g_incoming_transfer_state;
	uint8_t flag = g_packet_received;
	uint32_t r;
	double ratio, d;

	switch (state) {
	case 2:
		recompute_total_a4030();
		process_packets_3527c();
		if (g_transfer_block_complete != 0u)
			g_incoming_transfer_state = 3u;
		break;
	case 3:
		send_key_request_35220(0x47u);
		g_incoming_transfer_state = 5u;
		break;
	case 4:
		recompute_total_a4030();
		process_packets_3527c();
		if (g_transfer_block_complete == 1u) {
			g_incoming_transfer_state = 7u;
			guest_fn_a7a1c(g_session_first_handle, g_incoming_block_size, g_incoming_buffer);
			g_incoming_bytes_done += g_incoming_block_size;
			reset_transfer_block();
			ratio = (double)(int32_t)g_incoming_bytes_done / (double)(int32_t)g_incoming_total_size;
			rescale_dialog_widgets_35de0(ratio);
		}
		break;
	case 5:
		reset_transfer_block();
		g_incoming_block_number = 0u;
		g_incoming_transfer_state = 4u;
		g_expected_packet_type = 2u;
		break;
	case 7:
		send_key_request_35220(0x48u);
		g_incoming_transfer_state = 4u;
		break;
	case 9:
		d = 0.0;
		rescale_dialog_widgets_35de0(d);
		if (g_session_first_handle_owned != 0u) {
			g_session_first_handle_owned = 0u;
			close_handle_a7990(g_session_first_handle);
		}
		g_incoming_transfer_state = 0xau;
		g_transfer_counter = 10u;
		g_transfer_clock = guest_read_runtime_tick();
		r = step_generator_a45b3() & 0xffffu;
		g_transfer_retry_delay = r % 10u + 0x12u;
		send_key_request_35220(0x46u);
		break;
	case 10:
		recompute_total_a4030();
		if (guest_read_runtime_tick() - g_transfer_clock > g_transfer_retry_delay) {
			g_transfer_clock = guest_read_runtime_tick();
			r = step_generator_a45b3() & 0xffffu;
			g_transfer_retry_delay = r % 10u + 0x12u;
			send_key_request_35220(0x46u);
			g_transfer_counter = (uint16_t)(g_transfer_counter - 1u);
			if (g_transfer_counter == 0u)
				g_incoming_transfer_state = 0xbu;
		}
		break;
	case 11:
		g_incoming_transfer_state = 0u;
		g_incoming_transfer_kind = 0u;
		g_menu_screen_state = g_menu_screen_next_state;
		set_buttons_369ac();
		break;
	default:
		break;
	}
	if (state != g_incoming_transfer_state || flag != g_packet_received)
		enable_state_widget_36340();
}
