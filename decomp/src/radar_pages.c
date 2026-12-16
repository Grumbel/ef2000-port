/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The radar pages of the multifunction displays: the plan view, side view,
 * B-scope and map overlay backgrounds, the contact symbols plotted on top of
 * them and the target data box. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define PAGE_LAYOUT 0x00127a98u /* 10-byte records: cx, cy, w, h, slot, mode */
#define SCENE_STATE 0x00122c53u
#define RADAR_PLAN_MODE 0x0012823eu
#define SCAN_AZIMUTH 0x00128214u /* half-width of the azimuth scan */
#define SCAN_ELEVATION 0x00128216u
#define MAP_HEADING 0x00128212u
#define OWN_RECORD 0x001282acu
#define TARGET_RANGE 0x00128234u

#define CENTRE_Y 0x001a81b4u
#define CENTRE_X 0x001a81b6u
#define UNIT_COUNT 0x001a81c2u
#define MAP_SHIFT 0x001a81c4u
#define PAGE_WIDTH 0x001a81c8u
#define PAGE_HEIGHT 0x001a81ccu
#define TRACK_COUNT 0x001a81d6u
#define PAGE_MODE 0x001a81dfu
#define SYMBOL_SIZE 0x001a81e0u
#define JAMMED 0x001a81e1u
#define MAP_OVERLAY 0x001a81e2u
#define LOCKED_ID 0x001a8238u
#define ZOOM_ID 0x001a8240u
#define SELECTED_OBJECT 0x001a821cu

#define RANGE_SCALE 0x001a7d24u
#define OWN_Z 0x001a7d14u
#define OWN_X 0x001a7d18u
#define SCAN_FAR 0x001a7d1cu
#define SCAN_NEAR 0x001a7d20u
#define UNIT_POSITIONS 0x001a79a8u /* 12 bytes: x, y, z */
#define UNIT_RECORDS 0x001a7d28u /* 0x17 bytes */
#define TRACK_LIST 0x001a7c01u /* 8-byte entries, unit index at +0 */

#define PLAYER_X 0x001a5becu
#define PLAYER_Y 0x001a5be8u
#define PREVIEW_OWNER 0x001f71c4u

typedef struct radar_blip {
    int16_t colour;
    int16_t x;
    int16_t y;
} radar_blip;

static ef_addr32 page_record(uint32_t page)
{
    return PAGE_LAYOUT + page * 10u;
}

static int32_t table_sine(uint32_t index)
{
    return EF_S32(0x00141e06u + index * 2u) >> 16;
}

static int32_t table_cosine(uint32_t index)
{
    return EF_S32(0x00142e06u + index * 2u) >> 16;
}

/* Table index of the degree word at ADDRESS. */
static int32_t angle_index(ef_addr32 address)
{
    int32_t angle = (int32_t)EF_S16(address) * 0xb6 / 2;

    return (int32_t)((uint32_t)(uint16_t)angle >> 3);
}

static void line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t colour)
{
    renderer_viewport_five_c8ccc((uint16_t)y1, (uint16_t)x1, (uint16_t)y0,
                                 (uint16_t)x0, (uint16_t)colour);
}

static void dashed_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t colour)
{
    renderer_viewport_six_e7a34((uint16_t)y1, (uint16_t)x1, (uint16_t)y0,
                                (uint16_t)x0, 0xaaaau, (uint16_t)colour);
}

static void text(uint32_t colour, int32_t x, int32_t y, ef_addr32 format)
{
    draw_formatted_text_mode_48bb0(colour, 1u, (int16_t)x, (int16_t)y, format);
}

/* Select the page's bitmap and clip window and draw its frame. Returns 0
 * when the page's text slot has no bitmap. */
static int page_begin(uint8_t page)
{
    ef_addr32 rec = page_record(page);
    int8_t slot = (int8_t)EF_U8(rec + 8u);
    int32_t cx, cy, half_w, half_h;

    if (slot != -1) {
        uint32_t target = get_text_slot_cd7f0(slot);

        if (target == 0u)
            return 0;
        enter_scroll_mode_c39f0(target, 0x100u, 0xc0u);
    }
    EF_U16(CENTRE_X) = EF_U16(rec);
    EF_U16(CENTRE_Y) = EF_U16(rec + 2u);
    EF_U8(PAGE_MODE) = EF_U8(rec + 9u);
    cx = EF_S16(rec);
    cy = EF_S16(rec + 2u);
    half_w = EF_S16(PAGE_WIDTH) / 2;
    half_h = EF_S16(PAGE_HEIGHT) / 2;
    latch_values_ce328((uint32_t)(cx - half_w), (uint32_t)(cx + half_w),
                       (uint32_t)(cy - half_h), (uint32_t)(cy + half_h));
    store_four_dwords_17cf9c((uint32_t)(cx - half_w), (uint32_t)(cx + half_w),
                             (uint32_t)(cy - half_h), (uint32_t)(cy + half_h));
    draw_widget_rect_49144(page);
    return 1;
}

