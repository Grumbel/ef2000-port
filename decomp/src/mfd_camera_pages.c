/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The two cockpit display pages that show the world through a camera: the
 * laser designator (TIALD) and the seeker of a missile. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#ifndef EF_DECOMP_NATIVE
extern ef_addr32 g_active_entry_block;
extern uint8_t g_radar_zoom;
#endif

enum {
    PICTURE_WIDTH = 0x100,
    PICTURE_HEIGHT = 0xc0,
    PALETTE_ENTRIES = 0x100,
    GREY_BASE = 0x60,
    GREY_SPAN = 0x10,
    GREY_FULL_SCALE = 0xc0,
    ENTRY_SLEW_X = 0x26,             /* dwords in g_active_entry_block */
    ENTRY_SLEW_Y = 0x2a,
    ENTRY_CAMERA = 0x22,
    CAMERA_WHITE_HOT = 2,
    CAMERA_BLACK_HOT = 3,
    KEY_SLEW = 0x36,                 /* held together with one of these */
    KEY_DOWN = 0x71,
    KEY_LEFT = 0x75,
    KEY_RIGHT = 0x78,
    KEY_UP = 0x79,
    SEEKER_KEY_STEP = 100,
    SEEKER_LIMIT = 0x1554,           /* 30 degrees */
    SEEKER_VIEW_CODE = 0x32,
    SEEKER_RANGE = 0x500000,
    LOCK_DISTANCE = 3,
    DRIFT_MASK = 0x1f,
    RANGE_UNIT = 0x2aa,
    SYMBOL_COLOUR = 0x0f,
    LOCK_COLOUR = 0x0c
};

typedef struct {
    int16_t x, y, width, height;     /* of the box */
    int32_t left, right, top, bottom;
} camera_page;

static int camera_keys_enabled(int16_t page)
{
    return g_map_display_boxes[page].overlays != 0;
}

/* Draw into the picture of PAGE, if it has one: its address, or 0 when the
 * picture is missing. */
static int open_picture(int16_t page, ef_addr32 *picture)
{
    int8_t slot = g_map_display_boxes[page].background_slot;

    if (slot == -1)
        return 1;
    *picture = get_text_slot_cd7f0(slot);
    if (*picture == 0)
        return 0;
    enter_scroll_mode_c39f0(*picture, PICTURE_WIDTH, PICTURE_HEIGHT);
    return 1;
}

static void read_camera_page(camera_page *view, int16_t page)
{
    const map_display_box *box = &g_map_display_boxes[page];

    view->x = box->x;
    view->y = box->y;
    view->width = box->width;
    view->height = box->height;
    view->left = view->x - (view->width >> 1);
    view->right = view->x + (view->width >> 1);
    view->top = view->y - (view->height >> 1);
    view->bottom = view->y + (view->height >> 1);
}

static void set_camera_viewport(const camera_page *view)
{
    set_view_origin_dc21c((uint32_t)view->bottom, (uint32_t)view->right, (uint32_t)(int32_t)view->y,
                          (uint32_t)(int32_t)view->x);
    guest_fn_dc71b_x((uint32_t)(int32_t)view->y, (uint32_t)view->bottom, (uint32_t)view->top,
                     (uint32_t)view->right, (uint32_t)view->left);
    latch_values_ce328((uint32_t)view->left, (uint32_t)view->right, (uint32_t)view->top,
                       (uint32_t)view->bottom);
    store_four_dwords_17cf9c((uint32_t)view->left, (uint32_t)view->right, (uint32_t)view->top,
                             (uint32_t)view->bottom);
}

/* 0x1c0e8, 66 bytes. Slew the laser designator with the held keys. */
void slew_designator_by_keys(void)
{
    ef_addr32 entry = g_active_entry_block;

    if (g_keyboard_held_keys[KEY_SLEW] == 0)
        return;
    if (g_keyboard_held_keys[KEY_LEFT] != 0)
        EF_S32(entry + ENTRY_SLEW_X) -= 1;
    if (g_keyboard_held_keys[KEY_RIGHT] != 0)
        EF_S32(entry + ENTRY_SLEW_X) += 1;
    if (g_keyboard_held_keys[KEY_UP] != 0)
        EF_S32(entry + ENTRY_SLEW_Y) -= 1;
    if (g_keyboard_held_keys[KEY_DOWN] != 0)
        EF_S32(entry + ENTRY_SLEW_Y) += 1;
}

