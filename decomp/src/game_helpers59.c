/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Scene setup and table copy helpers (270..380 bytes). */

/* 0x57480, 380 bytes. Copy a decoded descriptor into its 0x30-byte table entry. */
void store_descriptor_entry_57480(ef_addr32 src)
{
    ef_addr32 e = 0x00211af0u + (uint32_t)(EF_S32(src + 0x13u) >> 16) * 0x30u;

    EF_U32(e) = EF_U32(src + 1u);
    EF_U32(e + 4u) = EF_U32(src + 5u);
    EF_U32(e + 8u) = EF_U32(src + 9u);
    EF_U16(e + 0xcu) = EF_U16(src + 0xdu);
    EF_U16(e + 0xeu) = EF_U16(src + 0xfu);
    EF_U16(e + 0x10u) = EF_U16(src + 0x11u);
    EF_U8(e + 0x24u) = (uint8_t)(EF_U8(e + 0x24u) & 0xfeu);
    EF_U16(e + 0x24u) = (uint16_t)(EF_U16(e + 0x24u) | (EF_U8(src + 0x13u) & 1u));
    EF_U8(e + 0x24u) = (uint8_t)(EF_U8(e + 0x24u) & 0xfdu);
    EF_U16(e + 0x24u) = (uint16_t)(EF_U16(e + 0x24u) | ((EF_U8(src + 0x14u) & 1u) * 2u));
    EF_U16(e + 0x2eu) = EF_U16(src + 0x17u);
    EF_U16(e + 0x18u) = EF_U16(src + 0x19u);
    if (EF_U8(src + 0x1bu) != 0) {
        open_entry_cd150(EF_S32(e + 0x1eu) >> 16);
        guest_fn_cd20c_w(0);
    }
}

/* 0x8bb50, 288 bytes. Per-frame selection refresh; mirrors the saved camera into the unit table. */
void refresh_selection_frame_8bb50(void)
{
    copy_selected_object();
    run_grid_unit_passes_8dd48();
    guest_fn_90828_w();
    if ((uint16_t)g_takeover_pending != 0) {
        if (g_network_players_ready == g_network_player_count || g_local_player == 0)
            take_control_8f644(g_takeover_object);
    }
    if (g_network_game != 0) {
        uint8_t i = g_local_player;
        uint32_t base = (uint32_t)i * 27u + 0x001a5c33u;
        double *position = ef_guest_memory_ptr(base);

        position[0] = g_player_position[0];
        position[1] = g_player_position[1];
        position[2] = g_player_position[2];
        if (i == 0 && g_network_players_ready < g_network_player_count)
            guest_fn_7eccc_w();
        if (g_message_filter != 0 && g_local_player == 0) {
            guest_fn_7e8c0_w(0x7080u);
            g_message_filter = 0;
        }
        if (g_round_finish_pending != 0) {
            guest_fn_7e7e0_w(0, 0);
            g_message_filter = 0;
        }
    }
    if (g_network_game == 0 && g_message_filter != 0) {
        guest_fn_7e8c0_w(0x7080u);
        g_message_filter = 0;
    }
}

/* 0x93060, 269 bytes. Point the scene camera at the current weapon station's object. */
void aim_scene_at_station_93060(void)
{
    int32_t idx;
    ef_addr32 rec;
    ef_addr32 obj;

    initialize_scene_angle_record(0x00214404u);
    idx = g_active_group;
    if (idx == 0xff)
        return;
    rec = g_group_table + (uint32_t)idx * 0xcau;
    if (g_view_member_index >= EF_U8(rec + 0x4fu))
        guest_fn_92ffc_w();
    rec = g_group_table + (uint32_t)g_active_group * 0xcau;
    obj = lookup_filtered_indexed_object(EF_S32(rec + (uint32_t)g_view_member_index * 2u + 0x4eu) >> 16);
    if (obj == 0) {
        g_scene_change_pending = 1;
        g_view_mode = g_previous_view_mode;
        return;
    }
    g_scene_camera_position[0] = EF_U32(obj);
    g_scene_camera_position[1] = EF_U32(obj + 4u);
    g_scene_camera_position[2] = EF_U32(obj + 8u);
    initialize_scene_angle_record(0x00214378u);
    update_scene_angle_first(0x00214378u, EF_U16(obj + 0xeu));
    if (EF_U8(0x0021454bu) != 0) {
        update_scene_angle_second(0x00214378u, EF_U16(obj + 0xcu));
        update_scene_angle_third(0x00214378u, EF_U16(obj + 0x10u));
    }
    if (scene_lookup_named_word(EF_S32(obj + 0x1eu) >> 16) != 0)
        g_view_data_word = (uint16_t)scene_lookup_named_word(EF_S32(obj + 0x1eu) >> 16);
    update_chase_camera_9357c();
}

/* 0x95ae0, 276 bytes. Set up the scene camera from the pending target record, or a default view. */
void setup_scene_camera_95ae0(void)
{
    ef_addr32 p;

    g_view_distance = 7;
    p = g_follow_target;
    if (p == 0) {
        g_view_distance = 0x14;
        initialize_scene_angle_record(0x0012dbecu);
        g_scene_change_pending = 1;
        g_view_mode = 0x3d;
        return;
    }
    g_scene_follow_angles[0] = 0x2000;
    g_scene_follow_angles[1] = 0;
    g_scene_follow_object = EF_U32(p + 0x30u);
    g_follow_camera_roll = 0;
    g_scene_start_position[0] = EF_U32(p);
    g_scene_intro_timer = 0xc8;
    g_scene_start_position[2] = EF_U32(p + 8u);
    g_scene_start_position[1] = EF_U32(p + 4u);
    g_follow_camera_distance = 0xa00u;
    g_view_snap_frames = 1;
    initialize_scene_angle_record(0x00214378u);
    update_scene_angle_first(0x00214378u, EF_U16(g_follow_target + 0xeu));
    update_scene_angle_second(0x00214378u, EF_U16(g_follow_target + 0xcu));
    update_scene_angle_third(0x00214378u, EF_U16(g_follow_target + 0x10u));
    guest_fn_957c8_w(0x0018abdcu);
    request_scene_refresh();
}
