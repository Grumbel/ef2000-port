/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Sessions and their statistics. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xa2f70, 406 bytes. Client-side session discovery step. While byte 0x1357c9 is clear, scan the received packets (count: byte at [0x136b88], indices: bytes at [0x136b84]) and stop at the first announcement (descriptor byte +0xd & 0xf equal to 2) whose payload name at +0xa equals the text 0x13579b and whose first eight bytes equal those at 0x137158: take the descriptor word +0xb into word 0x1357d6, store the clock minus it in dword 0x136dd4, copy payload word +8 to word 0x1357ae, format that entry (0xa2e90), set byte 0x1357c9 and take descriptor byte +5 as word 0x1357b0; a packet of kind 0xb copies its first payload byte to byte 0x13583d. Then, every ten clock ticks (dword 0x136bcc), while no session was found a broadcast is sent (0xe9a24 with 0x21, 0x135840, 0x137136, then request 0x137130, code 0x27, flag 1 through 0xa3e50) and with byte 0x1357c9 equal to 1 the entry scan 0xa2ef4 runs and its result is returned; otherwise returns 0. */
uint32_t discover_session_a2f70(void)
{
	uint32_t i, count, idx, desc, pay, now;
	int found = 0;

	if (g_session_discovered == 0u) {
		count = EF_U8(g_device_event_count_pointer);
		for (i = 0; (i & 0xffffu) < count && !found; i++) {
			idx = EF_U8(g_device_event_ids + (i & 0xffffu));
			desc = EF_U32(0x00135878u + idx * 32u);
			pay = EF_U32(0x0013587cu + idx * 32u);
			if ((EF_U8(desc + 0xdu) & 0xfu) == 2u) {
				if (guest_strcmp(pay + 0xau, 0x0013579bu) != 0u)
					continue;
				if (guest_memcmp(pay, 0x00137158u, 8u) != 0)
					continue;
				g_comms_initial_clock_dx = EF_U16(desc + 0xbu);
				g_comms_initial_tick = guest_read_runtime_tick() - g_comms_initial_clock_dx;
				g_local_machine_id = EF_U16(pay + 8u);
				format_entry_a2e90(g_local_machine_id);
				g_session_discovered = 1u;
				found = 1;
				g_tactical_lookup_count = (int16_t)(uint16_t)EF_U8(desc + 5u);
			} else if ((EF_U8(desc + 0xdu) & 0xfu) == 0xbu) {
				EF_U8(0x0013583du) = EF_U8(pay);
			}
		}
	}
	now = guest_read_runtime_tick();
	if (now > EF_U32(0x00136bccu)) {
		EF_U32(0x00136bccu) = guest_read_runtime_tick() + 10u;
		if (g_session_discovered == 0u) {
			copy_blocks_e9a24(0x21u, 0x00135840u, 0x00137136u);
			issue_request_a3e50(0x00137130u, 0x27u, 1u);
			return 0u;
		}
		if (g_session_discovered == 1u)
			return scan_entries_a2ef4() & 0xffu;
	}
	return 0u;
}

