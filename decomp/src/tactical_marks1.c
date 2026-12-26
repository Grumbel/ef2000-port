/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_gui_cursor_097.h"
#include "ef_mem.h"

/* Tactical map markers. */

/* 0x5d48c, 148 bytes. Draw a diamond of four lines around (x, y); the half-size is the word at 0x1a6ce8 shifted by the zoom byte 0x12b369 and the colour is 0x128148. */
void draw_diamond_5d48c(uint32_t x, uint32_t y)
{
    int32_t s = (int16_t)(uint16_t)((uint32_t)(uint16_t)g_mode_limit_second << g_tactical_display_mode);
    int32_t cx = (int16_t)x, cy = (int16_t)y;
    uint32_t colour = g_hud_colour;
    draw_tactical_line(cy - s, cx, cy, cx - s, colour);
    draw_tactical_line(cy, cx + s, cy - s, cx, colour);
    draw_tactical_line(cy + s, cx, cy, cx + s, colour);
    draw_tactical_line(cy, cx - s, cy + s, cx, colour);
}

/* 0x8873c, 148 bytes. Walk the object ring at 0x20f160: for each object of the current side whose link equals link, whose class byte matches kind and for which a random percentage is below chance, re-link it to new_link. */
void relink_random_objects_8873c(int32_t chance, ef_addr32 link, uint32_t kind, ef_addr32 new_link)
{
    uint32_t node = EF_PROJECTILE(g_object_list_head)->next;
    while (node != g_object_list_end) {
        if (EF_PROJECTILE(node)->player == g_local_player &&
            link == EF_PROJECTILE(node)->target &&
            (uint8_t)kind == g_weapon_type_records[EF_PROJECTILE(node)->type].guidance) {
            int16_t r = (int16_t)(half_word_9c960() % 100u);
            if (r < (int16_t)chance && new_link != 0u) {
                update_object_with_link(EF_PROJECTILE(node)->target, node);
                EF_PROJECTILE(node)->decoy = 1u;
                EF_PROJECTILE(node)->target_index = 0xffu;
                EF_PROJECTILE(node)->target = new_link;
            }
        }
        node = EF_PROJECTILE(node)->next;
    }
}

/* Overlay geometry and its per-entry text and animation metadata. */
typedef struct {
    int16_t top;
    int16_t left;
    int16_t bottom;
    int16_t right;
    uint8_t text_data[11];
    uint8_t animated;
    uint16_t path_index;
} ef_overlay_rectangle;
EF_STATIC_ASSERT(ef_overlay_rectangle_size, sizeof(ef_overlay_rectangle) == 22);
EF_STATIC_ASSERT(ef_overlay_animation_offset, offsetof(ef_overlay_rectangle, animated) == 19);
EF_STATIC_ASSERT(ef_overlay_path_offset, offsetof(ef_overlay_rectangle, path_index) == 20);

extern int16_t g_overlay_rectangle_count;
extern uint8_t g_overlay_previous_hit;
extern int8_t g_overlay_animated_rectangle;
extern int16_t g_overlay_parameter_index;
extern int16_t g_path_animation_stage;
extern int16_t g_path_animation_delta;
extern int16_t g_path_animation_path_index;
#ifdef EF_DECOMP_NATIVE
#define g_overlay_rectangle_count EF_S16(0x001616e6u)
#define g_overlay_previous_hit EF_U8(0x001616edu)
#define g_overlay_animated_rectangle (*(int8_t *)ef_guest_memory_ptr(0x00161e21u))
#define g_overlay_parameter_index EF_S16(0x00161e1eu)
#define g_path_animation_stage EF_S16(0x00161e16u)
#define g_path_animation_delta EF_S16(0x00161e18u)
#define g_path_animation_path_index EF_S16(0x00161e1au)
#endif

static const ef_overlay_rectangle *overlay_rectangle(int index)
{
    return ef_guest_memory_ptr(0x00485400u + index * sizeof(ef_overlay_rectangle));
}

/* 0xf3214. Draw the overlay outlines on four successive display pages. */
void draw_overlay_pages_f3214(void)
{
    int page;

    load_buffer_from_frame_a();
    flip_video_page();
    apply_palette_d663c(0x00425c8cu);

    for (page = 4; page > 0; --page) {
        const ef_addr32 color = 0x00161e10u + page;
        int index;

        load_buffer_from_frame_a();
        for (index = 0; index < g_overlay_rectangle_count; ++index) {
            const ef_overlay_rectangle *rect = overlay_rectangle(index);

            renderer_viewport_six_e7a34(rect->left, rect->bottom,
                                      rect->left, rect->top,
                                      EF_U8(color), (uint16_t)g_overlay_colour);
            renderer_viewport_six_e7a34(rect->right, rect->bottom,
                                      rect->left, rect->bottom,
                                      EF_U8(color), (uint16_t)g_overlay_colour);
            renderer_viewport_six_e7a34(rect->right, rect->top,
                                      rect->right, rect->bottom,
                                      EF_U8(color), (uint16_t)g_overlay_colour);
            renderer_viewport_six_e7a34(rect->left, rect->top,
                                      rect->right, rect->top,
                                      EF_U8(color), (uint16_t)g_overlay_colour);
        }
        flip_video_page();
    }
}

