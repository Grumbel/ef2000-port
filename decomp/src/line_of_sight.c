/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Scaling, selection and line-of-sight request helpers, 0x1c60c..0x66d80. */

/* 0x1c60c, 210 bytes. Scale six signed words by the percentage in dword 0x122dc4. */
void scale_words_1c60c(void)
{
    static const uint32_t words[6] = {0x00420d9cu, 0x00420d9au, 0x00420d9eu, 0x00420d96u, 0x00198446u, 0x0019844cu};
    int32_t percent;
    uint32_t i;
    if ((uint16_t)guest_fn_d6694() == 0)
        return;
    if (g_mode_input_enabled_a == 0 && g_ui_status_flag_c == 0)
        return;
    percent = EF_S32(0x00122dc4u);
    for (i = 0; i < 6; ++i)
        EF_U16(words[i]) = (uint16_t)(((int32_t)EF_S16(words[i]) * percent) / 100);
}

/* 0x238c0, 161 bytes. Can unit AX attack the target of its own target? */
uint8_t can_support_238c0(int32_t unit)
{
    ef_addr32 first = lookup_filtered_indexed_object((int32_t)(int16_t)unit);
    ef_addr32 second;
    ef_addr32 base;
    uint8_t flags;
    if (first == 0)
        return 0;
    second = lookup_filtered_indexed_object(EF_S32(first + 0x156u) >> 16);
    if (second == 0)
        return 0;
    if ((uint32_t)EF_U16(second + 0x146u) != (uint32_t)unit)
        return 0;
    base = g_world_grid_base;
    if (EF_U16(base + (uint32_t)(EF_S32(second + 0x26u) >> 16) * 0xcau + 0x15u) ==
        EF_U16(base + (uint32_t)(EF_S32(first + 0x26u) >> 16) * 0xcau + 0x15u))
        return 0;
    flags = EF_U8(second + 0x24u);
    if ((flags & 4u) || (flags & 8u))
        return 0;
    if (flags & 2u)
        return (uint8_t)((uint32_t)object_uses_secondary_grid(EF_S32(second + 0x14u) >> 16) != 0);
    return 1;
}

/* 0x327e0, 156 bytes. Latch the position and target vectors. */
void latch_vectors_327e0(void)
{
    ef_addr32 position = g_camera_view_subject;
    ef_addr32 target;
    if (position == 0) {
        EF_U8(0x0019e555u) = 0;
        return;
    }
    if (g_key_view_track_selected[0] == 1) {
        g_key_view_focus[0] = EF_U32(position);
        g_key_view_focus[1] = EF_U32(position + 4u);
        g_key_view_focus[2] = EF_U32(position + 8u);
        g_key_view_focus_angles[0] = EF_U16(position + 0xcu);
        g_key_view_focus_angles[1] = EF_U16(position + 0xeu);
        g_key_view_focus_angles[2] = EF_U16(position + 0x10u);
    }
    target = g_aid_camera_object;
    if (target != 0 && g_key_view_track_selected[1] == 1) {
        EF_U32(0x0019e572u) = EF_U32(target);
        EF_U32(0x0019e576u) = EF_U32(target + 4u);
        EF_U32(0x0019e57au) = EF_U32(target + 8u);
        return;
    }
    EF_U8(0x0019e556u) = 0;
}

/* 0x41028, 167 bytes. */
void setup_dialog_41028(void)
{
    g_reference_copy_mode = 0;
    if (g_socket_pending_ready != 0) {
        ef_addr32 dialog;
        g_custom_player_mode = 1;
        dialog = find_named_or_abort_a46cc(0x001843b8u);
        if (dialog != 0) {
            guest_fn_a73cc(dialog, 0x001843c0u, 1);
            guest_fn_a73cc(dialog, 0x001843ccu, 0);
        }
    } else {
        g_custom_player_mode = 0;
    }
    copy_last_token_abe44(0x001843d8u);
    g_ui_reset_flag = 0;
    g_credits_text_buffer = 0;
    if (g_custom_player_mode == 1 && (g_network_driver_mode == 1 || g_network_driver_mode == 2))
        guest_fn_a4db0(0x001843e4u);
    else
        guest_fn_a4d90(0x001843e4u);
}

