/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The symbols over the picture of the laser designator (TIALD). Their
 * coordinates are relative to the middle of the page and doubled in the
 * high resolution. */

#include <string.h>

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

enum {
    SYMBOL_COLOUR = 2,
    TEXT_COLOUR = 0x0f,
    TEXT_ROW = 0x38,
    OBJECT_ANGLES = 0x0c,
    OBJECT_STATIONS = 0x19b,        /* 3-byte entries, weapon type first */
    OBJECT_SELECTED_STATION = 0x1d7,
    OBJECT_COPY_SIZE = 0x238,
    STATION_SIZE = 3,
    NO_STATION = 0x14,
    WEAPON_RECORD_SIZE = 0x91,
    WEAPON_CATEGORY_LASER_GUIDED = 3,
    RELEASE_DISTANCE = 0x1287c00,
    CUE_COLUMN = 0x44,
    CUE_RADIUS = 30,
    CUE_TOP = -50,
    CUE_BOTTOM = 10,
    CUE_CENTER = -5,
    POINTER_LENGTH = 0x43,
    DESIGNATOR_FULL_POINTER = 0x10, /* g_designator_flags */
    DESIGNATOR_BUSY = 0x60,
    DESIGNATOR_NO_CORNERS = 0x01,   /* g_designator_view_flags */
    DESIGNATOR_FIRING = 0x40,
    TRACK_POINT = 2,
    TRACK_OFFSET = 3
};

static int16_t symbol_x(int16_t x)
{
    return (int16_t)(((uint32_t)(int32_t)x << (uint8_t)g_designator_scale_shift) +
                     g_ui_composite_offset_x);
}

static int16_t symbol_y(int16_t y)
{
    return (int16_t)(((uint32_t)(int32_t)y << (uint8_t)g_designator_scale_shift) +
                     g_ui_composite_offset_y);
}

static int16_t symbol_length(int16_t length)
{
    return (int16_t)((uint32_t)(int32_t)length << (uint8_t)g_designator_scale_shift);
}

/* 0x83758, 57 bytes. Top left corner of a box, in screen coordinates. */
void draw_corner_top_left(int16_t colour, int16_t x, int16_t y, int16_t length)
{
    draw_tactical_line(y + length, x, y, x, (uint32_t)(int32_t)colour);
    draw_tactical_line(y, x + length, y, x, (uint32_t)(int32_t)colour);
}

/* 0x83794, 57 bytes. Top right corner. */
void draw_corner_top_right(int16_t colour, int16_t x, int16_t y, int16_t length)
{
    draw_tactical_line(y, x, y, x - length, (uint32_t)(int32_t)colour);
    draw_tactical_line(y + length, x, y, x, (uint32_t)(int32_t)colour);
}

/* 0x837d0, 62 bytes. Bottom left corner. */
void draw_corner_bottom_left(int16_t colour, int16_t x, int16_t y, int16_t length)
{
    draw_tactical_line(y, x, y - length, x, (uint32_t)(int32_t)colour);
    draw_tactical_line(y, x + length, y, x, (uint32_t)(int32_t)colour);
}

/* 0x83810, 59 bytes. Bottom right corner. */
void draw_corner_bottom_right(int16_t colour, int16_t x, int16_t y, int16_t length)
{
    draw_tactical_line(y, x, y, x - length, (uint32_t)(int32_t)colour);
    draw_tactical_line(y, x, y - length, x, (uint32_t)(int32_t)colour);
}

/* 0x8384c, 62 bytes. The same corners in symbol coordinates. */
void draw_symbol_top_left(int16_t colour, int16_t x, int16_t y, int16_t length)
{
    draw_corner_top_left(colour, symbol_x(x), symbol_y(y), symbol_length(length));
}

/* 0x8388c, 62 bytes. */
void draw_symbol_top_right(int16_t colour, int16_t x, int16_t y, int16_t length)
{
    draw_corner_top_right(colour, symbol_x(x), symbol_y(y), symbol_length(length));
}

/* 0x838cc, 62 bytes. */
void draw_symbol_bottom_left(int16_t colour, int16_t x, int16_t y, int16_t length)
{
    draw_corner_bottom_left(colour, symbol_x(x), symbol_y(y), symbol_length(length));
}

/* 0x8390c, 62 bytes. */
void draw_symbol_bottom_right(int16_t colour, int16_t x, int16_t y, int16_t length)
{
    draw_corner_bottom_right(colour, symbol_x(x), symbol_y(y), symbol_length(length));
}

