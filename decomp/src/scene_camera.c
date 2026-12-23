/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Camera presets and the scene's view point. */

#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x817a8, 188 bytes. Per-frame hook of the tracked view target (record at 0x425b*): when its mode word 0x425bc8 is clear, or the dword 0x425bce >> 16 exceeds the dword 0x1a5bf0, and word 0x425bb8 is set, load the call block 0x15bddc.. (0x15bde0 = 0x425bb6 >> 16, 0x15bde8 = camera x 0x21444c, 0x15bdec = camera y 0x214448 - (0x425bb2 >> 16), 0x15bdf0 = camera z 0x214450 - (0x425bae >> 16), zeros in 0x15bddc/0x15bde4, 0xfa0 in 0x15be0c) and run 0x15be10. With the mode word set and within range, run 0x81680 when bit 0x80 of byte 0x425bc4 is set. Finally run 0x2a4c8 when word 0x1a5a8e is set. */
void update_view_target_817a8(void)
{
    int taken = 0;
    if (g_cloud_layer_enabled != 0u && (int32_t)((int32_t)g_cloud_layer_height_packed >> 16) > g_player_height)
        taken = 1;
    else if (g_cloud_layer_enabled == 0u)
        taken = 1;
    if (taken) {
        if ((uint16_t)g_heavenly_shape != 0u) {
            g_sprite_id = (uint32_t)g_heavenly_shape;
            g_sprite_x = g_camera_ground_position[0];
            g_sprite_colour = 0u;
            g_sprite_y = g_camera_height - (uint32_t)g_heavenly_value2;
            g_sprite_frame = 0u;
            g_sprite_z = g_camera_ground_position[1] - (uint32_t)g_heavenly_value3;
            g_sprite_margin = 0xfa0u;
            append_projected_global_record();
        }
    } else if ((EF_U8(0x00425bc4u) & 0x80u) != 0u) {
        update_random_effect_81680();
    }
    if ((uint16_t)g_burst_zone_count != 0u)
        spawn_zone_burst_2a4c8();
}

/* 0x83200, 145 bytes. Convert the world point (EDX, EBX, ECX) to camera-relative 8.8 fixed point for OUT (EAX): subtract the camera dwords 0x1fcc14, 0x1fcc18, 0x1fcc1c, halve all three differences until none needs more than 16 bits, add the camera back and pass the values shifted left by 8 to 0x15c0ea (z, y, x order of the stack arguments, result pointer last). */
void to_camera_space_83200(ef_addr32 out, int32_t x, int32_t y, int32_t z)
{
    int32_t cx = (int32_t)g_cursor_ray_from_x;
    int32_t cy = (int32_t)g_cursor_ray_from_y;
    int32_t cz = (int32_t)g_cursor_ray_from_z;
    int32_t dx = x - cx;
    int32_t dy = y - cy;
    int32_t dz = z - cz;
    uint32_t t = (uint32_t)((dx >> 31) ^ (dx >> 15)) | (uint32_t)((dy >> 31) ^ (dy >> 15)) | (uint32_t)((dz >> 31) ^ (dz >> 15));
    if (t != 0u) {
        do {
            dx >>= 1;
            dy >>= 1;
            dz >>= 1;
            t >>= 1;
        } while (t != 0u);
    }
    guest_fn_15c0ea_x((uint32_t)((dz + (int32_t)g_cursor_ray_from_z) << 8),
                      (uint32_t)((dy + (int32_t)g_cursor_ray_from_y) << 8),
                      (uint32_t)((dx + (int32_t)g_cursor_ray_from_x) << 8), out);
}

