/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* In-flight map page (keypad `.`): the theatre map with the watched group's
 * route, the air groups and the ground sites. While 0x122c52 is set it is a
 * placement tool as well: the mouse moves the player over the map, with a
 * magnifier and a view from above beside it. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/spatial.h"
#include "ef_structs/world_grid.h"

enum {
    MAP_FILE_COUNT = 5,
    MAP_FILE_SIZE = 25,
    MAP_FILE_ERROR = 0x00182638,     /* "Could not find map file %s" */
    MAP_POSITION_FORMAT = 0x00182654, /* "EX:%hd Y:%hd" */
    MAP_LEFT = 0x80,                 /* screen column of map cell 0 */
    MAP_CELLS = 400,
    MAP_CELL_SHIFT = 11,
    MAP_CELL_UNITS = 0x800,
    MAP_LIMIT = 0xc7800,

    CIRCLE_POINTS = 20,
    WATCHED_COLOUR = 2,
    OTHER_COLOUR = 12,
    SITE_ROUTE_TAG = 6,
    NO_GROUP = 0xff,

    SITE_ROW_SIZE = 0x45,
    SITE_X = 0x07,
    SITE_Y = 0x0f,
    SITE_LINK = 0x16,
    SITE_ID = 0x1d,
    LINK_NEXT = 0x15,

    KEY_ESCAPE = 0x01,
    KEY_I = 0x17,
    KEY_CONTROL = 0x1d,
    KEY_RIGHT_SHIFT = 0x36,
    KEY_KEYPAD_PERIOD = 0x53,
    KEY_HEIGHT_DOWN = 0x71,
    KEY_HEIGHT_UP = 0x79
};

#define METRES_PER_UNIT 2.4384
#define UNITS_PER_METRE 0.4101049868766404
#define CELLS_PER_UNIT 0.00048828125

static void set_map_clip(int32_t left, int32_t right, int32_t top, int32_t bottom)
{
    latch_values_ce328((uint32_t)left, (uint32_t)right, (uint32_t)top, (uint32_t)bottom);
    store_four_dwords_17cf9c((uint32_t)left, (uint32_t)right, (uint32_t)top, (uint32_t)bottom);
}

static void clip_to_map(void)
{
    set_map_clip(0x7c, 0x20e, 2, 0x18e);
}

static void clip_to_screen(void)
{
    set_map_clip(0, (int32_t)g_video_width - 1, 0, (int32_t)g_video_height - 1);
}

/* 0x2e950, 117 bytes. Points of a circle with a radius of five pixels. */
void build_map_circle(void)
{
    int16_t i;

    g_map_circle_ready = 1;
    for (i = 0; i < CIRCLE_POINTS; i++) {
        int32_t angle = ((i * 0xffff / CIRCLE_POINTS) & 0xffff) >> 3;

        g_map_circle[i].x = (int16_t)((g_sine_table[angle] * 5) >> 15);
        g_map_circle[i].y = (int16_t)(-(g_tactical_cosine_table[angle] * 5) >> 15);
    }
}

/* 0x2e9c8, 251 bytes. Draw the player at map column X and row Y: a circle
 * with a pointer in the direction of the view. */
void draw_map_player(uint8_t colour, int32_t x, int32_t y)
{
    ef_spatial_slot tip;
    int16_t i;

    if (g_map_circle_ready == 0)
        build_map_circle();
    x += MAP_LEFT;
    for (i = 0; i < CIRCLE_POINTS - 1; i++)
        draw_tactical_line(g_map_circle[i + 1].y + y, g_map_circle[i + 1].x + x,
                           g_map_circle[i].y + y, g_map_circle[i].x + x, colour);
    draw_tactical_line(g_map_circle[0].y + y, g_map_circle[0].x + x,
                       g_map_circle[CIRCLE_POINTS - 1].y + y,
                       g_map_circle[CIRCLE_POINTS - 1].x + x, colour);
    plot_byte_clipped(colour, x, y);
    load_sincos_dc7bc((uint16_t)g_view_heading);
    rotate_point_dc7e4(ef_guest_address(&tip), 0, -5);
    draw_tactical_line(tip.y * 2 + y, tip.x * 2 + x, tip.y + y, tip.x + x, colour);
}

/* 0x2eac4, 278 bytes. Magnify the map around the player ten times in the
 * top left corner. The cross takes the colour of the last pixel, -1 when
 * that lies outside the clip window. */
