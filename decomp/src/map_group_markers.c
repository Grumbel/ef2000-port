/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Group markers of the campaign map. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Original 0x43b14 (365 bytes). As 0x43f48 for type-0x16 nodes (group flag
 * read from the node's +0xb byte): pick the marker framebuffer position by
 * the group's positive / negative / zero flag and draw the marker for the
 * node's second-level record. */
void draw_group_markers4_43b14(ef_addr32 head, ef_addr32 list)
{
    ef_addr32 node, ptr = 0;
    uint8_t found;

    node = EF_U32(list);
    while (node != 0u) {
        if (EF_MISSION(node)->type == EF_MISSION_CARRIER) {
            int32_t row, col;

            found = 0;
            if ((uint16_t)group_flag_positive_cc22c(0u, EF_MISSION(node)->side, head) != 0u &&
                (uint16_t)g_map_show_nato != 0u) {
                row = EF_S16(0x00134327u);
                col = (int32_t)EF_U32(0x00134323u);
                ptr = g_map_sprite_sheet + (uint32_t)((col >> 16) + row * 0x280);
                found = 1;
            } else if ((uint16_t)group_flag_negative_cc1ac(0u, EF_MISSION(node)->side, head) != 0u &&
                       (uint16_t)g_map_show_russian != 0u) {
                row = EF_S16(0x0013431eu);
                col = EF_S16(0x0013431cu);
                ptr = g_map_sprite_sheet + (uint32_t)(col + row * 0x280);
                found = 1;
            } else if ((uint16_t)group_flag_zero_cc1ec(0u, EF_MISSION(node)->side, head) != 0u &&
                       (uint16_t)g_map_show_neutral != 0u) {
                row = EF_S16(0x00134330u);
                col = (int32_t)EF_U32(0x0013432cu);
                ptr = g_map_sprite_sheet + (uint32_t)((col >> 16) + row * 0x280);
                found = 1;
            }
            if (found != 0) {
                const ef_mission_waypoint *waypoint = EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT(node, 0), 1);
                uint16_t cx = (uint16_t)waypoint->y;
                uint16_t bx = (uint16_t)waypoint->x;
                int32_t y = (int16_t)(uint16_t)(0x190u - cx - 0xau);
                int32_t x = (int16_t)(uint16_t)(bx - 0xau);

                guest_fn_ca620((int32_t)ptr, x, y, 0x14u, 0x14u, 0x280u);
                if (g_map_marker_labels_shown != 0u)
                    guest_fn_440f4_x(EF_MISSION(node)->side, (uint32_t)x, (uint32_t)y, 0x14u, 0x1au, 0x280u);
            }
        }
        node = EF_MISSION(node)->next;
    }
}

/* Original 0x43df4 (338 bytes). Walk a node list and draw the map marker of
 * every type-0x11 node whose group flag (positive / zero / negative) matches,
 * using the cursor position of the matching panel as the framebuffer target. */
void draw_group_markers_43df4(ef_addr32 head, ef_addr32 list)
{
    ef_addr32 node, ptr = 0;
    uint8_t found;

    node = EF_U32(list);
    while (node != 0u) {
        if (EF_MISSION(node)->type == EF_MISSION_JSTARS_PATROL) {
            int32_t row, col;

            found = 0;
            if ((uint16_t)group_flag_positive_cc22c(0u, EF_MISSION(node)->side, head) != 0u &&
                (uint16_t)g_map_show_nato != 0u) {
                row = EF_S16(0x0013436fu);
                col = (int32_t)EF_U32(0x0013436bu);
                ptr = g_map_sprite_sheet + (uint32_t)((col >> 16) + row * 0x280);
                found = 1;
            } else if ((uint16_t)group_flag_zero_cc1ec(0u, EF_MISSION(node)->side, head) != 0u &&
                       (uint16_t)g_map_show_neutral != 0u) {
                row = EF_S16(0x00134378u);
                col = (int32_t)EF_U32(0x00134374u);
                ptr = g_map_sprite_sheet + (uint32_t)((col >> 16) + row * 0x280);
                found = 1;
            } else if ((uint16_t)group_flag_negative_cc1ac(0u, EF_MISSION(node)->side, head) != 0u &&
                       (uint16_t)g_map_show_neutral != 0u) {
                row = EF_S16(0x00134378u);
                col = (int32_t)EF_U32(0x00134374u);
                ptr = g_map_sprite_sheet + (uint32_t)((col >> 16) + row * 0x280);
                found = 1;
            }
            if (found != 0) {
                const ef_mission_flight *flight = EF_MISSION_FLIGHT(node, 0);
                uint16_t dx = (uint16_t)flight->start.x;
                uint16_t cx = (uint16_t)flight->start.y;
                int32_t x = (int16_t)(uint16_t)(dx - 0xau);
                int32_t y = (int16_t)(uint16_t)(0x190u - cx - 0xau);

                guest_fn_ca620((int32_t)ptr, x, y, 0x14u, 0x14u, 0x280u);
                if (g_map_marker_labels_shown != 0u)
                    guest_fn_440f4_x(EF_MISSION(node)->side, (uint32_t)x, (uint32_t)y, 0x14u, 0x1au, 0x280u);
            }
        }
        node = EF_MISSION(node)->next;
    }
}