/* 0xa312c, 337 bytes. Find or create the session entry for packet EAX (low word; descriptors at 0x135878/0x13587c, the sender name is at payload +6). Scans the entries (pointers at 0x1368bc, count = high half of dword 0x1357ae) that have flag bit 0 set: A is the last index whose name equals the sender name and B the last index for which 0xa3108 forwards (checked only when byte [0x136f04 + byte 0x13579a] is set). An index A above zero that equals B, or with that byte clear, gets flag bits 0 and 2 (values 1 and 2) set and is returned (sign-extended). With neither A nor B found and room left (word 0x1357b4 above the count) a new entry is announced through 0xe9a24 (0x21, name, entry), flagged and word 0x1357b0 is incremented; the old value of that word is returned. Otherwise returns 0xffff. ORIGINAL BUG: index 0 can never be matched because the test is "A > 0". */
uint32_t find_session_entry_a312c(uint32_t packet)
{
	int8_t a = -1, b = -1;
	uint32_t i, ent, name, n, old;
	int32_t cnt;

	packet &= 0xffffu;
	cnt = g_dialog_active_index_count;
	for (i = 0; (int32_t)(i & 0xffffu) < cnt; i++) {
		ent = EF_U32(0x001368bcu + (i & 0xffffu) * 4u);
		if ((EF_U8(ent + 0x1cu) & 1u) == 0u)
			continue;
		name = EF_U32(0x0013587cu + packet * 32u) + 6u;
		if (guest_strcmp(ent, name) == 0u)
			a = (int8_t)i;
		if (EF_U8(0x00136f04u + g_network_driver_mode) != 0u) {
			if ((compare_session_names((uint16_t)i, (uint16_t)packet) & 0xffu) != 0u)
				b = (int8_t)i;
		}
	}
	if (a > 0 && (a == b || EF_U8(0x00136f04u + g_network_driver_mode) == 0u)) {
		ent = EF_U32(0x001368bcu + (uint32_t)(int32_t)a * 4u);
		EF_U8(ent + 0x1cu) |= 1u;
		EF_U8(ent + 0x1cu) |= 2u;
		return (uint32_t)(int32_t)(int16_t)a & 0xffffu;
	}
	if (a == -1 && b == -1) {
		n = (uint32_t)g_dialog_active_index_count;
		if ((int32_t)n < (int32_t)g_session_entry_limit) {
			ent = EF_U32(0x001368bcu + n * 4u);
			name = EF_U32(0x0013587cu + packet * 32u) + 6u;
			copy_blocks_e9a24(0x21u, name, ent);
			n = (uint32_t)g_dialog_active_index_count;
			EF_U8(EF_U32(0x001368bcu + n * 4u) + 0x1cu) |= 1u;
			EF_U8(EF_U32(0x001368bcu + n * 4u) + 0x1cu) |= 2u;
			old = (uint16_t)g_tactical_lookup_count;
			g_tactical_lookup_count = (int16_t)(uint16_t)(old + 1u);
			return old;
		}
	}
	return 0xffffu;
}

/* 0xa348c, 247 bytes. Handle the event record INDEX (EAX; low 16 bits index the 32-byte records at 0x135878) by the type in the low nibble of its first record's byte +0xd: type 4 copies the name and flag (0xa3424); types 6, 8, 9 and 10 only act when the byte at the record's pointer (+0x13587c) equals word 0x1357ae: type 6 flushes the pending slots with the low byte of EAX (0xa374c), type 8 decrements and type 9 increments dword 0x136dd4, type 10 latches the clock hook 0x15b620 into word 0x1357d6 from the record word +0xb and stores the elapsed time in 0x136dd4; other types do nothing. */
void handle_event_record_a348c(uint32_t index)
{
    uint32_t i = index & 0xffffu;
    ef_addr32 rec = EF_U32(0x00135878u + (i << 5));
    ef_addr32 ptr = EF_U32(0x0013587cu + (i << 5));
    uint32_t type = (uint8_t)((EF_U8(rec + 0xdu) & 0xfu) - 4u);
    if (type > 6u)
        return;
    switch (type) {
    case 0:
        copy_name_and_flag_a3424((uint16_t)i);
        return;
    case 2:
        if (EF_U8(ptr) == g_local_machine_id)
            flush_pending_a374c(index & 0xffu);
        return;
    case 4:
        if (EF_U8(ptr) == g_local_machine_id)
            g_comms_initial_tick = g_comms_initial_tick - 1u;
        return;
    case 5:
        if (EF_U8(ptr) == g_local_machine_id)
            g_comms_initial_tick = g_comms_initial_tick + 1u;
        return;
    case 6:
        if (EF_U8(ptr) == g_local_machine_id) {
            g_comms_initial_clock_dx = EF_U16(rec + 0xbu);
            g_comms_initial_tick = guest_callptr0_ret_x(g_clock_callback) - g_comms_initial_clock_dx;
        }
        return;
    default:
        return;
    }
}

