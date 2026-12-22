/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <string.h>

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define PLAYER_UNIT_WORD 0x1f71cau
#define PREVIOUS_POSITION 0x1a5bf4u
#define POSITION 0x1a5be8u
#define GROUND_HEIGHT 0x1a2f28u
#define REPLAY_ACTIVE 0x1a364eu
#define TIME_SKIP_ALLOWED 0x127d9cu
#define TIME_SKIP_ACTIVE 0x125935u
#define TIME_SKIP_TICKS 0x12afd4u
#define FAST_TIME 0x1a3634u
#define FRAME_SECONDS 0x1a5b30u
#define AIRSPEED 0x4331c3u
#define AIRSPEED_KNOTS 0x1a5be4u
#define KNOTS_PER_METRE_SECOND 0x185b94u /* 1.942 */
#define HEIGHT_PROBE_DEPTH (-60.96) /* metres (200 ft) */
#define MAX_SKIP_TICKS 10

static void advance_simulation_time(double seconds)
{
	uint32_t halves[2];

	memcpy(halves, &seconds, sizeof halves);
	store_args_and_shutdown_e474c(halves[0], halves[1]);
}

/* One frame of the player's flight model: remember the last position,
   probe the ground height, advance simulation time (a replay, a time
   skip in ticks of 1/50 s or 1/200 s, or the frame time split into one
   or four steps) and update the airspeed in knots. */
void advance_player_frame_53ecc(void)
{
	EF_U32(PREVIOUS_POSITION + 4) = EF_U32(POSITION + 4);
	EF_U32(PREVIOUS_POSITION) = EF_U32(POSITION + 8);
	EF_U32(PREVIOUS_POSITION + 8) = EF_U32(POSITION);
	guest_fn_819b0_x();
	EF_F64(GROUND_HEIGHT) = terrain_pitch_limit_82478(EF_S16(PLAYER_UNIT_WORD), HEIGHT_PROBE_DEPTH);

	if (EF_U8(REPLAY_ACTIVE) != 0) {
		step_replay_drift();
	} else if (EF_U8(TIME_SKIP_ALLOWED) != 0 && EF_U8(TIME_SKIP_ACTIVE) != 0) {
		int32_t ticks_per_second = 50;
		int32_t ticks = EF_U16(TIME_SKIP_TICKS);

		if (EF_U8(FAST_TIME) != 0) {
			ticks_per_second = 200;
			ticks *= 4;
		}
		while (ticks > 0) {
			int32_t chunk = ticks > MAX_SKIP_TICKS ? MAX_SKIP_TICKS : ticks;

			advance_simulation_time((double)chunk / (double)ticks_per_second);
			ticks -= chunk;
		}
	} else {
		int32_t steps = EF_U8(FAST_TIME) != 0 ? 4 : 1;
		double seconds = EF_F64(FRAME_SECONDS) / (double)steps;
		int32_t i;

		for (i = 0; i < steps; i++)
			advance_simulation_time(seconds);
	}

	EF_S32(AIRSPEED_KNOTS) = (int32_t)truncate_9d72c(EF_F64(AIRSPEED) * EF_F64(KNOTS_PER_METRE_SECOND));
}

/* 0x53c80, 446 bytes. One replay frame. Byte 0x1a364e selects the
   integrator (1 camera, 2..5 the drift steps, 10 the tick accumulator;
   6..9 and anything else do nothing), then the player cell is read from
   the map position divided by 2048. The mission-done word 0x126518 and
   marker 0x1a363a update when the marker is already set, or when the
   altitude float 0x1a5bb8 is above 0x185b80 and the cell kind is 1 or
   view flag bit 6 is set. The nine dwords at 0x1a5bc0 are copied to
   0x433f08, the three position floats are truncated into the player
   position, and the view angles are taken from that same record. The
   mode byte ends as 10 and dword 0x1a5b5c is cleared. */
void step_replay_drift(void)
{
	uint8_t mode = EF_U8(REPLAY_ACTIVE);
	int32_t cell;
	int32_t kind;
	float altitude;
	float limit;
	int direct;
	int i;

	switch (mode) {
	case 1: integrate_camera_motion_53618(); break;
	case 2: integrate_drift_5375c(); break;
	case 3: integrate_drift_538e4(); break;
	case 4: integrate_drift_539e0(); break;
	case 5: integrate_drift_53aec(); break;
	case 10: accumulate_ticks_53c10(); break;
	default: break;
	}

	cell = (int32_t)(int16_t)read_plane_cell(0, EF_S32(POSITION + 4) / 2048,
	                                         EF_S32(POSITION) / 2048);
	if (cell == -1)
		kind = -1;
	else
		kind = record_type_value_a17e8((int16_t)cell);

	altitude = *(float *)ef_guest_memory_ptr(0x001a5bb8u);
	limit = *(float *)ef_guest_memory_ptr(0x00185b80u);
	direct = (int16_t)g_flight_finished == 0 && EF_U8(0x001a363au) != 0;
	if (direct || (altitude > limit && ((int16_t)kind == 1 ||
	                                    (EF_U8(0x00425bc4u) & 0x40u) != 0))) {
		g_flight_finished = 1;
		EF_U8(0x001a363au) = (uint8_t)(EF_U32(0x001a5b38u) == 0);
	}
	if (EF_U32(0x001a5b38u) == 0)
		g_flight_exited_early = 1;

	for (i = 0; i < 9; i++)
		EF_U32(0x00433f08u + (ef_addr32)i * 4u) = EF_U32(0x001a5bc0u + (ef_addr32)i * 4u);
	EF_U8(REPLAY_ACTIVE) = 10;
	EF_U32(0x001a5b5cu) = 0;
	EF_S32(POSITION + 4) = (int32_t)truncate_9d72c((double)*(float *)ef_guest_memory_ptr(0x001a5c00u));
	EF_S32(POSITION + 8) = (int32_t)truncate_9d72c((double)*(float *)ef_guest_memory_ptr(0x001a5bb8u));
	EF_S32(POSITION) = (int32_t)truncate_9d72c((double)*(float *)ef_guest_memory_ptr(0x001a5bbcu));
	g_palette_index_x = (uint16_t)angle_d13ac(0x001a5bc0u);
	g_tactical_view_yaw = (uint16_t)forward_pair_d13dc(0x001a5bc0u);
	g_palette_index_y = (uint16_t)angle_d13ec(0x001a5bc0u);
}
