/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Motion of objects without a pilot. */

#include <math.h>
#include <string.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x1db08, 280 bytes. Slew the two aim angles of object CTX (EAX), at +0x81 and +0x89, toward their targets. The first target is the offset from 0x1d844; the step is limited to rate(+0x69)*dt (dt is the double at 0x19af70) and applied only when larger than 5e-05. The second target is -atan(sign*step*(+0x71)/dt*0.10194) with a step limit of rate*dt*10. */
void slew_aim_angles_1db08(ef_addr32 ctx)
{
	double dt, rate, a81, a89, d1, a1, lim, d2, a2, v71;

	d1 = report_waypoint_offset_1d844(ctx);
	memcpy(&a81, ef_guest_memory_ptr(ctx + 0x81u), 8);
	memcpy(&a89, ef_guest_memory_ptr(ctx + 0x89u), 8);
	memcpy(&rate, ef_guest_memory_ptr(ctx + 0x69u), 8);
	memcpy(&v71, ef_guest_memory_ptr(ctx + 0x71u), 8);
	dt = g_object_frame_seconds;
	d1 = d1 - a81;
	a1 = abs_double_b427c(d1);
	if (a1 > 5e-05) {
		lim = rate * dt;
		if (a1 > lim)
			a1 = lim;
		a81 = (0.0 >= d1) ? a81 - a1 : a81 + a1;
		memcpy(ef_guest_memory_ptr(ctx + 0x81u), &a81, 8);
	}
	d2 = -atan_dc1d4(sign_double_b42b0(d1) * a1 * v71 / dt * 0.1019367991845056) - a89;
	a2 = abs_double_b427c(d2);
	if (a2 > 5e-05) {
		lim = rate * dt * 10.0;
		if (a2 > lim)
			a2 = lim;
		a89 = (0.0 >= d2) ? a89 - a2 : a89 + a2;
		memcpy(ef_guest_memory_ptr(ctx + 0x89u), &a89, 8);
	}
}

/* 0x1df90, 348 bytes. Ground impact test for the projectile REC (owner byte +0x27 must match byte 0x1a666b and the done flag +0x47 must be clear): convert its position pairs (+0x1b/1f/23 and +9/0d/11, >> 8) into the scratch dwords 0x420904..0x42091c and the word copies 0x420930..0x42093a, look the cell up with 0x7ae88; on a hit mark the record done, store the current word (0xcd24c) in 0x1a6634, trigger the crater effect (0x106b0, kind 0x26) and the sound 0x110ec; then look the position up again with 0x7af60 and, if solid, optionally relocate the record to the point stored at 0x1f8ea8/ac/b0 (<< 8) when 0x7b7d8 agrees. When the record is done, clear byte +0x48 and dispatch the event (3 = hit, 2 = relocated) through 0x1e0ec. */
void projectile_ground_test_1df90(uint32_t rec)
{
    uint32_t event = 0u;
    if (EF_U8(rec + 0x27u) != g_local_player || EF_U8(rec + 0x47u) != 0u)
        return;
    g_projectile_new_x = (uint32_t)((int32_t)EF_U32(rec + 0x1bu) >> 8);
    g_projectile_new_y = (uint32_t)((int32_t)EF_U32(rec + 0x1fu) >> 8);
    g_projectile_new_z = (uint32_t)((int32_t)EF_U32(rec + 0x23u) >> 8);
    g_projectile_old_x = (uint32_t)((int32_t)EF_U32(rec + 9u) >> 8);
    g_projectile_old_y = (uint32_t)((int32_t)EF_U32(rec + 0xdu) >> 8);
    g_projectile_old_z = (uint32_t)((int32_t)EF_U32(rec + 0x11u) >> 8);
    g_projectile_segment[0] = (uint16_t)(uint32_t)g_projectile_new_x;
    g_projectile_segment[1] = (uint16_t)(uint32_t)g_projectile_new_y;
    g_projectile_segment[3] = (uint16_t)(uint32_t)g_projectile_old_x;
    g_projectile_segment[2] = (uint16_t)(uint32_t)g_projectile_new_z;
    g_projectile_segment[4] = (uint16_t)(uint32_t)g_projectile_old_y;
    g_projectile_segment[5] = (uint16_t)(uint32_t)g_projectile_old_z;
    if (lookup_plane_cell_7ae88(0u, (uint32_t)g_projectile_old_x, 0u, (uint32_t)g_projectile_old_z) != 0u) {
        EF_U8(rec + 0x47u) = 1u;
        g_impact_cursor = cursor_word_at_2();
        guest_fn_106b0_x(0xffffffffu, (uint32_t)((int32_t)EF_U32(rec + 9u) >> 8), 0u,
                         (uint32_t)((int32_t)EF_U32(rec + 0x11u) >> 8), 0x26u);
        record_ground_result_110ec(1u, 0x64u);
        event = 3u;
    }
    if (lookup_plane_cell_7af60(0u, (uint32_t)((int32_t)EF_U32(rec + 9u) >> 8), 0u,
                                (uint32_t)((int32_t)EF_U32(rec + 0x11u) >> 8)) != 0u) {
        if (draw_marker_line_7b7d8() != 0u) {
            EF_U32(rec + 9u) = (uint32_t)g_cursor_target_x << 8;
            EF_U32(rec + 0xdu) = (uint32_t)g_cursor_target_y << 8;
            EF_U32(rec + 0x11u) = (uint32_t)g_cursor_target_z << 8;
        }
        event = 2u;
        EF_U8(rec + 0x47u) = 1u;
    }
    if (EF_U8(rec + 0x47u) != 0u) {
        EF_U8(rec + 0x48u) = 0u;
        dispatch_record_event_1e0ec(rec, (int16_t)event);
    }
}

