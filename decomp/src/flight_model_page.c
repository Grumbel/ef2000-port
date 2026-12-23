/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Debug page 5 of the mission loop: the flight model state as text. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))


/* Flight model doubles. */
#define MASS_BASE F64(0x001a30a0u)  /* kg, plus 10000 */
#define MASS_STORES F64(0x001a30b0u)
#define PITCH F64(0x001a3010u)      /* radians */
#define YAW F64(0x001a2fa0u)
#define ROLL F64(0x001a3058u)
#define PITCH_RATE F64(0x001a2f18u) /* radians per second */
#define YAW_RATE F64(0x001a2f20u)
#define ROLL_RATE F64(0x001a2f10u)
#define ALTITUDE F64(0x001a3030u)   /* metres, down is positive */
#define CLIMB_RATE F64(0x001a2f40u) /* metres per second, down is positive */

#define TEXT_TITLE 0x00183a98u       /* "**** FLIGHT MODEL INFORMATION **** " */
#define TEXT_PITCH 0x00183abcu       /* "PITCH:%2.1f DEG" */
#define TEXT_YAW 0x00183accu         /* "YAW:%3.1f DEG" */
#define TEXT_ROLL 0x00183adcu        /* "ROLL:%3.1f DEG" */
#define TEXT_PITCH_RATE 0x00183aecu  /* "PITCH RATE:%5.2f DEG/S" */
#define TEXT_YAW_RATE 0x00183b04u    /* "YAW RATE:%5.2f DEG/S" */
#define TEXT_ROLL_RATE 0x00183b1cu   /* "ROLL RATE:%5.2f DEG/S" */
#define TEXT_ANGLES 0x00183b34u      /* "ANGLE OF ATTACK:..., G LEVEL:%1.1f" */
#define TEXT_FORCES 0x00183b7cu      /* "NET THRUST:..., L/D:%3.2f" */
#define TEXT_SPEED 0x00183bbcu       /* "TRUE AIRSPEED:%4.1f KTS" */
#define TEXT_MACH 0x00183bd4u        /* "MACH NO.     :%2.2f" */
#define TEXT_ALTITUDE 0x00183be8u    /* "ALTITUDE     :%5.1f FT" */
#define TEXT_CLIMB 0x00183c00u       /* "RATE OF CLIMB:%5.1f FT/MIN" */
#define TEXT_MASS 0x00183c1cu        /* "MASS         :%5.0f KG" */
#define TEXT_TURN_RATE 0x00183c34u   /* "TURN RATE  :%6.1f DEG/S" */
#define TEXT_TURN_RADIUS 0x00183c4cu /* "TURN RADIUS:%6.0f FEET" */

#define GRAVITY 9.81
#define DEGREES 180.0
#define INV_PI 0.3183098861827565
#define KNOTS 1.944
#define FEET_DOWN -3.2808
#define FEET 3.28
#define KILO 0.001

#define COLOUR_TITLE 0x0fu
#define COLOUR_TEXT 5u
#define COLUMN_1 2
#define COLUMN_2 0x69
#define COLUMN_3 0xc8

static double deg(double radians)
{
	return radians * DEGREES * INV_PI;
}

/* 0x3efa8, 967 bytes. Clear the screen and print the flight model state:
 * attitude and rates, angles and G level, forces, speed, height, mass and
 * the sustained turn the current lift gives (none below 1 G). */
