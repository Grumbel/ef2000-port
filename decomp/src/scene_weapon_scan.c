/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include <stdint.h>

/* 0x00090438  size 0x223. EDX/EBX/ECX are the position, scale and other
 * position; the stack word is the weapon selector. EAX is unused. A failing
 * scaled-range or shifted-scale test returns zero immediately. */
int32_t scan_external_scene_weapons(uint32_t unused, int32_t x, int32_t scale,
                                    int32_t z, int16_t weapon)
{
    uint8_t checked = 0;
    int32_t hits = 0;
    uint8_t weapon_code;
    (void)unused;
    weapon_code = tfx2_weapon_type_8ac64(weapon);
    if ((double)scale * g_weapon_scan_scale * g_weapon_scan_step < g_weapon_scan_floor) {
        return 0;
    }
    if (g_map_row_count > 0) {
        int32_t z_cell = z >> 8;
        int32_t x_cell = x >> 8;
        int16_t row = 0;
        for (;;) {
            if (row != 0xff) {
                uint8_t *record = (uint8_t *)ef_guest_memory_ptr(g_ground_sites) +
                    (int32_t)row * 0x45;
                if (record[0] == 1) {
                    int16_t slot;
                    for (slot = 0; slot < 10; ++slot) {
                        uint32_t slot_off = 0x28u + (uint32_t)slot * 2u;
                        int16_t link = (int16_t)((uint16_t)record[slot_off] |
                            (uint16_t)((uint16_t)record[slot_off + 1u] << 8));
                        ef_addr32 node_addr;
                        ef_scene_node *node;
                        uint8_t kind;
                        uint8_t group;
                        if (link == 0) {
                            continue;
                        }
                        node_addr = lookup_scene_node(link);
                        if (node_addr == 0) {
                            continue;
                        }
                        node = (ef_scene_node *)ef_guest_memory_ptr(node_addr);
                        kind = node->kind;
                        group = 2;
                        if (kind >= 0x1b) {
                            group = 1;
                            kind = (uint8_t)(kind - 0x1b);
                        }
                        if ((int32_t)abs_cf94a((int32_t)node->position[0] - x) > 0x80000) {
                            continue;
                        }
                        if ((int32_t)abs_cf94a((int32_t)node->position[2] - z) > 0x80000) {
                            continue;
                        }
                        if ((node->state_bits & 0x01) != 0 || (node->state_bits & 0x02) != 0) {
                            continue;
                        }
                        if (node_addr == g_current_scene_node) {
                            continue;
                        }
                        if (checked == 0) {
                            uint32_t shift = cell_distance_at_7b16c(0, x_cell, z_cell) + 8u;
                            int32_t shifted = scale >> (shift & 31u);
                            if ((double)shifted < g_weapon_scan_shift_floor) {
                                return 0;
                            }
                            checked = 1;
                        }
                        if (segment_hits_object_d0470(node->segment_id,
                                                      (int32_t)node->position[0] >> 8,
                                                      (int32_t)node->position[1] >> 8,
                                                      (int32_t)node->position[2] >> 8) == 0) {
                            continue;
                        }
                        ++hits;
                        dispatch_scene_node_event(
                            (int16_t)((uint32_t)node->index_packed >> 16),
                            (int16_t)weapon_code,
                            (uint8_t)lookup_mapped_code_bbdc4(group, kind, weapon_code));
                    }
                }
            }
            ++row;
            if (row >= g_map_row_count) {
                break;
            }
        }
    }
    return hits;
}
