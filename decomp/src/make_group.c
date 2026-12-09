/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* MakeGroup(): a ground group record and its member scene objects placed
 * in formation. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define REPORT_HOOK EF_U32(0x00132a74u)
#define UNKNOWN_FTYPE_TEXT 0x00183344u /* "MakeGroup() - Unknown ftype in formation %d %d" */
#define WORLD_LAYOUTS EF_U8(0x00125847u)
#define GROUP_SIZE 0x45u
#define MAX_MEMBERS 10

/* Formations: ten 7-byte offsets each (int16 x, y, z, then the type). */
#define FORMATION(f, i) (0x00125990u + (uint32_t)(int32_t)(f) * 0x46u + (uint32_t)(int32_t)(i) * 7u)
#define FTYPE_ABSOLUTE 0u /* from the group position */
#define FTYPE_TRAILING 1u /* from the previous member, sharing its height */

/* Site types of 0xa4 bytes. */
#define SITE(type) ((uint32_t)(type) * 0xa4u)
#define SITE_NAME(type) EF_U32(0x0012380cu + SITE(type))
#define SITE_SPACING(type) EF_U32(0x00123815u + SITE(type))
#define SITE_PARTS(type) EF_U8(0x00123819u + SITE(type))
#define SITE_PART(type, k) (0x0012381au + SITE(type) + (uint32_t)(k) * 0x1eu)

/* Group record fields. */
#define GR_ACTIVE 0x00u     /* byte */
#define GR_FLAG 0x01u       /* byte */
#define GR_PLACED 0x02u     /* byte */
#define GR_OWNER 0x03u      /* word */
#define GR_FLIGHT 0x05u     /* word */
#define GR_X 0x07u          /* dword, position >> 8 */
#define GR_Y 0x0bu
#define GR_Z 0x0fu
#define GR_SPAWNED 0x13u    /* byte */
#define GR_HEADING 0x14u    /* word */
#define GR_SLOT 0x16u       /* word */
#define GR_LINK 0x18u       /* dword */
#define GR_SITE 0x1cu       /* byte */
#define GR_SIDE 0x1du       /* word */
#define GR_KIND 0x1fu       /* word */
#define GR_FLIGHT2 0x23u    /* word */
#define GR_FORMATION 0x25u  /* byte */
#define GR_COUNT 0x26u      /* word */
#define GR_MEMBERS 0x28u    /* ten scene node words */
#define GR_TIMER 0x3cu      /* dword */
#define GR_DONE 0x44u       /* byte */

/* Member scene object fields. */
#define OB_X 0x00u          /* dword */
#define OB_Y 0x04u
#define OB_Z 0x08u
#define OB_SPEED 0x0cu      /* word */
#define OB_HEADING 0x0eu    /* word */
#define OB_TURN 0x10u       /* word */
#define OB_TIMER 0x12u      /* dword */
#define OB_STATE 0x1cu      /* dword */
#define OB_NAME 0x20u       /* word */
#define OB_TARGET 0x22u     /* word */
#define OB_DAMAGE 0x24u     /* word */
#define OB_HITS 0x26u       /* word */
#define OB_LINK 0x28u       /* dword */
#define OB_FLAGS 0x30u      /* byte */
#define OB_DATA 0x32u       /* word */
#define OB_GROUP 0x34u      /* dword */
#define OB_GROUP_INDEX 0x38u /* word */
#define OB_SITE 0x3au       /* byte */
#define OB_MEMBER 0x3bu     /* byte */
#define OB_FIRED 0x3cu      /* byte */
#define OB_SIDE 0x3eu       /* word */
#define OB_PARTS 0x48u      /* dword, 0x44-byte parts */
#define PART_SIZE 0x44u

static void zero16(ef_addr32 a)
{
	EF_U16(a) = 0;
}

static void zero32(ef_addr32 a)
{
	EF_U32(a) = 0;
}

#define PART(obj, k) (EF_U32((obj) + OB_PARTS) + (uint32_t)(k) * PART_SIZE)

