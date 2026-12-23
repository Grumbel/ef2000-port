/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* What the scene camera looks at and from where. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Original 0x91afc (259 bytes). Look for the highest 5-byte record (index
 * 0x27 down to 0) whose enable word is set and whose threshold exceeds the
 * dword at 0x214448; apply view angles (YAW, 0, PITCH) and rotation patch for
 * it, reset the angle words, call 0x9e0c4 with its value and flush the
 * queue. When no record qualifies fall back to 0xd86e0(YAW, PITCH). */
void select_view_angles_91afc(uint32_t yaw, uint32_t pitch)
{
    int16_t i;
    uint16_t id = (uint16_t)pitch;

    reset_view_c4105();
    for (i = 0x27; i >= 0; i--) {
        uint32_t rec = (uint32_t)((int32_t)i * 5);

        if (EF_U16(0x0042239bu + rec) == 0u)
            continue;
        if ((int32_t)(int16_t)EF_U16(0x00422398u + rec) <= (int32_t)g_camera_height)
            continue;
        {
            int32_t v = ((int16_t)yaw >= 0) ? -(int32_t)(int16_t)yaw : (int32_t)(int16_t)yaw;
            uint16_t a0 = id;
            int32_t a1 = (int32_t)yaw;

            v = (int16_t)v;
            if (v <= -0x4000) {
                a1 = (int32_t)(0x8000u - yaw);
                a0 = (uint16_t)(a0 - 0x8000u);
            }
            guest_fn_dc519_x((uint32_t)(int32_t)(int16_t)a0, (uint32_t)(int32_t)(int16_t)a1);
        }
        set_scene_angles((int16_t)yaw, 0, (int16_t)id);
        g_scene_input_triplet.x = 0u;
        g_scene_input_triplet.y = 0u;
        g_scene_input_triplet.z = 0u;
        g_scene_input_high.x = 0u;
        g_horizon_height = 0u;
        g_scene_input_high.z = 0u;
        guest_fn_9e0c4((int32_t)(int16_t)EF_U16(0x0042239bu + rec), 0u, 0u, 0u);
        guest_fn_c4167_x();
        reset_view_c4105();
        return;
    }
    guest_fn_d86e0_x((uint16_t)yaw, id);
}

/* 0x92290, 928 bytes. Choose the current view target (0x214454) -- the
 * indexed object's table entry, the entry matched through 0x1a6b2c, or the
 * result of select_target_object -- and when one exists turn its offset
 * from the camera position 0x214458 into the two inverted direction words
 * at 0x2143e4. EDX is the incoming word used when no indexed object is
 * found. */
