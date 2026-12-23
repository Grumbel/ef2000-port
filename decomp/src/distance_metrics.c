/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Distances, exact and approximate. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x23760, 48 bytes. Approximate 3D distance (b39ec) from the position record to the reference at 0x1a5bec/0x1a5bf0/0x1a5be8. */
int32_t position_delta_metric(ef_addr32 position)
{
    return guest_fn_b39ec_q((int32_t)(EF_U32(position) - (uint32_t)g_player_x),
                            (int32_t)(EF_U32(position + 4u) - (uint32_t)g_player_height),
                            (int32_t)(EF_U32(position + 8u) - (uint32_t)g_player_y));
}

/* 0x237c8, 48 bytes. Distance (approx_distance3_b39ec) of a vector from the origin at 0x21444c... */
int32_t translate_and_call_237c8(ef_addr32 vector)
{
    return guest_fn_b39ec_q((int32_t)(EF_U32(vector) - g_camera_ground_position[0]),
                            (int32_t)(EF_U32(vector + 4u) - (uint32_t)g_camera_height),
                            (int32_t)(EF_U32(vector + 8u) - g_camera_ground_position[1]));
}

/* 0x2888c, 60 bytes. Largest of three magnitudes (via cf94a). */
uint32_t max_magnitude_2888c(uint32_t a, uint32_t b, uint32_t c)
{
    uint32_t pick = (int32_t)abs_cf94a(a) > (int32_t)abs_cf94a(b) ? a : b;
    uint32_t big = abs_cf94a(pick);
    uint32_t last = abs_cf94a(c);

    if ((int32_t)big > (int32_t)last)
        return big;
    return last;
}

/* 0x7f7dc, 115 bytes. Squared distance between a vector (>>8, 16-bit) and the origin at 0x21444c. */
uint32_t squared_distance_7f7dc(ef_addr32 vector)
{
    int16_t dx;
    int16_t dy;
    int16_t dz;

    if (vector == 0)
        return vector;
    dx = (int16_t)((g_camera_ground_position[0] & 0xffffu) - (((int32_t)EF_U32(vector) >> 8) & 0xffffu));
    dy = (int16_t)(((uint32_t)g_camera_height & 0xffffu) - (((int32_t)EF_U32(vector + 4u) >> 8) & 0xffffu));
    dz = (int16_t)((g_camera_ground_position[1] & 0xffffu) - (((int32_t)EF_U32(vector + 8u) >> 8) & 0xffffu));
    return (uint32_t)((int32_t)dy * dy + (int32_t)dx * dx + (int32_t)dz * dz);
}

/* 0xb3830, 343 bytes. Approximate 3D distance from three 16-bit components: 15/16 of the largest absolute value plus 3/8 of the other two. */
int32_t approx_distance3_16_b3830(int16_t a, int16_t b, int16_t c)
{
    int16_t x = (int16_t)abs_a28f2((int32_t)a);
    int16_t y = (int16_t)abs_a28f2((int32_t)b);
    int16_t z = (int16_t)abs_a28f2((int32_t)c);
    int16_t t;

    if (x < y) { t = x; x = y; y = t; }
    if (x < z) { t = x; x = z; z = t; }
    if (y < z) { t = y; y = z; z = t; }
    return (((int32_t)y + (int32_t)z) * 3) / 8 + ((int32_t)x * 15) / 16;
}

/* 0xb39ec, 235 bytes. Approximate 3D distance of three components (15/16 of the largest magnitude plus 3/8 of the other two). */
int32_t approx_distance3_b39ec(int32_t a, int32_t b, int32_t c)
{
    int32_t x = (int32_t)abs_cf94a(a);
    int32_t y = (int32_t)abs_cf94a(b);
    int32_t z = (int32_t)abs_cf94a(c);
    int32_t t;

    if (x < y) { t = x; x = y; y = t; }
    if (x < z) { t = x; x = z; z = t; }
    if (y < z) { t = y; y = z; z = t; }
    return ((y + z) * 3) / 8 + (x * 15) / 16;
}

/* 0xce578, 125 bytes. Approximate 3D distance: 15/16 of the largest absolute component plus 3/8 of the other two. */
int32_t approx_distance3_ce578(int32_t a, int32_t b, int32_t c)
{
    int32_t big = a < 0 ? -a : a;
    int32_t mid = b < 0 ? -b : b;
    int32_t small = c < 0 ? -c : c;
    int32_t t;

    if (mid > big) { t = big; big = mid; mid = t; }
    if (small > big) { t = big; big = small; small = t; }
    if (small > mid) { t = mid; mid = small; small = t; }
    return ((mid + small) * 3) / 8 + (big * 15) / 16;
}

/* 0xa28f2, 7 bytes. Absolute value. */
uint32_t abs_a28f2(int32_t value)
{
    if (value < 0)
        return 0u - (uint32_t)value;
    return (uint32_t)value;
}