/* 0x8394c, 130 bytes. Dashed line from (x0, y0) to (x1, y1). */
void draw_symbol_dashes(int16_t colour, int16_t pattern, int16_t x0, int16_t y0, int16_t x1,
                        int16_t y1)
{
    renderer_viewport_six_e7a34((uint16_t)symbol_y(y1), (uint16_t)symbol_x(x1),
                                (uint16_t)symbol_y(y0), (uint16_t)symbol_x(x0),
                                (uint16_t)pattern, (uint16_t)colour);
}

/* 0x839d0, 111 bytes. Line from (x0, y0) to (x1, y1). */
void draw_symbol_line(int16_t colour, int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    draw_tactical_line(symbol_y(y1), symbol_x(x1), symbol_y(y0), symbol_x(x0),
                       (uint32_t)(int32_t)colour);
}

/* 0x83b38, 22 bytes. Undo the zoom of 0x83b50. */
void restore_designator_zoom(void)
{
    use_default_view_scale();
    g_view_scale_shift = g_saved_view_scale_shift;
}

/* 0x83b9c, 116 bytes. Frame of the field of view. */
void draw_designator_frame(void)
{
    if ((g_designator_view_flags & DESIGNATOR_NO_CORNERS) != 0)
        return;
    draw_symbol_top_left(SYMBOL_COLOUR, -32, -28, 4);
    draw_symbol_top_right(SYMBOL_COLOUR, 32, -28, 4);
    draw_symbol_bottom_left(SYMBOL_COLOUR, -32, 28, 4);
    draw_symbol_bottom_right(SYMBOL_COLOUR, 32, 28, 4);
}

/* 0x83c10, 121 bytes. Triangle beside the release cue, pointing left (1)
 * or right (-1). */
void draw_cue_triangle(int16_t x, int16_t y, int16_t direction)
{
    int16_t tip = (int16_t)(x + direction);
    int16_t base = (int16_t)(tip + 6 * direction);
    int16_t top = (int16_t)(y - 3);
    int16_t bottom = (int16_t)(y + 3);

    draw_symbol_line(SYMBOL_COLOUR, tip, y, base, top);
    draw_symbol_line(SYMBOL_COLOUR, tip, y, base, bottom);
    draw_symbol_line(SYMBOL_COLOUR, base, top, base, bottom);
}

/* 0x87554, 191 bytes. Let a dropped weapon of type KIND fall until it
 * reaches the point or its height; the place it reached replaces it. */
void drop_preview_weapon(int16_t kind, ef_addr32 point)
{
    ef_addr32 record = ef_guest_address(&g_preview_record);
    uint16_t tick_step;
    int32_t reach;

    spawn_at_selected_872c8((uint32_t)(int32_t)kind, point);
    tick_step = g_simulation_tick_step;
    g_simulation_tick_step = 10;
    do {
        g_preview_approach_phase = 0;
        if (ui_record_current_is_active(record) == 1)
            guest_callptr_eax_x((ef_addr32)g_preview_record.step, record);
        reach = (int32_t)g_preview_record.step_parameter;
        if (EF_S32(point) - reach < g_preview_record.x &&
            EF_S32(point) + reach > g_preview_record.x &&
            EF_S32(point + 4u) - reach < g_preview_record.altitude &&
            EF_S32(point + 4u) + reach > g_preview_record.altitude &&
            EF_S32(point + 8u) - reach < g_preview_record.y &&
            EF_S32(point + 8u) + reach > g_preview_record.y)
            break;
    } while (g_preview_record.step != 0 && g_preview_record.altitude < EF_S32(point + 4u));
    EF_S32(point) = g_preview_record.x;
    EF_S32(point + 4u) = g_preview_record.altitude;
    g_simulation_tick_step = tick_step;
    EF_S32(point + 8u) = g_preview_record.y;
}

/* 0x83c8c, 203 bytes. Ground distance a laser-guided bomb released now
 * would cover, or -1 for another weapon. */