/* 0x1c12c, 62 bytes. Turn the angle words PITCH and YAW with the held keys. */
void slew_angles_by_keys(ef_addr32 pitch, ef_addr32 yaw)
{
    if (g_keyboard_held_keys[KEY_SLEW] == 0)
        return;
    if (g_keyboard_held_keys[KEY_LEFT] != 0)
        EF_U16(yaw) -= SEEKER_KEY_STEP;
    if (g_keyboard_held_keys[KEY_RIGHT] != 0)
        EF_U16(yaw) += SEEKER_KEY_STEP;
    if (g_keyboard_held_keys[KEY_UP] != 0)
        EF_U16(pitch) -= SEEKER_KEY_STEP;
    if (g_keyboard_held_keys[KEY_DOWN] != 0)
        EF_U16(pitch) += SEEKER_KEY_STEP;
}

/* ORIGINAL BUG: the levels and the area are worked out once, for the first
 * page and palette, and kept. */
static void prepare_thermal_picture(int16_t x, int16_t y, int16_t width, int16_t height)
{
    int32_t i;

    g_thermal_picture_ready = 1;
    for (i = 0; i < PALETTE_ENTRIES; i++) {
        const uint8_t *colour = &g_frame_palette[3 * i];
        int32_t sum = (int8_t)colour[0] + (int8_t)colour[1] + (int8_t)colour[2];

        g_thermal_levels[i] = (uint8_t)(sum * GREY_SPAN / GREY_FULL_SCALE + GREY_BASE);
    }
    g_thermal_left = (int16_t)(x - (width >> 1));
    g_thermal_right = (int16_t)(x + (width >> 1));
    g_thermal_top = (int16_t)(y - (height >> 1));
    g_thermal_bottom = (int16_t)(y + (height >> 1));
}

/* 0x1ef34, 402 bytes. Turn the picture grey for the two thermal cameras. */
void apply_thermal_camera(int16_t x, int16_t y, int16_t width, int16_t height, ef_addr32 picture)
{
    uint32_t camera;
    int32_t row, column;

    if (g_thermal_picture_ready == 0)
        prepare_thermal_picture(x, y, width, height);
    camera = (EF_U32(g_active_entry_block + ENTRY_CAMERA) >> 2) & 3u;
    if (camera != CAMERA_WHITE_HOT && camera != CAMERA_BLACK_HOT)
        return;
    for (row = g_thermal_top; row < g_thermal_bottom; row++) {
        uint8_t *pixel = (uint8_t *)ef_guest_memory_ptr(
            picture + (uint32_t)(row * PICTURE_WIDTH + g_thermal_left));

        for (column = 0; column < width; column++) {
            uint8_t level = g_thermal_levels[pixel[column]];

            if (camera == CAMERA_BLACK_HOT)
                level = (uint8_t)(GREY_BASE + (GREY_BASE + GREY_SPAN - level));
            pixel[column] = level;
        }
    }
}

/* 0x1ece0, 593 bytes. Page of the laser designator. */
void draw_designator_page(int16_t page)
{
    camera_page view;
    ef_addr32 picture = 0;
    int32_t x, y, z;

    read_camera_page(&view, page);
    if (!open_picture(page, &picture))
        return;
    select_world_remap_c6dac();
    update_view_scale_dc314();
    set_camera_viewport(&view);
    fill_rect_ceccc(3u, view.left, view.top, view.right, view.bottom);
    if (camera_keys_enabled(page))
        slew_designator_by_keys();
    run_state_handler_84678();
    fill_rect_clipped_cec00(0xe0u, view.left, view.top, view.right, view.bottom);
    reset_view_c4105();
    x = g_tactical_view_origin[0] >> 8;
    y = g_tactical_view_origin[1] >> 8;
    z = g_tactical_view_origin[2] >> 8;
    if (g_scene_gate_enabled != 0 && g_scene_gate_target_packed >> 16 >= g_scene_gate_limit)
        draw_tile_window_7ac74(g_ceiling_scenery, x, (uint32_t)y, z,
                               (uint32_t)((g_scene_gate_target_packed >> 16) + g_ceiling_offset));
    else
        draw_tile_window_7ac74(g_scene_metric_ref_packed >> 16, x, (uint32_t)y, z, 0u);
    age_effect_nodes_288c8();
    play_queued_effects_1d474();
    draw_placed_pages();
    renderer_finish_queue_c4167();
    apply_thermal_camera(view.x, view.y, view.width, view.height, picture);
    draw_designator_symbols(view.x, view.y);
    if (camera_keys_enabled(page))
        label_box_5fc80((uint32_t)(int32_t)page);
    leave_scroll_mode_c39ac();
}

