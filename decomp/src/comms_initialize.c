/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

typedef union {
    uint64_t pair;
    uint32_t words[2];
} ef_comms_clock_registers;

/* The installed initializers ed090/e0984/e11fc/e1568 take no inputs.
 * Only their AL result is consumed. */
#ifdef __WATCOMC__
static uint8_t initialize_comms_driver(void);
#pragma aux initialize_comms_driver = "call dword ptr ds:[0x136ba0]" \
    value [al] modify [eax ebx ecx edx esi edi]

/* Preserve the original zero inputs and EBX's uncleared high word. The
 * clock's EAX is stored first; its returned BX and DX/DL are still used
 * after clear_tables. Do not replace these with assumed zero constants. */
static uint64_t initialize_comms_clock(uint32_t upper_bx);
#pragma aux initialize_comms_clock parm [ebx] value [edx eax] \
    modify [eax ebx ecx edx esi edi] = \
    "xor eax,eax" \
    "xor edx,edx" \
    "xor ecx,ecx" \
    "xor esi,esi" \
    "xor edi,edi" \
    "call dword ptr ds:[0x15b620]" \
    "mov dword ptr ds:[0x136dd4],eax" \
    "mov eax,ebx"
#else
extern uint8_t initialize_comms_driver(void);
extern uint64_t initialize_comms_clock(uint32_t upper_bx);
#endif

/* 0xa3c18,390 bytes. No inputs, AL status, six non-EAX GPRs preserved.
 * Callers 346b3/34743 and 34bf1 inspect only AL. */
uint8_t initialize_comms_a3c18(void)
{
    uint8_t status, mode;
    ef_addr32 output;
    ef_comms_clock_registers clock;

    if (g_comms_initialized == 1u)
        guest_callptr1_x(g_gui_error_hook, 0x0018cee8u);
    g_comms_initialize_flag_1 = 0u;
    g_comms_initialize_flag_2 = 0u;
    check_comms_error_texts();
    g_comms_initialize_gate = 0u;
    g_menu_name_identifier = 0u;
    fill_block_a3b48();
    init_entry_table_a3bfc();
    if (g_network_player_fields_enabled == 0u) {
        latch_decoded_key_a29cc(1u);
        status = g_comms_initialize_status;
        if (status != 0u)
            return status;
    } else {
        g_comms_initialize_status = 0u;
    }
    install_handlers_a3acc();
    install_render_table_e1570();
    status = initialize_comms_driver();
    g_comms_initialize_status = status;
    if (status != 0u && status != 0x16u) {
        g_comms_status_message = EF_U32(0x00135710u + (uint32_t)status * 4u);
        return status;
    }
    clear_session_entries();
    mode = g_network_host;
    g_dialog_active_index_count = 0u;
    if (mode != 0u) {
        format_entry_a2e90(0u);
        g_dialog_active_index_count = 1u;
    }
    if (g_comms_initialize_gate == 0u)
        g_comms_initialized = 1u;
    output = g_comms_output_buffer;
    if (output != 0u)
        EF_U8(output) = 0u;
    status = g_comms_initialize_status;
    g_comms_device_ready = 0u;
    g_local_machine_id = 0u;
    g_pending_packet_length = 0u;
    g_outgoing_packet_type = 0u;
    output &= 0xffff0000u;
    {
        uint32_t message = EF_U32(0x00135710u + (uint32_t)status * 4u);
        g_session_discovered = 0u;
        EF_U8(0x00136bc9u) = 0u;
        g_device_event_scan_enabled = 0u;
        EF_U8(0x00136bd2u) = 0u;
        g_comms_status_message = message;
    }
    EF_U8(0x00136dd0u) = 0u;
    g_serial_packet_errors = 0u;
    clock.pair = initialize_comms_clock(output);
    g_comms_initial_clock_dx = (uint16_t)clock.words[1];
    clear_tables_a38c8();
    status = g_comms_initialize_status;
    EF_U16(0x001357d8u) = (uint16_t)clock.words[0];
    g_comms_initial_clock_dl = (uint8_t)clock.words[1];
    return status;
}

