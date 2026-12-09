/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The geometry between an AI object and the object it flies against:
 * range, closing terms, aim point and heading demand. */

#include "ef_abi.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define RANGE EF_F64(0x001f7000u)
#define RANGE_COPY EF_F64(0x001f70a0u)
#define RANGE_WEIGHT EF_F64(0x001f7068u)
#define AIM_BEARING 0x001f7018u   /* double, set by 0x2461c */
#define HEADING_DEMAND 0x001f6ff8u /* double */
#define PITCH_DEMAND 0x001f7078u   /* double */
#define TURN_ANGLE EF_F64(0x001f7008u)
#define TURN_RATE EF_F64(0x001f7058u)
#define BANK_ANGLE EF_F64(0x001f70e8u)
#define TURN_TIME EF_F64(0x001f7188u)
#define FORMATION_POINT 0x001f7118u
#define SKILL_LEVEL EF_U8(0x001264e2u)

/* Projections of the source's axes onto the target's velocity
 * (0x19b278..88), set here; 0x19b290..a0 are set by 0x2461c. */
#define CLOSING_SPEED EF_F64(0x0019b278u)
#define CROSS_SPEED EF_F64(0x0019b280u)
#define VERTICAL_SPEED EF_F64(0x0019b288u)
#define AHEAD_DISTANCE EF_F64(0x0019b290u)
#define AIM_SCALE EF_F64(0x0019b298u)
#define AIM_SIDE EF_F64(0x0019b2a0u)
#define AXIS_OFFSET EF_F64(0x0019b2c8u)

/* Object record fields. */
#define OBJECT_POSITION 0x49u /* three doubles */
#define OBJECT_PITCH 0x81u
#define OBJECT_SPEED 0x91u
#define OBJECT_MATRIX 0xa1u   /* 3x3 doubles, row major */
#define OBJECT_TYPE 0xe9u
#define OBJECT_HEADING 0x148u /* double */
#define OBJECT_FORMATION 0x16cu
#define OBJECT_BEARING 0x1dcu /* double, degrees */

/* Per-type records of 0xe5 bytes; +0x128635 is the weapon reach. */
#define TYPE_REACH(type) EF_U8(0x00128635u + (uint32_t)(type) * 0xe5u)

#define M(object, index) EF_F64((object) + OBJECT_MATRIX + 8u * (index))

static void copy_f64(ef_addr32 to, ef_addr32 from)
{
	EF_U32(to) = EF_U32(from);
	EF_U32(to + 4u) = EF_U32(from + 4u);
}

/* 0x2479c, 1187 bytes. Set up the pursuit of TARGET (DX) by SOURCE (AX) in
 * MODE (BL): the range, its weight, the closing terms and an aim point that
 * is the target's position, its position predicted after the closing time
 * (mode 1 with the target ahead), pushed along its forward axis (mode 3) or
 * lowered for the vertical separation (other modes outside formation 1);
 * from it the aim bearing, the heading, turn and pitch demands and the
 * source's bearing in degrees. Returns 0 when either object is missing. */
