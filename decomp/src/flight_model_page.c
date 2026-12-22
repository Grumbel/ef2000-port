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
	store_four_dwords_17cf9c(0u, SCREEN_WIDTH - 1u, 0u, SCREEN_HEIGHT - 1u);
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

/* The inputs and aerodynamic coefficients of page 4, named by their labels. */
#define STICK_X EF_S32(0x00420dc4u)
#define STICK_Y EF_S32(0x00420dc8u)
#define STICK2_X EF_S32(0x0015ba60u)
#define STICK2_Y EF_S32(0x0015ba78u)
#define RUDDER_Y EF_S32(0x0015ba90u)
#define ALPHA_MAX F64(0x00432830u)
#define PILOT_AILERON F64(0x00432928u)
#define AILERON F64(0x00432998u)
#define ROLL_RATE_DEMAND F64(0x00432338u)
#define FLAP F64(0x00432828u)
#define CL_FLAP F64(0x00432c10u)
#define LE_FLAP F64(0x00432850u)
#define TRIM F64(0x004322e0u)
#define STALLED EF_U8(0x00433996u)
#define LIFT_PART_1 F64(0x00432fa0u)
#define LIFT_PART_2 F64(0x00432fa8u)
#define ALPHA_PAGE F64(0x00432df0u)
#define ENGINE_LOSS_1 F64(0x00432770u)
#define ENGINE_LOSS_2 F64(0x004327b8u)
#define DRAG_COEFF F64(0x00432cc8u)
#define ALPHA_RATE F64(0x00432c90u)
#define AREA_FACTOR F64(0x00432ed8u)
#define FREE_STREAM F64(0x00432278u)
#define G_PAGE F64(0x001a3040u)
#define CD0 F64(0x00432c60u)
#define CL_MAX F64(0x00432c40u)
#define CN F64(0x00432a48u)
#define CN_BETA F64(0x00432a40u)
#define CN_R F64(0x00432ac0u)
#define CN_RUDDER F64(0x00432b28u)
#define CL_RUDDER F64(0x00432ae8u)
#define CL_BETA F64(0x00432be0u)
#define CM_E F64(0x00432c08u)
#define CR_A F64(0x00432ab0u)
#define CY_BETA F64(0x00432ac8u)
#define CY F64(0x00432a70u)
#define CD_CL2 F64(0x00432bc8u)
#define CL F64(0x00432c18u)
#define CM_Q F64(0x00432b80u)
#define CL_ALPHA F64(0x00432c68u)
#define CL_ALPHA_RATE F64(0x00432c80u)
#define CM_ALPHA F64(0x00432ba8u)
#define X_AC F64(0x00432f00u)
#define CG F64(0x00433070u)
#define T_X_AC F64(0x00432eb0u)
#define T_L_QC F64(0x00432e50u)
#define PEDAL F64(0x00432908u)
#define PEDAL_ROLL F64(0x00432900u)
#define PEDAL_RUDDER F64(0x00432948u)
#define ELEVATOR F64(0x00432990u)
#define PITCH_RATE_MAX F64(0x004328c0u)
#define PITCH_DEMAND F64(0x00432940u)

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
	draw_shadowed_text_48c90(COLOUR_INPUT, COEFF_COLUMN, 0x7c, TEXT_STICKS, STICK_X, STICK_Y, STICK2_X, STICK2_Y,
	                         RUDDER_Y);
	draw_shadowed_text_48c90(COLOUR_INPUT, COEFF_COLUMN, 0x82, TEXT_AILERONS, ALPHA_MAX, PILOT_AILERON, AILERON,
	                         deg(ROLL_RATE_DEMAND));
	draw_shadowed_text_48c90(COLOUR_COEFF, COEFF_COLUMN, 0x88, TEXT_FLAPS, FLAP, CL_FLAP, LE_FLAP, TRIM,
	                         (uint32_t)STALLED, LIFT_PART_1 + LIFT_PART_2, ALPHA_PAGE);
	draw_shadowed_text_48c90(COLOUR_FORCE, COEFF_COLUMN, 0x8e, TEXT_DRAG,
	                         THRUST / (ENGINE_LOSS_1 + ENGINE_LOSS_2), DRAG, DRAG_COEFF, ALPHA_RATE,
	                         AIR_DENSITY * 0.5 * FREE_STREAM * LIFT_COEFF, AREA_FACTOR, FREE_STREAM);
	draw_shadowed_text_48c90(COLOUR_FORCE, COEFF_COLUMN, 0x94, TEXT_LIMITS, G_PAGE, CD0, THRUST * KILO, CL_MAX);
	draw_shadowed_text_48c90(COLOUR_COEFF, COEFF_COLUMN, 0x9a, TEXT_YAWING, CN, CN_BETA, CN_R);
	draw_shadowed_text_48c90(COLOUR_COEFF, COEFF_COLUMN, 0xa0, TEXT_RUDDER, CN_RUDDER, CL_RUDDER, CL_BETA);
	draw_shadowed_text_48c90(COLOUR_COEFF, COEFF_COLUMN, 0xa8, TEXT_MOMENTS, CM_E, CL_BETA, CR_A, CY_BETA, CY);
	draw_shadowed_text_48c90(COLOUR_COEFF, COEFF_COLUMN, 0xae, TEXT_LIFT, CD0, CD_CL2, CL, DRAG_COEFF, CM_Q,
	                         CL_ALPHA);
	draw_shadowed_text_48c90(COLOUR_COEFF, COEFF_COLUMN, 0xb4, TEXT_BALANCE, CL_ALPHA_RATE, CM_ALPHA, X_AC,
	                         X_AC - CG, T_X_AC, T_L_QC);
	draw_shadowed_text_48c90(COLOUR_COEFF, COEFF_COLUMN, 0xba, TEXT_PEDALS, deg(PEDAL * PEDAL_ROLL),
	                         deg(PEDAL_RUDDER * PEDAL));
	draw_shadowed_text_48c90(COLOUR_COEFF, COEFF_COLUMN, 0xc0, TEXT_PITCH_LIMIT, ELEVATOR, deg(PITCH_RATE_MAX),
	                         deg(PITCH_DEMAND));
}
