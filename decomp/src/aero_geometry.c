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
