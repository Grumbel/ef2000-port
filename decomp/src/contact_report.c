/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Unit event reports between two objects. */

#include "ef_abi.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define GROUP_TABLE 0x0019bb58u
#define GROUP_STRIDE 0xcau
#define SITE_TABLE 0x001a14f8u
#define SITE_STRIDE 0x45u
#define RANGE_SCALE_TRACK 0x00184716u
#define RANGE_SCALE_SITE 0x0018470eu
#define HEIGHT_SCALE_SITE 0x00184706u

/* fistp of an already integral value. */
static int32_t store_integer(double x);
#pragma aux store_integer = "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [eax] modify exact [eax]
#ifdef EF_DECOMP_NATIVE
static int32_t store_integer(double x)
{
    return (int32_t)__builtin_rint(x);
}
#endif

static ef_addr32 object_group(ef_addr32 object)
{
    return EF_U32(GROUP_TABLE) + (int32_t)EF_S16(object + 0x28) * GROUP_STRIDE;
}

static void report(int16_t unit, int16_t other, uint32_t event)
{
    dispatch_unit_event_46254((uint32_t)(int32_t)unit, other, event, 0u, 0u, 0u);
}

/* 0x000474b8, 683 bytes. Dispatch the event for contact KIND (1-6) between
 * objects UNIT and OTHER. Kind 3 reports the other object's height, range
 * and bearing relative to the unit's target group (a tracked group or a
 * site); kind 5 adds event 0x62 for groups whose current waypoint type is
 * 4. Unknown kinds report event 0x73 with the kind as argument. */
void report_unit_contact_474b8(int16_t unit, int16_t other, uint8_t kind)
{
    ef_addr32 object = lookup_filtered_indexed_object(unit);
    ef_addr32 target = lookup_filtered_indexed_object(other);
    ef_addr32 group;
    ef_addr32 position;
    int16_t index;
    uint8_t height;
    int32_t range;
    double bearing;

    switch ((uint8_t)(kind - 1u)) {
    case 0:
        report(unit, other, EF_U8(target + 0x16c) == 2u ? 0x0fu : 0x71u);
        return;
    case 1:
        report(unit, other, 0x0eu);
        return;
    case 2:
        group = object_group(object);
        position = target + 0x49u;
        index = EF_S16(group + 0x24u);
        if (EF_U8(group + 0x26u) == 0u) {
            height = scale_to_byte_4600c(EF_F64(EF_U32(GROUP_TABLE) +
                                                (int32_t)index * GROUP_STRIDE + 0x71u));
            range = store_integer(truncate_9d72c(
                scaled_grid_distance_to_point(position, EF_S16(object_group(object) + 0x24u)) *
                EF_F64(RANGE_SCALE_TRACK)));
            bearing = grid_distance_to_point(position, EF_S16(object_group(object) + 0x24u));
        } else {
            height = scale_to_byte_4600c(
                (double)EF_S32(EF_U32(SITE_TABLE) + (int32_t)index * SITE_STRIDE + 0x0bu) *
                EF_F64(HEIGHT_SCALE_SITE));
            range = store_integer(truncate_9d72c(
                scaled_pair_distance_37bc8(position, EF_S16(object_group(object) + 0x24u)) *
                EF_F64(RANGE_SCALE_SITE)));
            bearing = report_point_offset_37c0c(position, EF_S16(object_group(object) + 0x24u));
        }
        dispatch_unit_event_46254((uint32_t)(int32_t)unit, other, 0x63u,
                                  (uint32_t)(int32_t)(int16_t)scale_to_angle_45fc4(bearing),
                                  (uint32_t)range, height);
        return;
    case 3:
        report(unit, other, 0x70u);
        return;
    case 4:
        group = object_group(object);
        if (EF_U8(EF_U32(group + 0x8au) + (uint32_t)EF_U8(group + 0x8eu) * 25u + 0x18u) == 4u)
            report(unit, other, 0x62u);
        report(unit, other, 0x60u);
        return;
    case 5:
        report(unit, other, 0x60u);
        return;
    default:
        dispatch_unit_event_46254((uint32_t)(int32_t)unit, other, 0x73u, kind, 0u, 0u);
        return;
    }
}
