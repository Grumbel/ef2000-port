/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define PANELS_DRAWING       0x0012813cu /* dword, set while the panels draw */
#define TACTICAL_ACTIVE      0x00128151u /* byte */
#define TACTICAL_OVERLAY     0x00197257u /* byte */
#define FULL_SCREEN_LATCHED  0x0012289eu /* byte */
#define LAST_TRANSITION      0x0012816au /* word */
#define PANEL_CLIP_A         0x001f88f2u /* word */
#define PANEL_CLIP_B         0x001f88f4u /* word */
#define DISPLAY_FLICKER      0x00197244u /* four words, bit 3 blanks a display */
#define LEFT_ENABLED         0x00123790u /* byte */
#define LEFT_PAGE            0x00123791u /* byte */
#define CENTRE_ENABLED       0x00123792u /* byte */
#define CENTRE_PAGE          0x00123793u /* byte */
#define RIGHT_ENABLED        0x00123794u /* byte */
#define RIGHT_PAGE           0x00123795u /* byte */
#define CLIMB_SCALE          0x00185e3eu /* double */

/* 0xc6dd0, 16 bytes. Select the second half of the texture remap page. */
void select_panel_remap_c6dd0(void)
{
    g_texture_remap_base = EF_U32(0x0041f3d4u) + 0x8000u;
}

/* 0xc6dac, 11 bytes. Select the first half again. */
void select_world_remap_c6dac(void)
{
    g_texture_remap_base = EF_U32(0x0041f3d4u);
}

/* The head-down instruments under the three displays: compass dial,
 * heading tape and climb-rate scale. */
static void draw_instrument_row(void)
{
    int32_t climb;

    set_scaled_table_38750(0xdau, 0x17u, 0x17u, 0x66u, 0xb4u, 0xfu, 0u);
    draw_dial_387e0((uint16_t)g_palette_index_x, (uint16_t)g_palette_index_y);
    draw_compass_38ce4(g_tactical_view_yaw, EF_S16(DISPLAY_FLICKER + 6u));
    climb = (int32_t)truncate_9d72c(g_tactical_climb_rate * *(double *)ef_guest_memory_ptr(CLIMB_SCALE));
    draw_climb_ladder_390a4((int16_t)climb);
}

#define PANEL_LAYOUTS        0x00127a98u /* 10-byte entries */
#define OBJECT_CURSOR        0x0012db6cu /* word */
#define OBJECT_SLOTS         0x898

/* 0x8f384, 59 bytes. Step down the object table from the previous call
 * (from the top when RESTART is negative) to the next live object
 * without flag 8 at +0x24; zero at the end. */
ef_addr32 next_live_object_8f384(int16_t restart)
{
    int16_t index = EF_S16(OBJECT_CURSOR);
    ef_addr32 obj = 0;

    if (restart < 0)
        index = OBJECT_SLOTS;
    for (;;) {
        --index;
        if (index < 0) {
            index = 0;
            obj = 0;
            break;
        }
        obj = EF_U32(0x0020f550u + 4u * (uint32_t)index);
        if (obj != 0u && (EF_U8(obj + 0x24u) & 8u) == 0u)
            break;
    }
    EF_U16(OBJECT_CURSOR) = (uint16_t)index;
    return obj;
}

/* 0x7ba04, 160 bytes. Trace the terrain between the player and a point
 * three units below OBJ; nonzero when the ground hides it. */
uint8_t terrain_hides_object_7ba04(ef_addr32 obj)
{
    int32_t x, y, z;

    if (obj == 0u)
        return 0u;
    g_projectile_new_x = (uint32_t)g_player_x;
    g_projectile_new_y = (uint32_t)g_player_height;
    g_projectile_new_z = (uint32_t)g_player_y;
    x = EF_S32(obj) >> 8;
    y = (EF_S32(obj + 4u) >> 8) - 3;
    z = EF_S32(obj + 8u) >> 8;
    g_projectile_old_x = (uint32_t)x;
    g_projectile_old_z = (uint32_t)z;
    g_projectile_segment[0] = (uint16_t)g_player_x;
    g_projectile_segment[1] = (uint16_t)g_player_height;
    g_projectile_segment[2] = (uint16_t)g_player_y;
    g_projectile_old_y = (uint32_t)y;
    g_projectile_segment[3] = (uint16_t)x;
    g_projectile_segment[4] = (uint16_t)y;
    g_projectile_segment[5] = (uint16_t)z;
    return (uint8_t)draw_marker_line_7b7d8();
}

