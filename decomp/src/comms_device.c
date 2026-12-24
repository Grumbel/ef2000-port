/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The communication device of a network game: start, requests and stop. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xa3acc, 122 bytes. Install the table of ten handler addresses. */
void install_handlers_a3acc(void)
{
    g_comms_start_hook = 0xa3a34u;
    g_comms_stop_hook = 0xa3a44u;
    EF_U32(0x00136ba0u) = 0xa3a54u;
    EF_U32(0x00136bb0u) = 0xa3ac8u;
    g_comms_shutdown_hook = 0xa3a68u;
    EF_U32(0x00136bb4u) = 0xa3a78u;
    EF_U32(0x00136bb8u) = 0xa3a88u;
    g_comms_send_hook = 0xa3aa8u;
    g_comms_poll_hook = 0xa3ab8u;
    EF_U32(0x00136bc4u) = 0xa3a98u;
}

/* 0xa3bdc, 31 bytes. Query the current slot through the callback and cache its table entry. */
void cache_current_slot_a3bdc(void)
{
    uint8_t slot = (uint8_t)guest_callptr0_ret_x(EF_U32(0x00136bb4u));

    g_comms_initialize_status = slot;
    g_comms_status_message = EF_U32(0x00135710u + (uint32_t)slot * 4u);
}

/* 0xa3da0, 99 bytes. Shut the device down and clear its state flags. */
void shutdown_device_a3da0(void)
{
    if (g_comms_initialized != 0 || g_comms_initialize_gate != 0) {
        stop_device_a42f4();
        if ((uint8_t)guest_callptr0_ret_x(g_comms_shutdown_hook) == 0)
            ui_report_missing_record(0x0018cf08u);
    }
    if (g_comms_initialized != 0) {
        poll_device_a3fe0();
        poll_device_a3fe0();
        clear_session_entries();
    }
    g_dialog_active_index_count = 0;
    g_comms_device_ready = 0;
    g_comms_initialized = 0;
}

/* 0xa3e04, 46 bytes. Close the device through its callback when it is armed but not running. */
void close_device_a3e04(void)
{
    if (g_comms_initialize_gate != 0 && g_comms_initialized == 0) {
        guest_callptr0_x(EF_U32(0x00136bb8u));
        g_comms_device_ready = 0;
        g_comms_initialized = 0;
        g_comms_initialize_gate = 0;
    }
}

/* 0xa3e50, 91 bytes. Issue a request through the callback and account for it. */
void issue_request_a3e50(uint32_t request, uint16_t size, uint8_t flag)
{
    if (g_comms_initialize_flag_2 == 0 && check_packet_size(size) != 0) {
        g_packets_sent = g_packets_sent + 1u;
        g_packets_sent_this_cycle = g_packets_sent_this_cycle + 1u;
        g_cycle_send_size = g_cycle_send_size + size;
        guest_callptr3r_x(g_comms_send_hook, (uint32_t)request, (uint32_t)size, (uint32_t)flag);
    }
}

/* 0xa3eac, 96 bytes. Issue a request with a zero flag if the device is ready. */
void issue_request_ready_a3eac(uint32_t request, uint16_t size)
{
    if (g_comms_initialize_flag_2 == 0 && require_device_ready_a292c() != 0 && check_packet_size(size) != 0) {
        g_packets_sent = g_packets_sent + 1u;
        g_packets_sent_this_cycle = g_packets_sent_this_cycle + 1u;
        g_cycle_send_size = g_cycle_send_size + size;
        guest_callptr3r_x(g_comms_send_hook, (uint32_t)request, (uint32_t)size, 0);
    }
}

/* 0xa3fe0, 78 bytes. Poll the device and accumulate its two status bytes. */
void poll_device_a3fe0(void)
{
    ef_addr32 first;
    ef_addr32 second;
    uint32_t total;

    guest_callptr0_x(g_comms_poll_hook);
    first = g_device_event_count_pointer;
    second = g_session_id_count_ptr;
    EF_U32(0x0013582cu) = (uint32_t)EF_U8(first) + (uint32_t)EF_U8(second);
    total = g_bytes_received + EF_U8(first);
    g_bytes_received = total;
    g_bytes_received = total + EF_U8(second);
}

