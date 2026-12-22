/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* Chase-camera state around 0x12db9e and 0x214370..0x2144b6. */
#define VIEW_MODE            0x0012db9eu /* byte: current view code */
#define VIEW_DISTANCE        0x0012dba0u /* int16, zoomed in steps of 5 */
#define VIEW_OFFSET          0x0012dba2u /* int16[3]: x, y, z offset */
#define VIEW_POSITION        0x0012dba8u /* int32[3], smoothed */
#define VIEW_SAVED_MATRIX    0x0012dbc8u /* 9 dwords */
#define VIEW_SUBJECT_MATRIX  0x0012dbecu /* 9 dwords */
#define VIEW_ZOOM_LOCK       0x0012dc76u /* word */
#define VIEW_CAMERA_MATRIX   0x00214378u /* 9 dwords */
#define VIEW_PREVIOUS_MATRIX 0x0021439cu /* 9 dwords */
#define VIEW_COMBINED_MATRIX 0x00214404u /* 9 dwords */
#define VIEW_MIN_DISTANCE    0x0021448au /* int16 */
#define VIEW_SNAP_FRAMES     0x00214492u /* int16: frames left without smoothing */
#define VIEW_ZOOM_KEYS       0x002144aau /* byte: 0x10 zoom in, 0x20 zoom out */
#define VIEW_ANGLE_B0        0x002144b0u /* int16 angles, smoothed */
#define VIEW_ANGLE_B4        0x002144b4u
#define VIEW_ANGLE_B6        0x002144b6u
#define VIEW_BASE            0x0021446cu /* int32[3], 24.8 */
#define VIEW_WORLD           0x0021444cu /* int32: x (0x21444c), y (0x214448), z (0x214450) */
#define VIEW_GROUND_Y        0x00214344u /* int32 */

static void copy_dwords_9357c(ef_addr32 dst, ef_addr32 src, uint32_t count)
{
    while (count--) {
        EF_U32(dst) = EF_U32(src);
        dst += 4u;
        src += 4u;
    }
}

static int16_t view_s16(ef_addr32 address)
{
    return (int16_t)EF_U16(address);
}

static int32_t view_s32(ef_addr32 address)
{
    return (int32_t)EF_U32(address);
}

/* Matrix row ROW times the offset vector, in wrapping 32-bit arithmetic. */
static int32_t view_row_dot(uint32_t row, int16_t x, int16_t y, int16_t z)
{
    ef_addr32 m = VIEW_CAMERA_MATRIX + row * 12u;

    return (int32_t)(EF_U32(m) * (uint32_t)(int32_t)x + EF_U32(m + 4u) * (uint32_t)(int32_t)y
                     + EF_U32(m + 8u) * (uint32_t)(int32_t)z);
}

/* The distance-scaled forward axis of the combined matrix (column 2). */
static uint32_t view_forward(uint32_t row, int32_t back)
{
    return EF_U32(VIEW_COMBINED_MATRIX + row * 12u + 8u) * (uint32_t)back;
}

/* Move a smoothed angle 1/2^SHIFT of the way to TARGET (16-bit wrap). */
static void view_smooth_angle(ef_addr32 angle, uint32_t target, unsigned shift)
{
    int32_t delta = (int16_t)(uint16_t)(target - EF_U16(angle));

    EF_U16(angle) = (uint16_t)(view_s16(angle) + (delta >> shift));
}

/* The world position (integer part, 0x21444c/48/50) and the 24.8 eye
 * position (0x214370/6c/74) from the camera base and smoothed position. */
static void view_set_world_position(void)
{
    g_scene_query_pair[0] = (uint32_t)((view_s32(VIEW_BASE) >> 8) + (view_s32(VIEW_POSITION) >> 16));
    g_scene_gate_limit = (uint32_t)((view_s32(VIEW_BASE + 4u) >> 8) + (view_s32(VIEW_POSITION + 4u) >> 16));
    g_scene_query_pair[1] = (uint32_t)((view_s32(VIEW_BASE + 8u) >> 8) + (view_s32(VIEW_POSITION + 8u) >> 16));
    g_scene_eye_position[1] = (EF_U32(VIEW_BASE) << 8) + EF_U32(VIEW_POSITION);
    g_scene_eye_position[0] = (EF_U32(VIEW_BASE + 4u) << 8) + EF_U32(VIEW_POSITION + 4u);
    g_scene_eye_position[2] = (EF_U32(VIEW_BASE + 8u) << 8) + EF_U32(VIEW_POSITION + 8u);
}

