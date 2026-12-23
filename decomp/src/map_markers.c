/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Markers of the campaign and planner maps. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x42568, 314 bytes. Debug overlay of the 40 x 40 cell map at dword 0x12657c (nothing when NULL): every cell (row i, column j) is outlined by four lines (0xc95ac) over the 10 x 10 unit square at (10*j, 10*i), coloured with the cell's byte (value 10 is drawn as 15). */
void draw_cell_grid_42568(void)
{
	int16_t i, j, y0, y1, x0, x1;
	uint32_t colour;

	if (g_flightinfo_page == 0u)
		return;
	y1 = 9;
	for (i = 0; i < 0x28; i++) {
		y0 = (int16_t)(i * 10);
		x1 = 9;
		for (j = 0; j < 0x28; j++) {
			colour = EF_U8(g_flightinfo_page + (uint32_t)(i * 0x28 + j));
			if (colour == 0xau)
				colour = 0xfu;
			x0 = (int16_t)(j * 10);
			draw_scaled_rect_c95ac(colour, (uint32_t)(int32_t)x0, (uint32_t)(int32_t)y0, (uint32_t)(int32_t)x1, (uint32_t)(int32_t)y0);
			draw_scaled_rect_c95ac(colour, (uint32_t)(int32_t)x1, (uint32_t)(int32_t)y0, (uint32_t)(int32_t)x1, (uint32_t)(int32_t)y1);
			draw_scaled_rect_c95ac(colour, (uint32_t)(int32_t)x0, (uint32_t)(int32_t)y1, (uint32_t)(int32_t)x1, (uint32_t)(int32_t)y1);
			draw_scaled_rect_c95ac(colour, (uint32_t)(int32_t)x0, (uint32_t)(int32_t)y0, (uint32_t)(int32_t)x0, (uint32_t)(int32_t)y1);
			x1 = (int16_t)(x1 + 10);
		}
		y1 = (int16_t)(y1 + 10);
	}
}

/* 0x433fc, 381 bytes. Walk the linked list whose head pointer is stored at HEAD (EDX; next link +4) for the group value A (EAX) and draw an icon for every entry of kind 0x10 (byte +0xa, index byte +0xb): when the positive, negative or zero group flag of the entry (0xcc22c, 0xcc1ac, 0xcc1ec; enabled by the words 0x126554, 0x126556, 0x126558) holds, the destination offset is dword 0x126570 plus the matching position pair (words 0x1342b9/0x1342bb, 0x1342b0/0x1342b2, 0x1342c2/0x1342c4; x + y * 640). The entry's record (dword +0x13; words +8 and +0xc) gives the icon position (x - 10, 400 - h - 10); the 20-pixel tile is blitted with 0xca620 and, when word 0x12656a is set and byte 0x1a53dc is clear, the sprite 0x1a is drawn at the same place (0x440f4). */
void draw_group_icons_433fc(uint32_t a, ef_addr32 head)
{
	uint32_t node = EF_U32(head);
	uint32_t ebp = 0u;
	uint32_t rec;
	int32_t x, y;
	uint8_t flag;

	while (node != 0u) {
		if (EF_MISSION(node)->type == EF_MISSION_REFUELLER_PATROL) {
			flag = 0u;
			if ((uint16_t)group_flag_positive_cc22c(0u, EF_MISSION(node)->side, a) != 0u && (uint16_t)g_map_show_nato != 0u) {
				ebp = g_map_sprite_sheet + (uint32_t)((int32_t)(int16_t)EF_U16(0x001342b9u) + (int32_t)(int16_t)EF_U16(0x001342bbu) * 0x280);
				flag = 1u;
			} else if ((uint16_t)group_flag_negative_cc1ac(0u, EF_MISSION(node)->side, a) != 0u && (uint16_t)g_map_show_russian != 0u) {
				ebp = g_map_sprite_sheet + (uint32_t)((int32_t)(int16_t)EF_U16(0x001342b0u) + (int32_t)(int16_t)EF_U16(0x001342b2u) * 0x280);
				flag = 1u;
			} else if ((uint16_t)group_flag_zero_cc1ec(0u, EF_MISSION(node)->side, a) != 0u && (uint16_t)g_map_show_neutral != 0u) {
				ebp = g_map_sprite_sheet + (uint32_t)((int32_t)(int16_t)EF_U16(0x001342c2u) + (int32_t)(int16_t)EF_U16(0x001342c4u) * 0x280);
				flag = 1u;
			}
			if (flag != 0u) {
				y = (int32_t)(int16_t)(0x190u - (uint16_t)EF_MISSION_FLIGHT(node, 0)->start.y - 10u);
				x = (int32_t)(int16_t)((uint16_t)EF_MISSION_FLIGHT(node, 0)->start.x - 10u);
				guest_fn_ca620((int32_t)ebp, x, y, 0x14u, 0x14u, 0x280u);
				if (g_map_marker_labels_shown != 0u && g_planner_mode == 0u)
					guest_fn_440f4_x(EF_MISSION(node)->side, x, y, 0x14u, 0x1au, 0x280u);
			}
		}
		node = EF_MISSION(node)->next;
	}
}