/* 0x5fd28: the scan limits and range scale printed under a B-scope page,
 * with the antenna marker. */
static void draw_range_labels_5fd28(int16_t page)
{
    ef_addr32 rec = page_record((uint32_t)(int32_t)page);
    int32_t width = EF_S16(rec + 4u);
    int16_t x = (int16_t)(EF_S16(rec) - (width >> 1) + 2);
    int16_t y = (int16_t)(EF_S16(rec + 6u) * 5 / 16 + EF_S16(rec + 2u));
    int32_t tick = width >> 4;
    int16_t text_x;
    int16_t offset[2];
    char label[12];

    if (EF_U8(PAGE_MODE) != 2u)
        return;
    text_x = (int16_t)(tick + x + 4);
    guest_sprintf_a4342(ef_guest_address(label), 0x0018607cu, EF_S32(SCAN_NEAR) / 1000);
    text(0xfu, text_x, y - 10, ef_guest_address(label));
    draw_formatted_text_mode_48bb0(0xfu, 1u, text_x, (int16_t)(y - 2), 0x00186080u,
                                   EF_S32(RANGE_SCALE) / 10);
    guest_sprintf_a4342(ef_guest_address(label), 0x0018607cu, EF_S32(SCAN_FAR) / 1000);
    text(0xfu, text_x, y + 6, ef_guest_address(label));
    dashed_line(x, y, tick + x, y, 6u);
    load_sincos_dc7bc((uint16_t)(EF_U16(0x001a81cau) + EF_U16(0x00127d3cu)));
    rotate_point_dc7e4(ef_guest_address(offset), (int16_t)tick, (int16_t)(-width >> 5));
    line(x, y, x + offset[0], y + offset[1], 6u);
    rotate_point_dc7e4(ef_guest_address(offset), (int16_t)tick, (int16_t)(width >> 5));
    line(x, y, x + offset[0], y + offset[1], 6u);
}

/* 0x60310: plan view, the azimuth scan cone with arcs at full and half
 * range, apex at the bottom centre. */
static void draw_plan_page_60310(uint8_t page)
{
    ef_addr32 rec = page_record(page);
    int32_t cx, base, height, s, c, index;

    if (!page_begin(page))
        return;
    cx = EF_S16(rec);
    height = EF_S16(PAGE_HEIGHT);
    base = EF_S16(rec + 2u) + height / 2;
    index = angle_index(SCAN_AZIMUTH);
    s = table_sine((uint32_t)index) * height / 32768;
    c = table_cosine((uint32_t)index) * height / 32768;
    line(cx, base, cx - s, base - c, 7u);
    line(cx, base, cx + s, base - c, 7u);
    if (EF_U8(PAGE_MODE) == 0u || EF_U8(PAGE_MODE) == 3u) {
        line(cx - 1, base, cx - 1 - s, base - c, 7u);
        line(cx + 1, base, cx + 1 + s, base - c, 7u);
    }
    for (; index >= 0; index -= angle_index(SCAN_AZIMUTH) / (EF_U8(PAGE_MODE) + 3)) {
        int32_t s2 = table_sine((uint32_t)index) * height / 32768;
        int32_t c2 = table_cosine((uint32_t)index) * height / 32768;

        line(cx - s, base - c, cx - s2, base - c2, 7u);
        line(cx + s, base - c, cx + s2, base - c2, 7u);
        line(cx - s / 2, base - c / 2, cx - s2 / 2, base - c2 / 2, 7u);
        line(cx + s / 2, base - c / 2, cx + s2 / 2, base - c2 / 2, 7u);
        if (EF_U8(PAGE_MODE) == 3u) {
            line(cx - s, base - c + 1, cx - s2, base - c2 + 1, 7u);
            line(cx + s, base - c + 1, cx + s2, base - c2 + 1, 7u);
            line(cx - s / 2, base - c / 2 + 1, cx - s2 / 2, base - c2 / 2 + 1, 7u);
            line(cx + s / 2, base - c / 2 + 1, cx + s2 / 2, base - c2 / 2 + 1, 7u);
        }
        s = s2;
        c = c2;
    }
    draw_range_labels_5fd28(page);
}

