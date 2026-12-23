/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Forces, moments and air of the flight model. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_double.h"
#include "ef_mem.h"

/* 0xe6c54, 289 bytes. The atmosphere at the present altitude: air density from the altitude in km (at least 0.088, corrected above 10 km), temperature falling with the lapse rate up to the tropopause, speed of sound and pressure. */
void update_atmosphere_e6c54(void)
{
	double p, m, q, w, r, s, z, v, f, t;

	p = g_altitude_km;
	m = g_sea_level_density;
	q = (20.0 - p) / (20.0 + p);
	q = q * m;
	g_air_density = q;
	if (p > 10.0) {
		p = g_altitude_km;
		t = p + -10.0;
		w = t * (t * 0.088) * 0.01;
		q = g_air_density;
		w = w + q;
		g_air_density = w;
		if (w < 0.088) {
			w = 0.088;
			g_air_density = w;
		}
	}
	r = g_tropopause_height;
	s = g_temperature_lapse_rate;
	t = 288.15;
	g_sea_level_temperature = t;
	v = 288.15 - s * r;
	g_air_temperature = v;
	z = g_flight_position[2];
	if (!(-z >= r)) {
		s = g_temperature_lapse_rate;
		v = s * z + 288.15;
		g_air_temperature = v;
	}
	v = g_air_temperature;
	f = guest_fn_a4470(v * 401.8);
	g_speed_of_sound = f;
	q = g_air_density;
	w = q * 0.287 * v;
	g_air_pressure = w;
	m = g_sea_level_density;
	w = v * (0.287 * m);
	g_sea_level_pressure = w;
}

/* 0xe6d78, 221 bytes. Burn fuel: the flow follows the dry thrust, air density and spool plus the reheat, half for each engine; the rates are per kilogram of thrust. Without fuel both engines and the reheat stop. */
void burn_fuel_e6d78(void)
{
    double t1 = g_dry_fuel_rate * g_dry_thrust * g_air_density / g_sea_level_density * g_engine_spool;
    double t2 = g_reheat_fuel_rate * g_reheat_thrust * g_reheat_level;
    double v;
    g_fuel_flow = t1 + t2;
    v = (g_left_engine_output + g_right_engine_output) * 0.0509683995922528 * g_fuel_flow; /* 0.5 / 9.81 */
    g_fuel_flow = v;
    g_fuel_mass = g_fuel_mass - v * g_flight_control_time_step;
    if (0.0 > g_fuel_mass)
        g_fuel_mass = 0.0;
    if (g_fuel_mass == 0.0) {
        g_reheat_level = 0.0;
        g_left_engine_output = 0.0;
        g_right_engine_output = 0.0;
    }
}

/* 0x10944c, 317 bytes. Scales the control input doubles into the two control-response sets selected by a mode flag. */
void apply_pilot_controls_10944c(void)
{
	double in_a = g_pitch_stick;
	double in_b = g_roll_stick;
	double t;
	double u;

	if (g_fly_by_wire != 0) {
		if (0.0 < in_a) {
			t = g_pitch_rate_max * in_a;
		} else {
			t = -in_a * g_pitch_rate_min;
		}
		g_pitch_rate_demand = t;
		g_roll_rate_demand = g_roll_rate_limit * in_b;
	} else {
		if (0.0 < in_a) {
			t = g_elevator_limit_up * in_a;
		} else {
			t = -in_a * g_elevator_limit_down;
		}
		g_elevator = t;
		g_aileron = g_aileron_limit * in_b;
		g_pilot_elevator = g_elevator;
		g_pilot_aileron = g_aileron;
	}
	u = g_rudder_pedal * g_rudder_limit;
	g_pilot_rudder = u;
	g_rudder = u;
	if (g_nose_steering_active != 0) {
		double k;
		if (g_ground_speed > 2.0) {
			k = g_nose_wheel_angle_max * 2.0 / g_ground_speed;
		} else {
			k = g_nose_wheel_angle_max;
		}
		g_nose_wheel_angle = -g_rudder_pedal * k;
	} else {
		g_nose_wheel_angle = 0.0;
	}
}