/* 0xa42d0, 34 bytes. Start the device through its callback if it is not yet started. */
void start_device_a42d0(void)
{
    if (g_comms_device_started == 0) {
        guest_callptr_eaxedx_x(g_comms_start_hook, 0, 1);
        g_comms_device_started = 1;
        EF_U8(0x0013583du) = 0;
    }
}

/* 0xa42f4, 35 bytes. Stop the device through its callback when running. */
void stop_device_a42f4(void)
{
    if (g_comms_initialized != 0 && g_comms_device_started != 0) {
        guest_callptr0_x(g_comms_stop_hook);
        g_comms_device_started = 0;
    }
}

/* 0xa41a0, 16 bytes. Run the device's idle callback, if it has one. */
void run_idle_callback_a41a0(void)
{
    if (EF_U32(0x00136bb0u) != 0u)
        guest_callptr0_x(EF_U32(0x00136bb0u));
}

/* 0x33750, 14 bytes. On the network host, refuse new players (0xa41c8). */
void host_refuse_new_players(void)
{
    if (g_network_host != 0)
        guest_fn_a41c8();
}

/* 0x58094. Send the packets collected so far (0xa3f30). */
uint32_t send_pending_packets(uint32_t a)
{
    return guest_tail_a3f30(a);
}

/* 0xa3f0c, 33 bytes. Send a zero byte request with code 5. */
void send_zero_request_5_a3f0c(void)
{
    uint8_t buf = 0;

    issue_request_a3e50((uint32_t)(uintptr_t)&buf, 1, 5);
}

/* 0xa3f30, 67 bytes. Flush the pending byte buffer through 0xa3eac. */
void flush_pending_bytes_a3f30(void)
{
    uint16_t count = g_pending_packet_length;

    if (count == 0)
        return;
    EF_U8(EF_U32(0x00136dccu) + count) = EF_U8(0x00135799u);
    issue_request_ready_a3eac(EF_U32(0x00136dccu), (uint16_t)(count + 1));
    g_pending_packet_length = 0;
    EF_U8(0x00136bd2u) = 0;
}

/* 0xa4104, 8 bytes. Poll the device and handle its events. The original runs
 * on into 0xa410c. */
void poll_device_a4104(void)
{
    guest_fn_a3fe0_p();
    pump_device_events_a410c();
}

/* 0xa41c8, 8 bytes. From now on players who ask to join get state 2
 * (0xa32e8). */
void refuse_new_players(void)
{
    EF_U8(0x00136dd0u) = 1;
}

/* 0xa41d0, 9 bytes. Players who ask to join are admitted again (0xa32e8). */
void admit_new_players(void)
{
    EF_U8(0x00136dd0u) = 0;
}

/* 0xa4030, 211 bytes. Recompute the total size at 0x135838 from the two index lists. */
void recompute_total_a4030(void)
{
    uint32_t total;
    uint32_t i;

    if (g_comms_device_ready == 0 || g_comms_initialize_flag_2 != 0)
        return;
    poll_device_a3fe0();
    pump_device_events_a410c();
    for (i = 0; (int32_t)i < (int32_t)EF_U8(g_device_event_count_pointer); i++) {
        ef_addr32 entry = EF_U32(0x00135878u + ((uint32_t)EF_U8(g_device_event_ids + i) << 5));

        g_cycle_receive_size += EF_U16(entry + 9u);
    }
    total = g_cycle_receive_size;
    for (i = 0; (int32_t)i < (int32_t)EF_U8(g_session_id_count_ptr); i++) {
        ef_addr32 entry = EF_U32(0x00135878u + ((uint32_t)EF_U8(g_session_id_list + i) << 5));

        total += EF_U16(entry + 9u);
    }
    g_cycle_receive_size = total;
    if (g_comms_initialize_flag_1 != 0) {
        g_comms_initialize_flag_2 = 1;
        shutdown_device_a3da0();
    }
}

/* 0xa4318, 23 bytes. Clear the counts of received bytes, sent and failed
 * packets. */
void clear_comms_counters(void)
{
    g_bytes_received = 0;
    g_packets_sent = 0;
    g_packets_failed = 0;
}
