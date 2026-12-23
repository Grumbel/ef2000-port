/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#ifdef EF_DECOMP_NATIVE
#include "ef_native_menu.h"
#endif

/* State resets. */

/* 0xa29f8, 126 bytes. Reset the input/menu state: default words and the 7-byte block at 0x13579b, clear the table, then set the control flags. */
void reset_input_state_a29f8(void)
{
    uint32_t i;
    g_network_host = 0u;
    g_network_driver_mode = 0u;
    g_session_entry_limit = 8u;
    g_network_socket_number = 0xffffu;
    for (i = 0; i < 7u; i++)
        EF_U8(0x0013579bu + i) = EF_U8(0x0018cc24u + i);
    g_network_channel_number = 1u;
    reset_table_ece90();
    EF_U8(0x0015f07cu) = 0u;
    g_serial_parity_index = 0u;
    EF_U8(0x0015f07eu) = 0u;
    g_serial_port_index = 1u;
    g_serial_fifo_mode = 1u;
    g_serial_fifo_toggle_guard = 0u;
    g_modem_initialization_choice = 0u;
    g_serial_fifo_length_index = 3u;
}

/* 0x2ce18, 127 bytes. Reset a 0xca-byte page record: clear the object limit of each of its six slots (unless 0xff), recompute its grid limit, and copy the two saved dwords at +0x99/+0x9d over +0x91/+0x95. */
void reset_page_record_2ce18(uint32_t page)
{
    int16_t p = (int16_t)page;
    ef_flight_group *rec;
    int16_t i;
    if ((int32_t)p == 0xff)
        return;
    for (i = 0; i < 6; i++) {
        if ((uint16_t)EF_FLIGHT_GROUP(p)->units[i] != 0xffu)
            reset_object_limit(EF_FLIGHT_GROUP(p)->units[i]);
    }
    recompute_grid_limit(p);
    rec = EF_FLIGHT_GROUP(p);
    rec->last_fuel = rec->fuel;
}

/* 0x103d80, 138 bytes. One-time setup of the runtime's locked ranges: register the code range 0x103d80..0x1046c4 and the six data ranges below, then mark it done at 0x17d2d4. */
void init_locked_ranges_103d80(void)
{
    if (EF_U32(0x0017d2d4u) != 0u)
        return;
    guest_fn_104840(0x00103d80u, 0x001046c4u);
    stack_range_104908(0x004dd670u, 0x40u);
    stack_range_104908(0x004dd7ccu, 0x4cu);
    stack_range_104908(0x004dd6b0u, 0x100u);
    stack_range_104908(0x004dd7b0u, 0x18u);
    stack_range_104908(0x0017d2d0u, 0x4u);
    stack_range_104908(0x004dd7c8u, 0x4u);
    EF_U32(0x0017d2d4u) = 1u;
}

/* 0x78ac0, 139 bytes. While the pending-message count at 0x1f8d56 is positive and 0x127da8 is clear, shrink it to the limit at 0x127d92 and redraw the uppercased message at row 0xc; otherwise clear the count. */
void redraw_pending_message_78ac0(void)
{
    int32_t limit, count, width;
    if (g_linked_session != 0u)
        return;
    if ((int16_t)g_navigation_record.marker <= 0) {
        g_navigation_record.marker = 0u;
        return;
    }
    limit = (int32_t)g_simulation_tick_step;
    count = (int16_t)g_navigation_record.marker;
    if (limit >= count)
        limit = count;
    g_navigation_record.marker = (uint16_t)(count - limit);
    uppercase_string(0x001f8d00u);
    g_tactical_text_shadow = 1u;
    width = (int32_t)(int16_t)guest_fn_48d5c_x(0x001f8d00u);
    guest_fn_48c90(0xcu, (uint32_t)(int32_t)(int16_t)(0x136 - width), 0x1eu, 0x001f8d00u);
}