/* 0x109a80, 151 bytes. Accelerations: forces over the mass, moments over the inertias. */
void compute_accelerations_109a80(void)
{
#define EF_D(a) (*(double *)ef_guest_memory_ptr(a))
    double k = 1.0 / g_total_mass;
    g_body_acceleration[0] = g_body_force[0] * k;
    g_body_acceleration[1] = g_body_force[1] * k;
    g_body_acceleration[2] = g_body_force[2] * k;
    g_world_acceleration[0] = g_world_force[0] * k;
    g_world_acceleration[1] = g_world_force[1] * k;
    g_world_acceleration[2] = g_world_force[2] * k;
    g_roll_acceleration = g_body_moment[0] / g_roll_inertia;
    g_pitch_acceleration = g_body_moment[1] / g_pitch_inertia;
    g_yaw_acceleration = g_body_moment[2] / g_yaw_inertia;
#undef EF_D
}

/* 0x10a164, 94 bytes. Blend two plane-style interpolations from the doubles at EBX (a) and EDX (b) and store the scaled sum at the double pointed to by EAX. */
void interp_blend_10a164(uint32_t eax, uint32_t edx, uint32_t ebx)
{
    double iR, P, T, X, Z, Z2;

    P = md_rd_f64(ebx + 0x18u) - md_rd_f64(ebx + 0x10u);
    iR = 1.0 / (md_rd_f64(ebx + 0x20u) - md_rd_f64(ebx));
    T = (md_rd_f64(ebx + 0x20u) - md_rd_f64(edx)) * P * iR;
    X = T + (md_rd_f64(edx) - md_rd_f64(ebx)) * (md_rd_f64(ebx + 0x38u) - md_rd_f64(ebx + 0x30u)) * iR;
    Z = P * (md_rd_f64(ebx + 0x20u) - md_rd_f64(edx + 0x10u)) * iR;
    Z2 = Z + iR * ((md_rd_f64(ebx + 0x38u) - md_rd_f64(ebx + 0x30u)) * (md_rd_f64(edx + 0x10u) - md_rd_f64(ebx)));
    *(double *)ef_guest_memory_ptr((ef_addr32)eax) =
        (md_rd_f64(edx + 8u) / X + md_rd_f64(edx + 0x18u) / Z2) * 0.5;
}

/* 0x119844, 166 bytes. The drag from lift, shape, stores, airbrake, landing gear and drag chute. */
void compute_drag_119844(void)
{
	double t;

	t = g_lift_coefficient * g_induced_drag_factor * g_lift_coefficient;
	t = t + (g_zero_lift_drag + g_store_drag);
	t = t + (double)(int16_t)g_model_airbrake_out * g_airbrake_drag;
	t = t + (double)(int16_t)g_model_gear_down * g_gear_drag;
	g_model_drag_coefficient = t;
	t = g_drag_chute_area * 1.2 / g_wing_area
	    * (double)(int16_t)g_model_drag_chute_open + t;
	g_model_drag_coefficient = t;
	g_drag_force =
	    g_wing_area * (g_air_density * 0.5 * g_airspeed_squared) * t;
}

/* 0x119938, 141 bytes. The pitch moment from angle of attack, elevator and pitch rate. */
void compute_pitch_moment_119938(void)
{
	double c = g_airspeed;
	double k = 0.5;
	double j = g_wing_chord;
	double q, t, u, v, w, z;

	q = g_angle_of_attack * g_pitch_per_alpha * c;
	t = g_pitch_per_elevator * g_elevator * g_full_elevator_angle * c;
	u = g_zero_alpha_pitch * c;
	v = t + u;
	w = g_pitch_per_pitch_rate * g_pitch_rate;
	v += w * j * k;
	z = v + q;
	g_pitch_moment_coefficient = z;
	g_pitch_moment =
		j * (c * (k * g_air_density) * g_wing_area) * z;
}

/* 0x1199c8, 139 bytes. The roll moment from rudder, sideslip, ailerons and roll rate. */
void compute_roll_moment_1199c8(void)
{
    double g = g_airspeed;
    double h = g_wing_span;
    double k = 0.5;
    double t = g_roll_per_rudder * g_rudder * g_full_rudder_angle
             + g_roll_per_sideslip * g_sideslip_angle
             + g_roll_per_aileron * g_aileron * g_full_aileron_angle;
    double x = t * g + g_roll_per_roll_rate * g_roll_rate * h * k;
    g_roll_moment_coefficient = x;
    g_roll_moment =
        k * g_air_density * (g * h * g_wing_area) * x;
}