#define SMUL(a, b) ((int32_t)((uint32_t)(int32_t)(a) * (uint32_t)(int32_t)(b)))
void select_view_target_92290(uint32_t edxin)
{
	uint16_t dx = (uint16_t)edxin;
	uint16_t di;
	uint32_t ecx, target = 0u;
	uint32_t mode;
	int go = 0;
	ecx = lookup_filtered_indexed_object((int32_t)g_watched_unit);
	if (ecx != 0u) {
		int32_t b = (int8_t)EF_U8(ecx + 0x1d7u);
		if (b == 0x14)
			dx = 0u;
		else
			dx = (uint16_t)(int16_t)(int8_t)EF_U8(ecx + (uint32_t)(b * 3) + 0x19bu);
	}
	mode = g_cockpit_mode;
	di = EF_U16(0x001a6cfeu);
	if (mode != 2u) {
		uint32_t h = g_view_mode;
		if (h == 0x13u || h == 0x14u || h == 0x36u) {
			if (dx >= 6u && dx <= 8u) {
				target = g_tactical_selected_object;
			} else {
				EF_U16(0x001a6cfeu) = di;
				if (mode == 6u)
					target = g_tactical_selected_object;
				else
					target = select_target_object_92668();
			}
		} else {
			target = select_target_object_92668();
		}
		g_scene_target = target;
		if (target == 0u)
			goto done;
		go = 1;
	} else {
		int16_t k, best, cnt;
		uint32_t bs, p;
		if ((int16_t)di == -1) {
			g_scene_target = 0u;
			goto done;
		}
		if (ecx == 0u) {
			g_scene_target = 0u;
			return;
		}
		best = 0;
		for (k = 0;; k++) {
			p = g_route_roster + (uint32_t)((int32_t)(int16_t)di * 0x22);
			cnt = (int16_t)EF_U8(p + 0x13u);
			if (!(k < cnt))
				break;
			if (EF_U16(EF_U32(p + 0x16u) + (uint32_t)((int32_t)k * 0x38) + 0x20u) == EF_U16(ecx + 0x28u))
				best = k;
		}
		bs = (uint32_t)((int32_t)best * 0x2a);
		{
			int32_t e1 = (int16_t)(((int32_t)EF_U32(0x001a6b2cu + bs)) >> 11) - (((int32_t)EF_U32(ecx)) >> 19);
			int32_t e2 = (int16_t)(((int32_t)EF_U32(0x001a6b34u + bs)) >> 11) - (((int32_t)EF_U32(ecx + 8u)) >> 19);
			int32_t q1 = SMUL(e1, e1), q2 = SMUL(e2, e2);
			if ((int32_t)(int16_t)q1 + (int32_t)(int16_t)q2 > 4) {
				EF_U16(0x001a6cfeu) = di;
				g_scene_target = 0u;
				return;
			}
		}
		EF_U32(0x002140e8u) = EF_U32(0x001a6b2cu + bs) << 8;
		EF_U32(0x002140ecu) = 0u;
		EF_U16(0x001a6cfeu) = di;
		g_scene_target = 0x002140e8u;
		EF_U32(0x002140f0u) = EF_U32(0x001a6b34u + bs) << 8;
		go = 1;
	}
	if (go) {
		uint32_t q = g_scene_subject, r = g_scene_target;
		int32_t dxv = ((int32_t)(EF_U32(r) - EF_U32(q))) >> 8;
		int32_t dzv = ((int32_t)(EF_U32(r + 8u) - EF_U32(q + 8u))) >> 8;
		int32_t dyv = ((int32_t)(EF_U32(r + 4u) - EF_U32(q + 4u))) >> 8;
		uint32_t zero[3], v[3], out[1];
		int16_t w24, w26;
		zero[0] = zero[1] = zero[2] = 0u;
		out[0] = 0u;
		guest_fn_d0b68_q(0x002143c0u);
		update_scene_angle_first(0x002143c0u, EF_U16(q + 0xeu));
		guest_fn_d0dbc_q(0x002143c0u, EF_U16(q + 0xcu));
		guest_fn_d0fb8_q(0x002143c0u, EF_U16(q + 0x10u));
		v[0] = (uint32_t)((SMUL(dyv, (uint32_t)g_scene_subject_matrix[3]) >> 15) + (SMUL(dxv, (uint32_t)g_scene_subject_matrix[0]) >> 15)
				  + (SMUL(dzv, (uint32_t)g_scene_subject_matrix[6]) >> 15));
		v[1] = (uint32_t)((SMUL(dyv, (uint32_t)g_scene_subject_matrix[4]) >> 15) + (SMUL(dxv, (uint32_t)g_scene_subject_matrix[1]) >> 15)
				  + (SMUL(dzv, (uint32_t)g_scene_subject_matrix[7]) >> 15));
		v[2] = (uint32_t)((SMUL(dxv, (uint32_t)g_scene_subject_matrix[2]) >> 15) + (SMUL(dyv, (uint32_t)g_scene_subject_matrix[5]) >> 15)
				  + (SMUL(dzv, (uint32_t)g_scene_subject_matrix[8]) >> 15));
		direction_angles_dc91c((uint32_t)(uintptr_t)out, (uint32_t)(uintptr_t)v, (uint32_t)(uintptr_t)zero);
		w24 = (int16_t)(out[0] & 0xffffu);
		w26 = (int16_t)(out[0] >> 16);
		if (w24 > 0x1000)
			w24 = 0x1000;
		g_scene_direction_words[0] = (uint16_t)w24;
		g_scene_direction_words[1] = (uint16_t)w26;
		g_scene_direction_words[0] = (uint16_t)~w24;
		g_scene_direction_words[1] = (uint16_t)~w26;
	}
done:
	return;
}
#undef SMUL

/* Original 0x92668 (793 bytes). Pick the current target object for the
 * active display mode; returns its guest pointer or 0. */