static int16_t clamp_word(int16_t value, int32_t low, int32_t high)
{
    if (value > high)
        value = (int16_t)high;
    if (value < low)
        value = (int16_t)low;
    return value;
}

static void place_seeker_camera(void)
{
    g_scene_input_triplet.x = (int32_t)((uint32_t)g_player_x << 16);
    g_scene_input_triplet.y = (int32_t)((uint32_t)g_player_height << 16);
    g_scene_input_triplet.z = (int32_t)((uint32_t)g_player_y << 16);
    g_scene_input_high.x = (int16_t)(g_scene_input_triplet.x >> 16);
    g_scene_input_high.y = (int16_t)(g_scene_input_triplet.y >> 16);
    g_scene_input_high.z = (int16_t)(g_scene_input_triplet.z >> 16);
    guest_fn_c4654((uint32_t)-g_palette_index_y, (uint32_t)-(g_tactical_view_yaw + g_seeker_yaw),
                   (uint32_t)-(g_palette_index_x + g_seeker_pitch));
}

/* The terrain is only drawn on the zoomed page. */
static void draw_seeker_terrain(void)
{
    int32_t scenery = g_scene_metric_ref_packed >> 16;
    uint32_t offset = 0;

    if (g_scene_gate_enabled != 0) {
        if (g_scene_gate_target_packed >> 16 < g_scene_gate_limit) {
            set_global_39310(0);
        } else {
            set_global_39310(2);
            scenery = g_ceiling_scenery;
            offset = (uint32_t)(g_ceiling_offset + (g_scene_gate_target_packed >> 16));
        }
    }
    draw_tile_window_7ac74(scenery, (int32_t)g_scene_query_pair[0], (uint32_t)g_scene_gate_limit,
                           (int32_t)g_scene_query_pair[1], offset);
}

static void draw_seeker_scene(int with_terrain)
{
    ef_addr32 query_x = g_scene_query_pair[0];
    ef_addr32 query_z = g_scene_query_pair[1];
    int32_t gate_limit = g_scene_gate_limit;
    uint8_t view_code;

    g_scene_query_pair[0] = (ef_addr32)g_player_x;
    g_scene_gate_limit = g_player_height;
    g_scene_query_pair[1] = (ef_addr32)g_player_y;
    reset_view_c4105();
    if (with_terrain)
        draw_seeker_terrain();
    view_code = g_scene_control_code;
    g_scene_control_code = SEEKER_VIEW_CODE;
    draw_effects_at_camera_8bb18();
    g_scene_control_code = view_code;
    visit_all_scene_nodes();
    draw_nearby_entries_87fe4();
    age_effect_nodes_288c8();
    play_queued_effects_1d474();
    draw_placed_pages();
    renderer_finish_queue_c4167();
    g_scene_query_pair[0] = query_x;
    g_scene_gate_limit = gate_limit;
    g_scene_query_pair[1] = query_z;
}

/* Move the seeker cross to the target and lock on once it is there. False
 * when there is no target in view. */