uint8_t register_view_target_2479c(int32_t source, int32_t target, uint32_t mode)
{
	ef_addr32 src;
	ef_addr32 tgt;
	double aim[3];
	ef_addr32 aim_point;
	uint32_t old_heading[2];
	uint32_t old_bearing[2];
	double bearing;
	double side;
	double drop;
	double scale;

	src = lookup_indexed_object((int16_t)source);
	tgt = lookup_indexed_object((int16_t)target);
	if (src == 0u)
		return 0;
	if (tgt == 0u)
		return 0;
	aim_point = (ef_addr32)(uintptr_t)aim;
	copy_f64(aim_point, tgt + OBJECT_POSITION);
	copy_f64(aim_point + 8u, tgt + OBJECT_POSITION + 8u);
	copy_f64(aim_point + 16u, tgt + OBJECT_POSITION + 16u);
	old_heading[0] = EF_U32(src + OBJECT_HEADING);
	old_heading[1] = EF_U32(src + OBJECT_HEADING + 4u);

	RANGE = distance_2d_b415c(src + OBJECT_POSITION, aim_point);
	RANGE_COPY = RANGE;
	if (EF_U8(src + OBJECT_FORMATION) == 2u)
		RANGE_WEIGHT = (double)((10 - (int32_t)SKILL_LEVEL) / 30);
	else
		RANGE_WEIGHT = guest_fn_dcb96_x(-RANGE * 0.0025);
	test_indexed_spatial_overlap((int16_t)source, tgt + OBJECT_POSITION,
	                             (double)TYPE_REACH(EF_U8(src + OBJECT_TYPE)) * 1000.0);

	CLOSING_SPEED = (M(src, 0) * M(tgt, 0) + M(src, 6) * M(tgt, 6)) * EF_F64(tgt + OBJECT_SPEED) -
	                EF_F64(src + OBJECT_SPEED);
	CROSS_SPEED = (M(src, 1) * M(tgt, 0) + M(src, 4) * M(tgt, 3) + M(src, 7) * M(tgt, 6)) *
	              EF_F64(tgt + OBJECT_SPEED);
	VERTICAL_SPEED = (M(src, 2) * M(tgt, 0) + M(src, 5) * M(tgt, 3) + M(src, 8) * M(tgt, 6)) *
	                 EF_F64(tgt + OBJECT_SPEED);
	AXIS_OFFSET = axis_offset_6a760((uint32_t)(int32_t)(int16_t)source, (uint32_t)(int32_t)(int16_t)target);
	old_bearing[0] = EF_U32(AIM_BEARING);
	old_bearing[1] = EF_U32(AIM_BEARING + 4u);
	update_indexed_projection_globals((int16_t)source, tgt + OBJECT_POSITION);

	if ((uint8_t)mode == 1u && !(0.0 >= AHEAD_DISTANCE)) {
		predict_unit_position_72f68((int16_t)target,
		                            RANGE / (EF_F64(src + OBJECT_SPEED) + 1025.0 + AXIS_OFFSET - EF_F64(tgt + OBJECT_SPEED)),
		                            aim_point);
		update_indexed_projection_globals((int16_t)source, aim_point);
		old_bearing[0] = EF_U32(AIM_BEARING);
		old_bearing[1] = EF_U32(AIM_BEARING + 4u);
	} else if ((uint8_t)mode == 3u) {
		/* Push the aim point along the target's forward axis by the range,
		 * less the more the two objects already point the same way. */
		scale = 1.0 - (M(src, 0) * M(tgt, 0) + M(src, 3) * M(tgt, 3) + M(src, 6) * M(tgt, 6));
		aim[0] = M(tgt, 0) * RANGE * scale + aim[0];
		aim[1] = M(tgt, 3) * RANGE * scale + aim[1];
		aim[2] = RANGE * M(tgt, 6) * scale + aim[2];
		update_indexed_projection_globals((int16_t)source, aim_point);
	} else if (EF_U8(src + OBJECT_FORMATION) == 1u) {
		update_indexed_projection_globals((int16_t)source, FORMATION_POINT);
	} else if (!(0.0 >= AXIS_OFFSET)) {
		drop = guest_fn_dcb96_x(-RANGE * 0.0006666666666666666) * 1000.0 * AXIS_OFFSET * 0.01;
		aim[2] = aim[2] - guest_fn_b45ac(EF_F64(AIM_BEARING) * 0.5) * drop;
		update_indexed_projection_globals((int16_t)source, aim_point);
	}

	if (aim[2] > -1000.0)
		aim[2] = -1000.0;
	bearing = EF_F64(AIM_BEARING);
	EF_U32(AIM_BEARING) = old_bearing[0];
	EF_U32(AIM_BEARING + 4u) = old_bearing[1];
	EF_F64(HEADING_DEMAND) = bearing;

	if (abs_double_b427c(AIM_SIDE) > 0.01) {
		side = AIM_SCALE * VERTICAL_SPEED / guest_fn_b3fd0(AIM_SIDE) + CROSS_SPEED / -AIM_SIDE;
		EF_F64(PITCH_DEMAND) = guest_fn_b3fd0(guest_fn_b45a2(BANK_ANGLE)) * side - EF_F64(src + OBJECT_PITCH);
	} else {
		EF_U32(PITCH_DEMAND) = 0u;
		EF_U32(PITCH_DEMAND + 4u) = 0u;
	}
	if (TURN_ANGLE > 3.1415926536)
		TURN_ANGLE = TURN_ANGLE + -6.2831853072;
	if (!(TURN_ANGLE > -3.1415926536))
		TURN_ANGLE = TURN_ANGLE + 6.2831853072;
	EF_F64(HEADING_DEMAND) = wrap_angle_b42f0(EF_F64(HEADING_DEMAND));
	TURN_RATE = (EF_F64(HEADING_DEMAND) - *(double *)old_heading) / TURN_TIME;
	update_threat_value_24074((uint32_t)(int32_t)(int16_t)source, (uint32_t)(int32_t)(int16_t)target);
	EF_F64(src + OBJECT_BEARING) = EF_F64(AIM_BEARING) * 180.0 * 0.3183098861827565;
	return 1;
}