/* A camera below the ground metric is lifted onto it; the subject matrix
 * is restored unless the camera climbed since the last lift. */
static void view_keep_above_ground(void)
{
    int32_t ground = scene_metric_remaining();

    g_scene_gate_limit = (uint32_t)ground;
    g_scene_eye_position[0] = (uint32_t)ground << 16;
    if (view_s32(VIEW_GROUND_Y) <= view_s32(VIEW_POSITION + 4u))
        copy_record9_d0858(VIEW_SUBJECT_MATRIX, VIEW_SAVED_MATRIX);
    EF_U32(VIEW_GROUND_Y) = EF_U32(VIEW_POSITION + 4u);
}

/* Hand the smoothed angles and eye position to the scene and raise 0x21454a. */
static void view_publish(void)
{
    request_scene_pair((int16_t)-view_s16(VIEW_ANGLE_B6), (int16_t)-view_s16(VIEW_ANGLE_B0));
    set_scene_angles((int16_t)-view_s16(VIEW_ANGLE_B6), (int16_t)-view_s16(VIEW_ANGLE_B4),
                     (int16_t)-view_s16(VIEW_ANGLE_B0));
    configure_scene_angle_triplet(view_s16(VIEW_ANGLE_B6), view_s16(VIEW_ANGLE_B4), view_s16(VIEW_ANGLE_B0));
    set_scene_input_triplet(view_s32(0x00214370u), view_s32(0x0021436cu), view_s32(0x00214374u));
    EF_U8(0x0021454au) = 1;
}

/* Camera offset rotated by the camera matrix, quartered (0x214460/3fc/45c). */
static void view_set_target_offset(int32_t target[3])
{
    int16_t x = view_s16(VIEW_OFFSET);
    int16_t y = view_s16(VIEW_OFFSET + 2u);
    int16_t z = view_s16(VIEW_OFFSET + 4u);
    uint32_t i;

    for (i = 0; i < 3u; ++i)
        target[i] = view_row_dot(i, x, y, z) / 4;
    g_scene_offset_x = (uint32_t)target[0];
    g_scene_offset_y = (uint32_t)target[1];
    g_scene_offset_z = (uint32_t)target[2];
}

static int view_mode_in(uint8_t mode, int with_41, int with_24)
{
    return mode == 0x37u || mode == 0x38u || mode == 0x39u || mode == 0x3au
        || (with_41 && mode == 0x41u) || (with_24 && mode == 0x24u);
}

/* 0x9357c, 1293 bytes, all registers but EAX preserved: one chase-camera
 * step. Save the subject matrix, run the orientation input except in the
 * fixed views, combine the camera rotation with it and set the third angle.
 * The zoom keys move the distance by 5 down to the minimum; the camera
 * offset rotated by the camera matrix (quartered) plus the distance along
 * the combined forward axis gives the target position, taken directly while
 * snap frames remain and otherwise approached by two thirds. The view angles
 * follow likewise by a quarter. The world position is the base plus the
 * camera position; outside the fixed views, a position below the ground
 * metric is lifted onto it and the subject matrix restored when the camera
 * did not climb. Finally the scene pair, angles, angle triplet and input
 * triplet are set and byte 0x21454a raised. */