/* 0xa35bc, 242 bytes. Fold the per-slot samples into running statistics: for each entry of the id list 0x136b74 (count byte at *0x136b78) take the table record 0x135878[id * 32], the clamped (-100..100) difference of the clock word 0x1357d6 and the record's stamp (+0xb), and add it to the per-kind sum (0x1357ec) and count (0x1357da). Once more than 500 + kind ticks have passed since the kind's last report (0x13580c) the packed 7-byte report (kind, count, sum) is sent with 0xa3e50 (code 0xd, length 6) and the kind's counters are reset. */
void accumulate_samples_a35bc(void)
{
    int32_t i;
    for (i = 0; i < (int32_t)EF_U8(g_session_id_count_ptr); i++) {
        uint32_t id = EF_U8(g_session_id_list + (uint32_t)i);
        uint32_t rec = EF_U32(0x00135878u + id * 32u);
        int16_t diff = (int16_t)(g_comms_initial_clock_dx - EF_U16(rec + 0xbu));
        uint32_t kind = EF_U8(rec + 6u);
        uint32_t sum;
        if (diff > 100)
            diff = 100;
        if (diff < -100)
            diff = -100;
        EF_U16(0x001357dau + kind * 2u)++;
        sum = EF_U32(0x001357ecu + kind * 4u) + (uint32_t)(int32_t)diff;
        EF_U32(0x001357ecu + kind * 4u) = sum;
        if ((uint32_t)(uint16_t)(g_comms_initial_clock_dx - EF_U16(0x0013580cu + kind * 2u)) > kind + 0x1f4u) {
            uint8_t pkt[8];
            uint16_t n = EF_U16(0x001357dau + kind * 2u);
            pkt[0] = (uint8_t)kind;
            pkt[1] = (uint8_t)n;
            pkt[2] = (uint8_t)(n >> 8);
            pkt[3] = (uint8_t)sum;
            pkt[4] = (uint8_t)(sum >> 8);
            pkt[5] = (uint8_t)(sum >> 16);
            pkt[6] = (uint8_t)(sum >> 24);
            issue_request_a3e50((uint32_t)(uintptr_t)pkt, 0xdu, 6u);
            EF_U16(0x001357dau + kind * 2u) = 0u;
            EF_U32(0x001357ecu + kind * 4u) = 0u;
            EF_U16(0x0013580cu + kind * 2u) = g_comms_initial_clock_dx;
        }
    }
}

/* 0xa374c, 118 bytes. When at least 8 bytes are pending (0x1357da), send a 13-byte request built from 0x1357ae, 7 bytes of the template at [0x13587c + 32 * code + 1], the pending count and the word at 0x1357ec, then clear both pending values. */
void flush_pending_a374c(uint32_t code)
{
    uint8_t req[0x10];
    if ((uint32_t)g_clock_sample_count < 8u)
        return;
    {
        uint32_t src = EF_U32(0x0013587cu + ((code & 0xffu) << 5));
        uint16_t w1 = EF_U16(src + 1u);
        uint32_t d3 = EF_U32(src + 3u);
        uint16_t pend = g_clock_sample_count;
        uint32_t d9 = (uint32_t)g_clock_sample_sum;
        req[0] = EF_U8(0x001357aeu);
        req[1] = (uint8_t)w1;
        req[2] = (uint8_t)(w1 >> 8);
        req[3] = (uint8_t)d3;
        req[4] = (uint8_t)(d3 >> 8);
        req[5] = (uint8_t)(d3 >> 16);
        req[6] = (uint8_t)(d3 >> 24);
        req[7] = (uint8_t)pend;
        req[8] = (uint8_t)(pend >> 8);
        req[9] = (uint8_t)d9;
        req[10] = (uint8_t)(d9 >> 8);
        req[11] = (uint8_t)(d9 >> 16);
        req[12] = (uint8_t)(d9 >> 24);
    }
    issue_request_a3e50((uint32_t)(uintptr_t)req, 0xdu, 7u);
    g_clock_sample_count = 0u;
    g_clock_sample_sum = 0u;
}

