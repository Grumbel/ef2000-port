/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_key_wait.h"
#include "ef_mem.h"

/* Game-state helpers, 0x1d700..0x39dc4. */

/* 0x1d700, 120 bytes. Dispatch on the kind byte +0x41 of the 171-byte record number AX. */
void update_record_1d700(int16_t index)
{
    ef_addr32 record = g_reference_records + (uint32_t)((int32_t)index * 171);
    uint8_t kind = EF_U8(record + 0x41u);
    if (kind == 0) {
        select_stage_byte_1d778(record);
    } else if (kind == 1) {
        advance_stage_1d8a8(record);
        init_autopilot_context_1d7a4(record);
        select_stage_byte_1d778(record);
    } else if (kind == 8) {
        integrate_flight_1d954(record);
    } else if (kind == 0x0c || kind == 0x10) {
        integrate_flight_1d954(record);
        if ((uint8_t)advance_stage_1d8a8(record) != 0)
            select_stage_byte_1d778(record);
    }
}

/* 0x1f878, 74 bytes. Push an entry onto the ten-entry stack at 0x19b0d0 and request an event. */
void push_event_1f878(uint32_t entry)
{
    int32_t index = (int16_t)g_scroll_text_queue_count;
    if (index >= 10)
        return;
    EF_U32(0x0019b0d0u + (uint32_t)index * 4u) = entry;
    g_scroll_text_queue_count = (uint16_t)(g_scroll_text_queue_count + 1u);
    if ((uint8_t)read_runtime_slot_flag(9, 2) == 0)
        toggle_page_button(9, 2);
}

/* 0x27858, 104 bytes. Show two panels and wait for key 0x15 or 0x31; true for 0x15. */
uint8_t confirm_dialog_27858(void)
{
    uint8_t key;

    guest_fn_dd370(0, 0x6b, 0x87, 0x001821ecu);
    guest_fn_dd370(0x9c, 0x6a, 0x86, 0x00182224u);
    toggle_page_dc250();
    g_key_scancode = 0;
    do {
        key = poll_key_scancode();
    } while (key != 0x15u && key != 0x31u);
    return key == 0x15u;
}

/* 0x28830, 90 bytes. Reset the ten 14-byte entries at 0x19b8d0 and chain them. */
void init_chain_28830(void)
{
    uint32_t previous = EF_U32(0x0019b8ccu);
    int16_t i;
    EF_U16(0x0019b8c0u) = (uint16_t)load_shape_de864(0x001823ccu);
    EF_U16(0x0019b8c2u) = (uint16_t)load_shape_de864(0x001823d8u);
    previous = 0;
    g_effect_node_list = 0;
    EF_U32(0x0019b8c8u) = 0;
    for (i = 0; i < 10; ++i) {
        uint32_t entry = (uint32_t)(int32_t)i * 14u + 0x0019b8d0u;
        EF_U32(entry + 0xau) = previous;
        previous = entry;
    }
    EF_U32(0x0019b8ccu) = previous;
}

/* 0x2a168, 92 bytes. */
void refresh_object_2a168(ef_addr32 object)
{
    uint8_t slot;

    /* The state byte from 0x2949c is the weapon slot 0x2a1fc fires (DL). */
    slot = (uint8_t)query_indexed_object_feature(EF_S32(object + 0x14u) >> 16, 0x1d);
    if (slot != 0x14)
        fire_object_slot_2a1fc((int16_t)(EF_S32(object + 0x14u) >> 16), slot, 0);
    slot = (uint8_t)query_indexed_object_feature(EF_S32(object + 0x14u) >> 16, 0x1d);
    if (slot != 0x14)
        fire_object_slot_2a1fc((int16_t)(EF_S32(object + 0x14u) >> 16), slot, 0);
    guest_fn_6b54c(object);
}