/* 0x608f8: side view, the elevation scan cone opening to the right from
 * the left edge. */
static void draw_side_page_608f8(uint8_t page)
{
    ef_addr32 rec = page_record(page);
    int32_t x0, cy, width, s, c, index;

    if (!page_begin(page))
        return;
    width = EF_S16(PAGE_WIDTH);
    x0 = EF_S16(rec) - width / 2;
    cy = EF_S16(rec + 2u);
    index = angle_index(SCAN_ELEVATION);
    c = table_cosine((uint32_t)index) * width / 32768;
    s = table_sine((uint32_t)index) * width / 32768;
    line(x0, cy, x0 + c, cy - s, 7u);
    line(x0, cy, x0 + c, cy + s, 7u);
    if (EF_U8(PAGE_MODE) == 3u) {
        line(x0, cy - 1, x0 + c, cy - 1 - s, 7u);
        line(x0, cy + 1, x0 + c, cy + 1 + s, 7u);
    }
    for (; index >= 0; index -= angle_index(SCAN_ELEVATION) / (EF_U8(PAGE_MODE) + 3)) {
        int32_t c2 = table_cosine((uint32_t)index) * width / 32768;
        int32_t s2 = table_sine((uint32_t)index) * width / 32768;

        line(x0 + c, cy - s, x0 + c2, cy - s2, 7u);
        line(x0 + c / 2, cy - s / 2, x0 + c2 / 2, cy - s2 / 2, 7u);
        line(x0 + c, cy + s, x0 + c2, cy + s2, 7u);
        line(x0 + c / 2, cy + s / 2, x0 + c2 / 2, cy + s2 / 2, 7u);
        if (EF_U8(PAGE_MODE) == 3u) {
            line(x0 + c + 1, cy - s, x0 + c2 + 1, cy - s2, 7u);
            line(x0 + c / 2 + 1, cy - s / 2, x0 + c2 / 2 + 1, cy - s2 / 2, 7u);
            line(x0 + c + 1, cy + s, x0 + c2 + 1, cy + s2, 7u);
            line(x0 + c / 2 + 1, cy + s / 2, x0 + c2 / 2 + 1, cy + s2 / 2, 7u);
        }
        c = c2;
        s = s2;
    }
    draw_range_labels_5fd28(page);
}

/* 0x60ec4: B-scope, a centred cross. */
static void draw_cross_page_60ec4(uint8_t page)
{
    int32_t x, y, half_w, half_h;

    if (!page_begin(page))
        return;
    x = EF_S16(CENTRE_X);
    y = EF_S16(CENTRE_Y);
    half_w = EF_S16(PAGE_WIDTH) >> 1;
    half_h = EF_S16(PAGE_HEIGHT) >> 1;
    line(x - half_w, y, x + half_w, y, 7u);
    line(x, y - half_h, x, y + half_h, 7u);
    if (EF_U8(PAGE_MODE) != 3u) {
        draw_range_labels_5fd28(page);
        return;
    }
    line(x - half_w, y + 1, x + half_w, y + 1, 7u);
    line(x + 1, y - half_h, x + 1, y + half_h, 7u);
}

/* 0x610a8: map overlay, the heading-rotated scan cone and range arcs over
 * the moving map, scaled up by MAP_SHIFT and centred on the own unit. */