/* 0x9775c, 222 bytes. Settle a falling object U (EAX) onto the ground: t = ~(cell distance (0x7b16c, plane 0) of its x/y (+0xc, +0x14 >> 8) << 8). A drop of more than 10000 below the stored height +0x10 raises word 0x12dc76; when t lies below +0x10 the object lands: clear word +0xa, store t in +0x10, run 0x975f0, clear the vector at +0x24 (0xea864), start the effect 0x44 (0x801e4), and depending on the speed (0xea884 of +0x18 against the float 0x18ac6a) send tactical code 4 or 5 for the word 0x21448c (5 also clears byte 0x132ac2). A zero timer 0x2143e8 becomes 0xfa; finally 0x9783c(U, 4) supplies the return value. Returns 0 when nothing landed. */
uint32_t land_object_9775c(ef_addr32 u)
{
    uint32_t d = cell_distance_at_7b16c(0u, (int32_t)EF_U32(u + 0xcu) >> 8, (int32_t)EF_U32(u + 0x14u) >> 8);
    int32_t t = (int32_t)(0xffffffffu - (d << 8));
    float lim;
    double speed;
    uint32_t result = 0u;
    if ((int32_t)EF_U32(u + 0x10u) - t > (int32_t)0xffffd8f0)
        g_view_scene_camera = 1u;
    if (t >= (int32_t)EF_U32(u + 0x10u))
        return result;
    EF_U16(u + 0xau) = 0u;
    EF_U32(u + 0x10u) = (uint32_t)t;
    guest_fn_975f0_x(u);
    store_triple_ea864(u + 0x24u, 0u, 0u, 0u);
    claim_ui_slot_801e4(0x44u, 1u, 1u);
    speed = guest_fn_ea884_x(u + 0x18u);
    lim = 16384.0f;
    if (speed < (double)lim) {
        run_page_text_9e508(g_view_data_page, 4u);
    } else {
        run_page_text_9e508(g_view_data_page, 5u);
        g_campaign_ended = 0u;
    }
    if (g_mission_end_timer == 0u)
        g_mission_end_timer = 0xfau;
    result = guest_fn_9783c_ret_x(u, 4u);
    return result;
}