/* Set up the parts (turrets, launchers) of OBJ from its site type. */
static void init_parts(ef_addr32 obj, uint8_t site)
{
	uint8_t k;
	uint32_t src;

	for (k = 0; k < SITE_PARTS(site); k++) {
		src = SITE_PART(site, k);
		EF_U8(PART(obj, k) + 0x19u) = EF_U8(src);
		EF_U16(PART(obj, k) + 0x1cu) = EF_U16(src + 0x01u);
		EF_U16(PART(obj, k) + 0x42u) = 0xffu;
		zero32(PART(obj, k) + 0x00u);
		zero32(PART(obj, k) + 0x04u);
		zero32(PART(obj, k) + 0x08u);
		zero16(PART(obj, k) + 0x0cu);
		zero16(PART(obj, k) + 0x0eu);
		zero16(PART(obj, k) + 0x10u);
		EF_U16(PART(obj, k) + 0x22u) = EF_U16(src + 0x03u);
		EF_U16(PART(obj, k) + 0x24u) = EF_U16(src + 0x05u);
		EF_U8(PART(obj, k) + 0x1bu) = EF_U8(src + 0x09u);
		EF_U16(PART(obj, k) + 0x26u) = EF_U16(src + 0x07u);
		EF_U32(PART(obj, k) + 0x28u) = EF_U32(src + 0x0au);
		EF_U32(PART(obj, k) + 0x2cu) = EF_U32(src + 0x0eu);
		EF_U32(PART(obj, k) + 0x30u) = EF_U32(src + 0x12u);
		zero16(PART(obj, k) + 0x34u);
		zero16(PART(obj, k) + 0x36u);
		zero16(PART(obj, k) + 0x38u);
		zero32(PART(obj, k) + 0x12u);
		EF_U8(PART(obj, k) + 0x16u) &= 0xfeu;
		EF_U8(PART(obj, k) + 0x1au) = 0;
		EF_U8(PART(obj, k) + 0x18u) = 0;
		zero32(PART(obj, k) + 0x1eu);
		EF_U32(PART(obj, k) + 0x3au) = EF_U32(src + 0x16u);
		EF_U32(PART(obj, k) + 0x3eu) = EF_U32(src + 0x1au);
	}
}

/* 0x37498, 1180 bytes (ret 0x24). MakeGroup(): take a group record
 * (0x3730c) at X, Y, Z (EAX, EDX, EBX) with HEADING (ECX) and fill it from
 * the stack arguments. Up to COUNT of its ten member slots get a scene
 * object, placed by the FORMATION offsets rotated by the heading: absolute
 * from the group position, or trailing the previous member; the height
 * climbs by the site type's spacing per member. Each member gets the site
 * type's parts and its DATA word (or its index). Returns the 0x3730c
 * result. */