int32_t guided_bomb_reach(void)
{
    uint8_t object[OBJECT_COPY_SIZE];
    ef_addr32 copy = ef_guest_address(object);
    ef_addr32 owner = g_player_object;
    int8_t station = (int8_t)EF_U8(owner + OBJECT_SELECTED_STATION);
    int16_t weapon = (int8_t)EF_U8(owner + OBJECT_STATIONS + (uint32_t)(station * STATION_SIZE));

    memcpy(object, ef_guest_memory_ptr(owner), sizeof(object));
    if (weapon != 10 && weapon != 11 && weapon != 28)
        return -1;
    EF_U16(copy + OBJECT_ANGLES + 2u) = (uint16_t)g_designator_heading;
    EF_U32(copy) = g_cursor_ray_from_x;
    EF_U32(copy + 4u) = g_cursor_ray_to_y;
    EF_U32(copy + 8u) = g_cursor_ray_from_z;
    EF_U16(copy + OBJECT_ANGLES) = 0;
    advance_position_cef3c(copy, copy + OBJECT_ANGLES, RELEASE_DISTANCE);
    drop_preview_weapon(weapon, copy);
    return approx_length_b3988(EF_U32(copy) - g_cursor_ray_from_x,
                               EF_U32(copy + 8u) - g_cursor_ray_from_z);
}

static int32_t scale_by_fraction(int32_t value, int16_t fraction)
{
    return (int32_t)((int64_t)value * fraction / 0x8000);
}

/* 0x83d58, 397 bytes. Release cue of a laser-guided bomb: the height of
 * the target mark inside the band shows when it is in reach. */
void draw_release_cue(void)
{
    ef_addr32 object = lookup_filtered_indexed_object(g_watched_unit);
    int8_t station;
    int8_t weapon;
    int32_t reach, distance, along, across, mark;
    uint16_t band = 0;
    uint16_t angle;

    if (object == 0)
        return;
    station = (int8_t)EF_U8(object + OBJECT_SELECTED_STATION);
    if (station == NO_STATION)
        return;
    weapon = (int8_t)EF_U8(object + OBJECT_STATIONS + (uint32_t)(station * STATION_SIZE));
    if (EF_U8(0x0012bc97u + (uint32_t)(weapon * WEAPON_RECORD_SIZE)) !=
        WEAPON_CATEGORY_LASER_GUIDED)
        return;
    reach = guided_bomb_reach();
    if (reach < 0)
        return;
    distance = approx_length_b3988(g_cursor_ray_to_x - g_cursor_ray_from_x,
                                   g_cursor_ray_to_z - g_cursor_ray_from_z);
    angle = (uint16_t)(g_designator_bearing >> 3);
    along = scale_by_fraction(distance, g_tactical_cosine_table[angle]);
    across = (int32_t)abs_cf94a(scale_by_fraction(distance, g_sine_table[angle]));
    across = across * CUE_RADIUS / reach;
    if (across <= CUE_RADIUS)
        band = (uint16_t)integer_sqrt((uint32_t)(CUE_RADIUS * CUE_RADIUS - across * across));
    mark = CUE_CENTER - along * CUE_RADIUS / reach;
    if (mark < CUE_TOP)
        mark = CUE_TOP;
    if (mark > CUE_BOTTOM)
        mark = CUE_BOTTOM;
    draw_cue_triangle(CUE_COLUMN, (int16_t)(CUE_CENTER - band), 1);
    draw_cue_triangle(CUE_COLUMN, (int16_t)mark, -1);
    draw_cue_triangle(CUE_COLUMN, CUE_CENTER, 1);
    draw_symbol_line(SYMBOL_COLOUR, CUE_COLUMN, CUE_TOP, CUE_COLUMN, CUE_BOTTOM);
}

/* 0x83f3c, 226 bytes. Box around the tracked point: closed while tracking,
 * otherwise only its corners. */
void draw_designator_box(void)
{
    int16_t x = (int16_t)(g_designator_point_x + g_ui_composite_offset_x);
    int16_t y = (int16_t)(g_designator_point_y + g_ui_composite_offset_y);
    int16_t radius = symbol_length(g_designator_box_radius);
    int16_t length = (int16_t)(2 * radius);

    if (g_ui_component_latch == 0) {
        length /= 4;
        draw_corner_top_right(SYMBOL_COLOUR, (int16_t)(x + radius), (int16_t)(y - radius), length);
        draw_corner_bottom_left(SYMBOL_COLOUR, (int16_t)(x - radius), (int16_t)(y + radius),
                                length);
    }
    draw_corner_top_left(SYMBOL_COLOUR, (int16_t)(x - radius), (int16_t)(y - radius), length);
    draw_corner_bottom_right(SYMBOL_COLOUR, (int16_t)(x + radius), (int16_t)(y + radius), length);
}