/* 0x6423c, 603 bytes. Head-down view of nearby objects: clear panel
 * PANEL to colour 3 and mark every object within 0x5000 units on each
 * axis (and 0x5000 in distance) that the terrain does not hide, in the
 * player's view frame. The selected target gets a second marker. */
void draw_visual_contacts_6423c(int16_t panel)
{
    ef_addr32 layout = PANEL_LAYOUTS + 10u * (uint32_t)(int32_t)panel;
    int16_t cx = EF_S16(layout), cy = EF_S16(layout + 2u);
    int16_t width = EF_S16(layout + 4u), height = EF_S16(layout + 6u);
    int32_t left, right, top, bottom;
    uint32_t slot = get_text_slot_cd7f0((int16_t)(int8_t)EF_U8(layout + 8u));
    int16_t index = -1;
    ef_addr32 obj;

    if (slot == 0u)
        return;
    enter_scroll_mode_c39f0(slot, 0x100u, 0xc0u);
    top = cy - (height >> 1);
    bottom = cy + (height >> 1);
    left = cx - (width >> 1);
    right = cx + (width >> 1);
    latch_values_ce328((uint32_t)left, (uint32_t)right, (uint32_t)top, (uint32_t)bottom);
    store_four_dwords_17cf9c((uint32_t)left, (uint32_t)right, (uint32_t)top, (uint32_t)bottom);
    fill_rect_ceccc(3u, left, top, right, bottom);
    do {
        int32_t v[3];
        int32_t sx, sy;
        int16_t x, y;

        obj = next_live_object_8f384(index);
        ++index;
        if (obj == 0u || EF_S16(obj + 0x16u) == g_watched_unit)
            continue;
        v[0] = (EF_S32(obj) >> 8) - g_player_x;
        v[1] = (EF_S32(obj + 4u) >> 8) - g_player_height;
        v[2] = (EF_S32(obj + 8u) >> 8) - g_player_y;
        if ((int32_t)abs_a28f2(v[0]) >= 0x5000 || (int32_t)abs_a28f2(v[1]) >= 0x5000 ||
            (int32_t)abs_a28f2(v[2]) >= 0x5000)
            continue;
        if (v[0] * v[0] + v[1] * v[1] + v[2] * v[2] >= 0x19000000)
            continue;
        if (terrain_hides_object_7ba04(obj) != 0u)
            continue;
        rotate_vector_64618(ef_guest_address(v));
        if (v[2] <= 0)
            continue;
        sx = (int32_t)((uint32_t)v[0] * 0x1770u) / v[2];
        sy = (int32_t)((uint32_t)v[1] * 0x1770u) / v[2];
        sy = (int32_t)((uint32_t)sy * (uint32_t)(int32_t)height) >> 9;
        sx = (int32_t)((uint32_t)sx * (uint32_t)(int32_t)height) >> 9;
        y = (int16_t)(sy / 40 + cy);
        x = (int16_t)(sx / 40 + cx);
        draw_map_marker_640b8(x, y, 1u, 0u);
        if (obj == g_tactical_selected_object)
            draw_map_marker_640b8(x, y, 2u, 0u);
    } while (obj != 0u);
    leave_scroll_mode_c39ac();
}

/* 0x2206c, 612 bytes. Target camera: render the scene from the locked
 * target's position, pulled back along the line of sight, into panel
 * PANEL while the target is within 0x7800 units. */
