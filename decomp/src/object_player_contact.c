/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <string.h>

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x88134, 344 bytes. Restore the target backlink for guided rounds.
 * If the player is targeted, test the sight line to the cockpit and
 * report the missile by guidance type to the warning receiver. */
void check_missile_contact(ef_addr32 object)
{
    ef_addr32 player = lookup_filtered_indexed_object(g_watched_unit);
    const ef_projectile *round = EF_PROJECTILE(object);
    int16_t target = round->target_index;
    int16_t id;
    double scene[3], eye[3];

    if (target != 0xff && round->suppress_steering == 0) {
        ef_addr32 unit = lookup_filtered_indexed_object(target);
        if (unit != 0 && EF_UNIT(unit)->missile == 0) {
            uint8_t category = g_weapon_type_records[round->type].target_class;
            if ((category == 1 || category == 3) && round->type != EF_ROUND_CANNON)
                update_object_remove_link(unit, object);
        }
    }

    if (player == 0 || EF_UNIT(player)->missile == 0 ||
        (uint16_t)g_watched_unit != (uint16_t)round->target_index)
        return;

    convert_scene_vector(object, ef_guest_address(scene));
    memcpy(eye, &EF_UNIT(player)->position[0], 2 * sizeof(double));
    eye[2] = EF_UNIT(player)->position[2] + g_missile_eye_offset;
    if ((uint8_t)store_scaled_vectors_7b08c((uint32_t)(uintptr_t)eye, (uint32_t)(uintptr_t)scene) != 0)
        return;

    if (round->decoy == 0)
        g_missile_warning = 1;
    id = (int16_t)(((uint32_t)round->player << 12) + round->number);
    switch (g_weapon_type_records[round->type].guidance) {
    case 1:
        g_missile_warning_infrared = 1;
        add_to_rwr_65030(3, id, 0);
        break;
    case 2:
        g_missile_warning_radar = 1;
        add_to_rwr_65030(4, id, 0);
        break;
    }
}
