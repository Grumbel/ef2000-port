/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Frame time and drift of the free camera. */

#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x53270, 149 bytes. Advance the smoothed frame time: the elapsed ticks (0x10688, low word as signed, at least 1) are stored in word 0x12afd4; above 10 the byte flag 0x127d9c is set and the step capped to 10, otherwise the flag is cleared. The double at 0x127d94 becomes (old * 3.0 + step) * 0.25 and the double 0x1a5b30 is set to step * 0.02. Finally word 0x127d92 receives the step (multiplied by 5 when byte 0x1a3647 is non-zero). */
void update_frame_time_53270(void)
{
	int32_t step = (int32_t)(int16_t)elapsed_ticks();
	double d, n, v;

	if (step < 1)
		step = 1;
	g_frame_ticks = (uint16_t)step;
	if ((int32_t)(uint16_t)step > 10) {
		g_time_skip_allowed = 1u;
		step = 10;
	} else {
		g_time_skip_allowed = 0u;
	}
	n = (double)(int32_t)(uint16_t)step;
	memcpy(&d, ef_guest_memory_ptr(0x00127d94u), 8);
	v = (d * 3.0 + n) * 0.25;
	memcpy(ef_guest_memory_ptr(0x00127d94u), &v, 8);
	v = n * 0.02;
	g_frame_seconds = v;
	if (g_time_accelerated != 0u)
		step *= 5;
	g_simulation_tick_step = (uint16_t)step;
}

static double rd_f32_53618(uint32_t addr)
{
	float f;

	memcpy(&f, ef_guest_memory_ptr(addr), 4);
	return (double)f;
}

static void wr_f32_53618(uint32_t addr, double v)
{
	float f = (float)v;

	memcpy(ef_guest_memory_ptr(addr), &f, 4);
}

/* 0x53618, 322 bytes. Integrate the camera motion state. After refreshing the scene angle record 0x1a5bc0 (value 0xfa00, 0xd0dbc), three float accumulators are decreased by the scaled words at 0x1a5bc4, 0x1a5bd0, 0x1a5bdc (0x53308: word * float 0x185b50, times -1.0) added to 0x1a5c00, 0x1a5bb8, 0x1a5bbc, and the three rates 0x1a5ba0, 0x1a5ba4, 0x1a5ba8 are set from the scaled words 0x1a5bc8, 0x1a5bd4, 0x1a5be0 times dword 0x1a5be4 times 1/256. With the frame time T (word 0x127d92), 0x1a5c00 += rate0 * T, 0x1a5bb8 += rate1 * T and 0x1a5bbc += T * rate2. The dwords 0x1a5b4c, 0x1a5b38, 0x1a5b5c are cleared and byte 0x1a364e incremented. */
void integrate_camera_motion_53618(void)
{
	double t, s;

	update_scene_angle_second(0x001a5bc0u, 0xfa00u);
	t = convert_signed_short_scale((int16_t)EF_U16(0x001a5bc4u)) * -1.0;
	wr_f32_53618(0x001a5c00u, t + rd_f32_53618(0x001a5c00u));
	t = convert_signed_short_scale((int16_t)EF_U16(0x001a5bd0u)) * -1.0;
	wr_f32_53618(0x001a5bb8u, t + rd_f32_53618(0x001a5bb8u));
	t = convert_signed_short_scale((int16_t)EF_U16(0x001a5bdcu)) * -1.0;
	wr_f32_53618(0x001a5bbcu, t + rd_f32_53618(0x001a5bbcu));
	t = convert_signed_short_scale((int16_t)EF_U16(0x001a5bc8u)) * (double)g_player_speed;
	wr_f32_53618(0x001a5ba0u, t * 0.00390625);
	t = convert_signed_short_scale((int16_t)EF_U16(0x001a5bd4u)) * (double)g_player_speed;
	wr_f32_53618(0x001a5ba4u, t * 0.00390625);
	t = convert_signed_short_scale((int16_t)EF_U16(0x001a5be0u)) * (double)g_player_speed;
	wr_f32_53618(0x001a5ba8u, t * 0.00390625);
	t = (double)(int32_t)g_simulation_tick_step;
	s = rd_f32_53618(0x001a5ba0u) * t;
	wr_f32_53618(0x001a5c00u, s + rd_f32_53618(0x001a5c00u));
	s = rd_f32_53618(0x001a5ba4u) * t;
	wr_f32_53618(0x001a5bb8u, s + rd_f32_53618(0x001a5bb8u));
	s = t * rd_f32_53618(0x001a5ba8u);
	EF_U32(0x001a5b4cu) = 0u;
	EF_U32(0x001a5b38u) = 0u;
	g_drift_ticks = 0u;
	g_drift_phase = (uint8_t)(g_drift_phase + 1u);
	wr_f32_53618(0x001a5bbcu, s + rd_f32_53618(0x001a5bbcu));
}