void draw_target_camera_2206c(int16_t panel)
{
    ef_addr32 layout = PANEL_LAYOUTS + 10u * (uint32_t)(int32_t)panel;
    int32_t cx = EF_S16(layout), cy = EF_S16(layout + 2u);
    int32_t half_width = EF_S16(layout + 4u) >> 1, half_height = EF_S16(layout + 6u) >> 1;
    int32_t left, right, top, bottom, distance;
    int8_t slot = (int8_t)EF_U8(layout + 8u);
    ef_addr32 player = lookup_filtered_indexed_object((int16_t)((int32_t)g_grid_secondary_selector >> 16));
    ef_addr32 target = g_tactical_cursor_lock;
    int32_t from[3], to[3];
    int16_t angles[2];

    if (target == 0u || player == 0u)
        return;
    to[0] = EF_S32(target) >> 8;
    to[1] = EF_S32(target + 4u) >> 8;
    to[2] = EF_S32(target + 8u) >> 8;
    from[0] = EF_S32(player) >> 8;
    from[1] = EF_S32(player + 4u) >> 8;
    from[2] = EF_S32(player + 8u) >> 8;
    if (position_delta_metric(ef_guest_address(to)) > 0x7800)
        return;
    if (slot != -1) {
        uint32_t text = get_text_slot_cd7f0(slot);

        if (text == 0u)
            return;
        enter_scroll_mode_c39f0(text, 0x100u, 0xc0u);
    }
    update_view_scale_dc314();
    right = cx + half_width;
    left = cx - half_width;
    bottom = cy + half_height;
    top = cy - half_height;
    set_view_origin_dc21c((uint32_t)bottom, (uint32_t)right, (uint32_t)cy, (uint32_t)cx);
    patch_span_dc71b((uint32_t)cy, (uint32_t)bottom, (uint32_t)top,
                     (uint32_t)right, (uint32_t)left);
    latch_values_ce328((uint32_t)left, (uint32_t)right, (uint32_t)top, (uint32_t)bottom);
    store_four_dwords_17cf9c((uint32_t)left, (uint32_t)right, (uint32_t)top, (uint32_t)bottom);
    fill_rect_ceccc(0x66u, left, top, right, bottom);
    direction_angles_dc91c(ef_guest_address(angles), ef_guest_address(to), ef_guest_address(from));

    to[0] = EF_S32(target);
    to[1] = EF_S32(target + 4u);
    to[2] = EF_S32(target + 8u);
    distance = -0x1400;
    if (EF_U16(target + 0x20u) != 0xffffu) {
        distance = -(int32_t)scene_lookup_named_word(EF_S32(target + 0x1eu) >> 16) * 256;
        if (distance == 0)
            distance = -0x1400;
    }
    advance_position_cef3c(ef_guest_address(to), ef_guest_address(angles), (uint32_t)distance);
    g_scene_input_triplet.x = (uint32_t)to[0] << 8;
    g_scene_input_triplet.y = (uint32_t)to[1] << 8;
    g_scene_input_triplet.z = (uint32_t)to[2] << 8;
    g_scene_input_high.x = (uint16_t)((uint32_t)g_scene_input_triplet.x >> 16);
    g_horizon_height = (uint16_t)((uint32_t)g_scene_input_triplet.y >> 16);
    g_scene_input_high.z = (uint16_t)((uint32_t)g_scene_input_triplet.z >> 16);
    set_params_and_run_c4654((uint32_t)-(int32_t)g_palette_index_y,
                             (uint32_t)-(int32_t)angles[1], (uint32_t)-(int32_t)angles[0]);
    reset_view_c4105();
    draw_effects_at_camera_8bb18();
    visit_all_scene_nodes();
    renderer_finish_queue_c4167();
    leave_scroll_mode_c39ac();
}

#define TACTICAL_LAYOUTS     0x0012816cu /* 15-byte entries of words */
#define TACTICAL_HIDDEN      0x00197254u /* byte */
#define TACTICAL_REDRAWN     0x001a6d20u /* byte */
#define TACTICAL_SPAN        0x001a6cf4u /* word */
#define TACTICAL_PAGE_KIND   0x001a2de0u /* byte: 0 none, 1 plain, 2 with view */
#define VIEW_FAILURE         0x00123767u /* byte: 0xb blank, 0xe flickering */

static void clip_tactical_area(int32_t top_inset)
{
    int32_t left = g_tactical_min_x, right = g_tactical_max_x;
    int32_t top = g_tactical_min_y + top_inset, bottom = g_tactical_max_y;

    latch_values_ce328((uint32_t)left, (uint32_t)right, (uint32_t)top, (uint32_t)bottom);
    store_four_dwords_17cf9c((uint32_t)left, (uint32_t)right, (uint32_t)top, (uint32_t)bottom);
}

/* 0x5951c, 698 bytes. Lay out the tactical map for LAYOUT (scaled by
 * the display mode), clip to it and draw the page the cockpit mode
 * selects, then the flight readout under a 15-pixel title strip. */
