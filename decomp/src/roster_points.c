/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Points, headings and nearest entries of the route roster. */

#include <math.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* 0x7ca8, 120 bytes. Scaled point from a table entry and one sub-entry, stored as two doubles. */
void scaled_entry_point_7ca8(ef_addr32 out, uint8_t index, uint8_t sub)
{
    ef_addr32 entry = g_route_roster + (uint32_t)index * 34u;
    ef_addr32 data;
    double scale;

    EF_F64(out) = word_to_scaled_b4230(EF_S32(entry + 0xau) >> 16);
    EF_F64(out + 8u) = word_to_scaled_b4230(EF_S32(entry + 6u) >> 16);
    data = EF_U32(entry + 0x1eu) + (uint32_t)sub * 25u;
    scale = 2.4384;
    EF_F64(out) = (double)EF_S16(data) * scale + EF_F64(out);
    EF_F64(out + 8u) = (double)EF_S16(data + 2u) * scale + EF_F64(out + 8u);
}

/* 0x7d20, 203 bytes. Test whether a 2D point lies inside the oriented box of a record. */
uint8_t point_in_oriented_box_7d20(ef_addr32 point, ef_addr32 box)
{
    double dx = EF_F64(point) - EF_F64(box + 0x28u);
    double dy = EF_F64(point + 8u) - EF_F64(box + 0x30u);
    double angle = EF_F64(box + 0x18u);
    double s = sin(angle);
    double c = cos(angle);
    int32_t half = EF_S32(box + 0x10u) / 2;
    double u = dx * c + dy * s;
    double v = c * dy - s * dx;

    if (abs_double_b427c(u) < (double)half) {
        half = EF_S32(box + 0x14u) / 2;
        if (abs_double_b427c(v) < (double)half)
            return 1;
    }
    return 0;
}

/* 0x80f4, 144 bytes. Distance from a context to a table entry's centre, or a large sentinel. */
double entry_distance_80f4(ef_addr32 context, uint32_t index)
{
    double v[3];
    ef_addr32 entry;
    double scale;
    uint32_t raw[2];

    if ((int32_t)index >= g_table_slot_count) {
        raw[0] = 0x78b58c40u;
        raw[1] = 0x4415af1du;
        return *(double *)raw;
    }
    entry = g_route_roster + index * 34u;
    scale = 2.4384;
    v[0] = (double)(int32_t)((EF_U32(entry + 0xcu) << 11) + 0x400u) * scale;
    v[1] = (double)(int32_t)((EF_U32(entry + 8u) << 11) + 0x400u) * scale;
    v[2] = 0.0;
    return distance_2d_b415c(context, ef_guest_address(v));
}

/* 0x8184, 104 bytes. Index of the table entry with the smallest metric, or 0xff. */
uint8_t find_min_metric_index_8184(ef_addr32 context)
{
    double best;
    uint32_t bestIndex = 0xff;
    int32_t i;
    uint32_t raw[2];

    raw[0] = 0x78b58c40u;
    raw[1] = 0x4415af1du;
    best = *(double *)raw;
    for (i = 0; i < g_table_slot_count; i++) {
        double value = entry_distance_80f4(context, (uint32_t)i);
        if (value < best) {
            best = value;
            bestIndex = (uint32_t)i;
        }
    }
    return (uint8_t)bestIndex;
}

/* 0x81ec, 111 bytes. Double value of a sub-entry, wrapped through a helper unless its kind is 1. */
double sub_entry_value_81ec(uint8_t index, uint8_t sub)
{
    ef_addr32 entry = g_route_roster + (uint32_t)index * 34u;
    ef_addr32 rec = EF_U32(entry + 0x16u) + (uint32_t)sub * 56u;

    if ((EF_S32(rec + 0x21u) >> 24) == 1)
        return EF_F64(rec + 0x18u);
    return wrap_angle_b42f0(EF_F64(rec + 0x18u) + 3.1415926536);
}

/* 0x82b8, 219 bytes. Find the first unmarked entry of the cell containing the scaled point and mark it. */
ef_addr32 mark_entry_at_point_82b8(int32_t x, int32_t y)
{
    int32_t cell_x = x >> 19;
    int32_t cell_y = y >> 19;
    double pair[2];
    int32_t i;
    int32_t count = g_table_slot_count;

    for (i = 0; i < count; i++) {
        ef_addr32 rec = g_route_roster + (uint32_t)i * 0x22u;
        uint32_t j;

        if (cell_y != EF_S32(rec + 0xcu) || cell_x != EF_S32(rec + 8u))
            continue;
        pair[0] = (double)y * 2.4384 * (1.0 / 256.0);
        pair[1] = (double)x * 2.4384 * (1.0 / 256.0);
        for (j = 0; j < EF_U8(rec + 0x13u); j++) {
            ef_addr32 entry = EF_U32(rec + 0x16u) + j * 0x38u;

            if (point_in_oriented_box_7d20(ef_guest_address(pair), entry) != 0) {
                if (EF_U8(entry + 0x27u) == 1)
                    return 0;
                EF_U8(entry + 0x27u) = 1;
                return entry;
            }
        }
    }
    return 0;
}

/* 0x8394, 144 bytes. Flag a sub-entry as ahead (1) or behind (0xff) from a direction test. */
void flag_sub_entry_side_8394(uint8_t index, uint8_t sub)
{
    ef_addr32 entry = g_route_roster + (uint32_t)index * 34u;
    ef_addr32 rec = EF_U32(entry + 0x16u) + (uint32_t)sub * 56u;
    double d = wrap_angle_b42f0(atan2_b4620(g_wind[1], g_wind[0]) - EF_F64(rec + 0x18u));

    if (d >= 1.5707963268)
        EF_U8(EF_U32(g_route_roster + (uint32_t)index * 34u + 0x16u) + (uint32_t)sub * 56u + 0x24u) = 0xff;
    else
        EF_U8(EF_U32(g_route_roster + (uint32_t)index * 34u + 0x16u) + (uint32_t)sub * 56u + 0x24u) = 1;
}

/* 0x8424, 145 bytes. Scaled heading of a sub-entry as an integer angle, wrapped positive. */
int32_t sub_entry_heading_8424(uint8_t index, uint8_t sub)
{
    ef_addr32 entry = g_route_roster + (uint32_t)index * 34u;
    ef_addr32 rec = EF_U32(entry + 0x16u) + (uint32_t)sub * 56u;
    double value = EF_F64(rec + 0x18u) * 5.729577951289617;

    if ((EF_S32(rec + 0x21u) >> 24) == -1)
        value = value + 18.0;
    if (0.0 > value)
        value = value + 36.0;
    return (int32_t)value;
}