/* 0xa3f74, 105 bytes. Append a packet to the outgoing buffer, flushing first when it would overflow. */
void append_packet_a3f74(ef_addr32 bytes, uint16_t size)
{
    int32_t limit = (int32_t)g_packet_size_limit - 1;
    int32_t length = size;

    if (length > limit) {
        guest_fatal_arg3(0x0018cf1cu, (uint32_t)length, (uint32_t)limit, 0);
        return;
    }
    if (length + (int32_t)g_pending_packet_length > limit)
        flush_pending_bytes_a3f30();
    guest_fn_e9a24(size, bytes, EF_U32(0x00136dccu) + g_pending_packet_length);
    g_pending_packet_length = (uint16_t)(g_pending_packet_length + size);
}

/* 0xa4138, 101 bytes. Update the frame delta (clamped to 100) and clear the frame counters. */
void update_frame_delta_a4138(void)
{
    uint16_t previous = g_comms_initial_clock_dx;
    uint16_t current;
    uint16_t delta;

    EF_U16(0x001357d8u) = previous;
    current = (uint16_t)(guest_callptr0_ret_x(g_clock_callback) - EF_U16(0x00136dd4u));
    g_comms_initial_clock_dx = current;
    delta = (uint16_t)(current - previous);
    if (delta > 0x64)
        delta = 0x64;
    g_comms_initial_clock_dl = 1;
    g_packets_sent_this_cycle = 0;
    g_cycle_send_size = 0;
    g_cycle_receive_size = 0;
    EF_U16(0x001357d8u) = delta;
}

/* 0xa41dc, 169 bytes. Start the device; returns true when it is running. */
uint8_t start_device_a41dc(void)
{
    uint8_t mode;

    if (g_comms_initialized == 0)
        ui_report_missing_record(0x0018cf60u);
    if (g_comms_device_ready != 0)
        return 1;
    if (g_comms_device_started == 0) {
        start_device_a42d0();
        EF_U32(0x00136bccu) = guest_callptr0_ret_x(g_clock_callback) + 10u;
    }
    guest_fn_a4104();
    mode = g_network_host;
    if (mode == 0) {
        ef_addr32 flag;

        if ((guest_fn_a2f70() & 0xffu) == 0)
            return 0;
        stop_device_a42f4();
        flag = g_comms_output_buffer;
        if (flag != 0)
            EF_U8(flag) = 1;
        g_comms_device_ready = 1;
        return 1;
    }
    if (mode == 1) {
        ef_addr32 flag = g_comms_output_buffer;

        EF_U8(0x00136bc9u) = 1;
        if (flag != 0)
            EF_U8(flag) = 1;
        g_comms_device_ready = 1;
        return 1;
    }
    return 0;
}

/* 0xa2948, 131 bytes. Probe the data file; returns a status code (8, 9, 0xc or 0). */
uint8_t probe_data_file_a2948(uint8_t key)
{
    uint8_t probe;

    g_network_driver_mode = 0;
    probe = (uint8_t)guest_fn_e94ec(0x0018cc18u, 0);
    if (probe == 1) {
        g_comms_initialize_status = 8;
        return 8;
    }
    if (probe == 2) {
        g_comms_initialize_status = 9;
        return 9;
    }
    if (guest_fn_e93dc_r(0x00136fb4u, key) == 0) {
        release_buffer_e9574();
        return 0xc;
    }
    release_buffer_e9574();
    g_network_player_fields_enabled = 1;
    if (g_session_entry_limit > 8)
        g_session_entry_limit = 8;
    return 0;
}

/* 0xa29cc, 41 bytes. Latch a decoded key into the state table. */
uint8_t latch_decoded_key_a29cc(uint8_t key)
{
    uint8_t decoded;

    reset_input_state_a29f8();
    decoded = probe_data_file_a2948(key);
    g_comms_initialize_status = decoded;
    g_comms_status_message = EF_U32(0x00135710u + (uint32_t)decoded * 4u);
    return decoded;
}