static int follow_seeker_target(ef_addr32 unit)
{
    ef_addr32 target = g_seeker_target;
    int16_t point[2];
    int16_t dx, dy;

    if (target == 0 ||
        (int32_t)abs_a28f2(EF_S32(g_seeker_candidate) - EF_S32(unit)) >= SEEKER_RANGE ||
        (int32_t)abs_a28f2(EF_S32(g_seeker_candidate + 8u) - EF_S32(unit + 8u)) >= SEEKER_RANGE ||
        project_fixedpoint_pair_from_stack((uint32_t)(int32_t)(int16_t)(EF_S32(target + 8u) >> 8),
                                           (uint32_t)(int32_t)(int16_t)(EF_S32(target + 4u) >> 8),
                                           (uint32_t)(int32_t)(int16_t)(EF_S32(target) >> 8),
                                           ef_guest_address(point)) == 0)
        return 0;
    if (point[0] == g_seeker_cursor_x && point[1] == g_seeker_cursor_y) {
        g_seeker_lock = target;
        return 1;
    }
    if ((int32_t)abs_a28f2(point[0] - g_seeker_cursor_x) <= LOCK_DISTANCE &&
        (int32_t)abs_a28f2(point[1] - g_seeker_cursor_y) <= LOCK_DISTANCE)
        g_seeker_lock = target;
    /* ORIGINAL BUG: only moves to the right and down are gradual. */
    dx = (int16_t)(point[0] - g_seeker_cursor_x);
    dy = (int16_t)(point[1] - g_seeker_cursor_y);
    if (dx >= 8)
        dx /= 8;
    if (dy >= 8)
        dy /= 8;
    g_seeker_cursor_x = (int16_t)(g_seeker_cursor_x + dx);
    g_seeker_cursor_y = (int16_t)(g_seeker_cursor_y + dy);
    return 1;
}

static void draw_lock_text(const camera_page *view)
{
    char buffer[24];
    ef_addr32 text = ef_guest_address(buffer);

    guest_sprintf_a4342(text, ef_guest_address(g_seeker_lock_text));
    draw_formatted_text_mode_48bb0(
        LOCK_COLOUR, 1u, (int16_t)(view->right - 2 - (int16_t)formatted_text_width_48c34(1u, text)),
        (int16_t)(view->top + 0x0e), text);
}

/* A box around the cursor with lines to the edges of the page. */
static void draw_seeker_cross(const camera_page *view)
{
    int32_t x = g_seeker_cursor_x, y = g_seeker_cursor_y;

    draw_tactical_line(y, x - 5, y, view->left, SYMBOL_COLOUR);
    draw_tactical_line(y, x + 5, y, view->right, SYMBOL_COLOUR);
    draw_tactical_line(y - 5, x, view->top, x, SYMBOL_COLOUR);
    draw_tactical_line(y + 5, x, view->bottom, x, SYMBOL_COLOUR);
    draw_tactical_line(y - 5, x + 5, y - 5, x - 5, SYMBOL_COLOUR);
    draw_tactical_line(y + 5, x + 5, y + 5, x - 5, SYMBOL_COLOUR);
    draw_tactical_line(y + 5, x - 5, y - 5, x - 5, SYMBOL_COLOUR);
    draw_tactical_line(y + 5, x + 5, y - 5, x + 5, SYMBOL_COLOUR);
}

static void draw_scale_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{
    g_tactical_pending_line.color = SYMBOL_COLOUR;
    g_tactical_pending_line.x0 = (int16_t)x0;
    g_tactical_pending_line.y0 = (int16_t)y0;
    g_tactical_pending_line.x1 = (int16_t)x1;
    g_tactical_pending_line.y1 = (int16_t)y1;
    forward_record_cf78c();
}