/* 0x4357c, 352 bytes. Variant of 0x436dc for the nodes of type 0x14: the position words come from 0x1344f9/fb (positive flag), 0x1344f0/f2 (negative) and 0x134502/04 (zero), and the marker is placed from the words +0 and +4 of the structure reached through +0x13 and +0x20 of the node. */
void draw_map_markers_4357c(uint32_t head, uint32_t list)
{
    uint32_t node = EF_U32(list);
    while (node != 0u) {
        if (EF_MISSION(node)->type == EF_MISSION_AIR_DEFENSE) {
            uint32_t idx = EF_MISSION(node)->side;
            uint32_t pos = 0u;
            uint8_t have = 0u;
            if ((group_flag_positive_cc22c(0u, idx, head) & 0xffffu) != 0u && (uint16_t)g_map_show_nato != 0u) {
                pos = g_map_sprite_sheet + (uint32_t)(int32_t)(int16_t)EF_U16(0x001344f9u) +
                      (uint32_t)((int32_t)(int16_t)EF_U16(0x001344fbu) * 0x280);
                have = 1u;
            } else if (((uint16_t)group_flag_negative_cc1ac(0u, idx, head) & 0xffffu) != 0u && (uint16_t)g_map_show_russian != 0u) {
                pos = g_map_sprite_sheet + (uint32_t)(int32_t)(int16_t)EF_U16(0x001344f0u) +
                      (uint32_t)((int32_t)(int16_t)EF_U16(0x001344f2u) * 0x280);
                have = 1u;
            } else if ((group_flag_zero_cc1ec(0u, idx, head) & 0xffffu) != 0u && (uint16_t)g_map_show_neutral != 0u) {
                pos = g_map_sprite_sheet + (uint32_t)(int32_t)(int16_t)EF_U16(0x00134502u) +
                      (uint32_t)((int32_t)(int16_t)EF_U16(0x00134504u) * 0x280);
                have = 1u;
            }
            if (have) {
                const ef_mission_waypoint *waypoint = EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT(node, 0), 0);
                int32_t x = (int16_t)((uint16_t)waypoint->x - 10u);
                int32_t y = (int16_t)(0x190u - (uint16_t)waypoint->y - 10u);
                guest_fn_ca620((int32_t)pos, x, y, 0x14u, 0x14u, 0x280u);
                if (g_map_marker_labels_shown != 0u)
                    guest_fn_440f4_x(idx, x, y, 0x14u, 0x1au, 0x280u);
            }
        }
        node = EF_MISSION(node)->next;
    }
}