void update_chase_camera_9357c(void)
{
    int32_t target[3];
    int32_t back;
    int16_t distance;
    uint32_t i;
    uint8_t mode;

    copy_record9_d0858(VIEW_SAVED_MATRIX, VIEW_SUBJECT_MATRIX);
    copy_dwords_9357c(VIEW_COMBINED_MATRIX, VIEW_CAMERA_MATRIX, 9u);
    if (!view_mode_in(EF_U8(VIEW_MODE), 1, 1))
        apply_orientation_input_91f30();
    if (EF_U8(VIEW_MODE) == 0x24u && EF_U16(VIEW_ZOOM_LOCK) == 0u)
        apply_orientation_input_91f30();
    copy_dwords_9357c(VIEW_PREVIOUS_MATRIX, VIEW_COMBINED_MATRIX, 9u);
    matrix_multiply_d08fc(VIEW_COMBINED_MATRIX, VIEW_PREVIOUS_MATRIX, VIEW_SUBJECT_MATRIX);
    update_scene_angle_third(VIEW_COMBINED_MATRIX, EF_U16(0x0012db96u));

    if (EF_U8(VIEW_MODE) != 0x24u && (EF_U8(VIEW_ZOOM_KEYS) & 0x10u)
        && view_s16(VIEW_DISTANCE) > view_s16(VIEW_MIN_DISTANCE))
        EF_U16(VIEW_DISTANCE) = (uint16_t)(EF_U16(VIEW_DISTANCE) - 5u);
    if (!view_mode_in(EF_U8(VIEW_MODE), 1, 0) && view_s16(VIEW_DISTANCE) < view_s16(VIEW_MIN_DISTANCE))
        EF_U16(VIEW_DISTANCE) = EF_U16(VIEW_MIN_DISTANCE);
    if (EF_U8(VIEW_MODE) != 0x24u && (EF_U8(VIEW_ZOOM_KEYS) & 0x20u))
        EF_U16(VIEW_DISTANCE) = (uint16_t)(EF_U16(VIEW_DISTANCE) + 5u);

    view_set_target_offset(target);

    distance = view_s16(VIEW_DISTANCE);
    back = -(int32_t)distance;
    if (EF_U16(VIEW_SNAP_FRAMES) != 0u) {
        for (i = 0; i < 3u; ++i)
            EF_U32(VIEW_POSITION + i * 4u) = view_forward(i, back) - (uint32_t)target[i];
    } else {
        for (i = 0; i < 3u; ++i) {
            ef_addr32 p = VIEW_POSITION + i * 4u;
            uint32_t step = view_forward(i, back) - EF_U32(p) + (uint32_t)target[i];

            EF_U32(p) += (uint32_t)((int32_t)(step * 2u) / 3);
        }
    }

    if (EF_U16(VIEW_SNAP_FRAMES) != 0u) {
        EF_U16(VIEW_ANGLE_B6) = (uint16_t)angle_d13ac(VIEW_COMBINED_MATRIX);
        EF_U16(VIEW_ANGLE_B4) = (uint16_t)forward_pair_d13dc(VIEW_COMBINED_MATRIX);
        EF_U16(VIEW_ANGLE_B0) = (uint16_t)angle_d13ec(VIEW_COMBINED_MATRIX);
        EF_U16(VIEW_SNAP_FRAMES) = (uint16_t)(EF_U16(VIEW_SNAP_FRAMES) - 1u);
    } else {
        view_smooth_angle(VIEW_ANGLE_B6, (uint32_t)angle_d13ac(VIEW_COMBINED_MATRIX), 2);
        view_smooth_angle(VIEW_ANGLE_B4, forward_pair_d13dc(VIEW_COMBINED_MATRIX), 2);
        view_smooth_angle(VIEW_ANGLE_B0, (uint32_t)angle_d13ec(VIEW_COMBINED_MATRIX), 2);
    }

    view_set_world_position();
    mode = EF_U8(VIEW_MODE);
    if (!view_mode_in(mode, 0, 1)
        && !scene_metric_reaches_threshold(view_s32(0x0021444cu), view_s32(0x00214448u)))
        view_keep_above_ground();
    view_publish();
}

#define VIEW_START_MATRIX 0x00433f08u /* 9 dwords, start orientation */

/* 0x93170, 1036 bytes, all registers but EAX preserved: one step of the
 * zero-offset follow camera. The camera base is the subject's position and
 * the camera matrix restarts from the fixed start orientation after the
 * rotated offset is applied; the subject's named word, when nonzero, is
 * the minimum distance. As in 0x9357c the subject matrix is saved and the
 * combined matrix built and given its third angle. The distance is
 * trunc(2 * 0x1a2f58 + 35) (constants 0x18ab44, 0x18ab4c), at least the
 * minimum; the
 * position moves a sixteenth of the way to the distance along the forward
 * axis plus the (zero) rotated offset, and the angles follow by 1/16, 1/16
 * and 1/8. The camera is kept above the ground and the scene updated. */