void draw_tactical_map_5951c(uint8_t layout)
{
    ef_addr32 entry = TACTICAL_LAYOUTS + 15u * layout;
    ef_addr32 player = lookup_filtered_indexed_object((int16_t)((int32_t)g_grid_secondary_selector >> 16));
    uint8_t shift;
    uint8_t failure;

    if (player == 0u || EF_U8(TACTICAL_HIDDEN) != 0u)
        return;
    EF_U8(TACTICAL_REDRAWN) = 0u;
    g_tactical_layout_index = layout;
    shift = g_tactical_display_mode;
    g_tactical_coordinate_offset_x = (uint16_t)((EF_U16(entry) << shift) + EF_U16(0x0015bdb8u));
    g_tactical_coordinate_offset_y = (uint16_t)((EF_U16(entry + 2u) << shift) + EF_U16(0x0015bdbcu));
    g_tactical_min_x = (uint16_t)((EF_U16(entry + 4u) << shift) + (uint16_t)g_tactical_coordinate_offset_x);
    g_tactical_max_x = (uint16_t)((EF_U16(entry + 6u) << shift) + (uint16_t)g_tactical_coordinate_offset_x);
    g_tactical_min_y = (uint16_t)((EF_U16(entry + 8u) << shift) + (uint16_t)g_tactical_coordinate_offset_y);
    g_tactical_max_y = (uint16_t)((EF_U16(entry + 10u) << shift) + (uint16_t)g_tactical_coordinate_offset_y);
    EF_U16(TACTICAL_SPAN) = (uint16_t)(EF_U16(entry + 12u) << shift);

    failure = EF_U8(VIEW_FAILURE);
    if (failure == 0xbu)
        return;
    if (failure == 0xeu && (step_generator_a45b3() & 1u) != 0u)
        return;
    clip_tactical_area(0);

    switch (g_cockpit_mode) {
    case 1:
        break;
    case 2:
        draw_waypoint_boxes_5f220();
        show_scaled_value_5c2d8();
        EF_U8(TACTICAL_PAGE_KIND) = 1u;
        break;
    case 3:
        if ((int8_t)EF_U8(player + 0x1d7u) == 0x14) {
            g_cockpit_mode = 5u;
            break;
        }
        reset_unit_counter();
        submit_view_5a8d0();
        redraw_panel_5cff0();
        show_scaled_value_5c2d8();
        draw_view_box_5f698();
        EF_U8(TACTICAL_PAGE_KIND) = 2u;
        break;
    case 4:
        if ((int8_t)EF_U8(player + 0x1d7u) == 0x14) {
            g_cockpit_mode = 5u;
            break;
        }
        refresh_current_object_598e8();
        show_scaled_value_5c2d8();
        draw_view_box_5f698();
        EF_U8(TACTICAL_PAGE_KIND) = 1u;
        break;
    case 5:
        EF_U8(TACTICAL_PAGE_KIND) = 1u;
        break;
    case 6:
        draw_player_coordinates_5a998();
        show_scaled_value_5c2d8();
        EF_U8(TACTICAL_PAGE_KIND) = 1u;
        break;
    default:
        EF_U8(TACTICAL_PAGE_KIND) = 0u;
        break;
    }
    clip_tactical_area(0xf << g_tactical_display_mode);
    draw_tactical_flight_readout_5bd8c();
    animate_corner_table_5e664();
    g_scene_direction_changed = 0u;
}

/* A damaged display (flicker bit set) shows its blank frame on one
 * frame in three. */
static int display_flickers(uint32_t display)
{
    return (uint16_t)step_generator_a45b3() % 3u == 0u &&
           (EF_U16(DISPLAY_FLICKER + 2u * display) & 8u) != 0u;
}

static void draw_text_page(int16_t page, int16_t slot)
{
    draw_text_box_1f994(page, 1u);
    set_runtime_slot_flag(slot, 1u);
    toggle_page_button(0xb, 2);
}

/* 0x2301c, 193 bytes. Left multifunction display. */
void draw_left_display_2301c(int16_t page)
{
    if (display_flickers(0u)) {
        highlight_widget_22e98(page);
        return;
    }
    if (EF_U8(LEFT_ENABLED) != 0u) {
        if (g_tactical_panel_mode == 4u)
            draw_seeker_page(page);
        else if (EF_U8(LEFT_PAGE) == 1u)
            draw_marker_box_21e04(page);
        else if (EF_U8(LEFT_PAGE) == 2u) {
            if (g_cockpit_alert_enabled != 0u)
                draw_radar_page_632fc(page);
            else
                highlight_widget_22e98(page);
        }
        draw_indicator_22f28((uint32_t)(int32_t)page);
    } else {
        highlight_widget_22e98(page);
    }
    leave_scroll_mode_c39ac();
    wave_image_region_233c4(page, EF_S16(DISPLAY_FLICKER));
}