ef_addr32 select_target_object_92668(void)
{
    uint8_t mode;
    int32_t id;
    ef_addr32 own, target, other;
    int32_t vec[3];
    int32_t dist;

    if (g_followed_weapon != 0u && g_view_mode == 0x18u)
        return g_followed_weapon;
    mode = g_view_mode;
    if (mode == 0x14u || mode == 0x18u || mode == 0x36u) {
        id = g_target_unit;
        if (id == -1 || id == 0xff)
            return 0u;
        return lookup_filtered_indexed_object((int16_t)id);
    }
    if (mode >= 0x15u && mode <= 0x17u && g_watched_unit != 0xff &&
        g_active_group != 0xff) {
        own = lookup_filtered_indexed_object(EF_FLIGHT_GROUP(g_active_group)->units[g_view_member_index]);
        if (own != 0u && (EF_U8(own + 0x24u) & 8u) == 0u) {
            if (mode == 0x15u) {
                target = own;
                vec[0] = EF_S32(target) >> 8;
                vec[1] = EF_S32(target + 4u) >> 8;
                vec[2] = EF_S32(target + 8u) >> 8;
                dist = position_delta_metric(ef_guest_address(vec));
                if (dist <= 0x5000) {
                    g_target_unit = EF_U16(target + 0x16u);
                    g_target_unit_mirror = EF_U16(target + 0x16u);
                }
                return target;
            }
            if (mode == 0x16u) {
                uint32_t partner = EF_U16(own + 0x146u);

                if (partner != 0xffu && partner != (uint32_t)g_watched_unit) {
                    other = lookup_filtered_indexed_object(
                        (int16_t)(EF_S32(own + 0x144u) >> 16));
                    if (other != 0u) {
                        vec[0] = EF_S32(other) >> 8;
                        vec[1] = EF_S32(other + 4u) >> 8;
                        vec[2] = EF_S32(other + 8u) >> 8;
                        dist = position_delta_metric(ef_guest_address(vec));
                        if (dist <= 0x2800) {
                            g_target_unit = EF_U16(own + 0x146u);
                            g_target_unit_mirror = EF_U16(own + 0x16u);
                        }
                        return other;
                    }
                }
            } else {
                if (EF_U16(own + 0x158u) != 0xffu) {
                    other = lookup_filtered_indexed_object(
                        (int16_t)(EF_S32(own + 0x156u) >> 16));
                    if (other != 0u) {
                        vec[0] = EF_S32(other) >> 8;
                        vec[1] = EF_S32(other + 4u) >> 8;
                        vec[2] = EF_S32(other + 8u) >> 8;
                        dist = position_delta_metric(ef_guest_address(vec));
                        if (dist <= 0x2800)
                            g_target_unit = EF_U16(own + 0x158u);
                        return other;
                    }
                }
            }
        }
    }
    id = g_shown_target_unit;
    if (id != 0xff) {
        target = lookup_filtered_indexed_object((int16_t)id);
        if (target != 0u)
            return target;
    }
    id = (int32_t)g_position_bin_packed >> 16;
    if (id != 0xff) {
        target = lookup_filtered_indexed_object((int16_t)id);
        if (target != 0u)
            return target;
    }
    if (g_tactical_selected_object != 0u)
        return g_tactical_selected_object;
    return EF_U32(g_scene_follow_source);
}

/* Original 0x92984 (633 bytes). Scene camera update for the node selected by
 * byte 0x12dc35: without a node reset the pending flag and mode byte, else
 * apply the direction keys (0x2144aa bits 0-3) to the angle bytes/words at
 * 0x21454e..0x214551, rebuild the angles, apply the zoom keys (bits 4/5),
 * place the camera at the node position offset by the zoom-scaled basis, and
 * push angles, pair and input triplet to the scene helpers. */