void update_follow_camera_93170(void)
{
    ef_addr32 subject = g_scene_subject;
    int32_t target[3];
    int32_t back;
    int16_t distance;
    uint32_t i;

    EF_U16(VIEW_OFFSET + 4u) = 0;
    EF_U16(VIEW_OFFSET + 2u) = 0;
    EF_U16(VIEW_OFFSET) = 0;
    EF_U32(VIEW_BASE) = EF_U32(subject);
    EF_U32(VIEW_BASE + 4u) = EF_U32(subject + 4u);
    EF_U32(VIEW_BASE + 8u) = EF_U32(subject + 8u);
    apply_rotated_offset_95bf4();
    copy_record9_d0858(VIEW_CAMERA_MATRIX, VIEW_START_MATRIX);
    if (scene_lookup_named_word((int32_t)EF_U32(g_scene_subject + 0x1eu) >> 16) != 0)
        EF_U16(VIEW_MIN_DISTANCE)
            = (uint16_t)scene_lookup_named_word((int32_t)EF_U32(g_scene_subject + 0x1eu) >> 16);

    copy_record9_d0858(VIEW_SAVED_MATRIX, VIEW_SUBJECT_MATRIX);
    copy_dwords_9357c(VIEW_COMBINED_MATRIX, VIEW_CAMERA_MATRIX, 9u);
    copy_dwords_9357c(VIEW_PREVIOUS_MATRIX, VIEW_COMBINED_MATRIX, 9u);
    matrix_multiply_d08fc(VIEW_COMBINED_MATRIX, VIEW_PREVIOUS_MATRIX, VIEW_SUBJECT_MATRIX);
    update_scene_angle_third(VIEW_COMBINED_MATRIX, EF_U16(0x0012db96u));

    distance = (int16_t)(int32_t)truncate_9d72c(EF_F64(0x001a2f58u) * EF_F64(0x0018ab44u) + EF_F64(0x0018ab4cu));
    EF_U16(VIEW_DISTANCE) = (uint16_t)distance;
    if (distance < view_s16(VIEW_MIN_DISTANCE))
        EF_U16(VIEW_DISTANCE) = EF_U16(VIEW_MIN_DISTANCE);

    view_set_target_offset(target);
    back = -(int32_t)view_s16(VIEW_DISTANCE);
    for (i = 0; i < 3u; ++i) {
        ef_addr32 p = VIEW_POSITION + i * 4u;
        uint32_t step = view_forward(i, back) - EF_U32(p) + (uint32_t)target[i];

        EF_U32(p) += (uint32_t)((int32_t)step >> 4);
    }
    view_smooth_angle(VIEW_ANGLE_B6, (uint32_t)angle_d13ac(VIEW_COMBINED_MATRIX), 4);
    view_smooth_angle(VIEW_ANGLE_B4, forward_pair_d13dc(VIEW_COMBINED_MATRIX), 4);
    view_smooth_angle(VIEW_ANGLE_B0, (uint32_t)angle_d13ec(VIEW_COMBINED_MATRIX), 3);

    view_set_world_position();
    if (!scene_metric_reaches_threshold(view_s32(0x0021444cu), view_s32(0x00214448u)))
        view_keep_above_ground();
    view_publish();
}

/* View transitions of 0x913dc: a progress 0..15 at 0x12dc70 blends the
 * saved camera offset and second angle towards the view slot's offset
 * (int16[3] at 0x12dc4a + 6 * slot) or back to zero. */
#define TRANSITION_OFFSET   0x0012dc3cu /* int16[3] current offset */
#define TRANSITION_ANGLE    0x0012dc48u /* int16 current second angle */
#define TRANSITION_SLOTS    0x0012dc4au /* int16[3] per view slot */
#define TRANSITION_STEP     0x0012dc70u /* int16 progress 0..15 */
#define TRANSITION_ACTIVE   0x0012dc72u /* byte: frames counted after arriving */
#define TRANSITION_SLOT     0x0012dc6eu /* byte: current slot, 0xff none */
#define TRANSITION_RETURN   0x0012dc82u /* byte: 1 while returning */
#define TRANSITION_INSTANT  0x0012dc83u /* byte: skip the blend */
#define TRANSITION_STEPS    15
#define TRANSITION_FULL_ANGLE 0x13e9

