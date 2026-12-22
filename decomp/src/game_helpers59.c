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
    if ((uint16_t)g_render_feature_enabled != 0) {
        if (g_external_grid_marked_count == g_external_grid_count || g_world_grid_marker == 0)
            take_control_8f644(EF_S32(0x00198440u) >> 16);
    }
    if (g_world_grid_mode != 0) {
        uint8_t i = g_world_grid_marker;
        uint32_t base = (uint32_t)i * 27u + 0x001a5c33u;
        uint32_t k;

        for (k = 0; k < 6; k++)
            EF_U32(base + k * 4u) = EF_U32(0x001a3020u + k * 4u);
        if (i == 0 && g_external_grid_marked_count < g_external_grid_count)
            guest_fn_7eccc_w();
        if (g_message_filter != 0 && g_world_grid_marker == 0) {
            guest_fn_7e8c0_w(0x7080u);
            g_message_filter = 0;
        }
        if (EF_U8(0x0019bc02u) != 0) {
            guest_fn_7e7e0_w(0, 0);
            g_message_filter = 0;
        }
    }
    if (g_world_grid_mode == 0 && g_message_filter != 0) {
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
    idx = EF_S32(0x0019bb5cu) >> 16;
    if (idx == 0xff)
        return;
    rec = g_world_grid_base + (uint32_t)idx * 0xcau;
    if (EF_U8(0x0012dc34u) >= EF_U8(rec + 0x4fu))
        guest_fn_92ffc_w();
    rec = g_world_grid_base + (uint32_t)(EF_S32(0x0019bb5cu) >> 16) * 0xcau;
    obj = lookup_filtered_indexed_object(EF_S32(rec + (uint32_t)EF_U8(0x0012dc34u) * 2u + 0x4eu) >> 16);
    if (obj == 0) {
        g_scene_change_pending = 1;
        g_scene_control_code = EF_U8(0x00214486u);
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

    g_scene_update_latch = 7;
    p = EF_U32(0x0020f15cu);
    if (p == 0) {
        g_scene_update_latch = 0x14;
        initialize_scene_angle_record(0x0012dbecu);
        g_scene_change_pending = 1;
        g_scene_control_code = 0x3d;
        return;
    }
    g_scene_follow_angles[0] = 0x2000;
    g_scene_follow_angles[1] = 0;
    g_scene_follow_object = EF_U32(p + 0x30u);
    EF_U16(0x00214468u) = 0;
    g_scene_start_position[0] = EF_U32(p);
    g_scene_intro_timer = 0xc8;
    g_scene_start_position[2] = EF_U32(p + 8u);
    g_scene_start_position[1] = EF_U32(p + 4u);
    EF_U32(0x0021433cu) = 0xa00u;
    g_scene_event_armed = 1;
    initialize_scene_angle_record(0x00214378u);
    update_scene_angle_first(0x00214378u, EF_U16(EF_U32(0x0020f15cu) + 0xeu));
    update_scene_angle_second(0x00214378u, EF_U16(EF_U32(0x0020f15cu) + 0xcu));
    update_scene_angle_third(0x00214378u, EF_U16(EF_U32(0x0020f15cu) + 0x10u));
    guest_fn_957c8_w(0x0018abdcu);
    request_scene_refresh();
}
