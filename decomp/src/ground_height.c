/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Placing points on the ground. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x39180. The choice prompt again (0x7a290). */
uint32_t ask_flight_choice_39180(uint32_t a)
{
    return guest_tail_7a290(a);
}

/* 0x7a290, 8 bytes. The choice prompt 0x7a194, result in AL only. */
uint8_t ask_flight_choice(void)
{
    return (uint8_t)guest_fn_7a194_r();
}

/* 0x7a298, 10 bytes. Tail-call 0x79ff0 with EAX = 0x12af60. */
uint32_t call_79ff0_12af60(void)
{
    return guest_fn_79ff0(0x0012af60u);
}

/* 0x7a338, 84 bytes. Copy the point at SRC to DST with its height set to
 * the negated terrain height of the map cell under it (16.16 fixed point). */
void ground_point_7a338(ef_addr32 dst, ef_addr32 src)
{
    int32_t x = (EF_S32(src) >> 16) - g_scene_input_high.x + (int32_t)g_camera_ground_position[0];
    int32_t y = (EF_S32(src + 8u) >> 16) - g_scene_input_high.z + (int32_t)g_camera_ground_position[1];
    uint32_t height = cell_distance_at_7b16c(0u, x, y);

    EF_U32(dst) = EF_U32(src);
    EF_U32(dst + 4u) = (uint32_t)(-(int32_t)height) << 16;
    EF_U32(dst + 8u) = EF_U32(src + 8u);
}

/* 0x7a38c, 24 bytes. Register the 0x7a2b0 handler and remember 0x7a338. */
void register_handler_7a38c(void)
{
    install_handler_e7fa4(0x007a2b0u);
    g_page_point_transform_hook = 0x007a338u;
}

/* 0x7a2b0, 134 bytes. The terrain hook of ground-aligned objects
 * (0x464360, through 0xe7f60): store the surface normal of the map cell
 * under the world position X, Z in the axis vector at 0x15b258. Cells
 * without a surface leave the vector unchanged. */
void terrain_normal_7a2b0(int32_t x, int32_t z)
{
    int32_t column, row, value;
    ef_addr32 normal;

    (void)select_plane_source(0);
    z += (int32_t)g_camera_ground_position[1];
    x += (int32_t)g_camera_ground_position[0];
    row = z >> 11;
    column = x >> 11;
    value = (int32_t)map_value_7ae0c(x, z);
    if ((uint16_t)value == 0xffffu)
        return;
    normal = collision_surface_cfc68((int16_t)value,
                                     (int32_t)((uint32_t)(column * 2 + 1) << 10),
                                     (int32_t)((uint32_t)(row * 2 + 1) << 10), x, z);
    EF_S32(0x0015b258u) = EF_S16(normal);
    EF_S32(0x0015b25cu) = EF_S32(normal) >> 16;
    EF_S32(0x0015b260u) = EF_S32(normal + 2u) >> 16;
}
