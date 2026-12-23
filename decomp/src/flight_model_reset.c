/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))


/* Reset the flight model: load the axis swap matrix (x <-> z), the time
   constants and the geometry (0x10c1b0), then clear the accumulators and
   rates and copy the derived reference values. */
void reset_flight_model_e78b4(void)
{
	static const double axis_swap[9] = {
		0.0, 0.0, 1.0,
		0.0, 1.0, 0.0,
		1.0, 0.0, 0.0,
	};
	uint32_t i;

	for (i = 0; i < 9u; ++i)
		g_axis_swap_matrix[i] = axis_swap[i];
	init_time_constants_e7850();
	for (i = 0; i < 3u; ++i)
		EF_F64(0x432000u + i * 8u) = 0.0;
	initialize_default_flight_geometry_10c1b0();

	g_roll_inertia = g_empty_roll_inertia;
	g_wet_friction_factor = 0.8;
	EF_F64(0x432720u) = 0.025;
	for (i = 0; i < 3u; ++i) {
		(&g_roll_rate)[i] = 0.0;
		g_wind_velocity[i] = 0.0;
	}
	EF_F64(0x432158u) = 0.0;
	EF_F64(0x15fa7cu) = 0.0;
	EF_F64(0x433038u) = 0.0;
	g_flight_model_frozen = 0;
	g_pitch_inertia = g_empty_pitch_inertia;
	EF_F64(0x432f38u) = g_fuel_capacity;
	g_fuel_mass = g_fuel_capacity;
}
