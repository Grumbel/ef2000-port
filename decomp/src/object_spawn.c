/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Spawning a unit at an indexed object through the shared unit record at
 * 0x20f1a0 (positions in 24.8 fixed point). */

#include "ef_abi.h"
#include "ef_mem.h"

#define UNIT 0x0020f1a0u
#define UNIT_HOOK 0x0020f1dcu

/* Run one step of the unit-record hook (0x866e0 decides whether it is
 * due) after clearing the step flag at 0x20f22f. */
static void step_unit_hook(void)
{
    EF_U8(0x0020f22fu) = 0;
    if (ui_record_current_is_active(UNIT) == 1u)
        guest_callptr_eax_x(EF_U32(UNIT_HOOK), UNIT);
}

/* 0x8af68, 747 bytes. Spawn a unit of KIND at object ID. Look up the object
 * (missing ones are fatal), move its position by the 0x85c90 page row
 * rotated by its three angle words (0xe9b38) and create the unit record
 * with 0x87a20. With the view distance word 0x127d92 forced to 10, step
 * the unit hook and publish the old/new cell positions at 0x420904.. until
 * it lands on a plane cell (0x7ae88/0x7af60; 0x7b7d8 may snap it to the
 * point at 0x1f8ea8) or the hook is cleared. Kinds 0x2d and 0x2e that did
 * not land are recreated from the record and stepped until they are at or
 * above the ground (0x7b16c). Finally the record position is converted
 * into OUT (0x88c54). The two stack arguments are unused. */
void spawn_unit_at_object_8af68(ef_addr32 out, int16_t id, int16_t kind,
                                uint32_t unused0, uint32_t unused1)
{
    int32_t vec[3];
    ef_addr32 object;
    uint8_t landed = 0;
    uint16_t saved_distance;

    (void)unused0;
    (void)unused1;
    object = lookup_filtered_indexed_object(id);
    if (object == 0u)
        guest_callptr1_x(EF_U32(0x00132a74u), 0x0018a7c8u); /* fatal sink */
    vec[0] = EF_S32(object);
    vec[1] = EF_S32(object + 4u);
    vec[2] = EF_S32(object + 8u);
    EF_U16(0x0020f194u) = 1;
    guest_fn_e9b38_x(page_row_85c90((int16_t)(EF_S32(object + 0x1d4u) >> 24)),
                     (uint32_t)(int32_t)(int16_t)EF_U16(object + 0x10u),
                     (uint32_t)(int32_t)(int16_t)EF_U16(object + 0xeu),
                     (uint32_t)(int32_t)(int16_t)EF_U16(object + 0xcu),
                     (ef_addr32)(uintptr_t)vec);
    EF_U16(0x0020f194u) = 0;
    guest_fn_87a20_x(UNIT, (uint32_t)vec[0], (uint32_t)vec[1], (uint32_t)vec[2],
                     (uint32_t)(int32_t)(int16_t)EF_U16(object + 0xcu),
                     (uint32_t)(int32_t)(int16_t)EF_U16(object + 0xeu),
                     (uint32_t)(int32_t)(int16_t)EF_U16(object + 0x10u),
                     (uint32_t)(int32_t)(int16_t)EF_U16(object + 0x14u),
                     (uint32_t)(int32_t)kind, 0u, object);
    saved_distance = EF_U16(0x00127d92u);
    EF_U16(0x00127d92u) = 10;
    do {
        int32_t x = EF_S32(UNIT) >> 8;
        int32_t y = EF_S32(UNIT + 4u) >> 8;
        int32_t z = EF_S32(UNIT + 8u) >> 8;

        step_unit_hook();
        EF_S32(0x00420910u) = x;
        EF_S32(0x00420904u) = y;
        EF_S32(0x00420918u) = z;
        EF_U16(0x00420930u) = (uint16_t)x;
        EF_U16(0x00420932u) = (uint16_t)y;
        EF_U16(0x00420934u) = (uint16_t)z;
        EF_S32(0x00420914u) = EF_S32(UNIT) >> 8;
        EF_S32(0x00420908u) = EF_S32(UNIT + 4u) >> 8;
        EF_S32(0x0042091cu) = EF_S32(UNIT + 8u) >> 8;
        EF_U16(0x00420936u) = EF_U16(0x00420914u);
        EF_U16(0x00420938u) = EF_U16(0x00420908u);
        EF_U16(0x0042093au) = EF_U16(0x0042091cu);
        if (lookup_plane_cell_7ae88(0u, EF_S32(0x00420914u), 0u, EF_S32(0x0042091cu)) != 0u)
            landed = 1;
        if (lookup_plane_cell_7af60(0u, EF_S32(UNIT) >> 8, 0u, EF_S32(UNIT + 8u) >> 8) != 0u) {
            if (draw_marker_line_7b7d8() != 0u) {
                EF_S32(UNIT) = EF_S32(0x001f8eb0u) << 8;
                EF_S32(UNIT + 4u) = EF_S32(0x001f8eacu) << 8;
                EF_S32(UNIT + 8u) = EF_S32(0x001f8ea8u) << 8;
            }
            landed = 1;
        }
    } while (EF_U32(UNIT_HOOK) != 0u && landed == 0);
    if ((kind == 0x2d || kind == 0x2e) && landed == 0) {
        uint8_t above;

        EF_U16(0x0020f194u) = 1;
        guest_fn_87a20_x(UNIT, EF_U32(UNIT), EF_U32(UNIT + 4u), EF_U32(UNIT + 8u),
                         (uint32_t)(int32_t)(int16_t)EF_U16(0x0020f1acu),
                         (uint32_t)(int32_t)(int16_t)EF_U16(0x0020f1aeu),
                         (uint32_t)(int32_t)(int16_t)EF_U16(0x0020f1b0u),
                         EF_U32(0x0020f1c6u), 0x10u, 0u, object);
        EF_U16(0x0020f194u) = 0;
        do {
            int32_t y;

            above = 0;
            step_unit_hook();
            y = EF_S32(UNIT + 4u);
            if (y > 0 ||
                (int32_t)cell_distance_at_7b16c(0u, EF_S32(UNIT) >> 8, EF_S32(UNIT + 8u) >> 8) + (y >> 8) >= 0)
                above = 1;
        } while (EF_U32(UNIT_HOOK) != 0u && above == 0);
    }
    EF_U16(0x00127d92u) = saved_distance;
    convert_scene_vector(UNIT, out);
}