void draw_map_magnifier(void)
{
    int16_t center_x = (int16_t)(g_player_x / MAP_CELL_UNITS);
    int16_t center_y = (int16_t)((MAP_CELLS - 1 - g_player_y / MAP_CELL_UNITS) % MAP_CELLS);
    int16_t colour = 0;
    int16_t row;
    int16_t column;

    for (row = -50; row < 50; row++) {
        for (column = -50; column < 50; column++) {
            colour = (int16_t)read_plane_pixel_dec4c((int16_t)(column / 10 + center_x),
                                                     (int16_t)(row / 10 + center_y));
            plot_byte(colour == -1 ? 0 : (uint8_t)colour, (uint32_t)(column + 50),
                      (uint32_t)(row + 50));
        }
    }
    draw_tactical_line(50, 10, 50, 49, (uint32_t)(int32_t)colour);
    draw_tactical_line(50, 90, 50, 51, (uint32_t)(int32_t)colour);
    draw_tactical_line(10, 50, 49, 50, (uint32_t)(int32_t)colour);
    draw_tactical_line(90, 50, 51, 50, (uint32_t)(int32_t)colour);
}

/* 0x2ebdc, 522 bytes. Draw the terrain below the player in a square at the
 * top right. Two keys change the height of the view. */
void draw_map_view_from_above(void)
{
    int16_t center_x = 0x208;
    int16_t center_y = 0x6e;
    int32_t left = center_x - 100;
    int32_t right = center_x + 100;
    int32_t top = center_y - 100;
    int32_t bottom = center_y + 100;

    if (g_keyboard_held_keys[KEY_HEIGHT_UP] != 0)
        g_map_view_height += 50;
    if (g_keyboard_held_keys[KEY_HEIGHT_DOWN] != 0)
        g_map_view_height -= 50;
    fill_rect_ceccc(0, left, top, right, bottom);
    set_map_clip(left, right, top, bottom);
    begin_render_queue();
    set_view_origin_dc21c((uint32_t)bottom, (uint32_t)right, (uint32_t)center_y,
                          (uint32_t)center_x);
    use_default_view_scale();
    guest_fn_dc71b_x((uint32_t)center_y, (uint32_t)bottom, (uint32_t)top, (uint32_t)right,
                     (uint32_t)left);
    g_scene_input_triplet.x = (int32_t)((uint32_t)g_player_x << 16);
    g_scene_input_triplet.y = (int32_t)((uint32_t)g_map_view_height << 16);
    g_scene_input_triplet.z = (int32_t)((uint32_t)g_player_y << 16);
    g_scene_input_high.x = (int16_t)(g_scene_input_triplet.x >> 16);
    g_scene_input_high.y = (int16_t)(g_scene_input_triplet.y >> 16);
    g_scene_input_high.z = (int16_t)(g_scene_input_triplet.z >> 16);
    set_view_angles(0, 0, 0xc000);
    draw_tile_window_7ac74(0, g_player_x, (uint32_t)g_map_view_height, g_player_y, 0);
    fill_rect_ceccc(0xe0, left, top, right, bottom);
    if (g_map_view_ready != 0)
        renderer_finish_queue_c4167();
    draw_tactical_line(center_y, center_x - 40, center_y, center_x - 1, 15);
    draw_tactical_line(center_y, center_x + 40, center_y, center_x + 1, 15);
    draw_tactical_line(center_y - 40, center_x, center_y - 1, center_x, 15);
    draw_tactical_line(center_y + 40, center_x, center_y + 1, center_x, 15);
    clip_to_screen();
}

static uint32_t map_marker_colour(uint16_t id)
{
    return id == g_watched_side ? WATCHED_COLOUR : OTHER_COLOUR;
}

/* 0x2ede8, 240 bytes. Mark every air group with a square. */
void draw_map_groups(void)
{
    int16_t i;

    for (i = 0; i < g_flight_count; i++) {
        const ef_flight_group *group;
        int16_t x;
        int16_t y;

        if (i == NO_GROUP)
            continue;
        group = EF_FLIGHT_GROUP(i);
        x = (int16_t)(int32_t)truncate_9d72c(group->position[1] * UNITS_PER_METRE * CELLS_PER_UNIT);
        x = (int16_t)(x + MAP_LEFT);
        y = (int16_t)(int32_t)truncate_9d72c(
            399.0 - group->position[0] * UNITS_PER_METRE * CELLS_PER_UNIT);
        fill_rect_clipped_cec00(map_marker_colour((uint16_t)group->side),
                                x - 1, y - 1, x + 1, y + 1);
    }
}

/* 0x2eed8, 360 bytes. Mark every ground site: with a cross, or in the
 * placement tool with a square and the route through its links.
 * ORIGINAL BUG: the route's rows subtract before the shift, so they all
 * land above the map. */