/* 0xa38f8, 225 bytes. Find the lowest rank (byte +5 of the entry record) among the flagged entries of two index lists: with byte 0x135798 set, scan the byte lists at dwords 0x136b84 (count byte at the pointer in 0x136b88; flag bit 0 of (byte +0xd of the record >> 5) &3) and 0x136b74 (count at the pointer in 0x136b78; same test), each index selecting a record pointer in the table at 0x135878 (32-byte stride); every entry whose rank is below the running minimum (word 0x1357b0) and whose flag is set updates the minimum and sets byte 0x13583c. */
void find_lowest_rank_a38f8(void)
{
    int16_t best = g_tactical_lookup_count;
    uint32_t list_b = g_session_id_list;
    uint32_t list_a = g_device_event_ids;
    uint16_t i;
    if (g_comms_device_ready != 0u) {
        for (i = 0u; i < EF_U8(g_device_event_count_pointer); i++) {
            uint32_t rec = EF_U32(0x00135878u + ((uint32_t)EF_U8(list_a + i) << 5));
            int16_t rank = (int16_t)EF_U8(rec + 5u);
            if (best >= rank)
                continue;
            if ((((uint32_t)EF_U8(rec + 0xdu) * 2u) & 0xffu) >> 6 & 1u) {
                g_device_event_scan_enabled = 1u;
                best = rank;
            }
        }
        for (i = 0u; i < EF_U8(g_session_id_count_ptr); i++) {
            uint32_t rec = EF_U32(0x00135878u + ((uint32_t)EF_U8(list_b + i) << 5));
            int16_t rank = (int16_t)EF_U8(rec + 5u);
            if (best >= rank)
                continue;
            if ((((uint32_t)EF_U8(rec + 0xdu) * 2u) & 0xffu) >> 6 & 1u) {
                g_device_event_scan_enabled = 1u;
                best = rank;
            }
        }
    }
    g_device_event_ids = list_a;
    g_session_id_list = list_b;
    g_tactical_lookup_count = (int16_t)(uint16_t)best;
}

/* 0xa42c4, 13 bytes. At the entry. Check the device (0xa292c) and, when it is ready, start it: the original falls through into 0xa42d0. */
uint32_t poll_device_ready_a42c4(void)
{
	uint32_t ready = require_device_ready_a292c() & 0xffu;

	if (ready != 0u)
		start_device_a42d0();
	return ready;
}

/* 0xa32e8, 98 bytes. Request the state matching the current limit, or a status string for a lookup. */
void request_status_for_a32e8(uint16_t key)
{
    if (g_dialog_active_index_count > (int32_t)g_session_entry_limit) {
        issue_state_request_a32c8(3);
        return;
    }
    if (EF_U8(0x00136dd0u) != 0) {
        issue_state_request_a32c8(2);
        return;
    }
    {
        int16_t r = (int16_t)guest_fn_a312c_w(key);

        if (r == -1) {
            issue_state_request_a32c8(1);
            return;
        }
        issue_state_request_a32c8(0);
        request_status_string_a3280((uint16_t)r);
    }
}

/* 0xa3424, 73 bytes. Copy the 0x21-byte name of table entry (index << 5) at 0x13587c into the buffer of the slot it names and flag that slot 1|2. */
void copy_name_and_flag_a3424(uint16_t index)
{
    ef_addr32 entry = EF_U32(0x0013587cu + ((uint32_t)index << 5));
    uint32_t slot = EF_U16(entry);
    guest_fn_e9a24(0x21, entry + 2u, EF_U32(0x001368bcu + slot * 4u));
    EF_U8(EF_U32(0x001368bcu + slot * 4u) + 0x1cu) |= 1;
    EF_U8(EF_U32(0x001368bcu + slot * 4u) + 0x1cu) |= 2;
}

/* 0xa36b0, 156 bytes. Accumulate clamped timing offsets of the listed entries. */
void accumulate_offsets_a36b0(void)
{
    uint16_t now = g_comms_initial_clock_dx;
    ef_addr32 ids = g_session_id_list;
    ef_addr32 header = g_session_id_count_ptr;
    uint32_t i;

    for (i = 0; i < EF_U8(header); i++) {
        uint32_t index = EF_U8(ids + i);
        ef_addr32 entry = EF_U32(0x00135878u + (index << 5));
        int16_t delta;

        if (EF_U8(entry + 6u) != 0)
            continue;
        delta = (int16_t)(now - EF_U16(entry + 0xbu));
        if (delta > 100)
            delta = 100;
        if (delta < -100)
            delta = -100;
        g_clock_sample_sum = g_clock_sample_sum + (uint32_t)(int32_t)delta;
        g_clock_sample_count = (uint16_t)(g_clock_sample_count + 1u);
    }
    g_session_id_count_ptr = header;
    g_session_id_list = ids;
    g_comms_initial_clock_dx = now;
}