/* 0x5a8d0, 197 bytes. */
void submit_view_5a8d0(void)
{
    if (lookup_filtered_indexed_object((int32_t)g_grid_secondary_selector >> 16) == 0)
        return;
    draw_outline_5af50(EF_U8(0x001a6d1cu));
    draw_tactical_status_5aa64(EF_U8(0x001a6d1cu));
    if (EF_U8(0x001a6d20u) == 0)
        return;
    g_tactical_pending_line.color = g_tactical_marker_code;
    g_tactical_pending_line.x0 = (uint16_t)g_tactical_min_x;
    g_tactical_pending_line.y0 = (uint16_t)g_tactical_min_y;
    g_tactical_pending_line.x1 = (uint16_t)g_tactical_max_x;
    g_tactical_pending_line.y1 = (uint16_t)g_tactical_max_y;
    forward_record_cf78c();
    g_tactical_pending_line.color = g_tactical_marker_code;
    g_tactical_pending_line.x0 = (uint16_t)g_tactical_min_x;
    g_tactical_pending_line.y0 = (uint16_t)g_tactical_max_y;
    g_tactical_pending_line.x1 = (uint16_t)g_tactical_max_x;
    g_tactical_pending_line.y1 = (uint16_t)g_tactical_min_y;
    forward_record_cf78c();
}

/* 0x66bf4, 224 bytes. Line-of-sight request from the viewpoint at 0x1a5bec to the object. */
uint8_t request_los_66bf4(ef_addr32 object)
{
    int32_t above;
    uint8_t result;
    if (object == 0)
        return 0;
    EF_U32(0x001a81fcu) = (uint32_t)g_player_x;
    EF_U32(0x001a8200u) = (uint32_t)g_player_height;
    EF_U32(0x001a8204u) = (uint32_t)g_player_y;
    EF_S32(0x001a81f0u) = EF_S32(object) >> 8;
    EF_S32(0x001a81f8u) = EF_S32(object + 8u) >> 8;
    above = EF_S32(object + 4u) >> 8;
    g_projectile_new_x = (uint32_t)g_player_x;
    g_projectile_new_y = (uint32_t)g_player_height;
    g_projectile_new_z = (uint32_t)g_player_y;
    EF_S32(0x001a81f4u) = above;
    g_projectile_old_x = EF_U32(0x001a81f0u);
    g_projectile_old_y = above - 10;
    g_projectile_old_z = EF_U32(0x001a81f8u);
    g_projectile_segment[0] = EF_U16(0x001a5becu);
    g_projectile_segment[1] = EF_U16(0x001a5bf0u);
    g_projectile_segment[2] = EF_U16(0x001a5be8u);
    g_projectile_segment[3] = EF_U16(0x00420914u);
    g_projectile_segment[4] = EF_U16(0x00420908u);
    g_projectile_segment[5] = EF_U16(0x0042091cu);
    result = (uint8_t)draw_marker_line_7b7d8();
    EF_U8(0x001a8244u) = result;
    return result;
}

/* 0x66cd4, 169 bytes. Line-of-sight request from `object` to unit AX. */
uint8_t request_los_66cd4(int16_t unit, ef_addr32 object)
{
    ef_addr32 target = lookup_scene_node((int32_t)unit);
    int32_t y;
    if (target == 0 || object == 0)
        return 1;
    g_projectile_new_x = EF_S32(object) >> 8;
    y = (EF_S32(object + 4u) >> 8) + 0x19;
    g_projectile_new_z = EF_S32(object + 8u) >> 8;
    g_projectile_old_x = EF_S32(target) >> 8;
    g_projectile_new_y = y;
    g_projectile_segment[1] = (uint16_t)y;
    g_projectile_old_z = EF_S32(target + 8u) >> 8;
    g_projectile_segment[0] = EF_U16(0x00420910u);
    g_projectile_segment[2] = EF_U16(0x00420918u);
    g_projectile_old_y = (EF_S32(target + 4u) >> 8) - 2;
    g_projectile_segment[3] = EF_U16(0x00420914u);
    g_projectile_segment[4] = EF_U16(0x00420908u);
    g_projectile_segment[5] = EF_U16(0x0042091cu);
    return (uint8_t)draw_marker_line_7b7d8();
}

/* 0x66d80, 165 bytes. As 0x66bf4 from the point at 0x21444c. */
uint8_t request_los_66d80(ef_addr32 object)
{
    int32_t above;
    uint8_t result;
    if (object == 0)
        return 0;
    g_projectile_new_x = g_scene_query_pair[0];
    g_projectile_new_y = (uint32_t)g_scene_gate_limit;
    g_projectile_new_z = g_scene_query_pair[1];
    g_projectile_old_x = EF_S32(object) >> 8;
    g_projectile_old_z = EF_S32(object + 8u) >> 8;
    g_projectile_segment[0] = EF_U16(0x0021444cu);
    g_projectile_segment[1] = EF_U16(0x00214448u);
    above = (EF_S32(object + 4u) >> 8) - 2;
    g_projectile_segment[2] = EF_U16(0x00214450u);
    g_projectile_old_y = above;
    g_projectile_segment[3] = EF_U16(0x00420914u);
    g_projectile_segment[4] = (uint16_t)above;
    g_projectile_segment[5] = EF_U16(0x0042091cu);
    result = (uint8_t)draw_marker_line_7b7d8();
    EF_U8(0x001a8244u) = result;
    return result;
}