/* 0x35b2c, 139 bytes. Commit the chosen game mode: copy the selection (0x1357ae) to the mode/slot bytes, format its name for mode 3, store the 0x12583b flag into the named setting and set the update flags. */
void commit_mode_selection_35b2c(void)
{
    uint32_t value;
    ef_addr32 setting;
    if (g_frontend_connection_mode != 1u)
        g_player_mission_target = EF_U8(0x001357aeu);
    if (g_frontend_connection_mode == 3u)
        guest_sprintf_a4342(0x00125828u, 0x00183080u, (uint32_t)g_local_machine_id);
    g_local_player = EF_U8(0x001357aeu);
    g_network_game = 1u;
    value = g_marker_selection_value;
    setting = lookup_key_a7ec4(0x0018308cu);
    EF_U32(setting) = value;
    if (g_frontend_connection_mode == 1u)
        g_linked_session = 1u;
    g_flight_world_active = 1u;
    g_combat_skill_level = g_campaign_difficulty;
}

/* 0xd1e50, 187 bytes. Switch the display mode (1..5; 3 and 4 count as 2 for the "already current" test against 0x15b7d0), tearing down and rebuilding the video state for the new mode. */
void switch_display_mode_d1e50(uint32_t mode)
{
    uint32_t target = (mode >= 3u && mode <= 4u) ? 2u : mode;
    uint32_t cur = EF_U8(0x0015b7d0u);
    if (cur == target)
        return;
    if (cur == 0u && target != 1u)
        guest_fn_cdb20_x();
    switch (mode - 1u) {
    case 0:
        g_video_callback = 0x000fee30u;
        release_buffer_cdc38();
        guest_fn_cdb20_x();
        fill_table_fef26();
        apply_palette_d663c(0x00420a90u);
        break;
    case 1:
    case 2:
        set_mode_640x400_d1da8(0x100u, 0x101u);
        break;
    case 3:
        set_mode_640x400_d1da8(0x101u, 0x100u);
        break;
    case 4:
        set_video_mode_d1de8(mode, mode, 0u, 0u);
        break;
    default:
        guest_callptr1_x(g_gui_error_hook, 0x0018f79cu);
        break;
    }
    EF_U8(0x0015b7d0u) = (uint8_t)target;
}

/* 0x8b2d8, 78 bytes. Reload the game data: tear down the video state, build the data file path, load it to 0x425190 through the handler at 0x132ab8, then rebuild the engine, page and video mode. */
void reload_game_data_8b2d8(void)
{
    uint8_t path[0x50];
    ef_addr32 buf = (uint32_t)(uintptr_t)path;
    guest_fn_cdb20_x();
    guest_fn_e4188();
    build_path_with_name_e7cec(0x0018a804u, 0x0018a7f8u, 0x0018a7f4u, buf);
    guest_callptr_eaxedx_x(g_resource_load_hook, buf, 0x00425190u);
    guest_fn_97dcc_x();
    reset_engine_e4264();
    restore_page_cd554();
    restore_video_mode_cdc64();
}

/* 0xd1f10, 73 bytes. Install the four handler pairs. */
void install_handlers_d1f10(void)
{
    EF_U32(0x0015b88cu) = 0x000d3c50u;
    EF_U32(0x0015b87cu) = 0x000d3c50u;
    EF_U32(0x0015b890u) = 0x000ff498u;
    EF_U32(0x0015b880u) = 0x000ff498u;
    EF_U32(0x0015b894u) = 0x000d4250u;
    EF_U32(0x0015b884u) = 0x000d4250u;
    EF_U32(0x0015b898u) = 0x000ff81cu;
    EF_U32(0x0015b888u) = 0x000ff81cu;
}

/* 0xd1f5c, 41 bytes. Copy dwords 0x15b88c..98 to 0x15b87c..88. */
void copy_four_dwords_15b87c(void)
{
    EF_U32(0x0015b87cu) = EF_U32(0x0015b88cu);
    EF_U32(0x0015b880u) = EF_U32(0x0015b890u);
    EF_U32(0x0015b884u) = EF_U32(0x0015b894u);
    EF_U32(0x0015b888u) = EF_U32(0x0015b898u);
}
