/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define CURRENT_UNIT_INDEX ((int16_t)EF_S16(0x001f71c8u))

/* Current object fields. */
#define OBJ_FLAG_LOW 0x40

#define TARGET_Z 0x1868b9u        /* -60.0 */
#define CLIMB_GAIN 0x1868c1u      /* 0.15 */
#define FINAL_DISTANCE 0x1868c9u  /* 10.0 */
#define SPEED_DEMAND 0x1f7100u

#define APPROACH_FINAL 3
#define UNIT_STATE_LANDED 0x0c

/* One step of the approach phases (2 and 3) of the current object: mark
   it low once below the touchdown height plus the margin, report the
   touchdown when it is below the touchdown height with a vertical speed
   under 1, steer onto the line towards its cell's entry point, set the
   climb demand and switch to the final phase (no speed demand) inside
   the final distance. */
void update_approach_710a4(void)
{
	ef_addr32 self = g_current_object;
	uint8_t entry = EF_FLIGHT_GROUP(EF_UNIT(self)->flight)->base;
	double point[3];
	double heading;

	if ((EF_UNIT(self)->flags & OBJ_FLAG_LOW) == 0 &&
	    !(g_ai_gear_height - g_ai_takeoff_clearance > EF_UNIT(self)->position[2]))
		EF_UNIT(self)->flags |= OBJ_FLAG_LOW;

	self = g_current_object;
	if (EF_UNIT(self)->position[2] > g_ai_gear_height && 1.0 > guest_fn_b427c_x(EF_UNIT(self)->speed2)) {
		EF_UNIT(g_current_object)->on_ground = 1;
		transition_indexed_object_state(CURRENT_UNIT_INDEX, UNIT_STATE_LANDED);
	}

	scaled_entry_point_7ca8(ef_guest_address(point), entry, EF_UNIT(g_current_object)->apron);
	self = g_current_object;
	heading = atan2_b4620(point[1] - EF_UNIT(self)->position[1], point[0] - EF_UNIT(self)->position[0]);
	steer_onto_line_70914(ef_guest_address(point), heading);

	self = g_current_object;
	g_ai_climb_rate_demand = (EF_F64(TARGET_Z) - EF_UNIT(self)->position[2]) * EF_F64(CLIMB_GAIN);
	if (!(g_ai_target_range >= EF_F64(FINAL_DISTANCE)))
		EF_UNIT(self)->stage = APPROACH_FINAL;
	self = g_current_object;
	if (EF_UNIT(self)->stage == APPROACH_FINAL) {
		EF_U32(SPEED_DEMAND) = 0;
		EF_U32(SPEED_DEMAND + 4) = 0;
		g_ai_climb_rate_demand = -EF_UNIT(self)->position[2] * EF_F64(CLIMB_GAIN);
	}
}