/* 0x2a720, 113 bytes. Reset counters and link the twenty 22-byte entries at 0x19b980. */
void init_entries_2a720(void)
{
    int16_t i;
    g_burst_origin_x = 0;
    g_burst_origin_y = 0;
    g_grid_node_free = 0;
    g_grid_node_head = 0;
    g_grid_node_tail = 0;
    for (i = 0; i < 0x14; ++i) {
        uint32_t entry = (uint32_t)(int32_t)i * 0x16u + 0x0019b980u;
        if (g_environment_view_flags & 1u)
            EF_U16(entry + 8u) = (uint16_t)call_9de08_9ddfc(0x001824d4u);
        EF_U32(entry + 0x12u) = g_grid_node_free;
        g_grid_node_free = entry;
    }
}

/* 0x2a7ac, 74 bytes. As 0x2a720 but for string EAX into the word at +8+2*EDX. */
void init_entries_2a7ac(ef_addr32 text, uint32_t slot)
{
    int16_t i;
    for (i = 0; i < 0x14; ++i) {
        uint32_t entry = (uint32_t)(int32_t)i * 0x16u + 0x0019b980u;
        EF_U16(entry + slot * 2u + 8u) = (uint16_t)call_9de08_9ddfc(text);
        EF_U32(entry + 0x12u) = g_grid_node_free;
        g_grid_node_free = entry;
    }
}

/* 0x316b8, 84 bytes. Run 0x32414 and add the three deltas at 0x19e560 to the position at 0x19e5c1. */
void advance_position_316b8(void)
{
    rotate_vector_by_angles_32414(0x0019e56cu, 0x0019e57eu, 0x0019e5c1u);
    g_camera_view_target[0] = (uint32_t)g_camera_view_target[0] + (uint32_t)g_key_view_focus[0];
    g_camera_view_target[1] = (uint32_t)g_camera_view_target[1] + (uint32_t)g_key_view_focus[1];
    g_camera_view_target[2] = (uint32_t)g_camera_view_target[2] + (uint32_t)g_key_view_focus[2];
}

/* 0x31aec, 84 bytes. Identical to 0x316b8. */
void advance_position_31aec(void)
{
    rotate_vector_by_angles_32414(0x0019e56cu, 0x0019e57eu, 0x0019e5c1u);
    g_camera_view_target[0] = (uint32_t)g_camera_view_target[0] + (uint32_t)g_key_view_focus[0];
    g_camera_view_target[1] = (uint32_t)g_camera_view_target[1] + (uint32_t)g_key_view_focus[1];
    g_camera_view_target[2] = (uint32_t)g_camera_view_target[2] + (uint32_t)g_key_view_focus[2];
}

/* 0x31d10, 108 bytes. Update the angle words from mode byte 0x19e55f. */
void update_angles_31d10(void)
{
    uint8_t mode = g_camera_view_mode;
    if (mode == 5) {
        g_camera_view_angles.target_yaw = (uint16_t)g_key_view_focus_angles[2];
        g_camera_view_angles.yaw = (uint16_t)g_key_view_focus_angles[2];
    }
    if (g_camera_view_mode == 4)
        g_camera_view_angles.target_yaw = (uint16_t)g_key_view_focus_angles[2];
    if (g_camera_view_mode == 3)
        g_camera_view_angles.target_yaw = 0;
    if (g_camera_view_mode == 0 && g_key_view_orbit_mode == 0)
        g_camera_view_angles.yaw = g_camera_view_angles.target_yaw;
}

/* 0x32260, 75 bytes. Save the current position and angles. */
void save_position_32260(void)
{
    g_key_view_eye[0] = (uint32_t)g_camera_view_target[0];
    g_key_view_eye[1] = (uint32_t)g_camera_view_target[1];
    g_key_view_eye[2] = (uint32_t)g_camera_view_target[2];
    g_camera_view_angles.pitch = g_camera_view_angles.target_pitch;
    g_camera_view_angles.roll = g_camera_view_angles.target_roll;
    g_camera_view_angles.yaw = g_camera_view_angles.target_yaw;
    g_key_view_save_requested = 0;
}