void update_scene_camera_node_92984(void)
{
    ef_addr32 node = lookup_scene_node((int16_t)EF_U8(0x0012dc35u));
    int32_t zoom;

    if (node == 0u) {
        g_scene_change_pending = 1u;
        g_view_mode = g_previous_view_mode;
        return;
    }
    init_bounds_d0b68(0x00214404u);
    if (EF_U8(0x002144aau) & 1u)
        EF_U8(0x0021454fu) = (uint8_t)(EF_U8(0x0021454fu) + 2u);
    if (EF_U8(0x002144aau) & 2u)
        EF_U16(0x0021454eu) = (uint16_t)(EF_U16(0x0021454eu) - 0x200u);
    if (EF_U8(0x002144aau) & 4u)
        EF_U8(0x00214551u) = (uint8_t)(EF_U8(0x00214551u) + 2u);
    if (EF_U8(0x002144aau) & 8u)
        EF_U16(0x00214550u) = (uint16_t)(EF_U16(0x00214550u) - 0x200u);
    EF_U16(0x0021454cu) = 0u;
    update_scene_angle_first(0x00214404u, EF_U16(0x0021454eu));
    update_scene_angle_second(0x00214404u, EF_U16(0x00214550u));
    g_scene_angle_saved_first = (uint16_t)angle_d13ac(0x00214404u);
    g_scene_angle_saved_second = (uint16_t)forward_pair_d13dc(0x00214404u);
    g_scene_angle_saved_third = (uint16_t)angle_d13ec(0x00214404u);
    if (EF_U8(0x002144aau) & 0x10u)
        g_scene_camera_distance = (uint16_t)((uint16_t)g_scene_camera_distance - g_simulation_tick_step);
    if (EF_U8(0x002144aau) & 0x20u)
        g_scene_camera_distance = (uint16_t)((uint16_t)g_scene_camera_distance + g_simulation_tick_step);
    if (g_scene_camera_distance < 10)
        g_scene_camera_distance = 10u;
    if (g_scene_camera_distance > 0x3e8)
        g_scene_camera_distance = 0x3e8u;
    zoom = -g_scene_camera_distance;
    g_eye_offset[0] = (uint32_t)(g_scene_combined_matrix[2] * zoom);
    g_eye_offset[1] = (uint32_t)(g_scene_combined_matrix[5] * zoom);
    g_eye_offset[2] = (uint32_t)(g_scene_combined_matrix[8] * zoom);
    g_camera_ground_position[0] = (uint32_t)((EF_S32(node) >> 8) + (g_eye_offset[0] >> 16));
    g_camera_height = (uint32_t)((EF_S32(node + 4u) >> 8) + (g_eye_offset[1] >> 16));
    g_camera_ground_position[1] = (uint32_t)((EF_S32(node + 8u) >> 8) + (g_eye_offset[2] >> 16));
    g_scene_eye_position[1] = (EF_U32(node) << 8) + (uint32_t)g_eye_offset[0];
    g_scene_eye_position[0] = (EF_U32(node + 4u) << 8) + (uint32_t)g_eye_offset[1];
    g_scene_eye_position[2] = (EF_U32(node + 8u) << 8) + (uint32_t)g_eye_offset[2];
    if (scene_metric_reaches_threshold((int32_t)g_camera_ground_position[0], (int32_t)g_camera_height) == 0u) {
        int32_t metric = scene_metric_remaining();

        g_camera_height = (uint32_t)metric;
        g_scene_eye_position[0] = (uint32_t)metric << 16;
    }
    request_scene_pair((int16_t)(0u - g_scene_angle_saved_first), (int16_t)(0u - g_scene_angle_saved_third));
    set_scene_angles((int16_t)(0u - g_scene_angle_saved_first), (int16_t)(0u - g_scene_angle_saved_second),
                     (int16_t)(0u - g_scene_angle_saved_third));
    set_scene_input_triplet((int32_t)(uint32_t)g_scene_eye_position[1], (int32_t)(uint32_t)g_scene_eye_position[0],
                            (int32_t)(uint32_t)g_scene_eye_position[2]);
}