/* 0x2310c, 316 bytes. Centre multifunction display. */
void draw_centre_display_2310c(int16_t page)
{
    if (display_flickers(1u)) {
        highlight_widget_22e98(page);
        return;
    }
    if (EF_U8(CENTRE_ENABLED) == 0u) {
        highlight_widget_22e98(page);
    } else {
        if (g_tactical_entry_retains_lock != 0u) {
            draw_designator_page(page);
        } else {
            switch (EF_U8(CENTRE_PAGE)) {
            case 1u:
                draw_marker_box_21e04(page);
                break;
            case 3u:
                draw_text_page(page, 0x1d);
                break;
            case 10u:
                render_table_entry_63d5c((uint32_t)(int32_t)page);
                break;
            case 11u:
                highlight_widget_22e98(page);
                if (g_tactical_compact_display != 0u)
                    draw_cockpit_moving_map(page);
                if (g_cockpit_map_centered != 0u)
                    draw_tactical_contact_display_3a3a8(page);
                break;
            default:
                highlight_widget_22e98(page);
                break;
            }
        }
        draw_indicator_22f28((uint32_t)(int32_t)page);
    }
    leave_scroll_mode_c39ac();
    wave_image_region_233c4(page, EF_S16(DISPLAY_FLICKER + 2u));
}

/* 0x2326c, 343 bytes. Right multifunction display; its text page (3)
 * never flickers. */
void draw_right_display_2326c(int16_t page)
{
    if (EF_U8(RIGHT_PAGE) != 3u && display_flickers(2u))
        return;
    if (EF_U8(RIGHT_ENABLED) == 0u) {
        highlight_widget_22e98(page);
    } else {
        switch (EF_U8(RIGHT_PAGE)) {
        case 1u: draw_marker_box_21e04(page); break;
        case 3u: draw_text_page(page, 0x2f); break;
        case 4u: draw_stores_page_1e7c0(page); break;
        case 5u: draw_cockpit_moving_map(page); break;
        case 7u:
            if (g_cockpit_radar_page_enabled != 0u)
                draw_radar_display_646d4(page);
            else
                highlight_widget_22e98(page);
            break;
        case 8u: draw_autopilot_panel_20b10((uint32_t)(int32_t)page); break;
        case 9u: draw_fuel_panel_21654((uint32_t)(int32_t)page); break;
        default: highlight_widget_22e98(page); break;
        }
        draw_indicator_22f28((uint32_t)(int32_t)page);
    }
    leave_scroll_mode_c39ac();
    if (EF_U8(RIGHT_PAGE) != 3u)
        wave_image_region_233c4(page, EF_S16(DISPLAY_FLICKER + 4u));
}

#define TICKER_TEXT          0x00197c50u /* bytes, the scrolling message */
#define TICKER_POSITION      0x0012289cu /* word, first shown character */
#define TICKER_REPEAT        0x001228a0u /* byte, restart when the text ran out */
#define TICKER_ENDED         0x00197de2u /* byte */
#define TICKER_REMAINDER     0x001228a8u /* word, ticks not yet scrolled */
#define TICKER_WINDOW        19
#define SPRITE_FONT_ID       0x001a6d02u /* word */
#define SPRITE_FONT_GLYPHS   0x001228acu /* signed byte per character & 0x3f */
#define PANEL_SCROLL_SHOWN   0x001f88f8u /* word, last scroll offset seen */
#define PANEL_SCROLL_SETTLE  0x001f88fcu /* byte, frames since it moved */
#define SCENE_DISPLAY_ENTRIES 0x00125ad0u /* 28-byte entries */
#define TACTICAL_PANEL_TAB   0x00128150u /* byte */
#define TACTICAL_MAP_OVERLAY 0x00197256u /* byte */
#define RADAR_PAGE_SHOWN     0x00122886u /* byte */
#define MAP_OVERLAY_WORD     0x00197246u /* word */

static ef_addr32 scene_display_entry(void)
{
    return SCENE_DISPLAY_ENTRIES + 28u * g_scene_control_code;
}

/* 0x15910, 137 bytes. Draw TEXT with the sprite font at (X, Y), four
 * pixels per character; spaces only advance and line breaks are
 * skipped. */
void draw_sprite_text_15910(int16_t x, int16_t y, ef_addr32 text)
{
    uint32_t font = lookup_id_b3f58(EF_S16(SPRITE_FONT_ID));
    int16_t i;

    for (i = 0;; ++i) {
        uint8_t ch = EF_U8(text + (uint32_t)(int32_t)i);
        int8_t glyph;

        if (ch == 0u)
            break;
        if (ch == ' ') {
            x = (int16_t)(x + 4);
            continue;
        }
        if (ch == '\r' || ch == '\n')
            continue;
        glyph = (int8_t)EF_U8(SPRITE_FONT_GLYPHS + (ch & 0x3fu));
        if (glyph == -1)
            continue;
        draw_table_sprite_cde00((uint32_t)(y + 2), (uint32_t)(x + 4),
                                (uint32_t)(int32_t)glyph, font);
        x = (int16_t)(x + 4);
    }
}