void draw_map_sites(uint8_t with_routes)
{
    int16_t i;

    for (i = 0; i < g_map_row_count; i++) {
        ef_addr32 site;
        uint32_t colour;
        int16_t x;
        int16_t y;

        if (with_routes != 0) {
            ef_addr32 link = resolve_link_pointer(
                EF_S16(g_ground_sites + (uint32_t)(i * SITE_ROW_SIZE) + SITE_LINK), 0);

            reset_spatial_slot_count();
            while (link != 0) {
                append_spatial_slot((int16_t)((EF_S32(link) >> MAP_CELL_SHIFT) + MAP_LEFT),
                                    (int16_t)((MAP_CELLS - 1 - EF_S32(link + 8u)) >>
                                              MAP_CELL_SHIFT),
                                    SITE_ROUTE_TAG);
                link = EF_U32(link + LINK_NEXT);
            }
            draw_spatial_route_26424(0, 0);
        }

        site = g_ground_sites + (uint32_t)(i * SITE_ROW_SIZE);
        colour = map_marker_colour(EF_U16(site + SITE_ID));
        x = (int16_t)((EF_S32(site + SITE_X) >> MAP_CELL_SHIFT) + MAP_LEFT);
        y = (int16_t)(MAP_CELLS - 1 - (EF_S32(site + SITE_Y) >> MAP_CELL_SHIFT));
        if (with_routes == 0) {
            draw_tactical_line(y, x + 2, y, x - 2, colour);
            draw_tactical_line(y + 2, x, y - 2, x, colour);
        } else if (EF_U8(site) == 1) {
            fill_rect_clipped_cec00(colour, x - 1, y - 1, x + 1, y + 1);
        } else {
            fill_rect_clipped_cec00(colour, x, y, x + 1, y + 1);
        }
    }
}

/* Route of the watched unit's group, with numbered markers. */
static void collect_watched_route(ef_addr32 object)
{
    int16_t i;

    reset_spatial_slot_count();
    g_spatial_label_mode = 2;
    if (object == 0)
        return;
    for (i = 0; ; i++) {
        const ef_flight_group *group = EF_FLIGHT_GROUP(EF_S16(object + 0x28u));
        const ef_flight_group *active;
        int32_t point[2];
        int16_t x;
        int16_t y;

        if (i >= (int16_t)group->waypoint_count)
            return;
        waypoint_position_84e3c(ef_guest_address(point), (uint32_t)(int32_t)g_watched_unit,
                               (uint8_t)i);
        x = (int16_t)((point[0] >> MAP_CELL_SHIFT) + MAP_LEFT);
        y = (int16_t)(MAP_CELLS - 1 - (point[1] >> MAP_CELL_SHIFT));
        active = EF_FLIGHT_GROUP(g_active_group);
        append_spatial_slot(x, y, EF_U8(active->waypoints + (uint32_t)(i * 25) + 0x18u));
    }
}

static ef_addr32 map_file(int16_t index)
{
    return EF_GLOBAL_ADDRESS(g_map_files) + (uint32_t)(index * MAP_FILE_SIZE);
}

/* Load a map picture into the back buffer and draw the markers on it. */
static void load_map(int16_t index)
{
    draw_to_frame_a();
    if ((uint16_t)start_driver_c34cc(map_file(index)) == 0)
        guest_callptr2_x(g_gui_error_hook, MAP_FILE_ERROR, map_file(index));
    clip_to_map();
    draw_spatial_route_26424(0, 0);
    draw_map_groups();
    draw_map_sites(g_debug_page);
}

static void draw_map_position(void)
{
    draw_formatted_text_mode_48bb0(15, 0, 400, 390, MAP_POSITION_FORMAT,
                                   g_player_x / MAP_CELL_UNITS, g_player_y / MAP_CELL_UNITS);
}

static int32_t clamp_to_map(int32_t value)
{
    if (value < 0)
        return 0;
    return value > MAP_LIMIT ? MAP_LIMIT : value;
}

/* Move the player with the mouse and restart the flight there. Right shift
 * slows the movement, with Ctrl further. I advances the ground sites. */
static void move_player_on_map(int16_t motion_x, int16_t motion_y)
{
    int32_t step = MAP_CELL_UNITS;

    if (g_key_scancode == KEY_I) {
        uint16_t tick_step = g_simulation_tick_step;
        int i;

        g_simulation_tick_step = 100;
        for (i = 0; i < 6; i++)
            tick_cycle_list_54274();
        g_simulation_tick_step = tick_step;
        if (g_keyboard_held_keys[KEY_I] == 0)
            g_key_scancode = 0;
    }
    if (g_keyboard_held_keys[KEY_RIGHT_SHIFT] != 0)
        step = g_keyboard_held_keys[KEY_CONTROL] != 0 ? 100 : 204;
    g_player_x = clamp_to_map(g_player_x + motion_x * step);
    g_player_y -= motion_y * step;
    g_player_position[1] = (double)g_player_x * METRES_PER_UNIT;
    g_player_y = clamp_to_map(g_player_y);
    g_player_position[0] = (double)g_player_y * METRES_PER_UNIT;
    start_flight_79d18(EF_GLOBAL_ADDRESS(g_player_position), g_player_heading_angle,
                       g_player_pitch_angle, g_player_roll_angle, g_player_ground_speed,
                       g_fuel_remaining, g_player_on_ground, 1, 0);
}