/* 0x5375c, 389 bytes. Powered drift mode step. The tick counter dword
 * 0x1a5b5c advances by DT (word 0x127d92); from 150 ticks on, only byte
 * 0x1a364e is incremented. Otherwise the positions 0x1a5c00, 0x1a5bb8 and
 * 0x1a5bbc advance by the velocities 0x1a5ba0, 0x1a5ba4 and 0x1a5ba8 times
 * DT, each velocity gains its scaled signed word (0x1a5bc4, 0x1a5bd0,
 * 0x1a5bdc via 0x53308) times the float -scale(24.0) times DT * (float
 * 0x185b68)^2, and 0x1a5ba4 finally gains scale(10.0) * DT * 0x185b68^2. */
void integrate_drift_5375c(void)
{
    float *v0 = (float *)ef_guest_memory_ptr(0x001a5ba0u);
    float *v1 = (float *)ef_guest_memory_ptr(0x001a5ba4u);
    float *v2 = (float *)ef_guest_memory_ptr(0x001a5ba8u);
    float *p0 = (float *)ef_guest_memory_ptr(0x001a5c00u);
    float *p1 = (float *)ef_guest_memory_ptr(0x001a5bb8u);
    float *p2 = (float *)ef_guest_memory_ptr(0x001a5bbcu);
    float c = 0.02f;
    int32_t ticks = (int32_t)g_drift_ticks + (int32_t)g_simulation_tick_step;
    double dt;
    float thrust;

    g_drift_ticks = (uint32_t)ticks;
    if (ticks >= 0x96) {
        g_drift_phase = (uint8_t)(g_drift_phase + 1u);
        return;
    }
    dt = (double)g_simulation_tick_step;
    *p0 = (float)((double)*v0 * dt + (double)*p0);
    *p1 = (float)((double)*v1 * dt + (double)*p1);
    *p2 = (float)(dt * (double)*v2 + (double)*p2);
    thrust = (float)-scale_float_52eb0(24.0f);
    *v0 = (float)(convert_signed_short_scale((int16_t)EF_U16(0x001a5bc4u)) * (double)thrust
        * (double)g_simulation_tick_step * (double)c * (double)c + (double)*v0);
    thrust = (float)-scale_float_52eb0(24.0f);
    *v1 = (float)(convert_signed_short_scale((int16_t)EF_U16(0x001a5bd0u)) * (double)thrust
        * (double)g_simulation_tick_step * (double)c * (double)c + (double)*v1);
    thrust = (float)-scale_float_52eb0(24.0f);
    *v2 = (float)(convert_signed_short_scale((int16_t)EF_U16(0x001a5bdcu)) * (double)thrust
        * (double)g_simulation_tick_step * (double)c * (double)c + (double)*v2);
    *v1 = (float)(scale_float_52eb0(10.0f) * (double)g_simulation_tick_step * (double)c * (double)c
        + (double)*v1);
}

/* 0x538e4, 252 bytes. Integrate the floating drift state for one frame of DT = word 0x127d92 ticks: the positions 0x1a5c00, 0x1a5bb8 and 0x1a5bbc (floats) advance by the velocities 0x1a5ba0, 0x1a5ba4 and 0x1a5ba8 times DT, and every velocity decays by itself * DT * the float 0x185b6c. Then 0x1a5ba4 gains scale(10.0) * DT * (float 0x185b70)^2 and, when scale(5.0) * float 0x185b70 is below it, byte 0x1a364e is incremented and dword 0x1a5b5c cleared. */
void integrate_drift_538e4(void)
{
    float *v0 = (float *)ef_guest_memory_ptr(0x001a5ba0u);
    float *v1 = (float *)ef_guest_memory_ptr(0x001a5ba4u);
    float *v2 = (float *)ef_guest_memory_ptr(0x001a5ba8u);
    float *p0 = (float *)ef_guest_memory_ptr(0x001a5c00u);
    float *p1 = (float *)ef_guest_memory_ptr(0x001a5bb8u);
    float *p2 = (float *)ef_guest_memory_ptr(0x001a5bbcu);
    float k = 0.005f;
    float k2 = 0.02f;
    double dt = (double)g_simulation_tick_step;
    double r;
    *p0 = (float)((double)*v0 * dt + (double)*p0);
    *p1 = (float)((double)*v1 * dt + (double)*p1);
    *p2 = (float)((double)*v2 * dt + (double)*p2);
    *v0 = (float)((double)*v0 - (double)*v0 * (double)k * dt);
    *v1 = (float)((double)*v1 - (double)*v1 * (double)k * dt);
    *v2 = (float)((double)*v2 - dt * ((double)k * (double)*v2));
    r = scale_float_52eb0(10.0f);
    dt = (double)g_simulation_tick_step;
    *v1 = (float)(r * dt * (double)k2 * (double)k2 + (double)*v1);
    r = scale_float_52eb0(5.0f);
    if (!(r * (double)k2 >= (double)*v1)) {
        g_drift_phase = (uint8_t)(g_drift_phase + 1u);
        g_drift_ticks = 0u;
    }
}

