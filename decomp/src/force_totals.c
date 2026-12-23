/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define GRAVITY 9.81
#define INV_GRAVITY 0.1019367991845056   /* 1 / 9.81 */


static double total_force(int axis)
{
	return g_aero_force[axis] + g_thrust_force[axis] + g_ground_force[axis] + g_external_force[axis];
}

static double total_moment(int axis)
{
	return g_aero_moment[axis] + g_thrust_moment[axis] + g_ground_moment[axis] + g_external_moment[axis];
}

/* Run the table initialisers and the two coefficient stages, then total
   the body forces with gravity, rotate the total into the world frame,
   derive the normal load factor and total the moments (the contact roll
   moment cleared first while on the ground). */
void total_forces_1098f0(void)
{
	double mass, fz;

	run_table_initialisers_1196a0();
	update_engine_thrust_119be0();
	apply_ground_forces_11a6e4();

	mass = g_total_mass;
	g_body_force[0] = total_force(0) + g_attitude_matrix[2][0] * mass * GRAVITY;
	g_body_force[1] = total_force(1) + g_attitude_matrix[2][1] * mass * GRAVITY;
	fz = total_force(2);
	g_body_force[2] = fz;
	g_normal_load =
		-fz / (mass * GRAVITY) + g_roll_rate * g_roll_rate * g_pilot_roll_arm * INV_GRAVITY;
	g_body_force[2] = mass * g_attitude_matrix[2][2] * GRAVITY + g_body_force[2];
	matrix_mul_vector_b4550(ef_guest_address(g_world_force), ef_guest_address(g_body_force), ef_guest_address(g_attitude_matrix));

	if (g_model_on_ground != 0) {
		g_aero_moment[0] = 0.0;
	}
	g_body_moment[0] = total_moment(0);
	g_body_moment[1] = total_moment(1);
	g_body_moment[2] = total_moment(2);
}