/* 0x2f040, 1679 bytes. Show the map until a key is pressed; the placement
 * tool stays until Esc. Keypad `.` steps to the next map picture. */
void run_world_map_page(void)
{
    uint8_t palette_pending = 1;
    uint8_t restore_display = 0;
    int16_t map = 0;
    uint32_t ticks = 0;
    int16_t motion_x;
    int16_t motion_y;
    ef_addr32 object = lookup_filtered_indexed_object(g_watched_unit);

    if (g_map_files[0] == 0)
        return;
    collect_watched_route(object);
    g_map_view_ready = 0;
    if (g_tactical_display_mode == 0) {
        restore_display = 1;
        switch_display_mode_d1e50(2);
    }
    load_map(map);
    leave_scroll_mode_c39ac();
    g_key_scancode = 0;
    load_sincos_dc7bc((uint16_t)g_view_heading);
    rotate_point_dc7e4(ef_guest_address(&g_map_pointer_tip), 0, -20);
    guest_callptr0_ret_x(g_clock_callback);

    do {
        load_buffer_from_frame_a();
        clip_to_map();
        draw_map_player(3, (g_player_x >> MAP_CELL_SHIFT) + 1,
                        MAP_CELLS - (g_player_y >> MAP_CELL_SHIFT));
        draw_map_player(2, g_player_x >> MAP_CELL_SHIFT,
                        MAP_CELLS - 1 - (g_player_y >> MAP_CELL_SHIFT));
        clip_to_screen();
        if (g_debug_page != 0) {
            draw_map_magnifier();
            draw_map_view_from_above();
            draw_map_position();
        }
        cycle_page_dc280();
        if (palette_pending != 0) {
            apply_palette_d663c(ef_guest_address(g_menu_picture_palette));
            palette_pending = 0;
        }

        do {
            if (g_custom_player_mode == 1) {
                ticks += guest_callptr0_ret_x(g_clock_callback);
                if (ticks >= 50) {
                    g_local_paused = 1;
                    send_owner_summary_56a4c();
                    send_pending_packets(0);
                    ticks = 0;
                }
            }
            mouse_read_motion_ce02c(ef_guest_address(&motion_x), ef_guest_address(&motion_y));
        } while (g_key_scancode == 0 && motion_x == 0 && motion_y == 0);

        if (g_debug_page != 0) {
            draw_map_position();
            move_player_on_map(motion_x, motion_y);
        }
        g_map_view_ready = 1;
        if (g_key_scancode == KEY_KEYPAD_PERIOD) {
            int16_t previous = map;

            do {
                if (++map == MAP_FILE_COUNT)
                    map = 0;
            } while (EF_U8(map_file(map)) == 0);
            if (map != previous) {
                load_map(map);
                clip_to_screen();
                leave_scroll_mode_c39ac();
                palette_pending = 1;
            }
            g_key_scancode = 0;
        }
    } while (g_debug_page != 0 ? g_key_scancode != KEY_ESCAPE
                                                  : g_key_scancode == 0);

    if (restore_display != 0)
        switch_display_mode_d1e50(1);
    leave_scroll_mode_c39ac();
    apply_palette_d663c(ef_guest_address(g_frame_palette));
    g_alternate_palette_active = 0;
}

/* 0x2f740, 160 bytes. Draw every marker of the 16-byte table that is in range. */
void draw_markers_2f740(void)
{
    int16_t i;

    if ((uint16_t)g_mission_shape_count == 0)
        return;
    for (i = 0; i < g_mission_shape_count; i++) {
        ef_addr32 record = 0x0019bc10u + (uint32_t)((int32_t)i * 16);
        int32_t dx = (int32_t)((uint32_t)g_player_y - EF_U32(record + 8u)) >> 16;
        int32_t dy = (int32_t)((uint32_t)g_player_x - EF_U32(record)) >> 16;

        if ((int32_t)length_2d_decb0(dy, dx) >= 0xc350)
            continue;
        set_record_words((int16_t)EF_U16(record + 0xeu), 0, (int16_t)EF_U16(record + 0xcu), 0);
        guest_fn_9e0c4((int16_t)EF_U16(record + 0xeu), EF_U32(record), EF_U32(record + 4u), EF_U32(record + 8u));
    }
}