/* Original 0x43f48 (343 bytes). As 0x43df4 for type 0x18/0xd nodes: pick the
 * marker framebuffer position by the group's positive / negative / zero flag
 * and draw the marker for the node's second-level record. */
void draw_group_markers2_43f48(ef_addr32 head, ef_addr32 list)
{
    ef_addr32 node, ptr = 0;
    uint8_t found;

    node = EF_U32(list);
    while (node != 0u) {
        uint32_t type = EF_MISSION(node)->type;

        if (type == EF_MISSION_LAND_KILL || type == EF_MISSION_LAND_SUPPLY) {
            int32_t row, col;

            found = 0;
            if ((uint16_t)group_flag_positive_cc22c(0u, EF_MISSION(node)->side, head) != 0u &&
                (uint16_t)g_map_show_nato != 0u) {
                row = EF_S16(0x001342f1u);
                col = (int32_t)EF_U32(0x001342edu);
                ptr = g_map_sprite_sheet + (uint32_t)((col >> 16) + row * 0x280);
                found = 1;
            } else if ((uint16_t)group_flag_negative_cc1ac(0u, EF_MISSION(node)->side, head) != 0u &&
                       (uint16_t)g_map_show_russian != 0u) {
                row = EF_S16(0x001342e8u);
                col = EF_S16(0x001342e6u);
                ptr = g_map_sprite_sheet + (uint32_t)(col + row * 0x280);
                found = 1;
            } else if ((uint16_t)group_flag_zero_cc1ec(0u, EF_MISSION(node)->side, head) != 0u &&
                       (uint16_t)g_map_show_neutral != 0u) {
                row = EF_S16(0x001342fau);
                col = (int32_t)EF_U32(0x001342f6u);
                ptr = g_map_sprite_sheet + (uint32_t)((col >> 16) + row * 0x280);
                found = 1;
            }
            if (found != 0) {
                const ef_mission_waypoint *waypoint = EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT(node, 0), 1);
                uint16_t cx = (uint16_t)waypoint->y;
                uint16_t bx = (uint16_t)waypoint->x;
                int32_t y = (int16_t)(uint16_t)(0x190u - cx - 0xau);
                int32_t x = (int16_t)(uint16_t)(bx - 0xau);

                guest_fn_ca620((int32_t)ptr, x, y, 0x14u, 0x14u, 0x280u);
                if (g_map_marker_labels_shown != 0u)
                    guest_fn_440f4_x(EF_MISSION(node)->side, (uint32_t)x, (uint32_t)y, 0x14u, 0x1au, 0x280u);
            }
        }
        node = EF_MISSION(node)->next;
    }
}

/* Original 0x441fc (450 bytes). Draw the map marker, cursor and count icon
 * for every type-0x31 node whose group flag matches. The count icon call
 * receives whatever 0xca620/0x440f4 left in ECX, so those two are called
 * through ECX-returning wrappers. */