/* 0xa2900, 44 bytes. Abort with "comms: Sys Data packet too long" when COUNT
 * exceeds g_packet_size_limit; returns 1. */
uint8_t check_packet_size(uint16_t count)
{
    if (count > g_packet_size_limit)
        guest_report_parser_enum_error(0x0018cbb8u, count, g_packet_size_limit);
    return 1;
}

/* 0xa33a4, 74 bytes. Dispatch on the low nibble of the entry's kind byte. */
void dispatch_entry_a33a4(uint32_t entry)
{
    uint32_t index = entry & 0xffffu;
    uint8_t kind = EF_U8(EF_U32(0x00135878u + (index << 5)) + 0xdu) & 0xfu;

    if (kind == 1)
        request_status_for_a32e8(index);
    else if (kind == 3)
        request_entry_details_a334c(index);
    else if (kind == 7)
        dispatch_entry_ratio_a3824(entry & 0xffu);
}

/* 0xa33f0, 52 bytes. Dispatch every entry of the list at 0x136b84. */
void dispatch_all_a33f0(void)
{
    uint16_t i = 0;

    while ((uint32_t)i < EF_U8(g_device_event_count_pointer)) {
        dispatch_entry_a33a4(EF_U8(g_device_event_ids + i));
        i++;
    }
}

/* 0xa39ec, 36 bytes. Check that the list of error texts ends with "End". */
void check_comms_error_texts(void)
{
    if ((uint32_t)guest_strcmp(EF_U32(0x00135770u), 0x0018ca80u) != 0)
        ui_report_missing_record(0x0018cd20u);
}

/* 0xa3280, 72 bytes. Request a status string for an index and restore the frame delta. */
void request_status_string_a3280(uint16_t index)
{
    uint16_t saved;

    EF_U16(0x00137160u) = index;
    saved = g_comms_initial_clock_dx;
    copy_string_9d749(0x00137162u, EF_U32(0x001368bcu + (uint32_t)index * 4u));
    update_frame_delta();
    g_comms_initial_clock_dx = saved;
    issue_request_a3e50(0x00137158u, 0x1b, 2);
}

/* 0xa32c8, 30 bytes. Issue a request for one byte of state. */
void issue_state_request_a32c8(uint8_t value)
{
    EF_U8(0x0013719au) = value;
    issue_request_a3e50(0x0013719au, 1, 0xb);
}

/* 0xa334c, 86 bytes. Request the details of an entry when its table flag is set. */
void request_entry_details_a334c(uint16_t index)
{
    uint16_t id = EF_U16(EF_U32(0x0013587cu + ((uint32_t)index << 5)));

    if ((EF_U8(EF_U32(0x001368bcu + (uint32_t)id * 4u) + 0x1cu) & 1) == 1) {
        EF_U16(0x00137174u) = id;
        copy_blocks_e9a24(0x21, EF_U32(0x001368bcu + (uint32_t)id * 4u), 0x00137176u);
        issue_request_a3e50(0x00137174u, 0x23, 4);
    }
}

/* 0xa37c4, 31 bytes. Send a one-byte request with code 8. */
void send_byte_request_8_a37c4(uint8_t value)
{
    uint8_t buf = value;

    issue_request_a3e50((uint32_t)(uintptr_t)&buf, 1, 8);
}

/* 0xa37e4, 31 bytes. Send a one-byte request with code 9. */
void send_byte_request_9_a37e4(uint8_t value)
{
    uint8_t buf = value;

    issue_request_a3e50((uint32_t)(uintptr_t)&buf, 1, 9);
}