/* 0x34390, 76 bytes. */
void show_notice_34390(void)
{
    ef_addr32 dialog;
    if (g_session_activity_flag != 0 || g_network_service_clear_gate != 0)
        return;
    guest_fn_e1730();
    if ((uint32_t)g_network_service_count != 0) {
        guest_fn_a4d90(0x00182db8u);
        return;
    }
    dialog = find_named_or_abort_a46cc(0x00182df0u);
    activate_widget_a4cb4(EF_U8(dialog + 0x10u));
    guest_fn_ac9a0(dialog);
}

/* 0x343dc, 109 bytes. Check both data files; show an error dialog and return 0 on failure. */
uint8_t check_files_343dc(void)
{
    ef_addr32 dialog;
    if ((uint32_t)guest_strcmp(0x00182b34u, 0x00125937u) == 0) {
        dialog = find_named_or_abort_a46cc(0x00182dd0u);
        activate_widget_a4cb4(EF_U8(dialog + 0x10u));
        guest_fn_ac9a0(dialog);
        return 0;
    }
    if ((uint32_t)guest_strcmp(0x00182b34u, 0x0019f566u) == 0) {
        dialog = find_named_or_abort_a46cc(0x00182e00u);
        activate_widget_a4cb4(EF_U8(dialog + 0x10u));
        guest_fn_ac9a0(dialog);
        return 0;
    }
    return 1;
}

/* 0x3458c, 71 bytes. Compact the four-entry dword table at 0x13577c: an empty entry shifts the later ones down. */
void compact_table_3458c(void)
{
    int32_t i;
    for (i = 0; i < 4; ++i) {
        if (EF_U32(0x0013577cu + (uint32_t)i * 4u) == 0) {
            if (i < 3) {
                uint32_t offset = (uint32_t)i * 4u + 4u;
                do {
                    EF_U32(0x00135778u + offset) = EF_U32(0x0013577cu + offset);
                    offset += 4u;
                } while ((int32_t)offset < 0xc);
            }
            g_menu_name_values[3] = 0;
        }
    }
}

/* 0x34f30, 97 bytes. */
void scan_entries_34f30(void)
{
    uint32_t i;
    for (i = 0; i < EF_U8(g_session_id_count_ptr); ++i) {
        uint32_t type = EF_U8(g_session_id_list + i);
        uint16_t state = EF_U16(EF_U32(0x00135878u + (type << 5)) + 7u);
        if (state == 5) {
            guest_fn_ac7a8(0x00182f2cu);
            EF_U8(0x0019f5a4u) = 1;
            guest_fn_35218();
        } else if (state == 7) {
            guest_fn_34d94(0);
        }
    }
}

/* 0x35144, 85 bytes. */
void reset_flags_35144(void)
{
    g_incoming_transfer_state = 0;
    g_outgoing_packet_key = 0x43;
    g_menu_screen_state = 0;
    EF_U8(0x0019f5abu) = 0;
    g_session_first_handle_owned = 0;
    g_session_second_handle_owned = 0;
    g_incoming_transfer_kind = 0;
    g_plane_window_redrawn = 0;
    EF_U8(0x0019f5a4u) = 1;
    g_custom_player_mode = 1;
    g_world_grid_mode = 1;
    guest_fn_a4d90(0x00182f4cu);
}

/* 0x35ab8, 113 bytes. Show the text for the session kind in the widget. */
void select_screen_35ab8(ef_addr32 widget)
{
    uint8_t mode = g_frontend_connection_mode;
    uint32_t text;
    if (mode == 2) {
        wrap_text_lines_e1e6c(widget, 0x00130fc8u, 0);
    } else if (mode == 1) {
        uint8_t variant = g_kots_lock;
        if (variant == 1)
            text = 0x00132137u;
        else if (variant == 2)
            text = 0x00132155u;
        else
            text = 0x00132171u;
        wrap_text_lines_e1e6c(widget, text, 0);
        EF_U16(0x00125835u) = g_world_grid_marker;
        g_reference_mirror[2] = 0;
        g_reference_mirror[3] = 0;
    }
}