/* 0x83a40, 245 bytes. Classify how directly the pick point 0x1fcc2c.. lies along the view axis: build the rotation from the three angle words (high halves of 0x1fcc1e, 0x1fcc20, 0x1fcc22, 0xe994c), transform the forward vector (0, 0, 0x4000) with 0x83734 and the offset from the camera 0x1fcc14.. to the pick point with 0x831a4, then store 2 * dot(forward, offset) / |offset| in 0x1fcbcc and set bit 0x80 of byte 0x1fcbe2 when the high word of 0x143ee8 exceeds that value (cleared otherwise). */
void classify_view_axis_83a40(void)
{
    int32_t fwd[3];
    int32_t off[3];
    int32_t dot, len, q;
    uint8_t cond;
    build_rotation_e994c(0u, (uint32_t)EF_S16(0x001fcc20u), (uint32_t)g_designator_heading, (uint32_t)EF_S16(0x001fcc24u));
    scale_vector_down_16(ef_guest_address(fwd), 0, 0x4000, 0);
    store_scaled_vector_831a4(ef_guest_address(off),
                              (int32_t)(g_cursor_ray_to_x - g_cursor_ray_from_x),
                              (int32_t)(g_cursor_ray_to_y - g_cursor_ray_from_y),
                              (int32_t)(g_cursor_ray_to_z - g_cursor_ray_from_z));
    dot = (int32_t)((uint32_t)fwd[1] * (uint32_t)off[1] + (uint32_t)fwd[0] * (uint32_t)off[0] + (uint32_t)fwd[2] * (uint32_t)off[2]);
    len = (int32_t)length_3d_decc4(off[0], off[1], off[2]);
    q = (int32_t)((uint32_t)dot * 2u) / len;
    g_designator_depression = (uint32_t)q;
    cond = g_sine_table[4209] > q ? 1u : 0u;
    g_designator_view_flags = (uint8_t)((g_designator_view_flags & 0x7fu) | (uint8_t)(cond << 7));
}

/* 0x843b0, 255 bytes. Per-frame wander of the view reference point. While either word at 0x1fcbd0/0x1fcbd2 is set, recentre (0x842b4) and refresh (0x84370); if the point at the high words of 0x1fcc3c/0x1fcc3e fails 0x834e8, do both again; either way restart the 0x28-tick timer at 0x12b4c0 from the clock 0x1fcbbc. Otherwise, once 0x28 ticks have passed, draw a new random word into 0x12b4bc; each frame move the point (0x1fcc2c, 0x1fcc34) by a random 0..0x1ff offset per axis (sign from bits 0 and 1 of that word) when 0x83294 accepts the new position, then recentre and refresh. Always returns 0. */
uint8_t wander_view_point_843b0(void)
{
    if ((uint16_t)g_cursor_screen_shift_x != 0u || (uint16_t)g_cursor_screen_shift_y != 0u) {
        center_view_842b4();
        update_ui_composite();
        if (shift_cursor_ray_834e8(g_designator_point_x, g_designator_point_y) != 0u) {
            center_view_842b4();
            update_ui_composite();
        }
        EF_U32(0x0012b4c0u) = EF_U32(0x001fcbbcu) - 0x28u;
    } else {
        int32_t dx, dy;
        if ((int32_t)(EF_U32(0x001fcbbcu) - EF_U32(0x0012b4c0u)) >= 0x28) {
            EF_U32(0x0012b4c0u) = EF_U32(0x001fcbbcu);
            EF_U16(0x0012b4bcu) = (uint16_t)step_generator_a45b3();
        }
        dx = (int32_t)(step_generator_a45b3() & 0x1ffu);
        if ((EF_U16(0x0012b4bcu) & 0x1u) != 0u)
            dx = -dx;
        dy = (int32_t)(step_generator_a45b3() & 0x1ffu);
        if ((EF_U16(0x0012b4bcu) & 0x2u) != 0u)
            dy = -dy;
        if (ui_point_near_reference((int32_t)g_cursor_ray_to_x + dx, (int32_t)g_cursor_ray_to_z + dy) != 0u) {
            g_cursor_ray_to_x = g_cursor_ray_to_x + (uint32_t)dx;
            g_cursor_ray_to_z = g_cursor_ray_to_z + (uint32_t)dy;
        }
        center_view_842b4();
        update_ui_composite();
    }
    return 0u;
}