/* 0x84020, 284 bytes. Line from the box towards the aircraft's nose; the
 * steeper the camera looks, the longer it is. */
void draw_designator_pointer(void)
{
    int16_t outer[2];
    int16_t inner[2];
    int32_t limit = POINTER_LENGTH - g_designator_box_radius;
    int32_t length = (0x8000 - g_designator_depression) *
                     ((5 << (uint8_t)g_designator_scale_shift) + limit) / 0x8000;
    ef_addr32 near_end = ef_guest_address(inner);
    ef_addr32 far_end = ef_guest_address(outer);

    if (length <= 2)
        return;
    if (length > limit) {
        if ((g_designator_flags & DESIGNATOR_FULL_POINTER) != 0)
            return;
        length = limit;
    }
    load_sincos_dc7bc(g_designator_bearing);
    rotate_point_dc7e4(near_end, 0, (int16_t)-g_designator_box_radius);
    rotate_point_dc7e4(far_end, 0, (int16_t)-(g_designator_box_radius + length));
    if (g_ui_component_latch != 0)
        draw_symbol_line(SYMBOL_COLOUR, inner[0], inner[1], outer[0], outer[1]);
    else
        draw_symbol_dashes(SYMBOL_COLOUR, g_designator_scale_shift != 0 ? 0x0f0f : 0x3333,
                           inner[0], inner[1], outer[0], outer[1]);
}

/* 0x8413c, 97 bytes. Cross with an open middle. */
void draw_designator_cross(void)
{
    draw_symbol_line(SYMBOL_COLOUR, -7, 0, -4, 0);
    draw_symbol_line(SYMBOL_COLOUR, 7, 0, 4, 0);
    draw_symbol_line(SYMBOL_COLOUR, 0, -7, 0, -4);
    draw_symbol_line(SYMBOL_COLOUR, 0, 7, 0, 4);
}

static void draw_designator_text(int16_t x, ef_addr32 text)
{
    draw_formatted_text_mode_48bb0(TEXT_COLOUR, 1u, (int16_t)(g_ui_composite_offset_x + x),
                                   (int16_t)(g_ui_composite_offset_y + TEXT_ROW), text);
}

/* 0x841cc, 316 bytes (0x841cc..0x842b1 and 0x83ee5..0x83f3a). Range and
 * state under the picture. */
void draw_designator_labels(void)
{
    char miles[24];
    ef_addr32 text = ef_guest_address(miles);
    ef_addr32 state = 0;
    int32_t range = approx_length_b3988(g_cursor_ray_to_x - g_cursor_ray_from_x,
                                        g_cursor_ray_to_z - g_cursor_ray_from_z);

    guest_sprintf_a4342(text, ef_guest_address(g_designator_miles_format),
                        (double)range * g_designator_miles_per_unit);
    draw_formatted_text_mode_48bb0(TEXT_COLOUR, 1u, (int16_t)(g_ui_composite_offset_x - 0x41),
                                   (int16_t)(g_ui_composite_offset_y + TEXT_ROW),
                                   ef_guest_address(g_designator_range_format), text);
    if (g_cursor_screen_shift_x != 0 || g_cursor_screen_shift_y != 0)
        draw_designator_text(0x39, ef_guest_address(g_designator_slew_text));
    if ((g_designator_flags & DESIGNATOR_BUSY) == 0 &&
        (g_designator_view_flags & DESIGNATOR_FIRING) != 0)
        state = ef_guest_address(g_designator_firing_text);
    else if (g_ui_component_enabled < TRACK_POINT)
        state = ef_guest_address(g_designator_slave_text);
    else if (g_ui_component_enabled == TRACK_POINT)
        state = ef_guest_address(g_designator_track_text);
    else if (g_ui_component_enabled == TRACK_OFFSET)
        state = ef_guest_address(g_designator_offset_text);
    draw_designator_text(-0x14, state);
}

/* 0x841a0, 44 bytes, running on into 0x841cc. All symbols, around (x, y). */
void draw_designator_symbols(int16_t x, int16_t y)
{
    g_ui_composite_offset_x = (uint16_t)x;
    g_ui_composite_offset_y = (uint16_t)y;
    restore_designator_zoom();
    draw_designator_box();
    draw_designator_pointer();
    draw_designator_cross();
    draw_designator_frame();
    draw_release_cue();
    draw_designator_labels();
}