static void draw_map_page_610a8(uint8_t page)
{
    ef_addr32 rec = page_record(page);
    int8_t slot = (int8_t)EF_U8(rec + 8u);
    int32_t height, cx, cy, half_w, half_h, half, shift;
    int32_t s, c, radius, step;

    if (slot != -1) {
        uint32_t target = get_text_slot_cd7f0(slot);

        if (target == 0u)
            return;
        enter_scroll_mode_c39f0(target, 0x100u, 0xc0u);
    }
    height = EF_S16(PAGE_HEIGHT);
    EF_U16(CENTRE_X) = EF_U16(rec);
    EF_U16(CENTRE_Y) = EF_U16(rec + 2u);
    EF_U8(PAGE_MODE) = EF_U8(rec + 9u);
    cy = EF_S16(CENTRE_Y);
    cx = EF_S16(CENTRE_X);
    half_h = height >> 1;
    half_w = EF_S16(PAGE_WIDTH) >> 1;
    latch_values_ce328((uint32_t)(cx - half_w), (uint32_t)(cx + half_w),
                       (uint32_t)(cy - half_h), (uint32_t)(cy + half_h));
    store_four_dwords_17cf9c((uint32_t)(cx - half_w), (uint32_t)(cx + half_w),
                             (uint32_t)(cy - half_h), (uint32_t)(cy + half_h));
    draw_widget_rect_49144(page);
    if (EF_S16(MAP_SHIFT) != 0) {
        ef_addr32 own = UNIT_POSITIONS + (uint32_t)(int32_t)EF_S16(OWN_RECORD) * 12u;
        int32_t scale = EF_S16(PAGE_HEIGHT);
        int32_t divisor;

        EF_S32(OWN_Z) = EF_S32(own + 8u);
        EF_S32(OWN_X) = EF_S32(own);
        shift = EF_S16(MAP_SHIFT);
        divisor = EF_S32(RANGE_SCALE) >> shift;
        cx -= EF_S32(OWN_X) * scale / divisor;
        cy += EF_S32(OWN_Z) * scale / divisor - (scale << shift) / 2;
    }
    shift = EF_S16(MAP_SHIFT);
    {
        int32_t index = angle_index(MAP_HEADING);

        s = table_sine((uint32_t)index) * height / 32768;
        c = table_cosine((uint32_t)index) * height / 32768;
    }
    half = height / 2;
    line(cx, cy + (half << shift), cx - (s << shift), cy + ((half - c) << shift), 7u);
    line(cx, cy + (half << shift), cx + (s << shift), cy + ((half - c) << shift), 7u);
    if (EF_U8(PAGE_MODE) == 3u) {
        line(cx - 1, cy + (half << shift), cx - 1 - (s << shift),
             cy + ((half - c) << shift), 7u);
        line(cx + 1, cy + (half << shift), cx + 1 + (s << shift),
             cy + ((half - c) << shift), 7u);
    }
    step = height * 10;
    for (radius = height; radius > 0;
         radius -= step / (EF_S32(RANGE_SCALE) / 10)) {
        int32_t index = angle_index(MAP_HEADING);
        int32_t sp = table_sine((uint32_t)index) * radius >> 15;
        int32_t cp = table_cosine((uint32_t)index) * radius >> 15;

        for (; index >= 0; index -= angle_index(MAP_HEADING) / (EF_U8(PAGE_MODE) + 3)) {
            int32_t s2 = table_sine((uint32_t)index) * radius >> 15;
            int32_t c2 = table_cosine((uint32_t)index) * radius >> 15;
            int32_t y_prev = cy + ((half - cp) << shift);
            int32_t y_next = cy + ((half - c2) << shift);

            if (EF_S16(PAGE_HEIGHT) == radius) {
                line(cx - (sp << shift), y_prev, cx - (s2 << shift), y_next, 7u);
                line(cx + (sp << shift), y_prev, cx + (s2 << shift), y_next, 7u);
            } else {
                dashed_line(cx - (sp << shift), y_prev, cx - (s2 << shift), y_next, 7u);
                dashed_line(cx + (sp << shift), y_prev, cx + (s2 << shift), y_next, 7u);
            }
            if (EF_U8(PAGE_MODE) == 3u && EF_S16(PAGE_HEIGHT) == radius) {
                line(cx - (sp << shift), y_prev + 1, cx - (s2 << shift), y_next + 1, 7u);
                line(cx + (sp << shift), y_prev + 1, cx + (s2 << shift), y_next + 1, 7u);
            }
            cp = c2;
            sp = s2;
        }
    }
    if (EF_U8(PAGE_MODE) == 2u && EF_U8(0x0019b117u) != 0u && EF_S16(ZOOM_ID) != -1)
        text(0xfu, EF_S16(CENTRE_X) - (EF_S16(PAGE_WIDTH) >> 1) + 5,
             (int16_t)(EF_S16(CENTRE_Y) + (EF_S16(PAGE_HEIGHT) >> 1) - 10),
             0x0012ff24u /* "8-FACHES ZOOM" */);
    draw_range_labels_5fd28(page);
}