void draw_flight_model_page_3efa8(void)
{
	double mass;
	double weight;
	double load;
	double load2;
	double turn_rate;
	double turn_radius;
	double root;
	double yaw;

	latch_values_ce328(0u, g_video_width - 1u, 0u, g_video_height - 1u);
	store_four_dwords_17cf9c(0u, g_video_width - 1u, 0u, g_video_height - 1u);
	draw_shadowed_text_48c90(COLOUR_TITLE, COLUMN_1, 2, TEXT_TITLE);

	mass = MASS_BASE + 10000.0 + MASS_STORES;
	weight = mass * GRAVITY;
	load = g_lift_force / weight;
	load2 = load * load;
	if (1.0 < load2) {
		root = guest_fn_a4470(load2 + -1.0);
		turn_radius = weight / g_wing_area * 2.0 * load / (g_air_density * GRAVITY * g_lift_coefficient * root);
		turn_rate = root * GRAVITY / g_airspeed;
	} else {
		turn_radius = 0.0;
		turn_rate = 0.0;
	}

	draw_shadowed_text_48c90(COLOUR_TEXT, COLUMN_1, 8, TEXT_PITCH, deg(PITCH));
	yaw = deg(YAW);
	if (0.0 >= YAW)
		yaw = yaw + 360.0;
	draw_shadowed_text_48c90(COLOUR_TEXT, COLUMN_2, 8, TEXT_YAW, yaw);
	draw_shadowed_text_48c90(COLOUR_TEXT, COLUMN_3, 8, TEXT_ROLL, deg(ROLL));
	draw_shadowed_text_48c90(COLOUR_TEXT, COLUMN_1, 0xe, TEXT_PITCH_RATE, deg(PITCH_RATE));
	draw_shadowed_text_48c90(COLOUR_TEXT, COLUMN_2, 0xe, TEXT_YAW_RATE, deg(YAW_RATE));
	draw_shadowed_text_48c90(COLOUR_TEXT, COLUMN_3, 0xe, TEXT_ROLL_RATE, deg(ROLL_RATE));
	draw_shadowed_text_48c90(COLOUR_TEXT, COLUMN_1, 0x1a, TEXT_ANGLES, deg(g_angle_of_attack), deg(g_sideslip_angle), g_normal_load);
	draw_shadowed_text_48c90(COLOUR_TEXT, COLUMN_1, 0x20, TEXT_FORCES, KILO * g_thrust, KILO * g_lift_force, g_drag_force * KILO,
	                         g_lift_force / g_drag_force);
	draw_shadowed_text_48c90(COLOUR_TEXT, COLUMN_1, 0x4c, TEXT_SPEED, g_airspeed * KNOTS);
	draw_shadowed_text_48c90(COLOUR_TEXT, COLUMN_1, 0x52, TEXT_MACH, g_mach_number);
	draw_shadowed_text_48c90(COLOUR_TEXT, COLUMN_1, 0x58, TEXT_ALTITUDE, ALTITUDE * FEET_DOWN);
	draw_shadowed_text_48c90(COLOUR_TEXT, COLUMN_1, 0x5e, TEXT_CLIMB, CLIMB_RATE * FEET_DOWN * 60.0);
	draw_shadowed_text_48c90(COLOUR_TEXT, COLUMN_1, 0x67, TEXT_MASS, mass);
	draw_shadowed_text_48c90(COLOUR_TEXT, COLUMN_3, 0x4c, TEXT_TURN_RATE, deg(turn_rate));
	draw_shadowed_text_48c90(COLOUR_TEXT, COLUMN_3, 0x52, TEXT_TURN_RADIUS, turn_radius * FEET);
}

/* The inputs and aerodynamic coefficients of page 4, named by their labels. */
#define G_PAGE F64(0x001a3040u)

#define TEXT_STICKS 0x00183cc4u      /* "JX %d JY %d 2 JX %d JY %d RJY %d" */
#define TEXT_AILERONS 0x00183ce8u    /* "AMAX %6.4f PL AIL %6.4f AIL %6.4f RR %6.4f" */
#define TEXT_FLAPS 0x00183d14u       /* "FLAP %6.4f CL FLAP ... L %6.4f A %6.4f" */
#define TEXT_DRAG 0x00183d60u        /* "THR %6.4f D %6.4f CD ... VFS %6.4f" */
#define TEXT_LIMITS 0x00183da4u      /* "G %6.4f CD0 %6.4f THRUST %6.4f KN CLMAX %6.4f" */
#define TEXT_YAWING 0x00183dd4u      /* "CN %6.4f CN B %6.4f CN R %6.4f" */
#define TEXT_RUDDER 0x00183df4u      /* "CN RUD %6.4f CL RUD %6.4f CL B %6.4f" */
#define TEXT_MOMENTS 0x00183e1cu     /* "CM E %6.4f CR B ... CY %6.4f" */
#define TEXT_LIFT 0x00183e54u        /* "CD0 %6.4f CDCL2 ... CLA %6.4f" */
#define TEXT_BALANCE 0x00183e90u     /* "CLADOT %6.4f CMA ... TLQC %6.4f" */
#define TEXT_PEDALS 0x00183ed4u      /* "PL RD %6.4f RUD %6.4f" */
#define TEXT_PITCH_LIMIT 0x00183eecu /* "ELEV %6.4f PITCH RATE MAX %6.4f DEMAND %6.4f" */