/* Saved offset x, y, z (int32 each); the saved angle is at 0x21434c. */
static const ef_addr32 saved_axis_913dc[3] = { 0x00214350u, 0x00214354u, 0x00214348u };

/* VALUE * FACTOR / 15 with the original's wrapping 32-bit product. */
static int32_t blend_913dc(uint32_t value, int32_t factor)
{
    return (int32_t)(value * (uint32_t)factor) / TRANSITION_STEPS;
}

static int16_t transition_step_913dc(void)
{
    return (int16_t)EF_U16(TRANSITION_STEP);
}

/* Remember the current offset and angle as the blend's starting point. */
static void save_transition_913dc(void)
{
    EF_U32(0x00214350u) = (uint32_t)(int32_t)(int16_t)EF_U16(TRANSITION_OFFSET);
    EF_U32(0x00214354u) = (uint32_t)(int32_t)(int16_t)EF_U16(TRANSITION_OFFSET + 2u);
    EF_U32(0x00214348u) = (uint32_t)(int32_t)(int16_t)EF_U16(TRANSITION_OFFSET + 4u);
    EF_U32(0x0021434cu) = (uint32_t)(int32_t)(int16_t)EF_U16(TRANSITION_ANGLE);
}

static int transition_blends_913dc(void)
{
    return g_mission_difficulty != 0u && EF_U8(TRANSITION_INSTANT) == 0u;
}

static int is_fixed_slot_913dc(uint8_t slot)
{
    return slot == 0u || slot == 1u || slot == 2u;
}

/* 0x913dc, 1298 bytes, EDX clobbered: step the view transition for SLOT
 * (AL; 0xff keeps the current slot) by ACTION (DL) and return in AL whether
 * the view is still moving. Action 0 blends from the saved offset and angle
 * towards the slot (restarting when the slot changes or after a return),
 * the fixed slots 0..2 also turning the angle by 0x13e9; once arrived it
 * counts up to 4 more frames. Action 1 blends back to zero; action 2 only
 * reports; action 3 clears the frame count; action 4 resets everything.
 * Whenever the progress starts or stops being zero, event 0x18 or 0x19 is
 * sent to the watched unit's page text (0x9e508). */
