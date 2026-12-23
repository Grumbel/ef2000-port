/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

typedef struct EF_PACKED radar_contact {
    int32_t x, height, y;
    uint8_t kind;
    uint8_t altitude_filtered;
    uint16_t reserved;
    uint8_t affiliation;
    uint8_t label;
} radar_contact;

EF_STATIC_ASSERT(radar_contact_kind, offsetof(radar_contact, kind) == 0xc);
EF_STATIC_ASSERT(radar_contact_filter, offsetof(radar_contact, altitude_filtered) == 0xd);
EF_STATIC_ASSERT(radar_contact_affiliation, offsetof(radar_contact, affiliation) == 0x10);
EF_STATIC_ASSERT(radar_contact_label, offsetof(radar_contact, label) == 0x11);

#ifndef EF_DECOMP_NATIVE
extern ef_tactical_ring_offset g_radar_ring[36];
#endif
#ifndef EF_DECOMP_NATIVE
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_radar_range_index;
#endif
#ifndef EF_DECOMP_NATIVE
extern int32_t g_radar_ranges[];
#endif
#ifndef EF_DECOMP_NATIVE
#endif
#ifndef EF_DECOMP_NATIVE
#endif
#ifndef EF_DECOMP_NATIVE
extern char g_radar_range_label[];
#endif

void draw_tactical_range_line(uint16_t color, int32_t x0, int32_t y0,
                              int32_t x1, int32_t y1)
{
    g_line_request.color = color;
    g_line_request.x0 = (int16_t)x0;
    g_line_request.y0 = (int16_t)y0;
    g_line_request.x1 = (int16_t)x1;
    g_line_request.y1 = (int16_t)y1;
    draw_current_line();
}

void draw_tactical_range_rings(const ef_tactical_ring_offset ring[36],
                               int32_t x, int32_t y, uint16_t color,
                               int thick, int radial_ticks)
{
    int32_t i;
    for (i = 0; i < 35; ++i) {
        const ef_tactical_ring_offset *first = &ring[i];
        const ef_tactical_ring_offset *second = &ring[i + 1];
        int32_t half_x0 = first->x >> 1;
        int32_t half_y0 = first->y >> 1;
        int32_t half_x1 = second->x >> 1;
        int32_t half_y1 = second->y >> 1;
        draw_tactical_range_line(color, x + first->x, y + first->y, x + second->x, y + second->y);
        draw_tactical_range_line(color, x + half_x0, y + half_y0, x + half_x1, y + half_y1);
        if (thick) {
            draw_tactical_range_line(color, x + first->x + 1, y + first->y,
                            x + second->x + 1, y + second->y);
            draw_tactical_range_line(color, x + half_x0 + 1, y + half_y0,
                            x + half_x1 + 1, y + half_y1);
            draw_tactical_range_line(color, x + first->x, y + first->y + 1,
                            x + second->x, y + second->y + 1);
            draw_tactical_range_line(color, x + half_x0, y + half_y0 + 1,
                            x + half_x1, y + half_y1 + 1);
        }
    }

    /* Close the rings before the radial ticks. Style 3 then duplicates
     * those four lines, offsetting the closing segments diagonally. */
    draw_tactical_range_line(color, x + ring[35].x, y + ring[35].y,
                    x + ring[0].x, y + ring[0].y);
    draw_tactical_range_line(color, x + (ring[35].x >> 1), y + (ring[35].y >> 1),
                    x + (ring[0].x >> 1), y + (ring[0].y >> 1));
    if (radial_ticks) {
        draw_tactical_range_line(color, x, y, x + ring[6].x, y + ring[6].y);
        draw_tactical_range_line(color, x, y, x + ring[30].x, y + ring[30].y);
    }
    if (thick) {
        draw_tactical_range_line(color, x + ring[35].x + 1, y + ring[35].y + 1,
                        x + ring[0].x + 1, y + ring[0].y + 1);
        draw_tactical_range_line(color, x + (ring[35].x >> 1) + 1,
                        y + (ring[35].y >> 1) + 1,
                        x + (ring[0].x >> 1) + 1,
                        y + (ring[0].y >> 1) + 1);
        if (radial_ticks) {
            draw_tactical_range_line(color, x + 1, y, x + 1 + ring[6].x, y + ring[6].y);
            draw_tactical_range_line(color, x + 1, y, x + 1 + ring[30].x, y + ring[30].y);
        }
    }
}