/* 0x151f4, 329 bytes. Scroll the message ticker: show the next 19
 * characters, advancing by the elapsed ticks (a quarter per tick, a
 * twentieth with control damping). When fewer remain the ticker ends,
 * or starts over when it repeats. */
void draw_message_ticker_151f4(void)
{
    uint8_t window[0x2c];
    int16_t position = EF_S16(TICKER_POSITION);
    int16_t length = 0;
    int32_t elapsed, step;

    while (length < TICKER_WINDOW) {
        uint8_t ch = EF_U8(TICKER_TEXT + (uint32_t)((int32_t)position + length));

        if (ch == 0u)
            break;
        window[length++] = ch;
    }
    window[length] = 0u;
    if (EF_U8(TICKER_TEXT + (uint32_t)((int32_t)position + length)) == 0u) {
        EF_U16(TICKER_POSITION) = (uint16_t)position;
        EF_U8(FULL_SCREEN_LATCHED) = 1u;
        if (EF_U8(TICKER_REPEAT) != 0u) {
            EF_U8(FULL_SCREEN_LATCHED) = 0u;
            EF_U16(TICKER_POSITION) = 0u;
            EF_U8(TICKER_ENDED) = 0u;
        }
        return;
    }

    elapsed = EF_S16(TICKER_REMAINDER) + (int32_t)g_simulation_tick_step;
    if (g_control_damping != 0u) {
        step = elapsed / 20;
        EF_U16(TICKER_REMAINDER) = (uint16_t)(elapsed - step * 20);
    } else {
        step = elapsed / 4;
        EF_U16(TICKER_REMAINDER) = (uint16_t)(elapsed - step * 4);
    }
    EF_U16(TICKER_POSITION) = (uint16_t)((int32_t)position + step);

    if (g_scene_control_code == 9u)
        draw_sprite_text_15910((int16_t)(EF_U16(PANEL_CLIP_B) + 0x7au),
                               (int16_t)(EF_U16(PANEL_CLIP_A) + 0x7au),
                               ef_guest_address(window));
    else
        draw_prop_text_15a14(6u, 0x7a, 0xb3, ef_guest_address(window));
}

/* 0x639e8, 383 bytes. Copy PANEL's image (centre and size from its
 * layout entry, texture from its text slot) into the screen rectangle
 * of half size HALF_W x HALF_H around (X, Y), scaled by the display
 * mode. */
void draw_panel_image_639e8(int16_t panel, int32_t x, int32_t y, int32_t half_w, int32_t half_h)
{
    ef_addr32 entry = PANEL_LAYOUTS + 10u * (uint32_t)(int32_t)panel;
    int16_t stream[17];
    uint16_t src_x, src_y, src_w, src_h;
    int32_t scale;

    if (get_text_slot_cd7f0((int8_t)EF_U8(entry + 8u)) == 0u)
        return;
    src_x = EF_U16(entry);
    src_y = EF_U16(entry + 2u);
    src_w = (uint16_t)(EF_S16(entry + 4u) >> 1);
    src_h = (uint16_t)(EF_S16(entry + 6u) >> 1);
    latch_values_ce328(0u, g_video_width - 1u, 0u, g_video_height - 1u);
    store_four_dwords_17cf9c(0u, g_video_width - 1u, 0u, g_video_height - 1u);

    half_h = (int16_t)half_h >> 1;
    half_w = (int16_t)half_w >> 1;
    scale = g_tactical_display_mode + 1;
    stream[0] = 4;
    stream[1] = (int16_t)(src_x - src_w);
    stream[2] = (int16_t)(src_y - src_h);
    stream[3] = (int16_t)(src_x + src_w);
    stream[4] = (int16_t)(src_y - src_h);
    stream[5] = (int16_t)(src_x + src_w);
    stream[6] = (int16_t)(src_y + src_h);
    stream[7] = (int16_t)(src_x - src_w);
    stream[8] = (int16_t)(src_y + src_h);
    stream[9] = (int16_t)((x - half_w) * scale);
    stream[10] = (int16_t)((y - half_h) * scale);
    stream[11] = (int16_t)((x + half_w) * scale);
    stream[12] = (int16_t)((y - half_h) * scale);
    stream[13] = (int16_t)((x + half_w) * scale);
    stream[14] = (int16_t)((y + half_h) * scale);
    stream[15] = (int16_t)((x - half_w) * scale);
    stream[16] = (int16_t)((y + half_h) * scale);
    g_renderer_texture_source = get_text_slot_cd7f0((int8_t)EF_U8(entry + 8u));
    render_texture_stream_c4c30(ef_guest_address(stream));
}