/* 0x848e0, 280 bytes. Refresh the view cursor record REC (EDX) from the camera block SRC (EAX: 12 bytes copied to 0x1fcc14, 6 bytes from +0xc to 0x1fcc20, dword 0x1fcc26 = SRC+0x12 >> 16). Does nothing unless the unit of word 0x1f71c8 has a slot (0x84a80). Resets the view when REC bit 0x10 of +0x23 is set, latches the control bits, runs 0x83a40 and clears the "placed" bits (0x1fcbe3 bit 0, REC+0x22 bit 0). When the pick point 0x1fcc2c.. is active (byte 0x1fcc43, words 0x1fcbd0/2 clear) and either bit 0x80 of 0x1fcbe2 is set or the point lies outside the bounds (0x832b8) it clears bits 0x38 of 0x1fcbe2 and re-initialises the UI. If bit 0x40 (and not 0x80) of 0x1fcbe2 is then set with the pick point active, mark it placed and copy the point into REC +0, +4, +8; otherwise invalidate REC+4 with 0x80000000. */
void refresh_view_cursor_848e0(ef_addr32 src, ef_addr32 rec)
{
    uint8_t active;
    uint8_t flags;
    if (unit_has_slot_84a80((int16_t)g_watched_unit) == 0u)
        return;
    memcpy_dc832(0x001fcc14u, src, 12u);
    memcpy_dc832(0x001fcc20u, src + 0xcu, 6u);
    EF_U32(0x001fcc26u) = (uint32_t)((int32_t)EF_U32(src + 0x12u) >> 16);
    if ((EF_U8(rec + 0x23u) & 0x10u) != 0u)
        reset_unit_view_846c8(rec);
    latch_control_bits_84788(rec);
    classify_view_axis_83a40();
    EF_U8(0x001fcbe3u) = (uint8_t)(EF_U8(0x001fcbe3u) & 0xfeu);
    active = g_ui_component_latch;
    EF_U8(rec + 0x22u) = (uint8_t)(EF_U8(rec + 0x22u) & 0xfeu);
    if (active != 0u && (uint16_t)g_cursor_screen_shift_x == 0u && (uint16_t)g_cursor_screen_shift_y == 0u) {
        if ((g_designator_view_flags & 0x80u) != 0u
            || box_outside_bounds_832b8((int32_t)g_cursor_ray_to_x, (int32_t)g_cursor_ray_to_y, (int32_t)g_cursor_ray_to_z) != 0u) {
            g_designator_view_flags = (uint8_t)(g_designator_view_flags & 0xc7u);
            initialize_ui_component();
            run_12d90_pair_13950();
        }
    }
    flags = g_designator_view_flags;
    if ((flags & 0x40u) != 0u && (flags & 0x80u) == 0u && g_ui_component_latch != 0u) {
        EF_U8(0x001fcbe3u) = (uint8_t)(EF_U8(0x001fcbe3u) | 1u);
        EF_U8(rec + 0x22u) = (uint8_t)((EF_U8(rec + 0x22u) & 0xfeu) | 1u);
        EF_U32(rec) = g_cursor_ray_to_x;
        EF_U32(rec + 4u) = g_cursor_ray_to_y;
        EF_U32(rec + 8u) = g_cursor_ray_to_z;
        return;
    }
    EF_U32(rec + 4u) = 0x80000000u;
}

static float md_rd_f32_86e44(uint32_t addr)
{
	float f;
	memcpy(&f, ef_guest_memory_ptr(addr), sizeof f);
	return f;
}

/* 0x86e44, 309 bytes. Computes a scaled offset vector from globals (optionally
 * rotated by sin/cos of a heading) and passes it to rotate_project_15c0ea. */
void offset_project_86e44(ef_addr32 outp)
{
	double k = 256.0;
	int32_t bx, by, bz, x, y, z;

	bx = (int32_t)truncate_9d72c((double)md_rd_f32_86e44(0x1a5c00u) * k);
	g_tactical_view_origin[0] = bx;
	by = (int32_t)truncate_9d72c((double)md_rd_f32_86e44(0x1a5bb8u) * k);
	g_tactical_view_origin[1] = by;
	g_preview_initializing = 1;
	bz = (int32_t)truncate_9d72c(k * (double)md_rd_f32_86e44(0x1a5bbcu));
	g_tactical_view_origin[2] = bz;
	if (g_player_equivalent_airspeed > 10.0) {
		double k2 = 800.0;
		int32_t tx = (int32_t)truncate_9d72c(g_player_velocity[1] * k2);
		int32_t ty = (int32_t)truncate_9d72c(g_player_velocity[2] * k2);
		int32_t tz = (int32_t)truncate_9d72c(k2 * g_player_velocity[0]);
		x = bx + tx;
		y = by + ty;
		z = bz + tz;
	} else {
		double a = g_player_heading_angle;
		double s = sin_b45ac(a);
		double c = cos_b45a2(a);
		double k3 = 10000.0;
		int32_t tx = (int32_t)truncate_9d72c(s * k3);
		int32_t tz = (int32_t)truncate_9d72c(k3 * c);
		x = bx + tx;
		y = by;
		z = bz + tz;
	}
	rotate_project_15c0ea((uint32_t)z << 8, (uint32_t)y << 8, (uint32_t)x << 8, outp);
	g_preview_initializing = 0;
}