/* 0x5fbd8: the name of scene node ID under its symbol on PAGE. */
static void draw_node_label_5fbd8(int16_t id, int16_t page)
{
    ef_addr32 rec = page_record((uint32_t)(int32_t)page);
    int16_t cx = EF_S16(rec), cy = EF_S16(rec + 2u);
    int16_t width = EF_S16(rec + 4u), height = EF_S16(rec + 6u);
    ef_addr32 node = lookup_scene_node(id);
    char name[0x18];

    if (node == 0u)
        return;
    copy_string_9d749(ef_guest_address(name),
                      EF_U32(0x0012380cu + (uint32_t)EF_U8(node + 0x3au) * 0xa4u));
    uppercase_string(ef_guest_address(name));
    text(0xcu, cx - (width >> 1) + 5, (height >> 1) + cy - 8, ef_guest_address(name));
}

/* 0x5f99c: the data box of the locked target OBJECT on PAGE: speed,
 * bearing, range and altitude, and its name in a linked session. */
static void draw_target_data_5f99c(ef_addr32 object, int16_t page)
{
    ef_addr32 rec = page_record((uint32_t)(int32_t)page);
    int32_t cx = EF_S16(rec), cy = EF_S16(rec + 2u);
    int32_t half_w = EF_S16(rec + 4u) >> 1, half_h = EF_S16(rec + 6u) >> 1;
    int32_t position[3];
    uint32_t bearing;
    int32_t altitude, range;
    int16_t y;

    if (object == 0u || lookup_filtered_indexed_object(EF_S16(object + 0x16u)) != object)
        return;
    if (EF_U8(JAMMED) != 0u)
        return;
    latch_values_ce328((uint32_t)(cx - half_w), (uint32_t)(cx + half_w),
                       (uint32_t)(cy - half_h), (uint32_t)(cy + half_h));
    store_four_dwords_17cf9c((uint32_t)(cx - half_w), (uint32_t)(cx + half_w),
                             (uint32_t)(cy - half_h), (uint32_t)(cy + half_h));
    bearing = (uint32_t)EF_U16(object + 0xeu) * 36u >> 16;
    position[0] = EF_S32(object) >> 8;
    position[1] = EF_S32(object + 4u) >> 8;
    position[2] = EF_S32(object + 8u) >> 8;
    altitude = EF_S32(0x0019723cu);
    range = position_delta_metric(ef_guest_address(position)) * 3 / 2048;
    if (EF_U8(0x00127da8u) != 0u)
        text(0xcu, cx - half_w + 5, cy + half_h - 20, object + 0x2bu);
    y = (int16_t)(cy + half_h - 10);
    draw_formatted_text_mode_48bb0(0xcu, 1u, (int16_t)(cx - half_w + 5), y, 0x0018604cu,
                                   EF_F64(object + 0x91u) * EF_F64(0x0018606au));
    draw_formatted_text_mode_48bb0(0xcu, 1u, (int16_t)(cx - 15), y, 0x00186054u, bearing);
    draw_formatted_text_mode_48bb0(0xcu, 1u, (int16_t)(cx + 15), y, 0x0018605cu,
                                   (int32_t)(int16_t)range);
    draw_formatted_text_mode_48bb0(0xcu, 1u, (int16_t)(cx + half_w - 30), y, 0x00186064u,
                                   altitude);
}

/* Category of the preview owner's current target, or 0. */
static int16_t owner_category(void)
{
    ef_addr32 owner = EF_U32(PREVIEW_OWNER);
    int32_t k = (int8_t)EF_U8(owner + 0x1d7u);

    if (k == 0x14)
        return 0;
    return (int16_t)(int8_t)EF_U8(owner + (uint32_t)(k * 3) + 0x19bu);
}

/* 0x616e4: the symbol of contact REC at BLIP: lock box, jam cross, the
 * altitude bracket of the selected target, the firing cue and the shape
 * of its kind. */
