/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Distances between units, records and points. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x2dbf8, 137 bytes. Whether an active flight is less than 120 km from
 * network player UNIT. */
uint8_t flight_near_network_player(int16_t index, uint8_t unit)
{
    uint8_t result = 0;
    uint32_t off = (uint32_t)unit * 27u;

    if (index == 0xff)
        return 0;
    if (lookup_filtered_indexed_object(EF_S32(0x001a5c2eu + off) >> 16) != 0) {
        if (distance_2d_b415c(ef_guest_address(EF_FLIGHT_GROUP(index)->position),
                           0x001a5c30u + off + 3u) < g_flight_activation_distance)
            result = 1;
    }
    if (EF_FLIGHT_GROUP(index)->mode == EF_MODE_NONE)
        result = 0;
    return result;
}

/* 0x2dc84, 90 bytes. Whether an active flight is less than 120 km from the
 * player. */
uint8_t flight_near_player(int16_t index)
{
    uint8_t result = 0;
    ef_flight_group *base;

    if (index == 0xff)
        return 0;
    base = EF_FLIGHT_GROUP(index);
    if (distance_2d_b415c(ef_guest_address(g_player_position), ef_guest_address(base->position)) < g_flight_activation_distance)
        result = 1;
    if (EF_FLIGHT_GROUP(index)->mode == EF_MODE_NONE)
        result = 0;
    return result;
}

/* 0x37bc8, 66 bytes. Distance helper over a scaled pair taken from a table entry. */
double scaled_pair_distance_37bc8(ef_addr32 out, int16_t index)
{
    double pair[2];
    ef_addr32 entry = g_ground_sites + (uint32_t)(int32_t)index * 69u;
    double scale = 2.4384;

    pair[0] = (double)EF_S32(entry + 0xfu) * scale;
    pair[1] = (double)EF_S32(entry + 7u) * scale;
    return distance_2d_b415c(out, ef_guest_address(pair));
}

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* 0x37c0c, 86 bytes. Return the helper result for the offset between a table point and a position (ST0). */
double report_point_offset_37c0c(ef_addr32 position, int16_t index)
{
    ef_addr32 entry = g_ground_sites + (uint32_t)(int32_t)index * 69u;
    double scale = 2.4384;
    double a = (double)EF_S32(entry + 0xfu) * scale;
    double b = (double)EF_S32(entry + 7u) * scale;

    return atan2_b4620(b - EF_F64(position + 8u), a - EF_F64(position));
}

/* 0x37c64, 117 bytes. True when a table point is close to a unit's position. */
uint8_t point_near_unit_37c64(int16_t index, uint8_t unit)
{
    double v[3];
    ef_addr32 entry = g_ground_sites + (uint32_t)(int32_t)index * 69u;
    double scale = 2.4384;
    double d;

    v[0] = (double)EF_S32(entry + 0xfu) * scale;
    v[1] = (double)EF_S32(entry + 7u) * scale;
    v[2] = (double)EF_S32(entry + 0xbu) * scale;
    d = distance_2d_b415c(ef_guest_address(v), 0x001a5c30u + (uint32_t)unit * 27u + 3u);
    return !(d >= 120000.0);
}

/* 0x37cdc, 96 bytes. True when a table point is close to the player. */
uint8_t point_near_player_37cdc(int16_t index)
{
    double v[3];
    ef_addr32 entry = g_ground_sites + (uint32_t)(int32_t)index * 69u;
    double scale = 2.4384;
    double d;

    v[0] = (double)EF_S32(entry + 0xfu) * scale;
    v[1] = (double)EF_S32(entry + 7u) * scale;
    v[2] = (double)EF_S32(entry + 0xbu) * scale;
    d = distance_2d_b415c(ef_guest_address(g_player_position), ef_guest_address(v));
    return !(d >= 120000.0);
}

/* 0x37d88, 117 bytes. True unless a table point is far from a unit's position. */
uint8_t point_not_far_from_unit_37d88(int16_t index, uint8_t unit)
{
    double v[3];
    ef_addr32 entry = g_ground_sites + (uint32_t)(int32_t)index * 69u;
    double scale = 2.4384;
    double d;

    v[0] = (double)EF_S32(entry + 0xfu) * scale;
    v[1] = (double)EF_S32(entry + 7u) * scale;
    v[2] = (double)EF_S32(entry + 0xbu) * scale;
    d = distance_2d_b415c(ef_guest_address(v), 0x001a5c30u + (uint32_t)unit * 27u + 3u);
    return d >= 140000.0;
}

/* 0x37e00, 96 bytes. True unless a table point is far from the player. */
uint8_t point_not_far_from_player_37e00(int16_t index)
{
    double v[3];
    ef_addr32 entry = g_ground_sites + (uint32_t)(int32_t)index * 69u;
    double scale = 2.4384;
    double d;

    v[0] = (double)EF_S32(entry + 0xfu) * scale;
    v[1] = (double)EF_S32(entry + 7u) * scale;
    v[2] = (double)EF_S32(entry + 0xbu) * scale;
    d = distance_2d_b415c(ef_guest_address(g_player_position), ef_guest_address(v));
    return d >= 140000.0;
}