/* 0x8935c, 283 bytes. Choose how to treat scene object OBJ (EAX) from its distance to the viewer. An object with +0x5a set is force-selected. One whose range word (+0x3e high) exceeds 0x5b4f is activated. Otherwise the object and its parent are converted into scene vectors (0x1fcf58, 0x1fcf88), their difference goes to 0x1fcfa0, and the flat distance and height (double at 0x1fcf68) pick the mode stored in 0x12d7b2: below 9000 units 3 (force-select) when the height is under -100 else 4 (activate); at 9000 or more 1 (force-select) when under -2700 else 2 (activate). */
void classify_scene_object_8935c(ef_addr32 obj)
{
	double dx, dy, dist, z;

	if (EF_U8(obj + 0x5au) != 0u) {
		force_select_898d4(obj);
		return;
	}
	if (((int32_t)EF_U32(obj + 0x3eu) >> 16) > 0x5b4f) {
		activate_89990(obj);
		return;
	}
	convert_scene_vector(obj, 0x001fcf58u);
	transform_child_coordinates(obj, 0x001fcf88u);
	subtract_scene_vectors(0x001fcfa0u, 0x001fcf58u, 0x001fcf88u);
	dx = g_flight_target_delta[0];
	dy = g_flight_target_delta[1];
	dist = guest_fn_a4470(square_double_b3fd0(dy) + square_double_b3fd0(dx));
	z = g_flight_world_position[2];
	if (dist >= 9000.0) {
		if (z < -2700.0) {
			EF_U8(0x0012d7b2u) = 1u;
			force_select_898d4(obj);
		} else {
			EF_U8(0x0012d7b2u) = 2u;
			activate_89990(obj);
		}
	} else if (z < -100.0) {
		EF_U8(0x0012d7b2u) = 3u;
		force_select_898d4(obj);
	} else {
		EF_U8(0x0012d7b2u) = 4u;
		activate_89990(obj);
	}
}

/* 0x91c98, 257 bytes. Advance the camera-preset queue: when the read index (word 0x2144ae) has not caught up with the write index (word 0x2144ac), switch the viewpoint byte 0x12db9e to the queued entry (byte table 0x214428, 2 bytes per entry; the previous value is remembered in 0x214486), set byte 0x1f88fc to 3, move the pending words 0x122c7a / 0x122c7c to 0x1f88f4 / 0x1f88f2 (unless -1), reset them to -1 and set word 0x2144b2 to 0xfa; otherwise reset both indices. Then apply a pending roll (word 0x122c54 into 0x12dba0) and, if word 0x2144a2 is set, copy the record 0x12dc10 over 0x12dbec; finally clear 0x2144a2, 0x122c54 and byte 0x12dbc4. */
void advance_view_queue_91c98(void)
{
    uint16_t roll;
    if ((uint16_t)g_scene_event_counters.secondary == (uint16_t)g_scene_event_counters.count) {
        g_scene_event_counters.count = 0u;
        g_scene_event_counters.secondary = 0u;
    } else {
        int16_t idx;
        if (g_previous_view_mode != g_view_mode)
            EF_U16(0x00214486u) = g_view_mode;
        idx = (int16_t)(uint16_t)g_scene_event_counters.secondary;
        g_view_mode = EF_U8(0x00214428u + (uint32_t)(int32_t)idx * 2u);
        g_cockpit_panel_settle_frames = 3u;
        g_scene_event_counters.secondary = (uint16_t)(idx + 1);
        if ((int16_t)g_pending_view_entry_count != -1)
            g_cockpit_panel_x = g_pending_view_entry_count;
        if ((int16_t)g_pending_view_entry_timer != -1)
            g_cockpit_panel_y = g_pending_view_entry_timer;
        g_pending_view_entry_count = 0xffffu;
        g_pending_view_entry_timer = 0xffffu;
        g_view_message_ticks = 0xfau;
    }
    roll = g_scene_transition_ticks;
    if (roll != 0u)
        g_view_distance = roll;
    if (g_scene_camera_pending != 0u)
        copy_record9_d0858(0x0012dbecu, 0x0012dc10u);
    g_scene_camera_pending = 0u;
    g_scene_transition_ticks = 0u;
    g_scene_refresh_pending = 0u;
}