static void draw_contact_symbol_616e4(const radar_blip *blip, ef_addr32 rec)
{
    int32_t x = blip->x, y = blip->y;
    int32_t size = EF_U8(SYMBOL_SIZE);
    int32_t h = size >> 1;
    int16_t cue = (int16_t)(size * 4);
    char label[2];
    uint8_t flags = EF_U8(rec + 8u);

    label[0] = (char)(EF_U8(rec + 0xau) + 'A');
    label[1] = 0;
    if (flags & 1u) {
        dashed_line(x - 2 - h, y - 2 - h, x + 2 + h, y - 2 - h, 0xfu);
        dashed_line(x + 2 + h, y - 2 - h, x + 2 + h, y + 2 + h, 0xfu);
        dashed_line(x + 2 + h, y + 2 + h, x - 2 - h, y + 2 + h, 0xfu);
        dashed_line(x - 2 - h, y + 2 + h, x - 2 - h, y - 2 - h, 0xfu);
    }
    if (EF_U8(rec + 8u) & 2u) {
        line(x - 8, y - 8, x + 8, y + 8, 0xfu);
        line(x + 8, y - 8, x - 8, y + 8, 0xfu);
    }
    if (EF_U8(rec + 8u) & 1u) {
        ef_addr32 selected = EF_U32(SELECTED_OBJECT);

        /* ORIGINAL BUG: without a selected target the original compares
         * Y against uninitialised bracket ends; here the cue is skipped. */
        if (selected != 0u &&
            (int8_t)EF_U8(EF_U32(PREVIEW_OWNER) + 0x1d7u) != 0x14) {
            int32_t position[3];
            int32_t metric, ceiling, floor_, top, bottom, scale;
            int16_t category;

            position[0] = EF_S32(selected) >> 8;
            position[1] = EF_S32(selected + 4u) >> 8;
            position[2] = EF_S32(selected + 8u) >> 8;
            metric = position_delta_metric(ef_guest_address(position)) / 64;
            ceiling = EF_S32(0x00197234u) / 64;
            floor_ = EF_S32(0x00197240u) / 64;
            scale = EF_S16(PAGE_HEIGHT);
            top = y - (ceiling - metric) * scale / EF_S32(RANGE_SCALE);
            bottom = y + (metric - floor_) * scale / EF_S32(RANGE_SCALE);
            if (ceiling < floor_)
                top = bottom = 1000;
            line(x, top, x, bottom, 0xfu);
            if (EF_U8(PAGE_MODE) != 2u)
                line(x + 1, top, x + 1, bottom, 0xfu);
            line(x - 2, top, x + 2, top, 0xfu);
            line(x - 2, bottom, x + 2, bottom, 0xfu);
            category = owner_category();
            if (top < y && y < bottom && !(EF_U8(rec + 8u) & 2u) && (EF_U8(rec + 8u) & 4u) &&
                category != 1 &&
                EF_U8(0x0012bc94u + (uint32_t)(int32_t)category * 0x91u) == 1u) {
                if (category != 2) {
                    if (EF_U8(0x001f909bu) == 0u)
                        claim_ui_slot_801e4(0x1b, 0u, 0u);
                    EF_U8(0x001f909bu) = 1u;
                }
                if (EF_S16(TARGET_RANGE) > 0x19) {
                    if (EF_S16(CENTRE_X) < blip->x)
                        cue = (int16_t)-cue;
                    fill_rect_clipped_cec00(0xcu, x + cue - 0xb, y - 1, x + cue + 0xa, y + 5);
                    if (EF_U8(PAGE_MODE) != 0u)
                        text(0xfu, x + cue - 10, y, 0x0012ff32u /* "SCHUSS" */);
                }
            }
        }
    }
    switch (EF_U8(rec + 0xbu)) {
    case 1: {
        uint32_t colour;

        switch (EF_U8(rec + 9u)) {
        case 1: colour = 2u; break;
        case 0: case 4: colour = 0xcu; break;
        default: colour = 0xfu; break;
        }
        if (EF_U8(PAGE_MODE) == 2u) {
            fill_rect_clipped_cec00(0xfu, x - h, y - h - 1, x + h, y + h + 1);
            fill_rect_clipped_cec00(colour, x - h + 1, y - h, x + h - 1, y + h);
            if ((int8_t)EF_U8(rec + 0xau) >= 0)
                draw_formatted_text_mode_48bb0(3u, 1u, (int16_t)(x - 1), (int16_t)(y - 2),
                                               ef_guest_address(label));
        } else {
            fill_rect_clipped_cec00(colour, x - h, y - h - 1, x + h, y + h + 1);
        }
        break;
    }
    case 2: {
        uint32_t colour = EF_U8(rec + 9u) == 1u ? 2u : 0xcu;
        int32_t q = size >> 2;

        if (EF_U8(PAGE_MODE) == 2u) {
            fill_rect_clipped_cec00(0xfu, x - size, y - q - 1, x + size, y + q + 1);
            fill_rect_clipped_cec00(colour, x - size + 1, y - q, x + size - 1, y + q);
        } else {
            fill_rect_clipped_cec00(colour, x - size, y - q - 1, x + size, y + q + 1);
        }
        if (EF_U8(rec + 8u) & 1u) {
            line(x - 2 * size, y, x - size + 1, y, 0xfu);
            line(x + 2 * size, y, x + size - 1, y, 0xfu);
            line(x, y - 2 * size, x, y - 2 * size + 1, 0xfu);
            line(x, y + 2 * size, x, y + 2 * size - 1, 0xfu);
        }
        break;
    }
    case 3:
        fill_rect_clipped_cec00(0xdu, x, y, x + 1, y + 1);
        break;
    case 4:
        fill_rect_clipped_cec00(0xeu, x, y, x + 1, y + 1);
        break;
    default:
        break;
    }
}