/* 0x436dc, 342 bytes. Draw the map markers for the objects of the list at *LIST (nodes of type 0x0e and 0x17, link +4; group flag tables checked against HEAD): when the node's index byte (+0xb) is flagged positive (cc22c, enabled by word 0x126554), negative (cc1ac, 0x126556) or zero (cc1ec, 0x126558) the target address is the base dword 0x126570 plus the matching position word pair (0x134325/27, 0x13431c/1e or 0x13432e/30; second word times 0x280); a 20x20 marker is then drawn at the object's screen position (words +8/+0xc of the structure at +0x13, y inverted from 0x190) with 0xca620 and, when word 0x12656a is set, a label with 0x440f4. */
void draw_map_markers_436dc(uint32_t head, uint32_t list)
{
    uint32_t node = EF_U32(list);
    while (node != 0u) {
        uint32_t type = EF_MISSION(node)->type;
        if (type == EF_MISSION_SEA_SUPPLY || type == EF_MISSION_SEA_KILL) {
            uint32_t idx = EF_MISSION(node)->side;
            uint32_t pos = 0u;
            uint8_t have = 0u;
            if ((group_flag_positive_cc22c(0u, idx, head) & 0xffffu) != 0u && (uint16_t)g_map_show_nato != 0u) {
                pos = g_map_sprite_sheet + (uint32_t)(int32_t)(int16_t)EF_U16(0x00134325u) +
                      (uint32_t)((int32_t)(int16_t)EF_U16(0x00134327u) * 0x280);
                have = 1u;
            } else if (((uint16_t)group_flag_negative_cc1ac(0u, idx, head) & 0xffffu) != 0u && (uint16_t)g_map_show_russian != 0u) {
                pos = g_map_sprite_sheet + (uint32_t)(int32_t)(int16_t)EF_U16(0x0013431cu) +
                      (uint32_t)((int32_t)(int16_t)EF_U16(0x0013431eu) * 0x280);
                have = 1u;
            } else if ((group_flag_zero_cc1ec(0u, idx, head) & 0xffffu) != 0u && (uint16_t)g_map_show_neutral != 0u) {
                pos = g_map_sprite_sheet + (uint32_t)(int32_t)(int16_t)EF_U16(0x0013432eu) +
                      (uint32_t)((int32_t)(int16_t)EF_U16(0x00134330u) * 0x280);
                have = 1u;
            }
            if (have) {
                const ef_mission_flight *flight = EF_MISSION_FLIGHT(node, 0);
                int32_t x = (int16_t)((uint16_t)flight->start.x - 10u);
                int32_t y = (int16_t)(0x190u - (uint16_t)flight->start.y - 10u);
                guest_fn_ca620((int32_t)pos, x, y, 0x14u, 0x14u, 0x280u);
                if (g_map_marker_labels_shown != 0u)
                    guest_fn_440f4_x(idx, x, y, 0x14u, 0x1au, 0x280u);
            }
        }
        node = EF_MISSION(node)->next;
    }
}

/* 0x44aec, 379 bytes. Draw the markers for every node of the list whose head pointer sits at EDX (next link at +4). Nodes with byte +0xb nonzero are skipped. A marker position (a screen address, 0x126570 + row * 0x280 + column) is taken from the screen-position pairs at 0x134443/0x134445, 0x13443a/0x13443c or 0x13444c/0x13444e when the group flag tests 0xcc22c, 0xcc1ac or 0xcc1ec of the node's byte +9 (against EAX) hold and the matching enable word (0x126554, 0x126556, 0x126558) is nonzero; the pair at 0x134740/0x134742 is used as well when 0xbc7ec accepts the node. With a position the frame is drawn at (word +0x16 - 10, 0x190 - word +0x1a - 10) with 0xca620 and, when word 0x12656a is nonzero, the node's byte +9 sprite is drawn through 0x440f4. */
void draw_node_markers_44aec(uint32_t group, ef_addr32 head_addr)
{
	uint32_t node, pos = 0u;
	int32_t x, y;
	int have;

	for (node = EF_U32(head_addr); node != 0u; node = EF_AREA(node)->next) {
		if (EF_AREA(node)->type != EF_TARGET_EWR_SITE)
			continue;
		have = 0;
		if ((group_flag_positive_cc22c(0u, EF_AREA(node)->side, group) & 0xffffu) != 0u && (uint16_t)g_map_show_nato != 0u) {
			pos = g_map_sprite_sheet + (uint32_t)(EF_S16(0x00134447u) * 0x280)
				+ (uint32_t)EF_S16(0x00134445u);
			have = 1;
		} else if (((uint16_t)group_flag_negative_cc1ac(0u, EF_AREA(node)->side, group) & 0xffffu) != 0u && (uint16_t)g_map_show_russian != 0u) {
			pos = g_map_sprite_sheet + (uint32_t)(EF_S16(0x0013443eu) * 0x280)
				+ (uint32_t)EF_S16(0x0013443cu);
			have = 1;
		} else if ((group_flag_zero_cc1ec(0u, EF_AREA(node)->side, group) & 0xffffu) != 0u && (uint16_t)g_map_show_neutral != 0u) {
			pos = g_map_sprite_sheet + (uint32_t)(EF_S16(0x00134450u) * 0x280)
				+ (uint32_t)EF_S16(0x0013444eu);
			have = 1;
		}
		if ((guest_fn_bc7ec(node) & 0xffffu) != 0u) {
			pos = g_map_sprite_sheet + (uint32_t)(EF_S16(0x00134744u) * 0x280)
				+ (uint32_t)EF_S16(0x00134742u);
			have = 1;
		}
		if (!have)
			continue;
		y = (int16_t)(0x190 - (uint16_t)EF_AREA(node)->position.y - 10);
		x = (int16_t)EF_AREA(node)->position.x - 10;
		guest_fn_ca620((int32_t)pos, x, y, 0x14u, 0x14u, 0x280u);
		if (g_map_marker_labels_shown != 0u)
			guest_fn_440f4_x(EF_AREA(node)->side, x, y, 0x14u, 0x1au, 0x280u);
	}
}