/* 0x119a54, 117 bytes. The yaw moment from yaw rate, sideslip and rudder. */
void compute_yaw_moment_119a54(void)
{
    double a = g_yaw_per_yaw_rate * g_yaw_rate;
    double c = g_wing_span;
    double d = 0.5;
    double g = g_airspeed;
    double m;

    m = a * c * d;
    m = m + g_yaw_per_sideslip * g_sideslip_angle * g;
    m = m + g_yaw_per_rudder * g_rudder * g_full_rudder_angle * g;
    g_yaw_moment_coefficient = m;
    g_aero_moment[2] = c * d * g_air_density * g * g_wing_area * m;
}

/* 0x119acc, 265 bytes. Turn lift and drag by the angle of attack into the aerodynamic body force and take over side force and moments; none of them act on the ground below a speed of 15. */
void combine_aero_forces_119acc(void)
{
	double a = g_angle_of_attack;
	double c = cos_b45a2(a);
	double s = sin_b45ac(a);
	double x = g_drag_force;
	double y = g_lift_force;
	uint32_t i;

	g_aero_force[0] = -(x * c - y * s);
	g_aero_force[1] = g_side_force;
	g_aero_force[2] = -y * c - x * s;
	g_aero_moment[0] = g_roll_moment;
	g_aero_moment[1] = g_pitch_moment;
	if (g_model_on_ground != 0u && g_ground_speed < 15.0) {
		for (i = 0; i < 3u; i++)
			g_aero_force[i] = 0.0;
		for (i = 0; i < 3u; i++)
			g_aero_moment[i] = 0.0;
	}
}

/* 0x119f10, 119 bytes. Add the force at EDX, acting at the point at EAX, to the ground force and moment. */
void add_ground_force_119f10(uint32_t eax, uint32_t edx)
{
    double ax = md_rd_f64(eax), ay = md_rd_f64(eax + 8u), az = md_rd_f64(eax + 0x10u);
    double bx = md_rd_f64(edx), by = md_rd_f64(edx + 8u), bz = md_rd_f64(edx + 0x10u);
    g_ground_force[0] = bx + g_ground_force[0];
    g_ground_force[1] = by + g_ground_force[1];
    g_ground_force[2] = bz + g_ground_force[2];
    g_ground_moment[0] = (ay * bz - az * by) + g_ground_moment[0];
    g_ground_moment[1] = (az * bx - ax * bz) + g_ground_moment[1];
    g_ground_moment[2] = (ax * by - ay * bx) + g_ground_moment[2];
}

/* 0x11a5c0, 292 bytes. The ground force on the body point OBJ when it is below the ground and the aircraft is not on its side: a spring on its depth and a damper on its sink speed. */
void push_body_point_11a5c0(ef_addr32 obj)
{
	double a[3], b[3], c[3], acc[3];
	double d, t;
	acc[0] = 0.0; acc[1] = 0.0; acc[2] = 0.0;
	body_to_world_ea038(ef_guest_address(c), obj);
	c[0] += g_flight_position[0];
	c[1] += g_flight_position[1];
	c[2] += g_flight_position[2];
	cross_product_doubles(ef_guest_address(b), ef_guest_address(&g_roll_rate), obj);
	b[0] += g_body_velocity[0];
	b[1] += g_body_velocity[1];
	b[2] += g_body_velocity[2];
	body_to_world_ea038(ef_guest_address(a), ef_guest_address(b));
	if (c[2] < g_ground_height)
		return;
	if (g_attitude_matrix[2][2] < 0.1)
		return;
	d = c[2] - g_ground_height;
	g_wheel_depth = d;
	t = (-d) * 180000.0 - a[2] * 24000.0;
	acc[0] += t * g_attitude_matrix[2][0];
	acc[1] += t * g_attitude_matrix[2][1];
	acc[2] += t * g_attitude_matrix[2][2];
	add_ground_force_119f10(obj, (uint32_t)(uintptr_t)acc);
}

/* 0x1196a0, 40 bytes. Run the seven table initialisers, then 0x11c20c. */
void compute_aero_forces_1196a0(void)
{
    update_lift_coefficient_1196c8();
    compute_drag_119844();
    compute_side_force_1198ec();
    compute_pitch_moment_119938();
    compute_roll_moment_1199c8();
    compute_yaw_moment_119a54();
    combine_aero_forces_119acc();
    update_contact_points_11c20c();
}

/* 0x1198ec, 75 bytes. The aerodynamic side force from rudder and sideslip. */
void compute_side_force_1198ec(void)
{
    g_side_force_coefficient = g_side_per_rudder * g_rudder * g_full_rudder_angle + g_sideslip_angle * g_side_per_sideslip;
    g_side_force = g_air_density * 0.5 * g_airspeed_squared * g_wing_area * g_side_force_coefficient;
}
