/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Debug page 5 of the mission loop: the flight model state as text. */

#include "ef_abi.h"
#include "ef_mem.h"

#define F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define SCREEN_WIDTH EF_U32(0x0015b744u)
#define SCREEN_HEIGHT EF_U32(0x0015b748u)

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
#define THRUST F64(0x004327a0u)     /* newtons */
#define DRAG F64(0x00432ab8u)
#define LIFT F64(0x00432ad0u)
#define MACH F64(0x00432ad8u)
#define SPEED F64(0x00432200u)      /* true airspeed, metres per second */
#define AIR_DENSITY F64(0x00432da0u)
#define WING_AREA F64(0x00432c18u)
#define LIFT_COEFF F64(0x00433058u)
#define ALPHA F64(0x00432c28u)
#define SIDESLIP F64(0x00432c48u)
#define G_LEVEL F64(0x00432f40u)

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

	latch_values_ce328(0u, SCREEN_WIDTH - 1u, 0u, SCREEN_HEIGHT - 1u);
	guest_fn_cdf48(0u, SCREEN_WIDTH - 1u, 0u, SCREEN_HEIGHT - 1u);
	draw_shadowed_text_48c90(COLOUR_TITLE, COLUMN_1, 2, TEXT_TITLE);

	mass = MASS_BASE + 10000.0 + MASS_STORES;
	weight = mass * GRAVITY;
	load = LIFT / weight;
	load2 = load * load;
	if (1.0 < load2) {
		root = guest_fn_a4470(load2 + -1.0);
		turn_radius = weight / LIFT_COEFF * 2.0 * load / (AIR_DENSITY * GRAVITY * WING_AREA * root);
		turn_rate = root * GRAVITY / SPEED;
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
	draw_shadowed_text_48c90(COLOUR_TEXT, COLUMN_1, 0x1a, TEXT_ANGLES, deg(ALPHA), deg(SIDESLIP), G_LEVEL);
	draw_shadowed_text_48c90(COLOUR_TEXT, COLUMN_1, 0x20, TEXT_FORCES, KILO * THRUST, KILO * LIFT, DRAG * KILO,
	                         LIFT / DRAG);
	draw_shadowed_text_48c90(COLOUR_TEXT, COLUMN_1, 0x4c, TEXT_SPEED, SPEED * KNOTS);
	draw_shadowed_text_48c90(COLOUR_TEXT, COLUMN_1, 0x52, TEXT_MACH, MACH);
	draw_shadowed_text_48c90(COLOUR_TEXT, COLUMN_1, 0x58, TEXT_ALTITUDE, ALTITUDE * FEET_DOWN);
	draw_shadowed_text_48c90(COLOUR_TEXT, COLUMN_1, 0x5e, TEXT_CLIMB, CLIMB_RATE * FEET_DOWN * 60.0);
	draw_shadowed_text_48c90(COLOUR_TEXT, COLUMN_1, 0x67, TEXT_MASS, mass);
	draw_shadowed_text_48c90(COLOUR_TEXT, COLUMN_3, 0x4c, TEXT_TURN_RATE, deg(turn_rate));
	draw_shadowed_text_48c90(COLOUR_TEXT, COLUMN_3, 0x52, TEXT_TURN_RADIUS, turn_radius * FEET);
}