void draw_group_markers3_441fc(ef_addr32 head, ef_addr32 list)
{
    ef_addr32 node, ptr = 0;
    uint8_t found;

    node = EF_U32(list);
    while (node != 0u) {
        if (EF_AREA(node)->type == EF_TARGET_AIRFIELD) {
            int32_t row, col;

            found = 0;
            if ((uint16_t)group_flag_positive_cc22c(0u, EF_AREA(node)->side, head) != 0u &&
                (uint16_t)g_map_show_nato != 0u) {
                row = EF_S16(0x001342d6u);
                col = EF_S16(0x001342d4u);
                ptr = g_map_sprite_sheet + (uint32_t)(col + row * 0x280);
                found = 1;
            } else if ((uint16_t)group_flag_negative_cc1ac(0u, EF_AREA(node)->side, head) != 0u &&
                       (uint16_t)g_map_show_russian != 0u) {
                row = EF_S16(0x001342cdu);
                col = (int32_t)EF_U32(0x001342c9u);
                ptr = g_map_sprite_sheet + (uint32_t)((col >> 16) + row * 0x280);
                found = 1;
            } else if ((uint16_t)group_flag_zero_cc1ec(0u, EF_AREA(node)->side, head) != 0u &&
                       (uint16_t)g_map_show_neutral != 0u) {
                row = EF_S16(0x001342dfu);
                col = (int32_t)EF_U32(0x001342dbu);
                ptr = g_map_sprite_sheet + (uint32_t)((col >> 16) + row * 0x280);
                found = 1;
            }
            if ((uint16_t)guest_fn_bc7ec(node) != 0u || EF_AREA(node)->active == 0u) {
                row = EF_S16(0x00134744u);
                col = EF_S16(0x00134742u);
                ptr = g_map_sprite_sheet + (uint32_t)(col + row * 0x280);
                found = 1;
            }
            if (found != 0) {
                uint16_t xs = (uint16_t)EF_AREA(node)->position.x;
                uint16_t bx = (uint16_t)EF_AREA(node)->position.y;
                uint16_t yv = (uint16_t)(0x190u - bx);
                int32_t y = (int16_t)(uint16_t)(0x190u - bx - 0xau);
                int32_t x = (int16_t)(uint16_t)(xs - 0xau);
                uint32_t ecx;

                ecx = guest_fn_ca620_e((int32_t)ptr, x, y, 0x14u, 0x14u, 0x280u);
                blit_cursor_4d1ec((int16_t)xs, (int16_t)yv, node);
                if (g_map_marker_labels_shown != 0u)
                    ecx = guest_fn_440f4_e(EF_AREA(node)->side, x, y, 0x14u, 0x1au, 0x280u);
                draw_count_icon_4d24c((uint32_t)(int32_t)(int16_t)xs, (uint32_t)(int32_t)(int16_t)yv, node, ecx);
            }
        }
        node = EF_AREA(node)->next;
    }
}

/* Line (X0, Y0)-(X1, Y1) in COLOUR; 0xc8ccc takes its five words in reverse. */
static void draw_marker_line_640b8(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t colour)
{
    renderer_viewport_five_c8ccc((uint16_t)y1, (uint16_t)x1, (uint16_t)y0, (uint16_t)x0, colour);
}

/* 0x640b8, 388 bytes. Draw the map marker of KIND at (X, Y): kinds 1 and 3
 * a 3x3 box (colour 2, 0xc), kind 2 two short horizontal bars 3 pixels above
 * and below (colour 2), kinds 8 and 9 a plus of radius 2 (colour 2, 0xc),
 * kinds 4/5, 6/7 and all others a 2x2 box (colour 0xd, 0xe, 0xf). A LABEL
 * other than 0 and 0xff is printed as a number to the right ("%hd"). */
void draw_map_marker_640b8(int16_t x, int16_t y, uint16_t kind, uint8_t label)
{
    switch (kind) {
    case 1:
        fill_rect_clipped_cec00(0x2u, x - 1, y - 1, x + 1, y + 1);
        break;
    case 2:
        draw_marker_line_640b8(x - 1, y - 3, x + 1, y - 3, 0x2u);
        draw_marker_line_640b8(x - 1, y + 3, x + 1, y + 3, 0x2u);
        break;
    case 3:
        fill_rect_clipped_cec00(0xcu, x - 1, y - 1, x + 1, y + 1);
        break;
    case 4:
    case 5:
        fill_rect_clipped_cec00(0xdu, x, y, x + 1, y + 1);
        break;
    case 6:
    case 7:
        fill_rect_clipped_cec00(0xeu, x, y, x + 1, y + 1);
        break;
    case 8:
        draw_marker_line_640b8(x, y - 2, x, y + 2, 0x2u);
        draw_marker_line_640b8(x - 2, y, x + 2, y, 0x2u);
        break;
    case 9:
        draw_marker_line_640b8(x, y - 2, x, y + 2, 0xcu);
        draw_marker_line_640b8(x - 2, y, x + 2, y, 0xcu);
        break;
    default:
        fill_rect_clipped_cec00(0xfu, x, y, x + 1, y + 1);
        break;
    }
    if (label != 0 && label != 0xffu)
        draw_formatted_text_mode_48bb0(0xfu, 1u, (int16_t)(x + 3), (int16_t)(y - 2), 0x001860a8u, (uint32_t)label);
}

/* 0x6a090, 90 bytes. True when any of the twenty slots refers to a record whose type byte is 10 or 11. */
uint8_t any_special_slot_6a090(void)
{
    int32_t i;
    for (i = 0; i < 0x14; ++i) {
        int32_t a = EF_S32(0x001282e2u + (uint32_t)i * 2u) >> 16;
        int32_t first = EF_S32(0x001f6ef1u + (uint32_t)a * 3u) >> 24;
        int32_t second = EF_S32(0x001f6ef1u + (uint32_t)i * 3u) >> 24;
        if (first == 10 || second == 10 || second == 11 || first == 11)
            return 1;
    }
    return 0;
}
