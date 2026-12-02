/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Append one world-space sprite (an effect or the tracked view target)
   to the renderer's per-frame record arrays when it lies inside the view
   volume. The callers fill the call block at 0x15bddc..0x15be0c first. */

#include "ef_abi.h"
#include "ef_mem.h"

/* Call block. */
#define SPRITE_COLOUR     0x0015bddcu /* dword, low byte stored */
#define SPRITE_ID         0x0015bde0u /* dword, low word: 1-based shape id */
#define SPRITE_FRAME      0x0015bde4u /* dword, low byte stored */
#define SPRITE_X          0x0015bde8u /* dword, world units */
#define SPRITE_Y          0x0015bdecu
#define SPRITE_Z          0x0015bdf0u
#define SPRITE_MARGIN     0x0015be0cu /* dword, low word: view volume margin */

/* Camera: origin in the immediates of the original transform at 0xc4755
   (written by the camera code), 3x3 fixed-point matrix at 0x1590c0. */
#define CAMERA_ORIGIN_X   0x000c4756u
#define CAMERA_ORIGIN_Y   0x000c475cu
#define CAMERA_ORIGIN_Z   0x000c4762u
#define CAMERA_MATRIX     0x001590c0u

/* Renderer record arrays, indexed by the record count. */
#define RECORD_COUNT      0x00146e52u /* word */
#define RECORD_COLOUR     0x00148e58u /* bytes */
#define RECORD_FRAME      0x00149658u /* bytes */
#define RECORD_FLAGS_A    0x00149e58u /* bytes */
#define RECORD_FLAGS_B    0x0014a658u /* bytes */
#define RECORD_ID         0x0014ae58u /* words */
#define RECORD_DEPTH      0x0014fe58u /* words: |high word of camera z| */
#define RECORD_CAM_X      0x00150e58u /* dwords */
#define RECORD_CAM_Y      0x00152e58u /* dwords */
#define RECORD_CAM_Z      0x00154e58u /* dwords: high word only, see below */

#define SHAPE_SORT_BIAS   0x10u       /* word in the shape record */

/* The world point (X, Y, Z) in camera space, as the original 0xc474c:
   the coordinates move to 16.16, the camera origin is subtracted and
   each row of the matrix is applied with a 64-bit sum taken >> 25. */
static void to_camera_space(uint32_t x, uint32_t y, uint32_t z, int32_t out[3])
{
	int32_t v[3];
	int row;

	v[0] = (int32_t)((x << 16) - EF_U32(CAMERA_ORIGIN_X));
	v[1] = (int32_t)((y << 16) - EF_U32(CAMERA_ORIGIN_Y));
	v[2] = (int32_t)((z << 16) - EF_U32(CAMERA_ORIGIN_Z));
	for (row = 0; row < 3; row++) {
		ef_addr32 m = CAMERA_MATRIX + (uint32_t)row * 12u;
		int64_t sum = (int64_t)(int32_t)EF_U32(m) * v[0]
		            + (int64_t)(int32_t)EF_U32(m + 4u) * v[1]
		            + (int64_t)(int32_t)EF_U32(m + 8u) * v[2];

		out[row] = (int32_t)(uint32_t)((uint64_t)sum >> 25);
	}
}

/* 0x15be10, 179 bytes. Returns 1 when the sprite was recorded and queued,
   0 when it lies outside the view volume. The record count is not
   advanced here (the renderer queue 0xc41b0 does that). */
uint32_t append_projected_global_record(void)
{
	int32_t cam[3];
	uint32_t n;
	int16_t depth;
	uint16_t key;

	to_camera_space(EF_U32(SPRITE_X), EF_U32(SPRITE_Y), EF_U32(SPRITE_Z), cam);
	if (point_in_view_volume_ceb40(0u, 0u, 0u, 0u, (int32_t)(uint16_t)EF_U32(SPRITE_MARGIN),
	                               cam[2], cam[1], cam[0]) & 1u)
		return 0;

	n = EF_U16(RECORD_COUNT);
	EF_U8(RECORD_COLOUR + n) = (uint8_t)EF_U32(SPRITE_COLOUR);
	EF_U8(RECORD_FRAME + n) = (uint8_t)EF_U32(SPRITE_FRAME);
	EF_U8(RECORD_FLAGS_A + n) = 0;
	EF_U8(RECORD_FLAGS_B + n) = 0;
	EF_U16(RECORD_ID + n * 2u) = (uint16_t)EF_U32(SPRITE_ID);
	depth = (int16_t)((uint32_t)cam[2] >> 16);
	EF_U16(RECORD_DEPTH + n * 2u) = (uint16_t)(depth < 0 ? -depth : depth);
	EF_U32(RECORD_CAM_X + n * 4u) = (uint32_t)cam[0];
	EF_U32(RECORD_CAM_Y + n * 4u) = (uint32_t)cam[1];
	/* ORIGINAL QUIRK: the depth's absolute value is taken with CWD, which
	   overwrites the low word of camera z with the depth's sign before z
	   is stored, so only its high word survives. */
	EF_U32(RECORD_CAM_Z + n * 4u) = ((uint32_t)cam[2] & 0xffff0000u) | (depth < 0 ? 0xffffu : 0u);

	key = (uint16_t)((uint32_t)cam[2] >> 16);
	key = (uint16_t)(key + EF_U16(lookup_id_b3f58((int16_t)EF_U32(SPRITE_ID)) + SHAPE_SORT_BIAS));
	renderer_enqueue_c41b0(key);
	return 1;
}

/* 0x15c0c4, 38 bytes (ret 0x10). Stack arguments Z, Y, X (world units)
   and OUT: transform the point to camera space as above and project it
   with 0x15c071 into the two screen words at OUT. Returns 1, or 0 with
   0xffffffff stored when the depth is outside 16..20000. */
uint32_t project_fixedpoint_pair_from_stack(uint32_t z, uint32_t y, uint32_t x, ef_addr32 out)
{
	int32_t cam[3];

	to_camera_space(x, y, z, cam);
	return project_point_15c071((uint32_t)cam[2], cam[0], cam[1], out);
}