/* 0x44f68, 396 bytes. Sibling of 0x433fc for entries of kind 0x44, 0x45 and 0x46 (byte +0xb; index byte +0x9): walk the list at HEAD (EDX; link +4) for the group value A (EAX); the positive, negative and zero group flags (0xcc22c, 0xcc1ac, 0xcc1ec; enabled by the words 0x126554, 0x126556 and again 0x126556 - ORIGINAL BUG: the zero case tests the negative-flag enable word) pick the destination offset 0x126570 + x + y * 640 from the word pairs 0x134496/0x134498 or 0x13448d/0x13448f, and a true 0xbc7ec test picks the pair 0x134742/0x134744. The icon (words +0x16 and +0x1a of the entry, 400 - h - 10) is blitted with 0xca620 and, when word 0x12656a is set, sprite 0x1a is drawn (0x440f4). */
void draw_unit_icons_44f68(uint32_t a, ef_addr32 head)
{
	uint32_t node = EF_U32(head);
	uint32_t ebp = 0u;
	int32_t x, y;
	uint8_t flag, kind;

	while (node != 0u) {
		kind = EF_AREA(node)->type;
		if (kind == EF_TARGET_ARTILLERY_UNIT || kind == EF_TARGET_GROUND_FORCE || kind == EF_TARGET_TROOPS) {
			flag = 0u;
			if ((uint16_t)group_flag_positive_cc22c(0u, EF_AREA(node)->side, a) != 0u && (uint16_t)g_map_show_nato != 0u) {
				ebp = g_map_sprite_sheet + (uint32_t)((int32_t)(int16_t)EF_U16(0x00134496u) + (int32_t)(int16_t)EF_U16(0x00134498u) * 0x280);
				flag = 1u;
			} else if ((uint16_t)group_flag_negative_cc1ac(0u, EF_AREA(node)->side, a) != 0u && (uint16_t)g_map_show_russian != 0u) {
				ebp = g_map_sprite_sheet + (uint32_t)((int32_t)(int16_t)EF_U16(0x0013448du) + (int32_t)(int16_t)EF_U16(0x0013448fu) * 0x280);
				flag = 1u;
			} else if ((uint16_t)group_flag_zero_cc1ec(0u, EF_AREA(node)->side, a) != 0u && (uint16_t)g_map_show_russian != 0u) {
				ebp = g_map_sprite_sheet + (uint32_t)((int32_t)(int16_t)EF_U16(0x0013448du) + (int32_t)(int16_t)EF_U16(0x0013448fu) * 0x280);
				flag = 1u;
			}
			if ((uint16_t)guest_fn_bc7ec(node) != 0u) {
				ebp = g_map_sprite_sheet + (uint32_t)((int32_t)(int16_t)EF_U16(0x00134742u) + (int32_t)(int16_t)EF_U16(0x00134744u) * 0x280);
				flag = 1u;
			}
			if (flag != 0u) {
				y = (int32_t)(int16_t)(0x190u - (uint16_t)EF_AREA(node)->position.y - 10u);
				x = (int32_t)(int16_t)((uint16_t)EF_AREA(node)->position.x - 10u);
				guest_fn_ca620((int32_t)ebp, x, y, 0x14u, 0x14u, 0x280u);
				if (g_map_marker_labels_shown != 0u)
					guest_fn_440f4_x(EF_AREA(node)->side, x, y, 0x14u, 0x1au, 0x280u);
			}
		}
		node = EF_AREA(node)->next;
	}
}

/* 0x45574, 285 bytes. Draw the enabled layers of the campaign map into
 * widget A, with the sizes S and B, when at least one side is shown: one
 * switch word (0x12655a..0x126566) for each group of draw routines. */