/* 0x845c0, 91 bytes. Forward the cursor vector, redoing it once when the hit test accepts the position. */
uint8_t update_designator_ray(void)
{
    uint16_t bx;
    uint16_t dx;

    guest_fn_842b4_x();
    update_ui_composite();
    bx = (uint16_t)g_designator_point_x;
    dx = (uint16_t)g_designator_point_y;
    compose_designator_vector(0x001fcbd4u);
    if ((uint16_t)g_cursor_screen_shift_x != 0 || (uint16_t)g_cursor_screen_shift_y != 0) {
        if (shift_cursor_ray_834e8((int16_t)bx, (int16_t)dx) != 0) {
            guest_fn_842b4_x();
            compose_designator_vector(0x001fcbd4u);
        }
    }
    return 0;
}

/* 0x8461c, 52 bytes. */
uint8_t advance_state_8461c(void)
{
    if (g_ui_component_enabled == 2u) {
        g_ui_component_enabled = 3;
        guest_fn_dc832(0x001fcbd4u, 0x001fcc2cu, 0xc);
    }
    return 0;
}

/* 0x846c8, 190 bytes. Reset the designator's view UNIT: keep its position,
 * clear its zoom and flags, and set the box of the designator back to the
 * middle of the screen at the first scale. */
void reset_designator_view(ef_addr32 unit)
{
    uint8_t shift;

    EF_U32(0x001fcbc0u) = EF_U32(unit);
    EF_U32(0x001fcbc4u) = EF_U32(unit + 4u);
    EF_U32(0x001fcbc8u) = EF_U32(unit + 8u);
    EF_U16(unit + 0x20u) = 0xffffu;
    EF_U16(unit + 0x1au) = 3;
    EF_U8(unit + 0x22u) = (uint8_t)(EF_U8(unit + 0x22u) | 4u);
    EF_U32(unit + 0x26u) = 0;
    g_designator_scale_shift = 0;
    EF_U32(unit + 0x2au) = 0;
    EF_U16(unit + 0x22u) = (uint16_t)(EF_U16(unit + 0x22u) & 0xe804u);
    guest_fn_dc832(0x001fcc2cu, 0x001fcbc0u, 0xcu);
    g_ui_component_enabled = 1;
    g_designator_point_x = 0;
    shift = (uint8_t)(uint16_t)g_designator_scale_shift;
    g_designator_point_y = 0;
    g_ui_composite_offset_x = (uint16_t)(0xa0u << shift);
    g_designator_box_radius = 8;
    g_ui_component_latch = 0;
    g_ui_composite_offset_y = (uint16_t)(0x64u << shift);
}

/* 0x83b50, 73 bytes. Advance the page counter by 3 or 1 depending on a flag bit. */
void advance_page_counter_83b50(void)
{
    uint8_t before = g_view_scale_shift;
    uint16_t step = ((EF_U16(0x001fcbe2u) & 1) == 1) ? 3 : 1;

    g_saved_view_scale_shift = before;
    EF_U16(0x001fcbe0u) = step;
    g_view_scale_shift = (uint8_t)(before + step);
    set_view_shift_dc334(step, step);
}

/* 0x84678, 79 bytes. Advance the page counter, run the transition selected by bits 3..5 of the word at 0x1fcbe2 (1..4), then call the handler indexed by the word at 0x12b4a6 in the table at 0x12b4a8. */
void run_state_handler_84678(void)
{
    advance_page_counter_83b50();
    switch ((EF_U16(0x001fcbe2u) >> 3) & 7u) {
    case 1: reset_pending_mode_844e4(); break;
    case 2: initialize_ui_component(); break;
    case 3: set_pending_mode_two(); break;
    case 4: advance_state_8461c(); break;
    default: break;
    }
    guest_callptr0_x(EF_U32(0x0012b4a8u + (uint32_t)g_ui_component_enabled * 4u));
}

/* 0x83734, 35 bytes. Call 0xe99b8, then arithmetic-shift three dwords of the
 * vector at EAX right by 16 in place. EBX, ECX and EDX are clobbered. */
void scale_vector_down_16(ef_addr32 vector, int32_t x, int32_t y, int32_t z)
{
    int32_t a, b, c;
    transform_vector_e99b8(vector, x, y, z);
    a = EF_S32(vector);
    b = EF_S32(vector + 4u);
    c = EF_S32(vector + 8u);
    EF_S32(vector) = a >> 16;
    EF_S32(vector + 4u) = b >> 16;
    EF_S32(vector + 8u) = c >> 16;
}