/* 0x91df4, 314 bytes. Apply the key-driven orientation nudges (byte flags 0x2144aa: 1/2 adjust the scratch matrix 0x21439c by +/-0x800, 4/8 rotate the camera matrix 0x12dbec by +/-0x200) and then clamp: if the pitch angle (0xd13ac) exceeds 0x2000 rotate by the word at 0x127d92 instead, and if the pitch or the second angle (0xd13dc) leave their allowed ranges restore the saved matrix and, for a pitch above 0x808, rotate back by -pitch. Sets byte 0x1a6d1f when either angle was nonzero on entry. */
void nudge_view_orientation_91df4(void)
{
    uint8_t saved[0x24];
    int32_t pitch, a, b;
    transpose_matrix3_d099c(0x0021439cu, 0x0012dbecu);
    pitch = angle_d13ac(0x0012dbecu);
    b = (int16_t)forward_pair_d13dc(0x0012dbecu);
    if ((int16_t)pitch != 0)
        g_scene_direction_changed = 1u;
    if (b != 0)
        g_scene_direction_changed = 1u;
    if (EF_U8(0x002144aau) & 1u)
        update_scene_angle_first(0x0021439cu, 0x800u);
    if (EF_U8(0x002144aau) & 2u)
        update_scene_angle_first(0x0021439cu, 0xf800u);
    transpose_matrix3_d099c(0x0012dbecu, 0x0021439cu);
    copy_record9_d0858((uint32_t)(uintptr_t)saved, 0x0012dbecu);
    if ((int16_t)pitch > 0x2000) {
        update_scene_angle_second(0x0012dbecu, g_simulation_tick_step);
        return;
    }
    if (EF_U8(0x002144aau) & 4u)
        update_scene_angle_second(0x0012dbecu, 0x200u);
    if (EF_U8(0x002144aau) & 8u)
        update_scene_angle_second(0x0012dbecu, 0xfe00u);
    pitch = (int16_t)angle_d13ac(0x0012dbecu);
    a = pitch;
    if (a >= 0x2000 || a < -0x3000)
        copy_record9_d0858(0x0012dbecu, (uint32_t)(uintptr_t)saved);
    if (b >= 0x5200 || b < -0x5200) {
        if ((int16_t)pitch > 0x808)
            update_scene_angle_second(0x0012dbecu, (uint16_t)(-pitch));
    }
}

/* 0x92e30, 222 bytes. Load the camera record 0x214378 from the object UNIT (word in EDX, 0x7489c): convert the float 0x1a5bb8 to the dword 0x1a5bf0 (0x9d72c) and initialise the bounds of 0x214404 and 0x214378. Without an object set word 0x21449c to 1 and copy byte 0x214486 to 0x12db9e. Otherwise copy the position (dwords +0..+8) to 0x21446c, run 0x95bf4 when byte +0xe9 is zero, rotate by the words at +0xe, +0xc (only when byte 0x21454b is set) and +0x10 and, if the target named by the high word of +0x1e resolves (0x9125c), store that result in word 0x21448a; finish with 0x9357c. The EBX and ECX arguments of the rotate helpers are not set by the original (EBX is the object for 0xd0dbc). */
void load_camera_92e30(uint32_t unit)
{
    ef_addr32 obj;
    double v = (double)g_player_eye_z;
    g_player_height = (uint32_t)(int32_t)truncate_9d72c(v);
    init_bounds_d0b68(0x00214404u);
    init_bounds_d0b68(0x00214378u);
    obj = lookup_filtered_indexed_object((int32_t)(int16_t)unit);
    if (obj == 0u) {
        g_scene_change_pending = 1u;
        g_view_mode = g_previous_view_mode;
        return;
    }
    g_scene_camera_position[0] = EF_U32(obj);
    g_scene_camera_position[1] = EF_U32(obj + 4u);
    g_scene_camera_position[2] = EF_U32(obj + 8u);
    if (EF_U8(obj + 0xe9u) == 0u)
        apply_rotated_offset_95bf4();
    update_scene_angle_first(0x00214378u, EF_U16(obj + 0xeu));
    if (EF_U8(0x0021454bu) != 0u)
        update_scene_angle_second(0x00214378u, EF_U16(obj + 0xcu));
    update_scene_angle_third(0x00214378u, EF_U16(obj + 0x10u));
    if ((uint16_t)scene_lookup_named_word((int32_t)EF_U32(obj + 0x1eu) >> 16) != 0u)
        g_view_data_word = (uint16_t)scene_lookup_named_word((int32_t)EF_U32(obj + 0x1eu) >> 16);
    update_chase_camera_9357c();
}