void draw_map_layers(uint32_t a, uint32_t s, uint32_t b)
{
    if ((uint16_t)g_map_show_nato == 0u && (uint16_t)g_map_show_russian == 0u && (uint16_t)g_map_show_neutral == 0u)
        return;
    if ((uint16_t)g_map_show_polit != 0u) {
        draw_hotspots_447ec(a, s);
        guest_fn_44c68_x(a, s);
        guest_fn_453f4_x(a, s);
    }
    if (EF_U16(0x00126562u) != 0u) {
        guest_fn_43f48_x(a, b);
        draw_unit_icons_44f68(a, s);
    }
    if ((uint16_t)g_map_show_comms != 0u) {
        guest_fn_450f4_x(a, s);
        draw_node_markers_44aec(a, s);
        guest_fn_4496c_x(a, s);
    }
    if ((uint16_t)g_map_show_supply != 0u) {
        guest_fn_44de8_x(a, s);
        guest_fn_443fc_x(a, s);
    }
    if ((uint16_t)g_map_show_navy != 0u) {
        draw_map_markers_436dc(a, b);
        guest_fn_43b14_x(a, b);
        guest_fn_45274_x(a, s);
    }
    if ((uint16_t)g_map_show_airdef != 0u) {
        draw_map_markers_4357c(a, b);
        draw_node_markers_44aec(a, s);
    }
    if ((uint16_t)g_map_show_airsup != 0u) {
        draw_group_icons_433fc(a, b);
        guest_fn_43c84_x(a, b);
        guest_fn_43df4_x(a, b);
        guest_fn_441fc_x(a, s);
    }
}

/* 0x45a54, 265 bytes. Hit-test the point (x = EAX, y = EDX, both 16-bit) against the marker table of the current map record (pointer 0x1a4a9c, count word +0x1c, entries of 0x19 bytes at the pointer +0x20: x word +0, y word +4 measured from 0x190, kind byte +0x18). Each entry owns a square of half-size 8 / (high word of 0x19769c); returns the first hit's index, or -1 when none, when byte 0x121e8c or 0x126576 is set, or when the kind byte of the last entry examined is 1, 2, 5 or 8. */
int32_t hit_test_markers_45a54(uint32_t x, uint32_t y)
{
    int32_t px = (int16_t)x;
    int32_t py = (int16_t)y;
    int32_t result = -1;
    uint8_t kind = 0u; /* ORIGINAL BUG: uninitialised stack byte when the table is not scanned */
    if (g_runtime_input_byte_c == 0u && g_campaign_step_state == 0u) {
        const ef_mission_flight *map = EF_MISSION_FLIGHT_AT(g_current_map_record);
        g_war_marker_count = (uint16_t)map->waypoint_count;
        if (map->waypoints != 0u) {
            int32_t i;
            for (i = 0; (int16_t)i < EF_MISSION_FLIGHT_AT(g_current_map_record)->waypoint_count; i++) {
                const ef_mission_waypoint *e = EF_MISSION_WAYPOINT(EF_MISSION_FLIGHT_AT(g_current_map_record), (int16_t)i);
                int32_t ex = (int16_t)e->x;
                int32_t ey = (int16_t)(uint16_t)(0x190 - (int32_t)(int16_t)e->y);
                int32_t m = 8 / EF_S16(0x0019769eu);
                kind = e->action;
                if (px > ex - m && px < ex + m && py > ey - m && py < ey + m) {
                    result = i;
                    break;
                }
            }
        }
    }
    if (kind == EF_ACTION_TAKE_OFF || kind == EF_ACTION_LANDING || kind == EF_ACTION_STRIKE_TARGET ||
        kind == EF_ACTION_REFUEL)
        result = -1;
    return result;
}

/* 0x413b0, 68 bytes. Load the map sprites "superspr.lbm" (640 x 480),
 * allocating their sheet the first time. */
void load_map_sprites(void)
{
    if (g_map_sprite_sheet == 0) {
        uint32_t handle = take_pool_block_b3db0(0x4b000u);

        g_map_sprite_sheet = lookup_id_b3f58((int32_t)(int16_t)handle);
    }
    draw_iff_to_buffer_c36b4(0x001843fcu, 0, 0, 0x280, 0x1e0, g_map_sprite_sheet);
}

/* 0x45694, 82 bytes. Set the filters of the map to their defaults. */
void reset_map_filters(void)
{
    g_map_show_nato = 1;
    g_map_show_russian = 1;
    g_map_show_neutral = 1;
    g_map_show_airdef = 0;
    g_map_show_airsup = 1;
    g_map_show_navy = 0;
    g_map_show_polit = 0;
    EF_U16(0x00126562u) = 0;
    g_map_show_comms = 0;
    g_map_marker_labels_shown = 1;
}