#define COEFF_COLUMN 0x0a
#define COLOUR_INPUT 0x14u
#define COLOUR_COEFF 0x0cu
#define COLOUR_FORCE 0u

/* 0x3f370, 1126 bytes. Clear the 320x200 screen and print the control
 * inputs and aerodynamic coefficients of the flight model. */
void draw_flight_coefficients_page_3f370(void)
{
	latch_values_ce328(0u, 0x13fu, 0u, 0xc7u);
	store_four_dwords_17cf9c(0u, 0x13fu, 0u, 0xc7u);
	draw_shadowed_text_48c90(COLOUR_INPUT, COEFF_COLUMN, 0x7c, TEXT_STICKS, g_mouse_motion_x, g_mouse_motion_y, (int32_t)g_gameport_axes[2].average, g_stick_position_y,
	                         (int32_t)g_gameport_axis_four_first_sample);
	draw_shadowed_text_48c90(COLOUR_INPUT, COEFF_COLUMN, 0x82, TEXT_AILERONS, g_aileron_limit, g_pilot_aileron, g_aileron,
	                         deg(g_roll_rate));
	draw_shadowed_text_48c90(COLOUR_COEFF, COEFF_COLUMN, 0x88, TEXT_FLAPS, g_flap, g_lift_per_flap, g_slat_position, g_elevator_trim,
	                         (uint32_t)g_lift_limited, g_fuselage_size[0] + g_fuselage_size[1], g_fuselage_measures[1]);
	draw_shadowed_text_48c90(COLOUR_FORCE, COEFF_COLUMN, 0x8e, TEXT_DRAG,
	                         g_thrust / (g_dry_thrust + g_reheat_thrust), g_drag_force, g_model_drag_coefficient, g_alpha_rate,
	                         g_air_density * 0.5 * g_airspeed_squared * g_wing_area, g_wing_planform[3], g_airspeed_squared);
	draw_shadowed_text_48c90(COLOUR_FORCE, COEFF_COLUMN, 0x94, TEXT_LIMITS, G_PAGE, g_zero_lift_drag, g_thrust * KILO, g_lift_coefficient_max);
	draw_shadowed_text_48c90(COLOUR_COEFF, COEFF_COLUMN, 0x9a, TEXT_YAWING, g_yaw_moment_coefficient, g_yaw_per_sideslip, g_yaw_per_yaw_rate);
	draw_shadowed_text_48c90(COLOUR_COEFF, COEFF_COLUMN, 0xa0, TEXT_RUDDER, g_yaw_per_rudder, g_roll_per_rudder, g_roll_per_sideslip);
	draw_shadowed_text_48c90(COLOUR_COEFF, COEFF_COLUMN, 0xa8, TEXT_MOMENTS, g_pitch_per_elevator, g_roll_per_sideslip, g_roll_per_aileron, g_side_per_sideslip, g_side_force_coefficient);
	draw_shadowed_text_48c90(COLOUR_COEFF, COEFF_COLUMN, 0xae, TEXT_LIFT, g_zero_lift_drag, g_induced_drag_factor, g_lift_coefficient, g_model_drag_coefficient, g_pitch_per_pitch_rate,
	                         g_lift_per_alpha);
	draw_shadowed_text_48c90(COLOUR_COEFF, COEFF_COLUMN, 0xb4, TEXT_BALANCE, g_lift_per_alpha_rate, g_pitch_per_alpha, g_wing_planform[8],
	                         g_wing_planform[8] - g_center_of_gravity[0], g_tailplane_planform[8], g_fin_planform[7]);
	draw_shadowed_text_48c90(COLOUR_COEFF, COEFF_COLUMN, 0xba, TEXT_PEDALS, deg(g_full_rudder_angle * g_pilot_rudder),
	                         deg(g_rudder * g_full_rudder_angle));
	draw_shadowed_text_48c90(COLOUR_COEFF, COEFF_COLUMN, 0xc0, TEXT_PITCH_LIMIT, g_elevator, deg(g_pitch_rate_max),
	                         deg(g_pitch_rate_demand));
}