uint8_t step_view_transition_913dc(uint8_t slot, uint8_t action)
{
    int16_t step = transition_step_913dc();
    uint8_t moving = 0;
    ef_addr32 unit;
    int32_t angle;
    uint32_t axis;

    if (slot == 0xffu)
        slot = EF_U8(TRANSITION_SLOT);

    switch (action) {
    case 0:
        if (slot != EF_U8(TRANSITION_SLOT) || EF_U8(TRANSITION_RETURN) == 1u) {
            save_transition_913dc();
            moving = 1;
            step = 0;
            EF_U8(TRANSITION_ACTIVE) = 1;
        } else if (step < TRANSITION_STEPS) {
            step = (int16_t)(step + (int16_t)g_simulation_tick_step);
            if (!transition_blends_913dc())
                step = TRANSITION_STEPS;
            EF_U16(TRANSITION_STEP) = (uint16_t)step;
            if (step > TRANSITION_STEPS) {
                step = TRANSITION_STEPS;
                EF_U16(TRANSITION_STEP) = (uint16_t)step;
            }
            init_bounds_d0b68(0x0012dbecu);
            step = transition_step_913dc();
            angle = blend_913dc(EF_U32(0x0021434cu), TRANSITION_STEPS - step);
            if (is_fixed_slot_913dc(slot))
                angle += step * TRANSITION_FULL_ANGLE / TRANSITION_STEPS;
            EF_U16(TRANSITION_ANGLE) = (uint16_t)angle;
            EF_U16(TRANSITION_STEP) = (uint16_t)step;
            update_scene_angle_second(0x0012dbecu, EF_U16(TRANSITION_ANGLE));
            step = transition_step_913dc();
            for (axis = 0; axis < 3u; ++axis) {
                int32_t towards = (int16_t)EF_U16(TRANSITION_SLOTS + (uint32_t)slot * 6u + axis * 2u);
                uint32_t from = EF_U32(saved_axis_913dc[axis]);

                EF_U16(TRANSITION_OFFSET + axis * 2u)
                    = (uint16_t)(blend_913dc(from, TRANSITION_STEPS - step) + towards * step / TRANSITION_STEPS);
            }
            moving = 1;
            EF_U8(TRANSITION_ACTIVE) = 1;
            EF_U8(TRANSITION_SLOT) = slot;
            EF_U8(TRANSITION_RETURN) = 0;
            break;
        } else {
            if (EF_U8(TRANSITION_ACTIVE) < 4u)
                moving = 1;
            EF_U8(TRANSITION_ACTIVE) = (uint8_t)(EF_U8(TRANSITION_ACTIVE) + 1u);
            if (EF_U8(TRANSITION_ACTIVE) > 4u)
                EF_U8(TRANSITION_ACTIVE) = 4;
        }
        EF_U8(TRANSITION_SLOT) = slot;
        EF_U8(TRANSITION_RETURN) = 0;
        break;

    case 1:
        if (EF_U8(TRANSITION_RETURN) != 1u) {
            save_transition_913dc();
            step = TRANSITION_STEPS;
            moving = 1;
        } else if (step != 0) {
            step = (int16_t)(step - (int16_t)g_simulation_tick_step);
            if (!transition_blends_913dc() || step < 0)
                step = 0;
            EF_U16(TRANSITION_STEP) = (uint16_t)step;
            init_bounds_d0b68(0x0012dbecu);
            step = transition_step_913dc();
            EF_U16(TRANSITION_ANGLE) = (uint16_t)blend_913dc(EF_U32(0x0021434cu), step);
            update_scene_angle_second(0x0012dbecu, EF_U16(TRANSITION_ANGLE));
            step = transition_step_913dc();
            for (axis = 0; axis < 3u; ++axis)
                EF_U16(TRANSITION_OFFSET + axis * 2u) = (uint16_t)blend_913dc(EF_U32(saved_axis_913dc[axis]), step);
            moving = 1;
        }
        EF_U8(TRANSITION_ACTIVE) = moving != 0u;
        EF_U8(TRANSITION_SLOT) = slot;
        EF_U8(TRANSITION_RETURN) = 1;
        break;

    case 2:
        if (is_fixed_slot_913dc(slot))
            moving = EF_U8(TRANSITION_ACTIVE);
        else
            moving = EF_U8(TRANSITION_ACTIVE) != 0u;
        break;

    case 3:
        EF_U8(TRANSITION_ACTIVE) = 0;
        break;

    case 4:
        if (step == 0)
            break;
        EF_U8(TRANSITION_ACTIVE) = 0;
        EF_U16(TRANSITION_OFFSET + 4u) = 0;
        EF_U16(TRANSITION_OFFSET + 2u) = 0;
        EF_U16(TRANSITION_OFFSET) = 0;
        EF_U16(TRANSITION_STEP) = 0;
        EF_U16(TRANSITION_ANGLE) = 0;
        EF_U32(0x0021434cu) = 0;
        EF_U32(0x00214348u) = 0;
        EF_U32(0x00214354u) = 0;
        EF_U32(0x00214350u) = 0;
        init_bounds_d0b68(0x0012dbecu);
        EF_U8(TRANSITION_SLOT) = 0xff;
        EF_U8(TRANSITION_RETURN) = 1;
        step = transition_step_913dc();
        break;

    default:
        break;
    }

    EF_U16(TRANSITION_STEP) = (uint16_t)step;
    if (step != 0) {
        if (EF_U8(0x00214548u) == 0u) {
            unit = lookup_filtered_indexed_object(g_watched_unit);
            if (unit != 0u)
                run_page_text_9e508((int16_t)EF_U16(unit + 0x20u), 0x18u);
            EF_U8(0x00214548u) = 1;
        }
    } else if (EF_U8(0x00214548u) != 0u) {
        unit = lookup_filtered_indexed_object(g_watched_unit);
        if (unit != 0u)
            run_page_text_9e508((int16_t)EF_U16(unit + 0x20u), 0x19u);
        EF_U8(0x00214548u) = 0;
    }
    return moving;
}