/* 0xa3804, 31 bytes. Send a one-byte request with code 10. */
void send_byte_request_10_a3804(uint8_t value)
{
    uint8_t buf = value;

    issue_request_a3e50((uint32_t)(uintptr_t)&buf, 1, 10);
}

/* 0xa3824, 164 bytes. Dispatch on the balance ratio of a table entry. */
void dispatch_entry_ratio_a3824(uint8_t index)
{
    ef_addr32 entry = EF_U32(0x0013587cu + ((uint32_t)index << 5));
    double r = (double)EF_S32(entry + 3u) / (double)EF_U16(entry + 1u)
               - (double)EF_S32(entry + 9u) / (double)EF_U16(entry + 7u);
    uint8_t kind = EF_U8(entry);

    if (r > 100.0 || !(r >= -100.0)) {
        send_byte_request_10_a3804(kind);
        return;
    }
    if (r > 2.0) {
        send_byte_request_8_a37c4(kind);
        return;
    }
    if (-r > 2.0)
        send_byte_request_9_a37e4(kind);
}

/* 0xa2e90, 32 bytes. 0xe9a24(0x21, 0x135840, dword 0x1368bc[AX]); callee pops 12. */
void format_entry_a2e90(uint16_t index)
{
    guest_fn_e9a24(0x21, 0x00135840u, EF_U32(0x001368bcu + (uint32_t)index * 4u));
}

/* 0xa2ef4, 123 bytes. Scan the first 0x1357b0 table entries for one without flag 1 (+0x1c); if found, queue request 0x137198 with its index and set 0x13583c. Returns 1 when all entries have the flag. */
uint32_t scan_entries_a2ef4(void)
{
    int16_t count = g_dialog_active_index_count;
    uint8_t ok = 1u;
    uint16_t i = 0u;
    while ((int32_t)i < (int32_t)count && ok == 1u) {
        uint32_t entry = EF_U32(0x001368bcu + (uint32_t)i * 4u);
        if (!(EF_U8(entry + 0x1cu) & 1u)) {
            i--;
            ok = 0u;
        }
        i++;
    }
    g_dialog_active_index_count = (uint16_t)count;
    if (ok == 0u) {
        EF_U16(0x00137198u) = i;
        issue_request_a3e50(0x00137198u, 2u, 3u);
        g_device_event_scan_enabled = 1u;
    } else {
        g_device_event_scan_enabled = 0u;
    }
    return ok;
}

/* 0xa3108, 33 bytes. Without a network driver mode, compare the names of two
 * session entries (0xec0ec); otherwise 0. */
uint32_t compare_session_names(uint16_t first, uint16_t second)
{
    if (g_network_driver_mode == 0)
        return (uint32_t)compare_names_ec0ec(first, second);
    return 0;
}

/* 0xa38c8, 48 bytes. Clear words at 0x1357d8+2i and 0x13580a+2i and dwords
 * at 0x1357e8+4i for i = 1..8. */
void clear_tables_a38c8(void)
{
    uint32_t i;
    for (i = 1; i <= 8; ++i) {
        EF_U16(0x001357d8u + i * 2u) = 0;
        EF_U16(0x0013580au + i * 2u) = 0;
        EF_U32(0x001357e8u + i * 4u) = 0;
    }
}

/* 0xa3a10, 24 bytes. Nonempty string whose 0xb1b8b result is at most 0x10. */
uint8_t string_short_enough(ef_addr32 text)
{
    if (EF_U8(text) == 0)
        return 0;
    return (uint8_t)(strlen_ds(text) <= 0x10u);
}

/* 0xec0ec, 51 bytes. Compare 6 bytes at dword 0x1368bc[AX]+0x15 with those at dword 0x135874[DX*32]+0x16. */
uint8_t compare_names_ec0ec(uint16_t first, uint16_t second)
{
    ef_addr32 a = EF_U32(0x001368bcu + (uint32_t)first * 4u) + 0x15u;
    ef_addr32 b = EF_U32(0x00135874u + ((uint32_t)second << 5)) + 0x16u;
    return guest_memcmp(a, b, 6) == 0;
}
