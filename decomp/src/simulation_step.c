/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <string.h>

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define PREVIOUS_POSITION 0x1a5bf4u
#define POSITION 0x1a5be8u
#define REPLAY_ACTIVE 0x1a364eu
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
	EF_U32(PREVIOUS_POSITION + 8) = (uint32_t)g_player_y;
	guest_fn_819b0_x();
	g_terrain_pitch_limit = terrain_pitch_limit_82478(g_watched_unit, HEIGHT_PROBE_DEPTH);

	if (EF_U8(REPLAY_ACTIVE) != 0) {
		step_replay_drift();
	} else if (g_time_skip_allowed != 0 && g_network_session_ready != 0) {
		int32_t ticks_per_second = 50;
		int32_t ticks = g_frame_ticks;

		if (g_player_on_ground != 0) {
			ticks_per_second = 200;
			ticks *= 4;
		}
		while (ticks > 0) {
			int32_t chunk = ticks > MAX_SKIP_TICKS ? MAX_SKIP_TICKS : ticks;

			advance_simulation_time((double)chunk / (double)ticks_per_second);
			ticks -= chunk;
		}
	} else {
		int32_t steps = g_player_on_ground != 0 ? 4 : 1;
		double seconds = g_frame_seconds / (double)steps;
		int32_t i;

		for (i = 0; i < steps; i++)
			advance_simulation_time(seconds);
	}

	g_player_speed = (int32_t)truncate_9d72c(g_flight_output.ground_speed * EF_F64(KNOTS_PER_METRE_SECOND));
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
	                                         g_player_y / 2048);
	if (cell == -1)
		kind = -1;
	else
		kind = record_type_value_a17e8((int16_t)cell);

	altitude = g_player_eye_z;
	limit = -20.0f;
	direct = (int16_t)g_flight_finished == 0 && g_flight_frozen != 0;
	if (direct || (altitude > limit && ((int16_t)kind == 1 ||
	                                    (EF_U8(0x00425bc4u) & 0x40u) != 0))) {
		g_flight_finished = 1;
		g_flight_frozen = (uint8_t)(EF_U32(0x001a5b38u) == 0);
	}
	if (EF_U32(0x001a5b38u) == 0)
		g_flight_exited_early = 1;

	for (i = 0; i < 9; i++)
		EF_U32(0x00433f08u + (ef_addr32)i * 4u) = EF_U32(0x001a5bc0u + (ef_addr32)i * 4u);
	EF_U8(REPLAY_ACTIVE) = 10;
	g_drift_ticks = 0;
	EF_S32(POSITION + 4) = (int32_t)truncate_9d72c((double)g_player_eye_y);
	EF_S32(POSITION + 8) = (int32_t)truncate_9d72c((double)g_player_eye_z);
	g_player_y = (int32_t)truncate_9d72c((double)g_player_eye_x);
	g_view_pitch = (uint16_t)angle_d13ac(0x001a5bc0u);
	g_view_heading = (uint16_t)matrix_heading(0x001a5bc0u);
	g_view_roll = (uint16_t)angle_d13ec(0x001a5bc0u);
}