typedef struct {
    uint32_t first;
    uint32_t second;
    int16_t params[6];
} ef_hover_parameter_block;
EF_STATIC_ASSERT(ef_hover_parameter_size, sizeof(ef_hover_parameter_block) == 20);
EF_STATIC_ASSERT(ef_hover_parameter_words_offset, offsetof(ef_hover_parameter_block, params) == 8);

enum {
    OVERLAY_ENTER_PARAMETERS = 0x00161dd4u,
    OVERLAY_LEAVE_PARAMETERS = 0x00161d98u
};

static void apply_hover_parameters(ef_addr32 table)
{
    int16_t index = g_overlay_parameter_index;
    const ef_hover_parameter_block *block =
        ef_guest_memory_ptr(table + (int32_t)index * sizeof(*block));

    set_pointer_image(block->first, block->second,
                          (uint32_t)(int32_t)block->params[0],
                          (uint32_t)(int32_t)block->params[1],
                          (uint32_t)(int32_t)block->params[2],
                          (uint32_t)(int32_t)block->params[3],
                          (uint32_t)(int32_t)block->params[4],
                          (uint32_t)(int32_t)block->params[5]);
}

/* 0xf3714. Update the overlay animation on a pointer enter or leave
 * and return the one-based index of the first matching rectangle. */
uint32_t gui_display_hit_test_097(int32_t x, int32_t y)
{
    int16_t count = g_overlay_rectangle_count;
    uint8_t hit = 0;
    int index;

    for (index = 0; index < count; ++index) {
        const ef_overlay_rectangle *rect = overlay_rectangle(index);

        if ((int16_t)x < rect->top ||
            (int16_t)x > rect->bottom ||
            (int16_t)y < rect->left ||
            (int16_t)y > rect->right)
            continue;

        hit = (uint8_t)(index + 1);
        if (index != g_overlay_animated_rectangle && rect->animated != 0) {
            g_overlay_animated_rectangle = (int8_t)index;
            g_path_animation_delta = -1;
            g_path_animation_stage = 4;
            g_path_animation_path_index = (int16_t)rect->path_index;
        }
        break;
    }

    g_overlay_rectangle_count = count;
    if (hit != 0 && g_overlay_previous_hit == 0) {
        apply_hover_parameters(OVERLAY_ENTER_PARAMETERS);
    } else if (hit == 0 && g_overlay_previous_hit != 0) {
        int8_t animated_index;

        apply_hover_parameters(OVERLAY_LEAVE_PARAMETERS);
        animated_index = g_overlay_animated_rectangle;

        if (animated_index != -1 && overlay_rectangle(animated_index)->animated != 0) {
            g_path_animation_delta = 1;
            g_overlay_animated_rectangle = -1;
        }
    }
    g_overlay_previous_hit = hit;
    return hit;
}

/* 0xf3610, 148 bytes. Draw the segments of path record index (42-byte records at 0x484be0, count in the first word): one 0xe7a34 call per segment but the last, with the colour byte selected from 0x161e10. */
void draw_path_segments_f3610(uint32_t index)
{
    uint32_t rec = (uint32_t)((int32_t)(int16_t)index * 0x2a);
    int16_t i;
    leave_scroll_mode_c39ac();
    load_buffer_from_frame_a();
    for (i = 0; (int32_t)i < (int32_t)EF_S16(rec + 0x484be0u) - 1; i++) {
        uint32_t p = rec + (uint32_t)(int32_t)i * 4u;
        guest_fn_e7a34_x((uint32_t)(int32_t)EF_S16(p + 0x484be8u),
                         (uint32_t)(int32_t)EF_S16(p + 0x484be6u),
                         (uint32_t)(int32_t)EF_S16(p + 0x484be4u),
                         (uint32_t)(int32_t)EF_S16(p + 0x484be2u),
                         EF_U8(0x00161e10u + (uint32_t)(int32_t)g_path_animation_stage),
                         (uint32_t)(int32_t)g_overlay_colour);
    }
    flip_video_page();
    draw_to_video_frame();
    draw_pointer();
}