/* 0x539e0, 265 bytes. Variant of 0x538e4 for the second drift mode: the tick counter 0x1a5b5c advances by DT (word 0x127d92), the positions and velocities integrate the same way with the decay float 0x185b74, 0x1a5ba4 gains scale(10.0) * DT * (float 0x185b78)^2 and when the counter exceeds 0x19 byte 0x1a364e is incremented and dword 0x1a5b38 set to 1. */
void integrate_drift_539e0(void)
{
    float *v0 = (float *)ef_guest_memory_ptr(0x001a5ba0u);
    float *v1 = (float *)ef_guest_memory_ptr(0x001a5ba4u);
    float *v2 = (float *)ef_guest_memory_ptr(0x001a5ba8u);
    float *p0 = (float *)ef_guest_memory_ptr(0x001a5c00u);
    float *p1 = (float *)ef_guest_memory_ptr(0x001a5bb8u);
    float *p2 = (float *)ef_guest_memory_ptr(0x001a5bbcu);
    float k = 0.005f;
    float k2 = 0.02f;
    uint32_t counter = g_drift_ticks + g_simulation_tick_step;
    double dt = (double)g_simulation_tick_step;
    double r;
    *p0 = (float)((double)*v0 * dt + (double)*p0);
    *p1 = (float)((double)*v1 * dt + (double)*p1);
    *p2 = (float)((double)*v2 * dt + (double)*p2);
    *v0 = (float)((double)*v0 - (double)*v0 * (double)k * dt);
    *v1 = (float)((double)*v1 - (double)*v1 * (double)k * dt);
    *v2 = (float)((double)*v2 - dt * ((double)k * (double)*v2));
    g_drift_ticks = counter;
    r = scale_float_52eb0(10.0f);
    dt = (double)g_simulation_tick_step;
    *v1 = (float)((double)k2 * (r * dt * (double)k2) + (double)*v1);
    if ((int32_t)g_drift_ticks > 0x19) {
        g_drift_phase = (uint8_t)(g_drift_phase + 1u);
        EF_U32(0x001a5b38u) = 1u;
    }
}

/* 0x53aec, 289 bytes. Third drift mode step. Convert the three signed words 0x1a5bda, 0x1a5bce, 0x1a5bc2 (high halves) with 0x53308, add the floats 0x1a5ba8, 0x1a5ba4, 0x1a5ba0 and pass the three sums to 0x53350. Then, with dt = word 0x127d92, advance the position floats 0x1a5c00, 0x1a5bb8, 0x1a5bbc by velocity * dt, damp the velocity floats 0x1a5ba0, 0x1a5ba4, 0x1a5ba8 by velocity * float 0x185b7c * dt and finally add the 0x52eb0(10.0) * dt * float 0x185b7c squared term to 0x1a5ba4. */
void integrate_drift_53aec(void)
{
    float damp, t1, t2, t3, fv;
    double v1, v2, v3, dt, r;
    uint32_t b1, b3;
    float *p0 = (float *)ef_guest_memory_ptr(0x001a5ba0u);
    float *p1 = (float *)ef_guest_memory_ptr(0x001a5ba4u);
    float *p2 = (float *)ef_guest_memory_ptr(0x001a5ba8u);
    float *q0 = (float *)ef_guest_memory_ptr(0x001a5c00u);
    float *q1 = (float *)ef_guest_memory_ptr(0x001a5bb8u);
    float *q2 = (float *)ef_guest_memory_ptr(0x001a5bbcu);
    v1 = convert_signed_short_scale((int16_t)EF_S16(0x001a5bdcu));
    t1 = (float)(v1 + (double)*p2);
    v2 = convert_signed_short_scale((int16_t)EF_S16(0x001a5bd0u));
    t2 = (float)(v2 + (double)*p1);
    v3 = convert_signed_short_scale((int16_t)EF_S16(0x001a5bc4u));
    t3 = (float)(v3 + (double)*p0);
    memcpy(&b1, &t1, sizeof b1);
    memcpy(&b3, &t3, sizeof b3);
    guest_fn_53350_w(0u, 0u, 0u, 0u, b3, t2, b1);
    dt = (double)(int32_t)g_simulation_tick_step;
    *q0 = (float)((double)*p0 * dt + (double)*q0);
    *q1 = (float)((double)*p1 * dt + (double)*q1);
    *q2 = (float)((double)*p2 * dt + (double)*q2);
    damp = 0.02f;
    *p0 = (float)((double)*p0 - ((double)*p0 * (double)damp) * dt);
    *p1 = (float)((double)*p1 - ((double)*p1 * (double)damp) * dt);
    *p2 = (float)((double)*p2 - ((double)*p2 * (double)damp) * dt);
    r = scale_float_52eb0(10.0f);
    dt = (double)(int32_t)g_simulation_tick_step;
    fv = (float)(((r * dt) * (double)damp) * (double)damp + (double)*p1);
    *p1 = fv;
}

/* 0x53c10, 69 bytes. Accumulate the frame ticks and clear the idle flag once past the limit. */
void accumulate_ticks_53c10(void)
{
    g_drift_ticks += (int32_t)g_simulation_tick_step;
    guest_fn_53350_w(0, 0, 0, 0, 0, 1.0f, 0);
    if (g_flight_finished == 0 && (int32_t)g_drift_ticks > 0xfa)
        g_flight_frozen = 0;
}