/* Scales of the seeker's yaw and pitch, with a pointer each. */
static void draw_seeker_scales(const camera_page *view)
{
    int32_t reach = view->width >> 2;
    int32_t left = view->left, bottom = view->bottom;
    int32_t mark;

    draw_scale_line(view->x - reach, bottom - 2, view->x + reach, bottom - 2);
    draw_scale_line(view->x - reach, bottom - 2, view->x - reach, bottom - 4);
    draw_scale_line(view->x, bottom - 2, view->x, bottom - 4);
    draw_scale_line(view->x + reach, bottom - 2, view->x + reach, bottom - 4);
    mark = g_seeker_yaw * reach / SEEKER_LIMIT + view->x;
    draw_tactical_line(bottom - 9, mark - 3, bottom - 6, mark, SYMBOL_COLOUR);
    draw_tactical_line(bottom - 9, mark + 3, bottom - 6, mark, SYMBOL_COLOUR);

    reach = view->height >> 2;
    draw_scale_line(left + 2, view->y - reach, left + 2, view->y + reach);
    draw_scale_line(left + 4, view->y - reach, left + 2, view->y - reach);
    draw_scale_line(left + 4, view->y, left + 2, view->y);
    draw_scale_line(left + 4, view->y + reach, left + 2, view->y + reach);
    mark = g_seeker_pitch * reach / SEEKER_LIMIT + view->y;
    draw_tactical_line(mark - 3, left + 9, mark, left + 6, SYMBOL_COLOUR);
    draw_tactical_line(mark + 3, left + 9, mark, left + 6, SYMBOL_COLOUR);
}

static void draw_seeker_range(const camera_page *view)
{
    char buffer[24];
    ef_addr32 text = ef_guest_address(buffer);
    int16_t row = (int16_t)(view->bottom - 8);

    guest_sprintf_a4342(text, ef_guest_address(g_seeker_range_format),
                        g_target_range / RANGE_UNIT);
    draw_formatted_text_mode_48bb0(SYMBOL_COLOUR, 1u, (int16_t)(view->left + 2), row, text);
    if (g_target_range > g_weapon_reach)
        return;
    guest_sprintf_a4342(text, ef_guest_address(g_seeker_in_range_text));
    draw_formatted_text_mode_48bb0(
        SYMBOL_COLOUR, 1u,
        (int16_t)(view->right - 2 - (int16_t)formatted_text_width_48c34(1u, text)), row, text);
}

/* 0x222d0, 3013 bytes. Page of the missile seeker. */
void draw_seeker_page(int16_t page)
{
    camera_page view;
    ef_addr32 picture = 0;
    ef_addr32 unit = lookup_filtered_indexed_object(g_watched_unit);
    int zoomed = camera_keys_enabled(page);

    read_camera_page(&view, page);
    if (unit == 0 || !open_picture(page, &picture))
        return;
    if (zoomed)
        slew_angles_by_keys(ef_guest_address(&g_seeker_pitch), ef_guest_address(&g_seeker_yaw));
    g_seeker_pitch = clamp_word(g_seeker_pitch, -SEEKER_LIMIT, SEEKER_LIMIT);
    g_seeker_yaw = clamp_word(g_seeker_yaw, -SEEKER_LIMIT, SEEKER_LIMIT);
    update_view_scale_dc314();
    if (g_radar_zoom != 0)
        guest_fn_dc334_s(2u, 2u);
    set_camera_viewport(&view);
    if (zoomed)
        select_view_angles_91afc(
            (uint32_t)(int32_t)(int16_t)-(g_palette_index_x + g_seeker_pitch),
            (uint32_t)(int32_t)(int16_t)-g_palette_index_y);
    else
        fill_rect_ceccc(0x66u, view.left, view.top, view.right, view.bottom);
    place_seeker_camera();
    draw_seeker_scene(zoomed);

    update_seeker_target(page);
    g_seeker_lock = 0;
    if (!follow_seeker_target(unit)) {
        g_seeker_cursor_x = (int16_t)(g_seeker_cursor_x + (EF_U8(unit + 4u) & DRIFT_MASK));
        g_seeker_cursor_y = (int16_t)(g_seeker_cursor_y + (EF_U8(unit) & DRIFT_MASK));
    }
    g_seeker_cursor_x = clamp_word(g_seeker_cursor_x, view.left, view.right);
    g_seeker_cursor_y = clamp_word(g_seeker_cursor_y, view.top, view.bottom);
    if (g_seeker_lock != 0)
        draw_lock_text(&view);
    draw_seeker_cross(&view);
    if (zoomed) {
        draw_seeker_scales(&view);
        if (g_tactical_selected_object != 0 && g_seeker_lock != 0)
            draw_seeker_range(&view);
        label_box_5fc80((uint32_t)(int32_t)page);
    }
    leave_scroll_mode_c39ac();
}