/* 0x6392c, 185 bytes. Over the tactical map: the radar page, the
 * contact display and the radar display, each drawn to its page and
 * copied to the screen. */
void draw_tactical_displays_6392c(void)
{
    select_panel_remap_c6dd0();
    if (EF_U8(RADAR_PAGE_SHOWN) != 0u) {
        draw_radar_page_632fc(10);
        draw_panel_image_639e8(10, 0x29, 0x96, 0x50, 0x3c);
    }
    if (g_cockpit_map_centered != 0u && EF_U8(TACTICAL_OVERLAY) != 0u &&
        EF_U16(MAP_OVERLAY_WORD) == 0u) {
        draw_tactical_contact_display_3a3a8(12);
        draw_panel_image_639e8(12, 0x117, 0x2f, 0x58, 0x42);
    }
    if (g_cockpit_radar_page_enabled != 0u && record_field_16_or_default(0u) != 0u) {
        draw_radar_display_646d4(11);
        draw_panel_image_639e8(11, 0x117, 0x96, 0x50, 0x3c);
    }
    select_world_remap_c6dac();
}

/* 0x7687c, 126 bytes. Clamp the panel scroll offset so the scene's
 * panel stays on screen; count down the settle frames after a move. */
void clamp_panel_scroll_7687c(void)
{
    int16_t offset = EF_S16(PANEL_CLIP_A);
    ef_addr32 entry = scene_display_entry();

    if (offset != EF_S16(PANEL_SCROLL_SHOWN)) {
        EF_U16(PANEL_SCROLL_SHOWN) = (uint16_t)offset;
        EF_U8(PANEL_SCROLL_SETTLE) = 3u;
    }
    if (EF_U8(PANEL_SCROLL_SETTLE) != 0u)
        EF_U8(PANEL_SCROLL_SETTLE) = (uint8_t)(EF_U8(PANEL_SCROLL_SETTLE) - 1u);
    if (offset < 0)
        offset = 0;
    if (EF_S16(entry + 0x16u) + offset > 0xc6)
        offset = (int16_t)(0xc6 - EF_S16(entry + 0x16u));
    EF_U16(PANEL_CLIP_A) = (uint16_t)offset;
}

/* 0x76908, 61 bytes. */
void scroll_scene_panel_76908(void)
{
    clamp_panel_scroll_7687c();
}

/* 0x76a20, 237 bytes. Outline the tab of the tactical panel twice
 * (shade 0xb, then shade 0xc in colour mode 0x80). */
void draw_panel_tab_76a20(void)
{
    uint16_t x = EF_U16(PANEL_CLIP_B), y = EF_U16(PANEL_CLIP_A);
    uint16_t stream[15];

    stream[0] = 0xbu;
    stream[1] = 0xfu;
    stream[2] = 6u;
    stream[3] = (uint16_t)(x + 0x56u);
    stream[4] = (uint16_t)(y + 8u);
    stream[5] = (uint16_t)(x + 0x5du);
    stream[6] = y;
    stream[7] = (uint16_t)(x + 0xe4u);
    stream[8] = y;
    stream[9] = (uint16_t)(x + 0xebu);
    stream[10] = (uint16_t)(y + 8u);
    stream[11] = (uint16_t)(x + 0xebu);
    stream[12] = (uint16_t)(y + 0x61u);
    stream[13] = (uint16_t)(x + 0x56u);
    stream[14] = (uint16_t)(y + 0x61u);
    render_index_stream_c4ccb(ef_guest_address(stream));
    stream[0] = 0xcu;
    stream[1] = 0x80u;
    render_index_stream_c4ccb(ef_guest_address(stream));
}

/* 0x58f1c, 34 bytes. Scene display hook of the tactical panel. */
void draw_tactical_panel_58f1c(void)
{
    if (EF_U8(TACTICAL_PANEL_TAB) != 0u)
        draw_panel_tab_76a20();
    draw_tactical_map_5951c(1u);
    scroll_scene_panel_76908();
    draw_label_entries_150d4();
}