/* 0x942cc, 162 bytes. Rebuild the 9-dword record at 0x21439c from the template 0x12dbec: set its word at +0x0e from 0xd13dc(0x400), classify the angle (0x92070), rotate by 0xd0ebc(0), and if the signed high word at 0x12db98 exceeds 0x6800 call 0x95018 and rotate again by 0xfc00. Then rotate by 0xf800 (0xd0dbc, EBX undefined in the original), back-copy the record to 0x12dbec, run 0x93a8c and finally store the record in the second buffer 0x2143c0 via 0xd099c. */
void rebuild_angle_record_942cc(void)
{
    transpose_matrix3_d099c(0x0021439cu, 0x0012dbecu);
    EF_U16(0x0012db9au) = (uint16_t)forward_pair_d13dc(0x0021439cu);
    classify_angle_92070();
    update_scene_angle_first(0x0021439cu, 0x400u);
    if (EF_S16(0x0012db9au) > 0x6800) {
        request_scene_refresh();
        update_scene_angle_first(0x0021439cu, 0xfc00u);
    }
    memcpy_dc832(0x002143c0u, 0x0021439cu, 36u);
    update_scene_angle_second(0x0021439cu, 0xf800u);
    transpose_matrix3_d099c(0x0012dbecu, 0x0021439cu);
    update_offset_camera_93a8c();
    transpose_matrix3_d099c(0x0012dbecu, 0x002143c0u);
}

/* 0x94370, 162 bytes. Mirror of 0x942cc for the opposite direction: the angle starts at 0xfc00, and when the signed high word at 0x12db98 is below -0x6800 the record is rotated by 0x400 after 0x95018. */
void rebuild_angle_record_rev_94370(void)
{
    transpose_matrix3_d099c(0x0021439cu, 0x0012dbecu);
    EF_U16(0x0012db9au) = (uint16_t)forward_pair_d13dc(0x0021439cu);
    classify_angle_92070();
    update_scene_angle_first(0x0021439cu, 0xfc00u);
    if (EF_S16(0x0012db9au) < -0x6800) {
        request_scene_refresh();
        update_scene_angle_first(0x0021439cu, 0x400u);
    }
    memcpy_dc832(0x002143c0u, 0x0021439cu, 36u);
    update_scene_angle_second(0x0021439cu, 0xf800u);
    transpose_matrix3_d099c(0x0012dbecu, 0x0021439cu);
    update_offset_camera_93a8c();
    transpose_matrix3_d099c(0x0012dbecu, 0x002143c0u);
}

/* 0x955c0, 157 bytes. Camera set-up (EAX, EDX, EBX, ECX and one stack argument, ret 4; named A, B, C, D, S): rebuild the rotation record at 0x12dbec (bounds init 0xd0b68, 0xd0ebc with -S, 0xd0dbc with -D scaled by C), store the negated rotation words A, B, C at 0x12dba2/0x12dba4/0x12dba6 (and 0 at 0x12dba0), copy the three position dwords at the pointer 0x214458 to 0x21446c.. and refresh the view (0x9357c). */
void setup_camera_955c0(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t s0)
{
    uint32_t p = g_scene_subject;
    init_bounds_d0b68(0x0012dbecu);
    update_scene_angle_first(0x0012dbecu, (0u - s0) & 0xffffu);
    update_scene_angle_second(0x0012dbecu, (0u - d) & 0xffffu);
    g_view_offset[0] = (uint16_t)(0u - a);
    g_view_offset[1] = (uint16_t)(0u - b);
    g_view_distance = 0u;
    g_view_offset[2] = (uint16_t)(0u - c);
    g_scene_camera_position[0] = EF_U32(p);
    g_scene_camera_position[1] = EF_U32(p + 4u);
    g_scene_camera_position[2] = EF_U32(p + 8u);
    update_chase_camera_9357c();
}