/* 0x1cde8, 496 bytes. One simulation frame: input latch, unit updates and the sub-step loop. */
void simulation_frame_1cde8(void)
{
    ef_addr32 obj;
    uint32_t e;
    uint32_t d;
    uint32_t steps;
    uint32_t i;

    g_time_accelerated = EF_U8(0x00198430u);
    obj = lookup_filtered_indexed_object(g_watched_unit);
    if (obj != 0) {
        EF_U8(obj + 0x26u) = (uint8_t)(EF_U8(obj + 0x26u) & 0xdfu);
        if (g_gun_trigger_frames != 0) {
            g_gun_trigger_frames = (uint8_t)(g_gun_trigger_frames - 1);
            if (g_gun_trigger_frames == 0)
                notify_tactical_action(EF_S32(obj + 0x1eu) >> 16, 0x10);
        }
    }
    if (guest_fn_4904c_x() == 0) {
        if (g_view_mode != 0x21)
            guest_fn_1c16c_x();
        guest_fn_1a3cc_x();
        guest_fn_1a47c_x();
    }
    guest_fn_1c3d0_x();
    EF_U32(0x001258f8u) = EF_U32(0x001258f8u) + 1u;
    g_time_accelerated = g_time_acceleration_on;
    g_time_accelerated = (uint8_t)(g_time_accelerated | (EF_U16(0x00127daau) != 0 ? 1u : 0u));
    e = (uint32_t)EF_S16(0x00127daau);
    d = g_simulation_tick_step;
    if ((int32_t)d >= (int32_t)e)
        d = e;
    EF_U16(0x00127daau) = (uint16_t)(e - d);
    if (g_flight_control_mode == 1) {
        EF_U16(0x0019841au) = g_mouse_button_down;
        EF_U16(0x00198414u) = g_gameport_extra_buttons[0];
        EF_U16(0x00198416u) = g_gameport_extra_buttons[1];
        EF_U16(0x00198418u) = g_gameport_extra_buttons[2];
        guest_fn_1c780_x();
    }
    if (guest_fn_4904c_x() == 0) {
        if (g_keyboard_held_keys[57] != 0) {
            if (EF_U16(0x00198424u) == 0)
                guest_fn_1abbc_x();
        } else {
            EF_U16(0x00198424u) = 0;
        }
    }
    EF_U16(0x00198430u) = g_time_accelerated;
    guest_fn_53270_x();
    if (g_view_mode == 0x45 || g_view_mode == 0x42) {
        uint32_t q = g_simulation_tick_step / 3u;

        if ((int32_t)q <= 1)
            q = 1;
        g_simulation_tick_step = (uint16_t)q;
    }
    if (g_flight_control_mode == 1)
        guest_fn_5331c_x();
    if (g_watched_unit != 0xff && g_frame_paused == 0) {
        steps = g_time_accelerated != 0 ? 5u : 1u;
        for (i = 1; i <= steps; i++) {
            if (g_autopilot_engaged != 0)
                guest_fn_1cfd8_x();
            guest_fn_791e0_x();
            advance_player_frame_53ecc();
            guest_fn_7957c_x();
        }
    }
    guest_fn_1cd90_x();
}

/* 0x1d318, 149 bytes. Reset the game-loop state and run ten warm-up ticks. */
void reset_simulation(void)
{
    int16_t i;

    initialize_key_bindings_1a580();
    g_time_acceleration_on = 0;
    EF_U16(0x00198430u) = 0;
    g_gun_trigger_frames = 0;
    g_player_afterburner = 0.0;
    EF_U16(0x00198424u) = 0;
    g_eject_key_presses = 0;
    g_terrain_use_quad_shades = 1;
    g_campaign_ended = 0;
    scan_nodes_near_unit_18a68();
    for (i = 0; i < 10; i++)
        refresh_tactical_indicator();
    g_autopilot_engaged = 0;
    g_saved_autopilot_mode = 0;
    g_saved_reheat = 0;
    g_autopilot_mode = 0;
    g_saved_autopilot_engaged = 0;
}

/* 0x1d420, 11 bytes. Install the page relation hook 0x1d42c. */
void restore_page_relation_hook(void)
{
    g_page_relation_hook = 0x0001d42cu;
}

/* 0x1d3c4, 79 bytes. */
void select_tables_1d3c4(uint16_t code)
{
    uint32_t first = 0;
    uint32_t second = 0;
    if (code == 0x30) {
        first = 0x0001a1d8u;
        second = 0x0001d3b0u;
    } else if (code == 0x46) {
        first = 0x0001a1e4u;
        second = 0x0001d3bcu;
    } else if (code == 0x47) {
        first = 0x0001a1f0u;
        second = 0x0001d3acu;
    }
    g_modifier_f5_handler = second;
    g_modifier_f1_handler = first;
}

static uint8_t read8(ef_addr32 address)
{
    return *(const uint8_t *)ef_guest_memory_ptr(address);
}

/* 0x1d5cc, 38 bytes: the optional first dispatch is controlled by
 * a guest mode byte, but the second dispatch always runs. */
void dispatch_two_object_events(ef_addr32 object, int16_t index)
{
    if (read8(0x00127da9) != 0) {
        guest_dispatch_object_event_optional(object, index);
    }
    guest_dispatch_object_event_required(object, index);
}