/* 0x58f40, 14 bytes. Scene display hook of the record list. */
void draw_record_panel_58f40(void)
{
    if (g_ui_record_head != 0u)
        scroll_scene_panel_76908();
}

/* 0x58f50, 83 bytes. Scene display hook of the full tactical map. */
void draw_full_tactical_map_58f50(void)
{
    if (EF_U8(TACTICAL_ACTIVE) == 0u)
        return;
    draw_tactical_map_5951c(0u);
    if (EF_U8(TACTICAL_MAP_OVERLAY) != 0u && g_scene_transition_flags == 0u)
        draw_tactical_displays_6392c();
    if (EF_U8(FULL_SCREEN_LATCHED) == 0u) {
        store_four_dwords_17cf9c(0u, g_video_width - 1u, 0u, g_video_height - 1u);
        draw_message_ticker_151f4();
    }
}

/* 0x58fa4, 909 bytes. Scene display hook of the cockpit view: draw the
 * tactical overlay, then either one display growing to full screen
 * (g_scene_transition_flags 1, 2, 4, 8, 0x10, 0x20) or all of them. A
 * mouse click during the normal view starts the last transition again. */
void draw_cockpit_panels_58fa4(void)
{
    uint16_t clip_a, clip_b;
    uint8_t transition;

    EF_U32(PANELS_DRAWING) = 1u;
    if (EF_U8(TACTICAL_ACTIVE) != 0u) {
        if (EF_U8(TACTICAL_OVERLAY) != 0u && g_scene_transition_flags == 0u)
            draw_tactical_displays_6392c();
        if (step_view_transition_913dc(0xffu, 2u) == 0u)
            draw_tactical_map_5951c(1u);
        if (EF_U8(FULL_SCREEN_LATCHED) == 0u) {
            store_four_dwords_17cf9c(0u, g_video_width - 1u, 0u, g_video_height - 1u);
            draw_message_ticker_151f4();
        }
    }
    clip_a = EF_U16(PANEL_CLIP_A);
    clip_b = EF_U16(PANEL_CLIP_B);
    EF_U16(PANEL_CLIP_A) = 0u;
    EF_U16(PANEL_CLIP_B) = 0u;
    select_panel_remap_c6dd0();

    transition = g_scene_transition_flags;
    if (transition != 0u) {
        EF_U16(LAST_TRANSITION) = (uint16_t)(int16_t)(int8_t)transition;
        switch (transition) {
        case 0x01u:
            draw_left_display_2301c(5);
            if (step_view_transition_913dc(0u, 0u) == 0u) {
                select_panel_remap_c6dd0();
                draw_zoomed_display_636e8(0);
            }
            break;
        case 0x02u:
            draw_centre_display_2310c(6);
            if (step_view_transition_913dc(1u, 0u) == 0u) {
                select_panel_remap_c6dd0();
                draw_zoomed_display_636e8(1);
            }
            break;
        case 0x04u:
            draw_right_display_2326c(7);
            if (step_view_transition_913dc(2u, 0u) == 0u) {
                select_panel_remap_c6dd0();
                draw_zoomed_display_636e8(2);
            }
            break;
        case 0x08u:
            draw_label_entries_150d4();
            if (step_view_transition_913dc(3u, 0u) == 0u)
                draw_display_cursor_12318(3);
            break;
        case 0x10u:
            draw_label_entries_150d4();
            draw_visual_contacts_6423c(3);
            draw_target_camera_2206c(3);
            if (step_view_transition_913dc(4u, 0u) == 0u)
                draw_display_cursor_12318(4);
            break;
        case 0x20u:
            draw_instrument_row();
            if (step_view_transition_913dc(5u, 0u) == 0u)
                draw_display_cursor_12318(5);
            break;
        default:
            break;
        }
    } else {
        if (step_view_transition_913dc(0xffu, 2u) == 0u && (mouse_read_buttons_ce064() & 3u) != 0u)
            g_scene_transition_flags = EF_U8(LAST_TRANSITION);
        if (step_view_transition_913dc(0xffu, 1u) != 0u)
            refresh_all_event_slots();
        draw_label_entries_150d4();
        draw_left_display_2301c(0);
        draw_centre_display_2310c(1);
        draw_right_display_2326c(2);
        draw_visual_contacts_6423c(3);
        draw_target_camera_2206c(3);
        draw_instrument_row();
    }

    EF_U16(PANEL_CLIP_A) = clip_a;
    EF_U16(PANEL_CLIP_B) = clip_b;
    select_world_remap_c6dac();
    EF_U32(PANELS_DRAWING) = 0u;
}
