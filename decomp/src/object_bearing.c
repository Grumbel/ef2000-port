/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Bearing of a world point as seen from an object: the offset in world
   axes and in the object's own axes, two ranges and three angles, all
   left in globals for the callers (0x24480 and 0x24982). */

#include "ef_abi.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define OBJECT_POSITION   0x49u       /* three doubles */

#define WORLD_OFFSET      0x0019b248u /* three doubles: point - object */
#define LOCAL_OFFSET      0x0019b290u /* three doubles: in object axes */
#define LOCAL_X           (LOCAL_OFFSET + 0u)
#define LOCAL_Y           (LOCAL_OFFSET + 8u)
#define LOCAL_Z           (LOCAL_OFFSET + 16u)
#define RANGE_YZ          0x0019b2b0u /* double */
#define RANGE_XY          0x0019b2a8u /* double */
#define ANGLE_Y_NEG_Z     0x001f70e8u /* double: atan2(y, -z) */
#define ANGLE_NEG_Z_X     0x001f7008u /* double: atan2(-z, x) */
#define ANGLE_OFF_AXIS    0x001f7018u /* double: |atan2(range_yz, x)| */

#define OBJECT_TYPE       0xe9u       /* byte: aircraft type */
#define AIRCRAFT_TYPES    0x00128599u /* 0xe5-byte rows */
#define AIRCRAFT_TYPE_SIZE 0xe5u
#define TYPE_CONE_FORE    0x84u       /* double, degrees */
#define TYPE_CONE_AFT     0x8cu       /* double, degrees */
#define TYPE_CONE_SIDE    0x94u       /* double, degrees */

#define HALF_PI           0x00181ca0u /* double 1.5707963268 */
#define PI                0x00181ca8u /* double 3.1415926536 */
#define DEG_TO_RAD        0x00181cb0u /* double 0.01745329252 */

/* |trunc(D)| through the original helpers: an offset past the int32
   range converts to 0x80000000, whose absolute value reloads as a
   negative number and so never exceeds the limit. */
static double whole_magnitude(double d)
{
	return (double)(int32_t)abs_a28f2((int32_t)truncate_9d72c(d));
}

/* sqrt(A^2 + B^2) through the original helpers, with a negative sum
   clamped to 0 before the square root. */
static double range_of(double a, double b)
{
	double sum = square_double_b3fd0(a);

	sum = square_double_b3fd0(b) + sum;
	if (sum < 0.0)
		sum = 0.0;
	return guest_fn_a4470(sum);
}

/* 0x2461c, 381 bytes. AX object index, EDX the world point (three
   doubles). Does nothing when the object is not live. EAX and EDX are
   clobbered. */
void update_indexed_projection_globals(int16_t index, ef_addr32 point)
{
	ef_addr32 obj = lookup_indexed_object(index);

	if (obj == 0u)
		return;
	EF_F64(WORLD_OFFSET) = EF_F64(point) - EF_F64(obj + OBJECT_POSITION);
	EF_F64(WORLD_OFFSET + 8u) = EF_F64(point + 8u) - EF_F64(obj + OBJECT_POSITION + 8u);
	EF_F64(WORLD_OFFSET + 16u) = EF_F64(point + 16u) - EF_F64(obj + OBJECT_POSITION + 16u);
	mul_object_matrix_transpose_vector(WORLD_OFFSET, LOCAL_OFFSET, index);

	EF_F64(RANGE_YZ) = range_of(EF_F64(LOCAL_Y), EF_F64(LOCAL_Z));
	EF_F64(RANGE_XY) = range_of(EF_F64(LOCAL_X), EF_F64(LOCAL_Y));
	EF_F64(ANGLE_Y_NEG_Z) = atan2_b4620(EF_F64(LOCAL_Y), -EF_F64(LOCAL_Z));
	EF_F64(ANGLE_NEG_Z_X) = atan2_b4620(-EF_F64(LOCAL_Z), EF_F64(LOCAL_X));
	EF_F64(ANGLE_OFF_AXIS) = abs_double_b427c(atan2_b4620(EF_F64(RANGE_YZ), EF_F64(LOCAL_X)));
}

/* 0x24480, 409 bytes (ret 8). AX object index, EDX the world point,
   stack double LIMIT. Returns 1 when the point lies within LIMIT of
   object AX on each world axis and in the x/y plane, and within the
   object type's view cone around its -z axis; 0 otherwise or when the
   object is not live. The cone's half-angle blends the type's fore (or
   aft, behind the object) and side limits in degrees by the bearing off
   the object's x axis. The bearing globals of 0x2461c are always updated
   for a live object, even when a range test already failed. */
uint8_t test_indexed_spatial_overlap(int16_t index, ef_addr32 point, double limit)
{
	ef_addr32 obj = lookup_filtered_indexed_object(index);
	ef_addr32 type;
	uint8_t inside = 1;
	double elevation;
	double off_axis;
	double cone;

	if (obj == 0u)
		return 0;
	EF_F64(WORLD_OFFSET) = EF_F64(point) - EF_F64(obj + OBJECT_POSITION);
	EF_F64(WORLD_OFFSET + 8u) = EF_F64(point + 8u) - EF_F64(obj + OBJECT_POSITION + 8u);
	EF_F64(WORLD_OFFSET + 16u) = EF_F64(point + 16u) - EF_F64(obj + OBJECT_POSITION + 16u);
	if (whole_magnitude(EF_F64(WORLD_OFFSET)) > limit)
		inside = 0;
	else if (whole_magnitude(EF_F64(WORLD_OFFSET + 8u)) > limit)
		inside = 0;
	else if (whole_magnitude(EF_F64(WORLD_OFFSET + 16u)) > limit)
		inside = 0;
	else if (distance_2d_b415c(point, obj + OBJECT_POSITION) > limit)
		inside = 0;

	update_indexed_projection_globals(index, point);
	elevation = atan2_b4620(EF_F64(RANGE_XY), -EF_F64(LOCAL_Z));
	off_axis = EF_F64(ANGLE_OFF_AXIS);
	type = AIRCRAFT_TYPES + (uint32_t)EF_U8(obj + OBJECT_TYPE) * AIRCRAFT_TYPE_SIZE;
	if (off_axis >= EF_F64(HALF_PI))
		cone = guest_fn_b45a2(EF_F64(PI) - off_axis) * EF_F64(type + TYPE_CONE_AFT);
	else
		cone = guest_fn_b45a2(off_axis) * EF_F64(type + TYPE_CONE_FORE);
	cone = (guest_fn_b45ac(off_axis) * EF_F64(type + TYPE_CONE_SIDE) + cone) * EF_F64(DEG_TO_RAD);
	if (elevation > cone)
		inside = 0;
	return inside;
}
