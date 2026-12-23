/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define BOX_SCALE 2.0

/* Double the first two doubles of a measurement record. */
static void double_pair(ef_addr32 record)
{
	EF_F64(record + 8u) = EF_F64(record + 8u) * BOX_SCALE;
	EF_F64(record) = EF_F64(record) * BOX_SCALE;
}

/* Derive the geometry from the corner boxes: the wing extended to the
   centre line and the wing from its root, the planforms of the wings,
   tailplane and fin (each half counted twice), the chord shares of the
   flaps, elevator and rudder, and the fuselage measures. */
void derive_geometry_records_109ec0(void)
{
	build_segment_record_10a078(ef_guest_address(g_full_wing_box), ef_guest_address(g_wing_box));
	build_extent_record_10a030(ef_guest_address(g_exposed_wing_box), ef_guest_address(g_wing_box));
	box_record_fill_10a0d4(ef_guest_address(g_wing_planform), ef_guest_address(g_wing_box));
	box_record_fill_10a0d4(ef_guest_address(g_exposed_wing_planform), ef_guest_address(g_exposed_wing_box));
	box_record_fill_10a0d4(ef_guest_address(g_full_wing_planform), ef_guest_address(g_full_wing_box));
	double_pair(ef_guest_address(g_wing_planform));
	double_pair(ef_guest_address(g_exposed_wing_planform));
	double_pair(ef_guest_address(g_full_wing_planform));
	box_record_fill_10a0d4(ef_guest_address(g_tailplane_planform), ef_guest_address(g_tailplane_box));
	double_pair(ef_guest_address(g_tailplane_planform));
	box_record_fill_10a0d4(ef_guest_address(g_fin_planform), ef_guest_address(g_fin_box));
	double_pair(ef_guest_address(g_fin_planform));
	interp_blend_10a164(ef_guest_address(&g_flap_chord_ratio), ef_guest_address(g_flap_stations), ef_guest_address(g_full_wing_box));
	interp_blend_10a164(ef_guest_address(&g_elevator_chord_ratio), ef_guest_address(g_elevator_stations), ef_guest_address(g_tailplane_box));
	interp_blend_10a164(ef_guest_address(&g_rudder_chord_ratio), ef_guest_address(g_rudder_stations), ef_guest_address(g_fin_box));
	derive_coefficients_10a1c4(ef_guest_address(g_fuselage_measures), ef_guest_address(g_fuselage_size));
}

/* 0x10a030, 72 bytes. Build a record at EAX from the one at EDX: zero the first 8 bytes, store the extent F64[+0x20] - F64[+0], and copy the dword pairs at +0x10..0x1f and +0x30..0x3f. */
void build_extent_record_10a030(uint32_t dst, uint32_t src)
{
    EF_U32(dst) = 0u;
    EF_U32(dst + 4u) = 0u;
    EF_F64(dst + 0x20u) = EF_F64(src + 0x20u) - EF_F64(src);
    EF_U32(dst + 0x10u) = EF_U32(src + 0x10u);
    EF_U32(dst + 0x14u) = EF_U32(src + 0x14u);
    EF_U32(dst + 0x18u) = EF_U32(src + 0x18u);
    EF_U32(dst + 0x1cu) = EF_U32(src + 0x1cu);
    EF_U32(dst + 0x30u) = EF_U32(src + 0x30u);
    EF_U32(dst + 0x34u) = EF_U32(src + 0x34u);
    EF_U32(dst + 0x38u) = EF_U32(src + 0x38u);
    EF_U32(dst + 0x3cu) = EF_U32(src + 0x3cu);
}

/* 0x10a078, 90 bytes. Interpolated segment end: keep SRC's +0x20 and
 * +0x30/+0x38 values, zero +0, and move +0x10/+0x18 along the line
 * through (+0, +0x30/+0x38) and (+0x20, +0x10/+0x18) to x = +0x20. */
void build_segment_record_10a078(uint32_t dst, uint32_t src)
{
    double y1;

    EF_U32(dst + 0x20u) = EF_U32(src + 0x20u);
    EF_U32(dst + 0x24u) = EF_U32(src + 0x24u);
    EF_U32(dst + 0x30u) = EF_U32(src + 0x30u);
    EF_U32(dst + 0x34u) = EF_U32(src + 0x34u);
    y1 = EF_F64(src + 0x38u);
    EF_U32(dst) = 0u;
    EF_U32(dst + 4u) = 0u;
    EF_F64(dst + 0x38u) = y1;
    EF_F64(dst + 0x10u) = (EF_F64(src + 0x10u) - EF_F64(src + 0x30u)) * EF_F64(src + 0x20u) /
                          (EF_F64(src + 0x20u) - EF_F64(src)) + EF_F64(src + 0x30u);
    EF_F64(dst + 0x18u) = (EF_F64(src + 0x18u) - EF_F64(src + 0x38u)) * EF_F64(src + 0x20u) /
                          (EF_F64(src + 0x20u) - EF_F64(src)) + EF_F64(src + 0x38u);
}

/* 0x11af60, 39 bytes. |((p[3] - p[2]) + (p[7] - p[6])) * ((p[4] - p[0]) * k)| for the doubles at EAX, with k at 0x195804. */
double abs_area_11af60(uint32_t p)
{
    double sum = (EF_F64(p + 0x18u) - EF_F64(p + 0x10u)) + (EF_F64(p + 0x38u) - EF_F64(p + 0x30u));
    double e = (EF_F64(p + 0x20u) - EF_F64(p)) * 0.5;
    return abs_double_b427c(sum * e);
}

/* 0x11af88, 17 bytes. Absolute width of a bounding box. */
double box_width_11af88(ef_addr32 box)
{
    return abs_double_b427c(EF_F64(box + 0x20u) - EF_F64(box));
}

/* 0x11af9c, 21 bytes. Scaled sum of two extents. */
double box_extent_sum_11af9c(ef_addr32 box)
{
    return (EF_F64(box + 0x18u) - EF_F64(box + 0x10u) + (EF_F64(box + 0x38u) - EF_F64(box + 0x30u)))
           * 0.5;
}

/* 0x11afe4, 15 bytes. Ratio of two extents. */
double box_extent_ratio_11afe4(ef_addr32 box)
{
    return (EF_F64(box + 0x38u) - EF_F64(box + 0x30u)) / (EF_F64(box + 0x18u) - EF_F64(box + 0x10u));
}

/* 0x11aff4, 74 bytes. (ret 8) Blend two pairs of doubles by the fraction d and return atan2(a - b, |p[4] - p[0]|): a = p[3] * (1 - d) + p[2] * d, b = p[7] * (1 - d) + p[6] * d. */
double blend_angle_11aff4(uint32_t p, double d)
{
    double a = EF_F64(p + 0x18u) * (1.0 - d) + EF_F64(p + 0x10u) * d;
    double b = EF_F64(p + 0x38u) * (1.0 - d) + EF_F64(p + 0x30u) * d;
    double dx = abs_double_b427c(EF_F64(p + 0x20u) - EF_F64(p));
    return atan2_dc1e9(a - b, dx);
}

/* 0x11b0ec, 40 bytes. atan2(p[1] - p[5], |p[4] - p[0]|) for the doubles at EAX. */
double slope_angle_11b0ec(uint32_t p)
{
    double dy = EF_F64(p + 8u) - EF_F64(p + 0x28u);
    double dx = abs_double_b427c(EF_F64(p + 0x20u) - EF_F64(p));
    return atan2_dc1e9(dy, dx);
}