/* 0x95704, 196 bytes. Set up the external view from the angle words A, B, C (EAX, EDX, EBX), D (ECX) and the stack argument E (ret 4): reset the view matrix 0x12dbec (0xd0b68), rotate it by -E (0xd0ebc) and -D (0xd0dbc), store the angles at words 0x12dba2/a4/a6 (negated, word 0x12dba0 = 0), copy the target's position (dwords 0 .. 8 of the record at dword 0x20f15c) to 0x21446c/70/74 and, when the target's class (high word of +0x2c) passes 0x9125c, store the same lookup result for it in word 0x21448a. Finishes with 0x9357c. */
void setup_external_view_95704(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e)
{
    uint32_t tgt;
    init_bounds_d0b68(0x0012dbecu);
    update_scene_angle_first(0x0012dbecu, (uint16_t)(0u - e));
    update_scene_angle_second(0x0012dbecu, (uint16_t)(0u - d));
    tgt = g_follow_target;
    g_view_offset[0] = (uint16_t)a;
    g_view_offset[1] = (uint16_t)b;
    g_view_offset[2] = (uint16_t)c;
    g_view_offset[0] = (uint16_t)(0u - a);
    g_view_offset[1] = (uint16_t)(0u - b);
    g_scene_camera_position[0] = EF_U32(tgt);
    g_view_distance = 0u;
    g_scene_camera_position[1] = EF_U32(tgt + 4u);
    g_scene_camera_position[2] = EF_U32(tgt + 8u);
    g_view_offset[2] = (uint16_t)(0u - c);
    if ((scene_lookup_named_word((int32_t)EF_U32(tgt + 0x2cu) >> 16) & 0xffffu) != 0u)
        g_view_data_word = (uint16_t)scene_lookup_named_word((int32_t)EF_U32(g_follow_target + 0x2cu) >> 16);
    update_chase_camera_9357c();
}

/* 0x95bf4, 313 bytes. Rotates a small vector by the object's angles and adds the result to the camera position words. */
void apply_rotated_offset_95bf4(void)
{
	int32_t m[9];
	int32_t x, y, z;
	ef_addr32 rec = g_scene_subject;
	ef_addr32 vec = 0x12dcb0;
	uint32_t key;
	uint32_t found = 0;

	if (rec == 0) {
		return;
	}
	key = (uint32_t)lookup_name_value_a1a40(0x18abe8);
	if (key == 0) {
		return;
	}
	if (EF_U16(rec + 0x20) != 0 && EF_U16(rec + 0x20) != 0xffff) {
		found = find_page_pair_a1a90((int16_t)EF_S16(rec + 0x20), (int32_t)key);
	}
	if (found != 0) {
		vec = found;
	}
	x = EF_S16(vec);
	y = EF_S16(vec + 2);
	z = EF_S16(vec + 4);
	init_bounds_d0b68(ef_guest_address(m));
	update_scene_angle_first(ef_guest_address(m), EF_U16(rec + 0xe));
	update_scene_angle_second(ef_guest_address(m), EF_U16(rec + 0xc));
	update_scene_angle_third(ef_guest_address(m), EF_U16(rec + 0x10));
	g_scene_camera_position[0] += (m[1] * y + m[0] * x + m[2] * z) / 0x6900;
	g_scene_camera_position[1] += (m[3] * x + m[4] * y + m[5] * z) / 0x6900;
	g_scene_camera_position[2] += (m[6] * x + m[7] * y + m[8] * z) / 0x6900;
}

/* 0x94880, 68 bytes. */
void update_view_94880(ef_addr32 argument)
{
    ef_addr32 unit = lookup_filtered_indexed_object(g_watched_unit);

    if (((uint32_t)scene_lookup_named_word(EF_S16(unit + 0x20u)) & 0xffffu) != 0)
        g_view_data_word = (uint16_t)scene_lookup_named_word(EF_S16(unit + 0x20u));
    update_scene_camera_9457c(unit, argument);
}