/* Displace a jammed blip by the low bits of the player position. Returns 0
 * when the blip is not drawn. */
static int jitter(radar_blip *blip)
{
    if (EF_U8(JAMMED) == 0u)
        return 1;
    blip->x = (int16_t)(blip->x + (EF_U8(PLAYER_X) & 0x1fu));
    blip->y = (int16_t)(blip->y + (EF_U8(PLAYER_Y) & 0x1fu));
    return (EF_U8(PLAYER_X) & 0x1fu) != 0u && (EF_U8(PLAYER_Y) & 0x1fu) != 0u;
}

/* 0x61dd8: contact REC at map position (X, Z) on a plan or map page. */
static void plot_plan_contact_61dd8(uint8_t page, int32_t px, int32_t pz, ef_addr32 rec)
{
    ef_addr32 layout = page_record(page);
    radar_blip blip;
    int32_t scale = EF_S16(PAGE_HEIGHT);

    blip.colour = 7;
    if (EF_S16(MAP_SHIFT) != 0) {
        int32_t shift = EF_S16(MAP_SHIFT);

        blip.x = (int16_t)(EF_S16(layout) +
                           ((px - EF_S32(OWN_X)) * scale << shift) / EF_S32(RANGE_SCALE));
        blip.y = (int16_t)(EF_S16(layout + 2u) -
                           ((pz - EF_S32(OWN_Z)) * scale << shift) / EF_S32(RANGE_SCALE));
    } else {
        blip.x = (int16_t)(px * scale / EF_S32(RANGE_SCALE) + EF_S16(layout));
        blip.y = (int16_t)(EF_S16(layout + 2u) + scale / 2 - pz * scale / EF_S32(RANGE_SCALE));
    }
    if (!jitter(&blip))
        return;
    if (EF_U16(rec) != 0u)
        line(blip.x, blip.y, blip.x - EF_S16(rec + 2u) / 10, blip.y + EF_S16(rec + 6u) / 10,
             0xfu);
    draw_contact_symbol_616e4(&blip, rec);
    if ((EF_U8(rec + 8u) & 1u) && EF_U8(MAP_OVERLAY) != 0u)
        draw_node_label_5fbd8(EF_S16(rec + 0xcu), page);
}

/* 0x61fac: contact REC at range Z and height Y on a side page. */
static void plot_side_contact_61fac(uint8_t page, int32_t pz, int32_t py, ef_addr32 rec)
{
    ef_addr32 layout = page_record(page);
    radar_blip blip;
    int32_t scale = EF_S16(PAGE_WIDTH);

    blip.colour = 0xc;
    blip.x = (int16_t)(pz * scale / EF_S32(RANGE_SCALE) + (EF_S16(layout) - scale / 2));
    blip.y = (int16_t)(py * scale / EF_S32(RANGE_SCALE) + EF_S16(layout + 2u));
    if (!jitter(&blip))
        return;
    if (EF_U16(rec) != 0u)
        line(blip.x, blip.y, blip.x - EF_S16(rec + 6u) / 10, blip.y - EF_S16(rec + 4u) / 10,
             0xfu);
    draw_contact_symbol_616e4(&blip, rec);
}

/* 0x620c8: contact REC at (X, Y) on a B-scope page. */
static void plot_cross_contact_620c8(uint8_t page, int32_t px, int32_t py, ef_addr32 rec)
{
    ef_addr32 layout = page_record(page);
    radar_blip blip;
    int32_t scale = EF_S16(PAGE_HEIGHT);

    blip.colour = 6;
    blip.x = (int16_t)(px * scale / EF_S32(RANGE_SCALE) + EF_S16(layout));
    blip.y = (int16_t)(py * scale / EF_S32(RANGE_SCALE) + EF_S16(layout + 2u));
    if (!jitter(&blip))
        return;
    if (EF_U16(rec) != 0u)
        line(blip.x, blip.y, blip.x - EF_S16(rec + 2u) / 10, blip.y + EF_S16(rec + 4u) / 10,
             0xfu);
    draw_contact_symbol_616e4(&blip, rec);
}

