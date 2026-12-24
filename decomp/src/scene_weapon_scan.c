/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include <stdint.h>

/* 0x00090438  size 0x223. EDX/EBX/ECX are the position, scale and other
 * position; the stack word is the weapon selector. EAX is unused. A failing
 * scaled-range or shifted-scale test returns zero immediately. */
int32_t blast_ground_units(uint32_t unused, int32_t x, int32_t scale,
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
    if (g_ground_site_count > 0) {
        int32_t z_cell = z >> 8;
        int32_t x_cell = x >> 8;
        int16_t row = 0;
        for (;;) {
            if (row != 0xff) {
                const ef_ground_site *site = EF_GROUND_SITE(row);
                if (site->in_scene == 1) {
                    int16_t slot;
                    for (slot = 0; slot < EF_SITE_UNITS; ++slot) {
                        int16_t link = site->units[slot];
                        ef_addr32 node_addr;
                        ef_scene_node *node;
                        uint8_t type;
                        uint8_t group;
                        if (link == 0) {
                            continue;
                        }
                        node_addr = lookup_scene_node(link);
                        if (node_addr == 0) {
                            continue;
                        }
                        node = (ef_scene_node *)ef_guest_memory_ptr(node_addr);
                        type = node->type;
                        group = 2;
                        if (type >= EF_SITE_SHIPS) {
                            group = 1;
                            type = (uint8_t)(type - EF_SITE_SHIPS);
                        }
                        if ((int32_t)abs_cf94a((int32_t)node->position[0] - x) > 0x80000) {
                            continue;
                        }
                        if ((int32_t)abs_cf94a((int32_t)node->position[2] - z) > 0x80000) {
                            continue;
                        }
                        if ((node->flags & EF_SCENE_NODE_DESTROYED) != 0 || (node->flags & EF_SCENE_NODE_GONE) != 0) {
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
                        if (segment_hits_object_d0470(node->shape,
                                                      (int32_t)node->position[0] >> 8,
                                                      (int32_t)node->position[1] >> 8,
                                                      (int32_t)node->position[2] >> 8) == 0) {
                            continue;
                        }
                        ++hits;
                        dispatch_scene_node_event(
                            node->number,
                            (int16_t)weapon_code,
                            (uint8_t)lookup_mapped_code_bbdc4(group, type, weapon_code));
                    }
                }
            }
            ++row;
            if (row >= g_ground_site_count) {
                break;
            }
        }
    }
    return hits;
}