/* 0x35bb8, 78 bytes. */
void copy_counts_35bb8(void)
{
    g_external_grid_count = EF_U8(0x001357b0u);
    g_custom_player_mode = 1;
    if (g_frontend_connection_mode != 1)
        g_reference_mirror[3] = EF_U8(0x001357aeu);
    g_world_grid_marker = EF_U8(0x001357aeu);
    g_world_grid_mode = 1;
    if (g_frontend_connection_mode == 1)
        g_linked_session = 1;
}

/* 0x363c4, 80 bytes. Walk the list from dword 0x19f320 (next at +0x21), toggling each node by the flag bytes at 0x19f318. */
void sync_list_363c4(void)
{
    ef_addr32 node = g_network_loop_widget;
    int32_t i;
    for (i = 0; i < g_dialog_active_index_count; ++i) {
        if (EF_U8(0x0019f318u + (uint32_t)i) == 0) {
            if (!(EF_U8(node + 0x1du) & 1u))
                enable_widget_a72d8(node);
        } else if (EF_U8(node + 0x1du) & 1u) {
            clear_widget_dirty(node);
        }
        node = EF_U32(node + 0x21u);
    }
}

/* 0x37d3c, 76 bytes. True when 0x37cdc, or 0x37c64 for any subitem, accepts the index. */
uint8_t any_accepts_37d3c(int16_t index)
{
    uint8_t result = (uint8_t)((uint8_t)point_near_player_37cdc((int32_t)index) != 0);
    if (g_world_grid_mode != 0) {
        uint8_t i;
        for (i = 0; i < g_external_grid_count; ++i) {
            if ((uint8_t)point_near_unit_37c64((int32_t)index, i) != 0)
                result = 1;
        }
    }
    return result;
}

/* 0x37e60, 76 bytes. True when 0x37e00 and 0x37d88 for every subitem accept the index. */
uint8_t all_accept_37e60(int16_t index)
{
    uint8_t result = 1;
    if ((uint8_t)point_not_far_from_player_37e00((int32_t)index) == 0)
        result = 0;
    if (g_world_grid_mode != 0) {
        uint8_t i;
        for (i = 0; i < g_external_grid_count; ++i) {
            if ((uint8_t)point_not_far_from_unit_37d88((int32_t)index, i) == 0)
                result = 0;
        }
    }
    return result;
}

/* 0x39204, 78 bytes. */
void redraw_screen_39204(void)
{
    switch_display_mode_d1e50(2);
    set_black_palette_d65e8();
    select_buffer_15b758();
    if (EF_U8(0x0012ddb4u) <= 2)
        guest_fn_c34cc(0x00183504u);
    toggle_page_dc250();
    fade_palette_in_de580(0x00425c8cu);
    init_list_391d0();
}

/* 0x394e0, 104 bytes. Consume the pending request at 0x1a3608 and apply it through 0x1d5cc. */
void apply_pending_394e0(void)
{
    int32_t x, y;
    uint32_t type, size;
    int16_t value;
    uint32_t extra;
    if (EF_U8(0x001a3608u) == 0)
        return;
    x = EF_S16(0x001a360du);
    y = EF_S16(0x001a3615u);
    size = EF_U16(0x001a3611u);
    EF_U8(0x001a3608u) = 0;
    type = EF_U16(0x001a3609u);
    value = (int16_t)centre_view_sample_39744(y, type, x, size);
    if (value >= 0x70 && value <= 0x8f)
        extra = EF_U32(0x00425bd8u);
    else
        extra = EF_U32(0x00425bdau);
    dispatch_two_object_events(0x001a3609u, (int32_t)extra >> 16);
}

/* 0x39dc4, 72 bytes. Reset the ten-entry table at dword 0x1a1860. */
void reset_table_39dc4(void)
{
    uint8_t count;
    uint8_t i;
    EF_U8(0x001a1864u) = 10;
    alloc_slot_table_39db0(10);
    count = EF_U8(0x001a1864u);
    for (i = 0; i < count; ++i) {
        ef_addr32 table = g_slot_pointer_table;
        EF_U16(table + (uint32_t)i * 4u + 2u) = 0xffu;
        EF_U16(table + (uint32_t)i * 4u) = 0;
    }
    EF_U8(0x001a1864u) = count;
}