static uint32_t half_square(int32_t value)
{
    return (uint32_t)(value / 2) * (uint32_t)value;
}

static void draw_radar_contacts(int32_t x, int32_t y)
{
    ef_addr32 addr = 0;
    apply_runtime_word_negated();
    while ((addr = record_field_16_or_default(addr)) != 0u) {
        const radar_contact *contact = (const radar_contact *)ef_guest_memory_ptr(addr);
        int32_t east = (int32_t)((uint32_t)(contact->x >> 8) - (uint32_t)g_player_x);
        int32_t height = (int32_t)((uint32_t)(contact->height >> 8) - (uint32_t)g_player_height);
        int32_t north = (int32_t)((uint32_t)g_player_y - (uint32_t)(contact->y >> 8));
        int32_t range = g_radar_ranges[g_radar_range_index];
        int32_t projected[3];
        uint16_t marker_kind;

        if ((int32_t)abs_a28f2(east) > range || (int32_t)abs_a28f2(height) > range ||
            (int32_t)abs_a28f2(north) > range)
            continue;
        if ((int32_t)(half_square(east) + half_square(height) + half_square(north)) >=
            (int32_t)half_square(range))
            continue;

        projected[0] = (int32_t)((uint32_t)east * 50u) / range;
        projected[1] = (int32_t)((uint32_t)height * 50u) / range;
        projected[2] = (int32_t)((uint32_t)north * 50u) / range;
        rotate_vector_6456c(ef_guest_address(projected));

        switch (contact->kind) {
        case 1: marker_kind = contact->affiliation == 1 ? 1 : 3; break;
        case 2: marker_kind = 9; break;
        case 3: marker_kind = 5; break;
        case 4: marker_kind = 7; break;
        default: marker_kind = 0; break;
        }
        g_map_marker_alternate = marker_kind != 1;
        if (contact->altitude_filtered == 0 || g_radar_altitude_filter < 12)
            draw_map_marker_640b8((int16_t)(x + projected[0]),
                                  (int16_t)(y + projected[2]),
                                  marker_kind, contact->label);
    }
}

/* 0x646d4: Draw the rings, range labels and projected radar contacts. */
void draw_radar_display_646d4(int16_t index)
{
    const map_display_box *widget = &g_map_display_boxes[index];
    int32_t x = widget->x;
    int32_t y = widget->y;
    int32_t half_width = widget->width >> 1;
    int32_t half_height = widget->height >> 1;
    ef_addr32 slot = get_texture_slot(widget->background_slot);

    if (slot == 0u)
        return;

    enter_scroll_mode_c39f0(slot, 0x100u, 0xc0u);
    if (g_radar_ring_ready == 0)
        build_ring_table_64498();
    latch_values_ce328(x - half_width, x + half_width,
                      y - half_height, y + half_height);
    store_four_dwords_17cf9c(x - half_width, x + half_width,
                             y - half_height, y + half_height);
    draw_widget_rect_49144(index);
    draw_tactical_range_rings(g_radar_ring, x, y, 7, widget->overlays == 3, 1);
    if (widget->overlays == 2) {
        draw_formatted_text_mode_48bb0(7, 1, (int16_t)(x + 51), y,
            ef_guest_address(g_radar_range_label),
            g_radar_ranges[g_radar_range_index] / 682);
        draw_formatted_text_mode_48bb0(7, 1, (int16_t)(x + 26), y,
            ef_guest_address(g_radar_range_label),
            g_radar_ranges[g_radar_range_index] / 1364);
    }
    draw_radar_contacts(x, y);
    if (widget->overlays == 2)
        label_box_5fc80(index);
    leave_scroll_mode_c39ac();
}

/* 0x65d18, 12 bytes. Make the next radar contact the target of the radar
 * zoom. */
void zoom_to_next_radar_contact(void)
{
    g_radar_zoom_target = (int16_t)next_round_robin_record();
}