/* 0x6a5ac, 66 bytes. Helper result for the offset from a position to a unit, or 0.0. */
double unit_offset_value_6a5ac(ef_addr32 position, int16_t unit)
{
    ef_addr32 u = lookup_filtered_indexed_object(unit);

    if (u == 0)
        return 0.0;
    return atan2_b4620(EF_F64(u + 0x51u) - EF_F64(position + 8u), EF_F64(u + 0x49u) - EF_F64(position));
}

/* 0x6a66c, 121 bytes. Distance between two units, or 0.0 when either is missing. */
double unit_distance_6a66c(int16_t first, int16_t second)
{
    double v[3];
    double w[3];
    ef_addr32 a = lookup_indexed_object(first);
    ef_addr32 b = lookup_indexed_object(second);

    if (a == 0 || b == 0)
        return 0.0;
    v[0] = EF_F64(a + 0x49u) - EF_F64(b + 0x49u);
    v[1] = EF_F64(a + 0x51u) - EF_F64(b + 0x51u);
    v[2] = EF_F64(a + 0x59u) - EF_F64(b + 0x59u);
    w[0] = 0.0;
    w[1] = 0.0;
    w[2] = 0.0;
    return distance_3d_b41bc(ef_guest_address(v), ef_guest_address(w));
}

/* 0x6a6e8, 117 bytes. Difference of two units' weighted axes, stored as three doubles. */
void unit_axis_difference_6a6e8(ef_addr32 out, int16_t first, int16_t second)
{
    ef_addr32 a = lookup_indexed_object(first);
    ef_addr32 b = lookup_indexed_object(second);

    if (a == 0 || b == 0)
        return;
    EF_F64(out) = EF_F64(b + 0x91u) * EF_F64(b + 0xa1u) - EF_F64(a + 0x91u) * EF_F64(a + 0xa1u);
    EF_F64(out + 8u) = EF_F64(b + 0x91u) * EF_F64(b + 0xb9u) - EF_F64(a + 0x91u) * EF_F64(a + 0xb9u);
    EF_F64(out + 0x10u) = EF_F64(b + 0x91u) * EF_F64(b + 0xd1u) - EF_F64(a + 0x91u) * EF_F64(a + 0xd1u);
}

/* 0x8bf58, 91 bytes. Scaled distance from a unit to an integer vector, truncated; 0 if the unit is missing. */
int32_t unit_vector_distance_8bf58(int16_t unit, ef_addr32 vec)
{
    ef_addr32 u = lookup_filtered_indexed_object(unit);
    double v[3];
    double k1;
    double k2;

    if (u == 0)
        return 0;
    k1 = 2.4384;
    k2 = (1.0 / 256.0);
    v[0] = (double)EF_S32(vec + 8u) * k1 * k2;
    v[1] = (double)EF_S32(vec) * k1 * k2;
    v[2] = (double)EF_S32(vec + 4u) * k1 * k2;
    return (int32_t)(distance_2d_b415c(u + 0x49u, ef_guest_address(v)) * 0.4101049868766404);
}

/* 0x97534, 163 bytes. True when an object faces the camera closely enough and is active. */
uint8_t object_faces_camera_97534(ef_addr32 object)
{
    uint8_t a[0x40];
    ef_addr32 base = ef_guest_address(a);
    int32_t dot;

    set_identity_matrix(base);
    update_scene_angle_first(base, EF_U16(object + 0x24u));
    update_scene_angle_second(base, EF_U16(object + 0x28u));
    update_scene_angle_third(base, EF_U16(object + 0x2cu));
    store_triple_ea864(base + 0x24u, 0, 0xffff0000u, 0);
    store_triple_ea864(base + 0x30u, 0, 0xffff0000u, 0);
    transform_vector_by_matrix_ea9ec(base + 0x30u, base);
    dot = dot_product_fixed(base + 0x30u, base + 0x24u);
    return (double)dot * (1.0 / 65536.0) > 0.9 && EF_S32(object + 0x1cu) > 0;
}

/* 0x37d3c, 76 bytes. True when 0x37cdc, or 0x37c64 for any subitem, accepts the index. */
uint8_t any_accepts_37d3c(int16_t index)
{
    uint8_t result = (uint8_t)((uint8_t)point_near_player_37cdc((int32_t)index) != 0);
    if (g_network_game != 0) {
        uint8_t i;
        for (i = 0; i < g_network_player_count; ++i) {
            if ((uint8_t)point_near_unit_37c64((int32_t)index, i) != 0)
                result = 1;
        }
    }
    return result;
}

/* 0x37e60, 76 bytes. True when 0x37e00 and 0x37d88 for every subitem accept the index. */
uint8_t all_accept_37e60(int16_t index)
{
    uint8_t result = 1;
    if ((uint8_t)point_not_far_from_player_37e00((int32_t)index) == 0)
        result = 0;
    if (g_network_game != 0) {
        uint8_t i;
        for (i = 0; i < g_network_player_count; ++i) {
            if ((uint8_t)point_not_far_from_unit_37d88((int32_t)index, i) == 0)
                result = 0;
        }
    }
    return result;
}