/* 0x948c4, 132 bytes. Pair the current unit with a target unit, or reset the target state. */
void pair_with_target_948c4(int16_t target_id)
{
    ef_addr32 self = lookup_filtered_indexed_object(g_watched_unit);
    ef_addr32 target = lookup_filtered_indexed_object((int32_t)target_id);
    uint16_t word;

    if (target == 0 || target_id == 0xff || self == 0 || EF_U16(self + 0x20u) == 0) {
        g_scene_change_pending = 1;
        g_view_mode = g_previous_view_mode;
        return;
    }
    word = (uint16_t)scene_lookup_named_word((int32_t)EF_U32(self + 0x1eu) >> 16);
    if (word != 0)
        g_view_data_word = (uint16_t)scene_lookup_named_word((int32_t)EF_U32(self + 0x1eu) >> 16);
    update_scene_camera_9457c(self, target);
}

/* 0x94954, 198 bytes. Update the navigation target of a unit from its linked object. */
void update_navigation_target_94954(int16_t unit_id)
{
    ef_addr32 unit = lookup_filtered_indexed_object((int32_t)unit_id);
    ef_addr32 target;

    g_view_data_word = 0x14;
    if (unit == 0)
        return;
    if (EF_U8(unit + 0x16cu) == 6) {
        target = guest_lookup_object_8ffe8((int32_t)EF_U32(unit + 0x168u) >> 16);
        if (target == 0)
            return;
        if (guest_lookup_object_8ffe8((int32_t)EF_U32(target + 0x14u) >> 16) == target)
            prepare_navigation_component(unit, target);
    } else {
        target = lookup_filtered_indexed_object((int32_t)EF_U32(unit + 0x144u) >> 16);
        if (target == 0 || (EF_U8(target + 0x24u) & 8u) != 0)
            return;
        if (scene_lookup_named_word((int32_t)EF_U32(target + 0x1eu) >> 16) != 0)
            g_view_data_word = (uint16_t)scene_lookup_named_word((int32_t)EF_U32(target + 0x1eu) >> 16);
        if (lookup_filtered_indexed_object((int32_t)EF_U32(target + 0x14u) >> 16) == target)
            prepare_navigation_component(unit, target);
    }
    guest_record_field_30(unit, target);
}

/* 0x9586c, 256 bytes. Chase-camera distance control driven by the speed input bits. */
void update_chase_distance_9586c(void)
{
    uint32_t step = (uint32_t)g_simulation_tick_step * 20u;
    int32_t v;
    ef_addr32 p;

    if (EF_U8(0x002144aau) & 0x10u)
        g_overhead_camera_height = g_overhead_camera_height + step;
    if (EF_U8(0x002144aau) & 0x20u)
        g_overhead_camera_height = g_overhead_camera_height - (uint32_t)g_simulation_tick_step * 20u;
    p = g_scene_subject;
    if ((int32_t)(g_overhead_camera_height << 8) > EF_S32(p + 4u) - 0x400)
        g_overhead_camera_height = g_overhead_camera_height - (uint32_t)g_simulation_tick_step * 20u;
    p = g_scene_subject;
    v = (int32_t)g_overhead_camera_height;
    g_camera_ground_position[0] = (uint32_t)(EF_S32(p) >> 8);
    g_camera_ground_position[1] = (uint32_t)(EF_S32(p + 8u) >> 8);
    g_camera_height = (uint32_t)v;
    guest_fn_c4105_x();
    request_scene_pair((int32_t)0xffffc000, 0);
    p = g_scene_subject;
    set_scene_input_triplet(EF_S32(p) << 8, (int32_t)g_overhead_camera_height << 16, EF_S32(p + 8u) << 8);
    set_scene_angles((int16_t)0xc000, 0, 0);
}

/* 0x94484, 109 bytes. */
void update_camera_94484(void)
{
    transpose_matrix3_d099c(0x0021439cu, 0x0012dbecu);
    EF_U16(0x0012db9au) = (uint16_t)forward_pair_d13dc(0x0021439cu);
    classify_angle_92070();
    update_scene_angle_first(0x0021439cu, 0xfc00u);
    if (EF_S16(0x0012db9au) < -0x1800) {
        request_scene_refresh();
        update_scene_angle_first(0x0021439cu, 0x400u);
    }
    transpose_matrix3_d099c(0x0012dbecu, 0x0021439cu);
    update_offset_camera_93a8c();
}
