/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

typedef struct ef_cockpit_geometry {
    int16_t horizontal_extent;
    int16_t round_robin_count;
    uint16_t reserved_b2[3];
    int16_t origin_y;
    int16_t origin_x;
    int16_t mirror_y;
    uint16_t reserved_be;
    int16_t vertical_extent;
    uint16_t active_record_count;
    uint16_t tracking_flag;
    uint16_t auxiliary_flag;
    int16_t view_depth;
    int16_t tilt;
    int16_t view_limit;
    uint16_t reserved_ce;
    int16_t alternate_origin_x;
    int16_t mirror_x;
    int16_t alternate_origin_y;
} ef_cockpit_geometry;

#define GEOMETRY_OFFSET(field, offset) \
    EF_STATIC_ASSERT(ef_cockpit_geometry_##field, offsetof(ef_cockpit_geometry, field) == offset)
GEOMETRY_OFFSET(round_robin_count, 0x02);
GEOMETRY_OFFSET(origin_y, 0x0a);
GEOMETRY_OFFSET(origin_x, 0x0c);
GEOMETRY_OFFSET(mirror_y, 0x0e);
GEOMETRY_OFFSET(vertical_extent, 0x12);
GEOMETRY_OFFSET(active_record_count, 0x14);
GEOMETRY_OFFSET(tracking_flag, 0x16);
GEOMETRY_OFFSET(auxiliary_flag, 0x18);
GEOMETRY_OFFSET(view_depth, 0x1a);
GEOMETRY_OFFSET(tilt, 0x1c);
GEOMETRY_OFFSET(view_limit, 0x1e);
GEOMETRY_OFFSET(alternate_origin_x, 0x22);
GEOMETRY_OFFSET(mirror_x, 0x24);
GEOMETRY_OFFSET(alternate_origin_y, 0x26);
#undef GEOMETRY_OFFSET

#ifndef EF_DECOMP_NATIVE
extern ef_cockpit_geometry g_cockpit_geometry;
#endif
#ifndef EF_DECOMP_NATIVE
extern int32_t g_cockpit_extent_left;
extern int32_t g_cockpit_extent_right;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint32_t g_cockpit_range;
extern uint32_t g_cockpit_range_squared;
#endif
#ifndef EF_DECOMP_NATIVE
extern int8_t g_cockpit_range_index;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_cockpit_alternate_geometry;
#endif
#ifndef EF_DECOMP_NATIVE
extern int16_t g_cockpit_aperture_x;
extern int16_t g_cockpit_aperture_y;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_cockpit_tilt_index;
#endif
#ifndef EF_DECOMP_NATIVE
extern int32_t g_cockpit_range_table[];
extern int32_t g_cockpit_alternate_range_table[];
#endif
#ifndef EF_DECOMP_NATIVE
extern int32_t g_cockpit_aperture_table[];
extern int32_t g_cockpit_tilt_table[];
#endif
#ifndef EF_DECOMP_NATIVE
extern double g_cockpit_angle_x;
extern double g_cockpit_angle_y;
#endif
#ifndef EF_DECOMP_NATIVE
extern double g_cockpit_angle_scale_a;
extern double g_cockpit_angle_scale_b;
#endif

/* The guest uses a signed selector, so offsets can precede a table. */
static int32_t cockpit_table_lookup(const int32_t *table, int32_t index)
{
    return EF_S32(ef_guest_address(table) + (uint32_t)index * 4u);
}

static int32_t quantize_extent(uint32_t rotated)
{
    int32_t relative = (int32_t)((uint32_t)((int32_t)rotated >> 15) -
                                 (uint32_t)g_player_height);

    if (relative < 0)
        relative = 0;
    return ((int32_t)((uint32_t)relative << 3) / 100) * 100;
}

/* 0x5fefc, 845 bytes. Prepare the view extents and its cockpit transform. */
void prepare_cockpit_geometry(void)
{
    ef_cockpit_geometry *geo = &g_cockpit_geometry;
    uint32_t matrix[9];
    ef_addr32 matrix_address = ef_guest_address(matrix);
    int32_t old_left = g_cockpit_extent_left;
    int32_t old_right = g_cockpit_extent_right;
    uint32_t range_scaled, sine_product, cosine_product;
    int32_t phase, decrement;
    ef_addr32 sine_table = ef_guest_address(g_sine_table);

    geo->round_robin_count = 0;
    geo->auxiliary_flag = 0;
    geo->tracking_flag = 0;
    if (g_cockpit_alternate_geometry == 0u) {
        g_cockpit_range = cockpit_table_lookup(g_cockpit_range_table, g_cockpit_range_index);
        g_round_robin_cursor = 0;
        g_cockpit_aperture_x = (int16_t)cockpit_table_lookup(g_cockpit_aperture_table, g_cockpit_range_index);
        g_cockpit_aperture_y = g_cockpit_aperture_x;
    } else {
        if (g_cockpit_range_index > 3)
            g_cockpit_range_index = 3;
        g_cockpit_range = cockpit_table_lookup(g_cockpit_alternate_range_table, g_cockpit_range_index);
        g_cockpit_aperture_x = 60;
        g_cockpit_aperture_y = 60;
        geo->tilt = (int16_t)(-60 - EF_S16(0x00127d3cu));
        if (EF_U8(0x0019b117u) != 0u && EF_S16(0x001a8240u) != -1)
            geo->tracking_flag = 3;
    }
    g_cockpit_range_squared = g_cockpit_range * g_cockpit_range;
    if (g_cockpit_alternate_geometry == 0u)
        geo->tilt = (int16_t)cockpit_table_lookup(g_cockpit_tilt_table, g_cockpit_tilt_index);

    geo->active_record_count = 0;
    geo->mirror_x = geo->alternate_origin_x = geo->origin_x = EF_S16(0x00127a98u);
    geo->alternate_origin_y = geo->origin_y = geo->mirror_y = EF_S16(0x00127a9au);
    range_scaled = g_cockpit_range * 100u;
    geo->vertical_extent = (int16_t)((int32_t)(range_scaled *
        (uint32_t)EF_S16(0x001a7c5cu + (uint32_t)(g_cockpit_aperture_x / 2) * 2u)) / 564);
    geo->horizontal_extent = (int16_t)((int32_t)(range_scaled *
        (uint32_t)EF_S16(0x001a7c5cu + (uint32_t)(g_cockpit_aperture_y / 2) * 2u)) / 564);
    geo->view_depth = EF_S16(0x00127a9cu);
    geo->view_limit = EF_S16(0x00127a9eu);
    EF_U8(0x001a81e0u) = 4;
    decrement = (int16_t)(EF_U16(0x00128234u) - g_simulation_tick_step);
    EF_U16(0x00128234u) = (uint16_t)(decrement < 0 ? 50 : decrement);

    g_cockpit_extent_left = old_left;
    g_cockpit_extent_right = old_right;
    initialize_scene_angle_record(matrix_address);
    update_scene_angle_second(matrix_address, (uint16_t)(geo->tilt + EF_S16(0x00127d3cu)));

    phase = (uint16_t)(g_cockpit_aperture_y * 182 / 2) >> 3;
    range_scaled = g_cockpit_range << 5;
    sine_product = (uint32_t)((int32_t)((uint32_t)EF_S16(sine_table + (uint32_t)phase * 2u) * range_scaled) >> 15) *
                   matrix[4];
    cosine_product = (uint32_t)((int32_t)((uint32_t)EF_S16(sine_table + ((uint32_t)phase + 2048u) * 2u) *
                                         range_scaled) >> 15) * matrix[7];

    g_cockpit_angle_x = g_cockpit_aperture_x * g_cockpit_angle_scale_a *
                        g_cockpit_angle_scale_b;
    g_cockpit_angle_y = g_cockpit_aperture_y * g_cockpit_angle_scale_a *
                        g_cockpit_angle_scale_b;
    g_cockpit_extent_left = quantize_extent(cosine_product + sine_product);
    g_cockpit_extent_right = quantize_extent(cosine_product - sine_product);
}