uint32_t make_group_37498(int32_t x, int32_t y, int32_t z, uint32_t heading, int32_t slot, uint32_t formation,
                          uint32_t side, uint32_t kind, uint32_t count, uint32_t site, uint32_t data,
                          uint32_t flight, int32_t owner)
{
	int32_t m[9];
	uint32_t index;
	ef_addr32 group;
	ef_addr32 obj;
	ef_addr32 prev;
	ef_addr32 entry;
	int32_t fx;
	int32_t fy;
	int32_t fz;
	int32_t dx;
	int32_t dz;
	int16_t i;

	index = take_table_record_3730c();
	group = g_external_grid_base + (uint32_t)((int32_t)(int16_t)index * (int32_t)GROUP_SIZE);
	if (group == 0u)
		return index;
	EF_U8(group + GR_SPAWNED) = 1;
	EF_U16(group + GR_SLOT) = (uint16_t)slot;
	EF_U32(group + GR_LINK) = resolve_link_pointer((int16_t)slot, 0);
	EF_U16(group + GR_SIDE) = (uint16_t)side;
	EF_U16(group + GR_KIND) = (uint16_t)kind;
	EF_U16(group + GR_OWNER) = (uint16_t)owner;
	EF_U16(group + GR_FLIGHT) = (uint16_t)flight;
	zero32(group + GR_TIMER);
	EF_U8(group + GR_DONE) = 0;
	EF_U8(group + GR_FORMATION) = (uint8_t)formation;
	EF_U16(group + GR_COUNT) = (uint16_t)count;
	EF_U8(group + GR_SITE) = (uint8_t)site;
	EF_U8(group + GR_FLAG) = 0xffu;
	EF_U32(group + GR_X) = (uint32_t)(x >> 8);
	EF_U8(group + GR_PLACED) = 1;
	EF_U32(group + GR_Y) = (uint32_t)(y >> 8);
	EF_U8(group + GR_ACTIVE) = 1;
	EF_U32(group + GR_Z) = (uint32_t)(z >> 8);
	EF_U16(group + GR_HEADING) = (uint16_t)heading;
	EF_U16(group + GR_FLIGHT2) = (uint16_t)flight;
	init_bounds_d0b68((ef_addr32)(uintptr_t)m);
	update_scene_angle_first((ef_addr32)(uintptr_t)m, (uint16_t)-heading);

	prev = 0;
	for (i = 0; i < MAX_MEMBERS; i++) {
		if ((int16_t)count <= i) {
			EF_U16(group + GR_MEMBERS + (uint32_t)i * 2u) = 0;
			continue;
		}
		EF_U16(group + GR_MEMBERS + (uint32_t)i * 2u) = create_effect_record_8ff48();
		obj = lookup_scene_node(EF_S16(group + GR_MEMBERS + (uint32_t)i * 2u));
		if (obj == 0u)
			continue;
		if (WORLD_LAYOUTS != 0u)
			EF_U16(obj + OB_NAME) = (uint16_t)call_9de08_9ddfc(SITE_NAME((uint8_t)site));
		entry = FORMATION((int16_t)formation, i);
		EF_U16(obj + OB_GROUP_INDEX) = (uint16_t)index;
		zero32(obj + OB_STATE);
		fx = EF_S16(entry);
		fy = EF_S16(entry + 2u);
		fz = EF_S16(entry + 4u);
		dx = (fy * m[3] + m[0] * fx + m[6] * fz) >> 7;
		dz = (m[8] * fz + (fy * m[5] + fx * m[2])) >> 7;
		y += (int32_t)SITE_SPACING((uint8_t)site);
		if (EF_U8(entry + 6u) == FTYPE_ABSOLUTE || (EF_U8(entry + 6u) == FTYPE_TRAILING && prev == 0u)) {
			EF_U32(obj + OB_Y) = (uint32_t)y;
			EF_U32(obj + OB_X) = (uint32_t)(x + dx);
			EF_U32(obj + OB_Z) = (uint32_t)(z + dz);
		} else if (EF_U8(entry + 6u) == FTYPE_TRAILING) {
			EF_U32(obj + OB_X) = EF_U32(prev + OB_X) + (uint32_t)dx;
			EF_U32(obj + OB_Y) = EF_U32(prev + OB_Y);
			EF_U32(obj + OB_Z) = EF_U32(prev + OB_Z) + (uint32_t)dz;
		} else {
			guest_callptr3_x(REPORT_HOOK, UNKNOWN_FTYPE_TEXT, (uint32_t)(int32_t)(int16_t)formation,
			                 (uint32_t)(int32_t)i);
		}
		EF_U16(obj + OB_HEADING) = (uint16_t)heading;
		EF_U32(obj + OB_GROUP) = group;
		EF_U8(obj + OB_SITE) = (uint8_t)site;
		EF_U8(obj + OB_MEMBER) = (uint8_t)i;
		EF_U16(obj + OB_SIDE) = (uint16_t)side;
		zero16(obj + OB_SPEED);
		zero16(obj + OB_TURN);
		zero32(obj + OB_TIMER);
		zero16(obj + OB_DAMAGE);
		zero16(obj + OB_HITS);
		zero32(obj + OB_LINK);
		zero16(obj + OB_TARGET);
		EF_U8(obj + OB_FIRED) = 0;
		zero16(obj + 0x40u);
		zero16(obj + 0x42u);
		zero16(obj + 0x44u);
		EF_U8(obj + OB_FLAGS) &= 0xfcu;
		zero16(obj + 0x46u);
		EF_U32(obj + OB_PARTS) = alloc_zero_68_8ff20(SITE_PARTS((uint8_t)site));
		init_parts(obj, (uint8_t)site);
		if (data != 0u)
			EF_U16(obj + OB_DATA) = EF_U16(data + (uint32_t)((int32_t)i * 2));
		else
			EF_U16(obj + OB_DATA) = (uint16_t)i;
		prev = obj;
	}
	return index;
}
