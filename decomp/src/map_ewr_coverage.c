/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

typedef struct EF_PACKED map_overlay_entry {
    uint8_t reserved[4];
    ef_addr32 next;
    uint8_t reserved2[2];
    uint8_t kind;
    uint8_t side_index;
    uint8_t reserved3[7];
    ef_addr32 site;
} map_overlay_entry;

typedef struct EF_PACKED map_overlay_site {
    uint8_t reserved[0x20];
    ef_addr32 position;
} map_overlay_site;

typedef struct EF_PACKED map_overlay_position {
    int16_t x;
    uint16_t reserved;
    int16_t height;
} map_overlay_position;

EF_STATIC_ASSERT(map_overlay_kind_offset, offsetof(map_overlay_entry, kind) == 0xa);
EF_STATIC_ASSERT(map_overlay_site_offset, offsetof(map_overlay_entry, site) == 0x13);
EF_STATIC_ASSERT(map_overlay_position_offset, offsetof(map_overlay_site, position) == 0x20);
EF_STATIC_ASSERT(map_overlay_height_offset, offsetof(map_overlay_position, height) == 4);

extern uint8_t g_ewr_overlay_mode;
extern const int16_t g_ewr_overlay_half_widths[10];

static uint32_t ewr_overlay_color(ef_addr32 groups, uint8_t index)
{
    if ((uint16_t)group_flag_positive_cc22c(0, index, groups) != 0 && g_map_show_nato != 0)
        return 3;
    if ((uint16_t)group_flag_negative_cc1ac(0, index, groups) != 0 && g_map_show_russian != 0)
        return 1;
    if ((uint16_t)group_flag_zero_cc1ec(0, index, groups) != 0 && g_map_show_neutral != 0)
        return 4;
    return 0;
}

/* 0x4c120. Draw the selected map overlay for each matching site. */
void draw_ewr_coverage_4c120(ef_addr32 groups, ef_addr32 list)
{
    ef_addr32 address = EF_U32(list);
    int16_t half_widths[10];
    int i;

    for (i = 0; i < 10; ++i)
        half_widths[i] = g_ewr_overlay_half_widths[i];
    if (g_ewr_overlay_mode == 0)
        return;

    while (address != 0) {
        const map_overlay_entry *entry = ef_guest_memory_ptr(address);
        if (entry->kind == 0x14) {
            uint32_t color = ewr_overlay_color(groups, entry->side_index);
            if (color != 0) {
                const map_overlay_site *site = ef_guest_memory_ptr(entry->site);
                const map_overlay_position *position = ef_guest_memory_ptr(site->position);
                int16_t x = position->x;
                int16_t y = (int16_t)(400 - position->height);

                if (g_ewr_overlay_mode == 2) {
                    int16_t top = y;
                    int16_t bottom = y;
                    for (i = 0; i < 10; i += 3) {
                        int16_t left = (int16_t)(x - half_widths[i]);
                        int16_t right = (int16_t)(x + half_widths[i]);
                        draw_scaled_rect_c95ac(color, left, bottom, right, bottom);
                        draw_scaled_rect_c95ac(color, left, top, right, top);
                        top = (int16_t)(top - 3);
                        bottom = (int16_t)(bottom + 3);
                    }
                }
                if (g_ewr_overlay_mode == 1) {
                    int16_t left = (int16_t)(x - 2);
                    int16_t right = (int16_t)(x + 2);
                    int16_t top = (int16_t)(y - 2);
                    int16_t bottom = (int16_t)(y + 2);
                    draw_circle_scaled_c9680(color, x, y, 10);
                    draw_scaled_rect_c95ac(color, left, bottom, right, top);
                    draw_scaled_rect_c95ac(color, left, top, right, bottom);
                }
            }
        }
        address = entry->next;
    }
}