/* 0x97860, 135 bytes. Step the animation record: bump its frame word (+6), restart it through 0x975f0 when the frame reaches the limit table entry 0x12dcb8[kind], then act on the kind word (+8): 1 restarts with kind 3 when the object faces the camera, 2 refreshes and applies 0x9775c, 3 and 4 apply 0x9775c. Returns the result of the final call or 0. */
uint32_t step_animation_97860(uint32_t obj)
{
    int16_t frame = (int16_t)EF_U16(obj + 6u);
    int32_t limit = EF_S32(0x0012dcb8u + (uint32_t)((int32_t)(int16_t)EF_U16(obj + 8u)) * 4u);
    uint32_t result = 0u;
    EF_U16(obj + 6u) = (uint16_t)(frame + 1);
    if ((int32_t)frame >= limit)
        guest_fn_975f0_x(obj);
    switch ((uint16_t)(EF_U16(obj + 8u) - 1u)) {
    case 0:
        if (object_faces_camera_97534(obj) != 0u)
            result = guest_fn_9783c_ret_x(obj, 3u);
        break;
    case 1:
        if (object_faces_camera_97534(obj) != 0u)
            guest_fn_975f0_x(obj);
        result = land_object_9775c(obj);
        break;
    case 2:
    case 3:
        result = land_object_9775c(obj);
        break;
    default:
        break;
    }
    return result;
}

/* 0x97914, 59 bytes. Unless 0x122c5c is set, copy the vector at obj+0x30 to a temporary, scale it by the float bits at 0x132b20 and add it to the vector at obj+0x24. */
void add_scaled_vector_97914(uint32_t obj)
{
    uint8_t tmp[12];
    ef_addr32 t = (uint32_t)(uintptr_t)tmp;
    if (g_local_paused != 0u)
        return;
    copy_vector3(t, obj + 0x30u);
    scale_vector3_ea8cc(t, EF_U32(0x00132b20u));
    add_vector3(obj + 0x24u, t);
}

/* 0x97950, 118 bytes. Integrate a record's motion unless 0x122c5c is set: add the vector at +0x18 (scaled by the step 0x132b20) to the position at +0x0c, then fold the vector scaled by +0x48 and offset by +0x3c back into +0x18 (also scaled by the step). */
void integrate_motion_97950(uint32_t obj)
{
    uint8_t tmp[12];
    ef_addr32 t = (uint32_t)(uintptr_t)tmp;
    if (g_local_paused != 0u)
        return;
    copy_vector3(t, obj + 0x18u);
    scale_vector3_ea8cc(t, EF_U32(0x00132b20u));
    add_vector3(obj + 0xcu, t);
    copy_vector3(t, obj + 0x18u);
    scale_vector3_ea8cc(t, EF_U32(obj + 0x48u));
    add_vector3(t, obj + 0x3cu);
    scale_vector3_ea8cc(t, EF_U32(0x00132b20u));
    add_vector3(obj + 0x18u, t);
}

/* 0x979c8, 129 bytes. Unless the simulation is paused (0x122c5c), damp the
 * rate vector at +0x30: add frame time (0x132b20) times -0.5 * rate plus
 * -5e-5 * |velocity| * velocity, where the velocity vector is at +0x24. */
void apply_drag_979c8(uint32_t obj)
{
    uint8_t tmp[24];
    ef_addr32 rate = (uint32_t)(uintptr_t)tmp;
    ef_addr32 drag = rate + 12u;
    union { float f; uint32_t u; } k;

    if (g_local_paused != 0u)
        return;
    copy_vector3(rate, obj + 0x30u);
    scale_vector3_ea8cc(rate, 0xbf000000u); /* -0.5f */
    copy_vector3(drag, obj + 0x24u);
    k.f = (float)(guest_fn_ea884_x(obj + 0x24u) * -5e-05);
    scale_vector3_ea8cc(drag, k.u);
    add_vector3(rate, drag);
    scale_vector3_ea8cc(rate, EF_U32(0x00132b20u));
    add_vector3(obj + 0x30u, rate);
}
