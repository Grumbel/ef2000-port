/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Placing the camera for the fly-by view (scene mode 0x28, 0x95020). */

#include "ef_abi.h"
#include "ef_mem.h"

#define VIEW_TARGET          EF_U32(0x002119e8u)  /* tracked position: x, y, z (24.8) */
#define SUBJECT_X            EF_S32(0x0021444cu)
#define SUBJECT_Y            EF_S32(0x00214448u)
#define SUBJECT_Z            EF_S32(0x00214450u)
#define EYE                  0x0021443cu          /* x, y, z */
#define FINE_X               EF_S32(0x00214370u)  /* 16.16 */
#define FINE_Y               EF_S32(0x0021436cu)
#define FINE_Z               EF_S32(0x00214374u)
#define VIEW_ANGLES          0x00127d3cu          /* heading, pitch, roll words */
#define PITCH_DOWN           0x2bc
#define VIEW_DISTANCE        EF_S32(0x001a5be4u)
#define VIEW_EVENT           0x22

#define TRAIL_MATRIX         0x00091210u          /* nine dwords */
#define VIEW_MATRIX          0x0012dbecu
#define WORK_MATRIX          0x0021439cu
#define TRAIL_ANGLE          0x200u
#define TRAIL_HEIGHT         EF_U16(0x0012dba0u)
#define TRAIL_HEIGHT_LOW     200
#define TRAIL_LOW_LIMIT      (-200)
#define TRAIL_HEIGHT_RAISE   500
#define TRAIL_OFFSET         0x0012dba8u          /* x, y, z (16.16) */
#define TRAIL_ANGLE_A        EF_U16(0x002144b6u)
#define TRAIL_ANGLE_B        EF_U16(0x002144b4u)

static void look_at_subject(void)
{
	uint16_t angles[4];
	int32_t subject[3];

	clear_scene_event_counters();
	angles[0] = EF_U16(VIEW_ANGLES);
	angles[1] = (uint16_t)(EF_U16(VIEW_ANGLES + 2u) - PITCH_DOWN);
	angles[2] = EF_U16(VIEW_ANGLES + 4u);
	EF_S32(EYE) = SUBJECT_X;
	EF_S32(EYE + 4u) = SUBJECT_Y;
	EF_S32(EYE + 8u) = SUBJECT_Z;
	offset_vector_by_angles_ceda0(EYE, (ef_addr32)(uintptr_t)angles,
	                              (uint32_t)(int32_t)(int16_t)(VIEW_DISTANCE >> 1));
	subject[0] = SUBJECT_X;
	subject[1] = SUBJECT_Y;
	subject[2] = SUBJECT_Z;
	direction_angles_dc91c((ef_addr32)(uintptr_t)angles, (ef_addr32)(uintptr_t)subject, EYE);
	record_scene_event(VIEW_EVENT);
	request_scene_refresh();
}

/* Move one trail offset halfway towards the matrix column value times
 * the height. */
static void ease_offset(uint32_t axis, int32_t column, int32_t height)
{
	int32_t old = EF_S32(TRAIL_OFFSET + 4u * axis);
	int32_t delta = (int32_t)((uint32_t)column * (uint32_t)height - (uint32_t)old);

	EF_S32(TRAIL_OFFSET + 4u * axis) = (int32_t)((uint32_t)old + (uint32_t)(delta / 2));
}

static void trail_target(void)
{
	int32_t matrix[9];
	ef_addr32 target = VIEW_TARGET;
	int32_t height;
	uint32_t k;

	for (k = 0; k < 9u; k++)
		matrix[k] = EF_S32(TRAIL_MATRIX + 4u * k);
	TRAIL_HEIGHT = TRAIL_HEIGHT_LOW;
	if (EF_S32(target + 4u) > TRAIL_LOW_LIMIT)
		TRAIL_HEIGHT = (uint16_t)(EF_U16(target + 4u) + TRAIL_HEIGHT_RAISE);
	transpose_matrix3_d099c(WORK_MATRIX, VIEW_MATRIX);
	update_scene_angle_first(WORK_MATRIX, TRAIL_ANGLE);
	transpose_matrix3_d099c(VIEW_MATRIX, WORK_MATRIX);
	for (k = 0; k < 9u; k++)
		EF_S32(WORK_MATRIX + 4u * k) = matrix[k];
	matrix_multiply_d08fc((uint32_t)(uintptr_t)matrix, WORK_MATRIX, VIEW_MATRIX);

	height = -(int32_t)(int16_t)TRAIL_HEIGHT;
	ease_offset(0, matrix[2], height);
	ease_offset(1, matrix[5], height);
	ease_offset(2, matrix[8], height);
	TRAIL_ANGLE_A = (uint16_t)angle_d13ac((ef_addr32)(uintptr_t)matrix);
	TRAIL_ANGLE_B = (uint16_t)forward_pair_d13dc((ef_addr32)(uintptr_t)matrix);

	target = VIEW_TARGET;
	SUBJECT_X = (EF_S32(target) >> 8) + (EF_S32(TRAIL_OFFSET) >> 16);
	SUBJECT_Y = (EF_S32(target + 4u) >> 8) + (EF_S32(TRAIL_OFFSET + 4u) >> 16);
	SUBJECT_Z = (EF_S32(target + 8u) >> 8) + (EF_S32(TRAIL_OFFSET + 8u) >> 16);
	FINE_X = (int32_t)((EF_U32(target) << 8) + EF_U32(TRAIL_OFFSET));
	FINE_Y = (int32_t)((EF_U32(target + 4u) << 8) + EF_U32(TRAIL_OFFSET + 4u));
	FINE_Z = (int32_t)((EF_U32(target + 8u) << 8) + EF_U32(TRAIL_OFFSET + 8u));
	if (!scene_metric_reaches_threshold(SUBJECT_X, SUBJECT_Y)) {
		SUBJECT_Y = scene_metric_remaining();
		FINE_Y = (int32_t)((uint32_t)SUBJECT_Y << 16);
	}
	request_scene_pair((int32_t)(int16_t)-TRAIL_ANGLE_A, 0);
	set_scene_angles((int16_t)-TRAIL_ANGLE_A, (int16_t)-TRAIL_ANGLE_B, 0);
	set_scene_input_triplet(FINE_X, FINE_Y, FINE_Z);
}

/* 0x95020, 728 bytes. Without a tracked position, place the eye at the
 * view distance from the subject at 0x21444c along the view angles
 * (pitched down) and turn it towards the subject. With one, ease the
 * trail offset towards the rotated trail matrix scaled by the trail
 * height, put the subject at the target plus that offset (kept above the
 * ground metric) and pass the trail angles and the fine position on. */
void update_flyby_view_95020(void)
{
	if (VIEW_TARGET == 0u)
		look_at_subject();
	else
		trail_target();
}