typedef void (*contact_plotter)(uint8_t page, int32_t a, int32_t b, ef_addr32 rec);

/* Plot the hidden-label units, then the tracked units, with PLOT taking
 * the position words at offsets A and B. */
static void plot_contacts(uint8_t page, contact_plotter plot, uint32_t a, uint32_t b)
{
    uint16_t i = EF_U16(UNIT_COUNT);

    while (i != 0u) {
        ef_addr32 rec, pos;

        i--;
        rec = UNIT_RECORDS + (uint32_t)(int32_t)(int16_t)i * 0x17u;
        pos = UNIT_POSITIONS + (uint32_t)(int32_t)(int16_t)i * 12u;
        if ((int8_t)EF_U8(rec + 0xau) < 0)
            plot(page, EF_S32(pos + a), EF_S32(pos + b), rec);
    }
    i = EF_U16(TRACK_COUNT);
    while (i != 0u) {
        uint32_t unit;

        i--;
        unit = EF_U8(TRACK_LIST + (uint32_t)(int32_t)(int16_t)i * 8u);
        plot(page, EF_S32(UNIT_POSITIONS + unit * 12u + a),
             EF_S32(UNIT_POSITIONS + unit * 12u + b), UNIT_RECORDS + unit * 0x17u);
    }
}

/* 0x621cc: contacts of a plan or map page. */
static void plot_plan_contacts_621cc(uint8_t page)
{
    ef_addr32 locked;

    plot_contacts(page, plot_plan_contact_61dd8, 0u, 8u);
    if (EF_U8(PAGE_MODE) != 2u || EF_S16(LOCKED_ID) == -1)
        return;
    locked = lookup_filtered_indexed_object(EF_S16(LOCKED_ID));
    if (locked == 0u)
        return;
    label_box_5fc80(page);
    if (EF_S16(LOCKED_ID) != -1 && EF_U8(MAP_OVERLAY) == 0u &&
        active_unit_record_contains(EF_S16(LOCKED_ID)))
        draw_target_data_5f99c(locked, page);
}

static void finish_scope_contacts(uint8_t page)
{
    if (EF_U8(PAGE_MODE) != 2u)
        return;
    label_box_5fc80(page);
    if (EF_S16(LOCKED_ID) != -1 && active_unit_record_contains(EF_S16(LOCKED_ID)))
        draw_target_data_5f99c(EF_U32(SELECTED_OBJECT), page);
}

/* 0x622b8: contacts of a side page. */
static void plot_side_contacts_622b8(uint8_t page)
{
    plot_contacts(page, plot_side_contact_61fac, 8u, 4u);
    finish_scope_contacts(page);
}

/* 0x62388: contacts of a B-scope page. */
static void plot_cross_contacts_62388(uint8_t page)
{
    plot_contacts(page, plot_cross_contact_620c8, 0u, 4u);
    finish_scope_contacts(page);
}

static void draw_page(uint8_t page)
{
    if (EF_U8(MAP_OVERLAY) != 0u) {
        draw_map_page_610a8(page);
        plot_plan_contacts_621cc(page);
    } else if (EF_U8(RADAR_PLAN_MODE) == 0u) {
        draw_plan_page_60310(page);
        plot_plan_contacts_621cc(page);
    } else if (EF_U8(RADAR_PLAN_MODE) == 2u) {
        draw_cross_page_60ec4(page);
        plot_cross_contacts_62388(page);
    } else {
        draw_side_page_608f8(page);
        plot_side_contacts_622b8(page);
    }
    leave_scroll_mode_c39ac();
}

/* 0x632fc: the radar page PAGE of a multifunction display. During scene
 * transitions 1, 2 and 4 the radar is drawn on page 5 (0x63654). */
void draw_radar_page_632fc(int32_t page)
{
    uint8_t state = EF_U8(SCENE_STATE);

    if (state == 0u)
        draw_page((uint8_t)page);
    else if (state == 1u || state == 2u || state == 4u)
        draw_page(5u);
}