/* 0x85f78, 148 bytes. Starting after the current slot (byte +0x1d7) of the player's unit, scan its 20 three-byte slots (+0x198) cyclically for one of class key whose count word (+0x19c) is non-zero and whose type byte is not 0x21/0x22. Returns the slot, 0x13 (after storing key at 0x12bd25) or 0x14 for none. */
uint16_t next_matching_slot_85f78(uint32_t key)
{
    ef_addr32 unit = lookup_filtered_indexed_object((int32_t)g_watched_unit);
    int16_t slot;
    key &= 0xffu;
    if (EF_UNIT(unit)->selected_store == EF_UNIT_NO_STORE)
        return 0x14u;
    slot = EF_UNIT(unit)->selected_store;
    for (;;) {
        uint32_t base;
        int32_t type;
        slot++;
        if ((int32_t)slot >= 0x14)
            slot = 0;
        if (slot == 0x13) {
            EF_U8(0x0012bd25u) = (uint8_t)key;
            return (uint16_t)slot;
        }
        if (slot == (int16_t)EF_UNIT(unit)->selected_store)
            return 0x14u;
        base = unit + (uint32_t)(int32_t)slot * 3u;
        type = EF_S32(base + 0x198u) >> 24; /* -1: empty */
        if (key != EF_U8(0x0012bc94u + (uint32_t)(type * 0x91)))
            continue;
        if (EF_U16(base + 0x19cu) == 0u)
            continue;
        if (type == 0x21 || type == 0x22)
            continue;
        return (uint16_t)slot;
    }
}

/* 0x9e3f8, 155 bytes. Make a page current: record it at 0x41722a/0x417174/0x41717c and, when its table entry has flag 1, clear the eight words (+2..+0x10) and eight bytes (+0x14..) of each of its 0x1d-byte sub-records before notifying action 0. */
void select_page_9e3f8(uint32_t page)
{
    ef_addr32 obj, entry;
    uint32_t i, j;
    g_active_page_identifier = (uint16_t)page;
    obj = (uint32_t)lookup_id_b3f58((int32_t)(int16_t)page);
    entry = EF_U32(0x0040d200u + (uint32_t)EF_U16(obj) * 4u);
    g_active_page_record_data = obj;
    if (EF_U8(entry + 5u) & 1u) {
        for (i = 0; i < EF_U8(entry + 1u); i++) {
            uint32_t base = obj + 0xbu + i * 0x1du;
            for (j = 0; j < 8u; j++) {
                EF_U8(base + 0x14u + j) = 0u;
                EF_U16(base + 2u + j * 2u) = 0u;
            }
        }
    }
    g_active_page_point_data = entry;
    notify_tactical_action((int32_t)(int16_t)page, 0u);
}

/* 0x110790, 156 bytes. Load run-length palette blocks into the 768-byte table at 0x4dd9b0: a count byte, then per block a start delta and an entry count (0 means 256) followed by 3 bytes per entry. Calls the hook at 0x17d61c afterwards if set. */
void load_palette_blocks_110790(ef_addr32 data)
{
    uint32_t blocks = EF_U8(data);
    uint32_t p = data + 2u;
    uint32_t b;
    uint8_t cur = 0u;
    for (b = 0; (int16_t)b < (int16_t)blocks; b++) {
        int16_t n = (int16_t)EF_U8(p + 1u);
        int16_t k;
        cur = (uint8_t)(cur + EF_U8(p));
        p += 2u;
        if (n == 0)
            n = 0x100;
        for (k = 0; (int32_t)k < (int32_t)n * 3; k++)
            EF_U8(0x004dd9b0u + (uint32_t)cur * 3u + (uint32_t)(int32_t)k) = EF_U8(p++);
    }
    if (EF_U32(0x0017d61cu) != 0u)
        guest_callptr_eax_x(EF_U32(0x0017d61cu), 0x004dd9b0u);
}

/* 0xc9238, 171 bytes. Store a clip rectangle (a, b, c-1, d-1) at 0x15b60e..0x15b61c, build the two 64-entry shade tables at 0x41f3f0 on first use, then select table s0 and run 0xc4b95 on the rectangle block. */
void set_clip_and_shade_c9238(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t shade)
{
    uint32_t t, k;
    EF_U16(0x0015b614u) = (uint16_t)b;
    EF_U16(0x0015b610u) = (uint16_t)b;
    EF_U16(0x0015b61au) = (uint16_t)a;
    EF_U16(0x0015b60eu) = (uint16_t)a;
    EF_U16(0x0015b61cu) = (uint16_t)(d - 1u);
    EF_U16(0x0015b618u) = (uint16_t)(d - 1u);
    EF_U16(0x0015b616u) = (uint16_t)(c - 1u);
    EF_U16(0x0015b612u) = (uint16_t)(c - 1u);
    if (EF_U8(0x0015b61eu) == 0u) {
        EF_U8(0x0015b61eu) = 1u;
        for (t = 0; t < 2u; t++)
            for (k = 0; k < 0x40u; k++)
                fill_bytes_b3fb0(0x0041f3f0u + t * 0x100u + k * 4u, (uint8_t)k, 4u);
    }
    g_texture_atlas_page_index = 0u;
    g_renderer_texture_source = 0x0041f3f0u + (shade & 0xffu) * 4u;
    guest_fn_c4b95_x(0x0015b5fcu);
}