/* 0x9457c, 583 bytes. Update the scene camera for OBJECT: when OBJECT or ENABLED is zero only reset the pending flag (0x21449c = 1) and copy the mode byte 0x214486 to 0x12db9e; otherwise derive the view angles from the navigation component (0x92254), apply the zoom keys (0x2144aa bits 0x10/0x20 on 0x12dba0), scale the basis axes at 0x21440c/18/24 by the zoom, add the object position (>>8 and <<8 forms) to the camera, fall back to the remaining scene metric when the threshold check fails, and push the angles, scene pair and input triplet to the scene helpers. */
void update_scene_camera_9457c(ef_addr32 object, uint32_t enabled)
{
    uint16_t a;
    uint16_t b;
    int32_t zoom;
    uint16_t negPitch;
    uint16_t negYaw;

    if (object == 0u || enabled == 0u) {
        g_scene_change_pending = 1u;
        g_view_mode = g_previous_view_mode;
        return;
    }
    init_bounds_d0b68(0x00214404u);
    g_scene_direction_words[0] = 0u;
    g_scene_direction_words[1] = 0u;
    prepare_navigation_component(object, enabled);
    a = g_scene_direction_words[0];
    g_scene_angle_saved_third = 0u;
    g_scene_angle_saved_first = a;
    b = g_scene_direction_words[1];
    g_scene_angle_saved_second = b;
    negPitch = (uint16_t)(0u - b);
    negYaw = (uint16_t)(0u - a);
    g_scene_angle_saved_second = negPitch;
    g_scene_angle_saved_first = negYaw;
    update_scene_angle_first(0x00214404u, negPitch);
    update_scene_angle_second(0x00214404u, g_scene_angle_saved_first);
    if (EF_U8(0x002144aau) & 0x10u) {
        int16_t z = (int16_t)g_view_distance;

        if (z > (int16_t)g_view_data_word)
            g_view_distance = (uint16_t)(z - 1);
    }
    if (EF_U8(0x002144aau) & 0x20u)
        g_view_distance = (uint16_t)(g_view_distance + 1u);
    zoom = -(int16_t)g_view_distance;
    g_eye_offset[0] = (uint32_t)(g_scene_combined_matrix[2] * zoom);
    g_eye_offset[1] = (uint32_t)(g_scene_combined_matrix[5] * zoom);
    g_eye_offset[2] = (uint32_t)(g_scene_combined_matrix[8] * zoom);
    g_scene_camera_position[0] = EF_U32(object);
    g_scene_camera_position[1] = EF_U32(object + 4u);
    g_scene_camera_position[2] = EF_U32(object + 8u);
    if (object == g_scene_subject)
        apply_rotated_offset_95bf4();
    g_camera_ground_position[0] = (uint32_t)((g_scene_camera_position[0] >> 8) + (g_eye_offset[0] >> 16));
    g_camera_height = (uint32_t)((g_scene_camera_position[1] >> 8) + (g_eye_offset[1] >> 16));
    g_camera_ground_position[1] = (uint32_t)((g_scene_camera_position[2] >> 8) + (g_eye_offset[2] >> 16));
    g_scene_eye_position[1] = ((uint32_t)g_scene_camera_position[0] << 8) + (uint32_t)g_eye_offset[0];
    g_scene_eye_position[0] = ((uint32_t)g_scene_camera_position[1] << 8) + (uint32_t)g_eye_offset[1];
    g_scene_eye_position[2] = ((uint32_t)g_scene_camera_position[2] << 8) + (uint32_t)g_eye_offset[2];
    if (scene_metric_reaches_threshold((int32_t)g_camera_ground_position[0], (int32_t)g_camera_height) == 0u) {
        int32_t metric = scene_metric_remaining();

        g_camera_height = (uint32_t)metric;
        g_scene_eye_position[0] = (uint32_t)metric << 16;
    }
    request_scene_pair((int16_t)(0u - g_scene_angle_saved_first), (int16_t)(0u - g_scene_angle_saved_third));
    set_scene_angles((int16_t)(0u - g_scene_angle_saved_first), (int16_t)(0u - g_scene_angle_saved_second),
                     (int16_t)(0u - g_scene_angle_saved_third));
    set_scene_input_triplet((int32_t)(uint32_t)g_scene_eye_position[1], (int32_t)(uint32_t)g_scene_eye_position[0],
                            (int32_t)(uint32_t)g_scene_eye_position[2]);
}

/* 0x947c4, 108 bytes. */
void look_at_unit_947c4(int16_t unit)
{
    ef_addr32 player = lookup_filtered_indexed_object(g_watched_unit);
    ef_addr32 target = lookup_filtered_indexed_object((int32_t)unit);
    if (target == 0) {
        g_scene_change_pending = 1;
        g_view_mode = g_previous_view_mode;
        return;
    }
    if ((uint16_t)scene_lookup_named_word(EF_S32(target + 0x1eu) >> 16) != 0)
        g_view_data_word = (uint16_t)scene_lookup_named_word(EF_S32(target + 0x1eu) >> 16);
    update_scene_camera_9457c(target, player);
}

/* 0x94830, 78 bytes. */
void look_from_player_94830(int16_t unit)
{
    ef_addr32 player = lookup_filtered_indexed_object(g_watched_unit);
    ef_addr32 target = lookup_filtered_indexed_object((int32_t)unit);
    if ((uint16_t)scene_lookup_named_word(EF_S32(player + 0x1eu) >> 16) != 0)
        g_view_data_word = (uint16_t)scene_lookup_named_word(EF_S32(player + 0x1eu) >> 16);
    update_scene_camera_9457c(player, target);
}

/* 0x94a1c, 87 bytes. Unit 0xff means the record at dword 0x1a821c. */
void look_at_target_94a1c(int16_t unit)
{
    ef_addr32 player = lookup_filtered_indexed_object(g_watched_unit);
    ef_addr32 target;
    if (unit == 0xff)
        target = g_tactical_selected_object;
    else
        target = lookup_filtered_indexed_object((int32_t)unit);
    if ((uint16_t)scene_lookup_named_word(EF_S32(target + 0x1eu) >> 16) != 0)
        g_view_data_word = (uint16_t)scene_lookup_named_word(EF_S32(target + 0x1eu) >> 16);
    update_scene_camera_9457c(target, player);
}