/* 0x74ed8, 219 bytes. Randomly raise the twelve 0..100 counters (+0x18e) of the object found for key by up to n, redrawing its entries first when the counter is zero and the object is not flagged 4 or 8. */
void raise_random_counters_74ed8(uint32_t key, uint32_t n)
{
    ef_addr32 obj = lookup_filtered_indexed_object((int32_t)(int16_t)key);
    uint32_t j;
    if (obj == 0u || (int16_t)n <= 0)
        return;
    for (j = 0; j < 12u; j++) {
        uint32_t rem2, add, v;
        if ((half_word_9c960() & 0xffffu) % 2u == 0u)
            continue;
        if (!(EF_UNIT(obj)->flags & EF_UNIT_DYING) && !(EF_UNIT(obj)->flags & EF_UNIT_FREE) && EF_UNIT(obj)->damage[j] == 0u)
            draw_object_entries_46168((uint32_t)(int32_t)(int16_t)key, (uint32_t)(int32_t)EF_S16(0x00128524u + j * 2u), 0u, 0u, 0u);
        rem2 = (half_word_9c960() & 0xffffu);
        add = rem2 % (uint32_t)(int32_t)(int16_t)n;
        v = (uint8_t)(EF_UNIT(obj)->damage[j] + add);
        EF_UNIT(obj)->damage[j] = (uint8_t)v;
        if (v > 100u)
            EF_UNIT(obj)->damage[j] = 100u;
    }
}

/* 0x22f28, 241 bytes. Draw the HUD indicator for slot idx (10-byte records at 0x127a96): if its text slot exists and its enable byte (0x1a81d8, offset 5 for slots above 2) is set, set up the scaled table and plot the indicator at the position scaled by 1/4 and 3/8 from the record's words. */
void draw_indicator_22f28(uint32_t index)
{
    int32_t idx = (int16_t)index;
    uint32_t rec = (uint32_t)(idx * 10);
    int32_t px, py;
    if (get_texture_slot(EF_S32(rec + 0x127a9du) >> 24) == 0u)
        return;
    if (EF_U8(0x001a81d8u + (uint32_t)(idx - (idx > 2 ? 5 : 0))) == 0u)
        return;
    set_up_dial(0xedu, 0x1eu, 0xfu, 6u, 0xdu, 1u, 1u);
    guest_fn_387e0_x((uint16_t)g_view_pitch, (uint16_t)g_view_roll);
    px = (int32_t)EF_S16(rec + 0x127a9eu) / 4 + (int32_t)EF_S16(rec + 0x127a9au);
    py = (int32_t)EF_S16(rec + 0x127a9cu) * 3 / 8 + (int32_t)EF_S16(rec + 0x127a98u);
    guest_fn_38be8_x((uint32_t)(EF_S32(rec + 0x127a9du) >> 24), (int32_t)(int16_t)py, (int32_t)(int16_t)px);
}

/* 0x5c8e0, 242 bytes. Walk the 12-byte point table at 0x1fd098 from the current index (0x20f19a) backwards in steps of n = remaining/50 + 1, projecting each point with 0x15c0ea and drawing a line between consecutive visible projections; stores the last projection at *out. Returns 0 when nothing is left to draw, else 1. */
uint32_t draw_trail_5c8e0(ef_addr32 out)
{
    int16_t left = (int16_t)g_probe_flight_time;
    int16_t pos = (int16_t)g_probe_trail_index;
    int32_t step = (int32_t)left / 50 + 1;
    uint32_t cur = 0u, prev = 0u;
    uint8_t flag = 0u, prev_flag = 0u;
    if (left == 0)
        return 0u;
    while (left > 0) {
        uint32_t ent = 0x001fd098u + (uint32_t)((int32_t)pos * 12);
        flag = (uint8_t)guest_fn_15c0ea_x(EF_U32(ent + 8u) << 8, EF_U32(ent + 4u) << 8, EF_U32(ent) << 8, (uint32_t)(uintptr_t)&cur);
        if ((uint16_t)left != g_probe_flight_time && flag != 0u && prev_flag != 0u)
            draw_tactical_line((int16_t)(cur >> 16), (int16_t)cur, (int16_t)(prev >> 16), (int16_t)prev, g_hud_colour);
        prev = cur;
        pos = (int16_t)(pos - step);
        left = (int16_t)(left - step);
        prev_flag = flag;
        if (pos < 0)
            pos = 0xc7;
    }
    EF_U32(out) = cur;
    return 1u;
}
