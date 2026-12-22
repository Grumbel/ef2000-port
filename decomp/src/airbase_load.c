/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Loading an airbase: its runways, taxiways and apron points. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

#define AIRBASES EF_U32(0x001972e0u)
#define AIRBASE_LIMIT EF_S16(0x001972e4u)
#define AIRBASE_COUNT EF_U16(0x001972e6u)
#define AIRBASE_SIZE 0x22u

/* Nonzero when the airbase layouts come from the world data; otherwise
 * every airbase gets the default layout. */
#define WORLD_LAYOUTS EF_U8(0x00125847u)

/* The ground records, 0x45 bytes each, with their scene node. */
#define GROUND_RECORDS EF_U32(0x001a14f8u)
#define GROUND_RECORD_SIZE 0x45u
#define GROUND_NODE 0x28u /* word */
#define NODE_LAYOUT 0x20u /* word, the layout key */
#define NO_RECORD 0xff

/* The named layout values, looked up by the layout key. */
#define MSG_BASE_TOO_BIG 0x00180440u   /* "base_number is too big" */
#define NAME_NUM_RUNWAYS 0x00180458u   /* "NUM_RUNWAYS" */
#define NAME_RUNWAYS 0x00180464u       /* "RUNWAYS" */
#define NAME_NUM_TAXIWAYS 0x0018046cu  /* "NUM_TAXIWAYS" */
#define NAME_TAXIWAYS 0x0018047cu      /* "TAXIWAYS" */
#define MSG_BAD_DIRECTION 0x00180488u  /* "Airbase %d: Taxiway direction %d incorrect. ..." */
#define MSG_BAD_RUNWAY 0x001804c4u     /* "Airbase %d: Taxiway runway number %d invalid. ..." */
#define NAME_NUM_APRON 0x0018050cu     /* "NUM_APRON_POINTS" */
#define NAME_APRON 0x00180520u         /* "APRON_POINTS" */

#define PI_10 3.1415926536
#define ANGLE_UNIT (1.0 / 32768.0)
#define GRID_TO_METRES 2.4384

/* Airbase record fields. */
#define BASE_DATA 0x00u
#define BASE_ENTRY 0x04u
#define BASE_Y 0x08u       /* int32 */
#define BASE_X 0x0cu       /* int32 */
#define BASE_SIDE 0x10u    /* word */
#define BASE_OFF_PLANE 0x12u
#define BASE_RUNWAYS 0x13u /* byte counts */
#define BASE_TAXIWAYS 0x14u
#define BASE_APRON 0x15u
#define BASE_RUNWAY_LIST 0x16u /* dword pointers */
#define BASE_TAXIWAY_LIST 0x1au
#define BASE_APRON_LIST 0x1eu

/* A runway: 0x38 bytes, from 10 source bytes. */
#define RUNWAY_SIZE 0x38u
#define RUNWAY_SOURCE_SIZE 10u
#define RUNWAY_BASE_Y 0x00u
#define RUNWAY_BASE_X 0x04u
#define RUNWAY_Y 0x08u       /* int32, relative grid */
#define RUNWAY_X 0x0cu
#define RUNWAY_LENGTH 0x10u
#define RUNWAY_WIDTH 0x14u
#define RUNWAY_HEADING 0x18u /* double, radians */
#define RUNWAY_USER 0x20u    /* word */
#define RUNWAY_STATE 0x27u
#define RUNWAY_WORLD_X 0x28u /* double */
#define RUNWAY_WORLD_Y 0x30u /* double */
#define DEFAULT_RUNWAYS 2u
#define DEFAULT_LENGTH 1000
#define DEFAULT_WIDTH 20

/* A taxiway: 0x2a bytes (runway, direction, 20 path words) from 0x2c. */
#define TAXIWAY_SIZE 0x2au
#define TAXIWAY_SOURCE_SIZE 0x2cu
#define TAXIWAY_PATH_WORDS 20

/* An apron point: 0x19 bytes from 0x1c. */
#define APRON_SIZE 0x19u
#define APRON_SOURCE_SIZE 0x1cu
#define APRON_HEADING 0x04u /* double */
#define APRON_KIND 0x0cu
#define APRON_USER 0x0du    /* word */
#define APRON_SLOTS 0x0fu   /* 10 bytes */
#define APRON_SLOT_COUNT 10
#define DEFAULT_APRON 20u
#define DEFAULT_APRON_X 0x132
#define DEFAULT_APRON_STEP 10
#define DEFAULT_APRON_Y 0x1e8u
#define DEFAULT_APRON_HEADING 4.7123889804

#define UNUSED 0xffu

static double source_angle(ef_addr32 word)
{
	return (double)EF_S16(word) * PI_10 * ANGLE_UNIT;
}

/* The layout key of the airbase at X, Y: the plane cell, or for a base
 * off the plane the layout of the ground record's scene node there. */
static uint16_t layout_key(ef_addr32 base, int16_t x, int16_t y)
{
	uint16_t key;
	int16_t record;
	ef_addr32 node;

	key = (uint16_t)read_plane_cell(0, y, x);
	if (key != 0u) {
		EF_U8(base + BASE_OFF_PLANE) = 0;
		return key;
	}
	EF_U8(base + BASE_OFF_PLANE) = 1;
	record = (int16_t)find_record_at_cell_37b44(y, x);
	if (record == NO_RECORD)
		return key;
	node = lookup_scene_node(EF_S16(GROUND_RECORDS + (uint32_t)((int32_t)record * (int32_t)GROUND_RECORD_SIZE) +
	                             GROUND_NODE));
	if (node != 0u)
		key = EF_U16(node + NODE_LAYOUT);
	return key;
}

static void load_runways(ef_addr32 base, uint16_t key)
{
	ef_addr32 src;
	ef_addr32 runway;
	int32_t i;

	src = lookup_by_word_checked(NAME_NUM_RUNWAYS, key);
	EF_U8(base + BASE_RUNWAYS) = src != 0u ? EF_U8(src) : 0u;
	EF_U32(base + BASE_RUNWAY_LIST) = alloc_zero_product_7780(EF_U8(base + BASE_RUNWAYS), RUNWAY_SIZE);
	src = lookup_by_word_checked(NAME_RUNWAYS, key);
	if (src == 0u)
		return;
	for (i = 0; i < (int32_t)EF_U8(base + BASE_RUNWAYS); i++) {
		runway = EF_U32(base + BASE_RUNWAY_LIST) + (uint32_t)i * RUNWAY_SIZE;
		EF_S32(runway + RUNWAY_Y) = EF_S16(src);
		EF_S32(runway + RUNWAY_X) = EF_S16(src + 2u);
		EF_S32(runway + RUNWAY_LENGTH) = EF_S16(src + 4u);
		EF_S32(runway + RUNWAY_WIDTH) = EF_S16(src + 6u);
		F64(runway + RUNWAY_HEADING) = source_angle(src + 8u);
		EF_U16(runway + RUNWAY_USER) = UNUSED;
		EF_U8(runway + RUNWAY_STATE) = 0;
		src += RUNWAY_SOURCE_SIZE;
	}
}

static void load_taxiways(ef_addr32 base, uint16_t key)
{
	ef_addr32 list;
	ef_addr32 src;
	ef_addr32 taxiway;
	int32_t i;
	int8_t direction;
	int k;

	src = lookup_by_word_checked(NAME_NUM_TAXIWAYS, key);
	if (src != 0u)
		EF_U8(base + BASE_TAXIWAYS) = EF_U8(src);
	EF_U32(base + BASE_TAXIWAY_LIST) = alloc_zero_product_7780(EF_U8(base + BASE_TAXIWAYS), TAXIWAY_SIZE);
	list = lookup_by_word_checked(NAME_TAXIWAYS, key);
	if (list == 0u)
		return;
	for (i = 0; i < (int32_t)EF_U8(base + BASE_TAXIWAYS); i++) {
		src = list + (uint32_t)i * TAXIWAY_SOURCE_SIZE;
		taxiway = EF_U32(base + BASE_TAXIWAY_LIST) + (uint32_t)i * TAXIWAY_SIZE;
		EF_U8(taxiway) = EF_U8(src);
		EF_U8(taxiway + 1u) = EF_U8(src + 2u);
		/* ORIGINAL QUIRK: both messages print the airbase record address
		 * as the airbase number. */
		direction = (int8_t)EF_U8(EF_U32(base + BASE_TAXIWAY_LIST) + (uint32_t)i * TAXIWAY_SIZE + 1u);
		if (direction != 1 && direction != -1)
			guest_callptr3_x(g_gui_error_hook, MSG_BAD_DIRECTION, base, (uint32_t)(int32_t)EF_S16(src + 2u));
		if (EF_U8(base + BASE_RUNWAYS) <= EF_U8(EF_U32(base + BASE_TAXIWAY_LIST) + (uint32_t)i * TAXIWAY_SIZE))
			guest_callptr4c_x(g_gui_error_hook, MSG_BAD_RUNWAY, base, (uint32_t)(int32_t)EF_S16(src),
			                  EF_U8(base + BASE_RUNWAYS));
		for (k = 0; k < TAXIWAY_PATH_WORDS; k++)
			EF_U16(EF_U32(base + BASE_TAXIWAY_LIST) + (uint32_t)i * TAXIWAY_SIZE + 2u + (uint32_t)k * 2u) =
				EF_U16(list + (uint32_t)i * TAXIWAY_SOURCE_SIZE + 4u + (uint32_t)k * 2u);
	}
}

static void load_apron(ef_addr32 base, uint16_t key)
{
	ef_addr32 list;
	ef_addr32 src;
	ef_addr32 point;
	int32_t i;
	int k;

	src = lookup_by_word_checked(NAME_NUM_APRON, key);
	if (src != 0u)
		EF_U8(base + BASE_APRON) = EF_U8(src);
	EF_U32(base + BASE_APRON_LIST) = alloc_zero_product_7780(EF_U8(base + BASE_APRON), APRON_SIZE);
	list = lookup_by_word_checked(NAME_APRON, key);
	if (list == 0u)
		return;
	for (i = 0; i < (int32_t)EF_U8(base + BASE_APRON); i++) {
		src = list + (uint32_t)i * APRON_SOURCE_SIZE;
		point = EF_U32(base + BASE_APRON_LIST) + (uint32_t)i * APRON_SIZE;
		EF_U16(point) = EF_U16(src);
		EF_U16(point + 2u) = EF_U16(src + 2u);
		F64(point + APRON_HEADING) = source_angle(src + 4u);
		EF_U8(point + APRON_KIND) = EF_U8(src + 6u);
		EF_U16(point + APRON_USER) = UNUSED;
		for (k = 0; k < APRON_SLOT_COUNT; k++)
			EF_U8(point + APRON_SLOTS + (uint32_t)k) = EF_U8(src + 8u + (uint32_t)k * 2u);
	}
}

/* Without world layouts: two blank runways and a row of 20 apron points. */
static void load_default_layout(ef_addr32 base)
{
	ef_addr32 runway;
	ef_addr32 point;
	int32_t i;

	EF_U8(base + BASE_RUNWAYS) = DEFAULT_RUNWAYS;
	EF_U32(base + BASE_RUNWAY_LIST) = alloc_zero_product_7780(DEFAULT_RUNWAYS, RUNWAY_SIZE);
	for (i = 0; i < (int32_t)EF_U8(base + BASE_RUNWAYS); i++) {
		runway = EF_U32(base + BASE_RUNWAY_LIST) + (uint32_t)i * RUNWAY_SIZE;
		EF_U32(runway + RUNWAY_Y) = 0;
		EF_U32(runway + RUNWAY_X) = 0;
		EF_S32(runway + RUNWAY_LENGTH) = DEFAULT_LENGTH;
		EF_S32(runway + RUNWAY_WIDTH) = DEFAULT_WIDTH;
		EF_U32(runway + RUNWAY_HEADING) = 0;
		EF_U32(runway + RUNWAY_HEADING + 4u) = 0;
		EF_U16(runway + RUNWAY_USER) = UNUSED;
		EF_U8(runway + RUNWAY_STATE) = 0;
	}
	EF_U8(base + BASE_APRON) = DEFAULT_APRON;
	EF_U32(base + BASE_APRON_LIST) = alloc_zero_product_7780(DEFAULT_APRON, APRON_SIZE);
	for (i = 0; i < (int32_t)DEFAULT_APRON; i++) {
		point = EF_U32(base + BASE_APRON_LIST) + (uint32_t)i * APRON_SIZE;
		EF_U16(point) = (uint16_t)(DEFAULT_APRON_X + i * DEFAULT_APRON_STEP);
		EF_U16(point + 2u) = DEFAULT_APRON_Y;
		F64(point + APRON_HEADING) = DEFAULT_APRON_HEADING;
		EF_U16(point + APRON_USER) = UNUSED;
	}
}

/* 0x8748, 1401 bytes. Load airbase OWNER (BL) of SIDE (CX) from its world
 * DATA (EAX) at the grid position POS (EDX, x and y words): the record
 * gets the data, the matching 0x815b4 entry, position and side. With
 * world layouts the runways (10-byte sources; length, width and heading),
 * taxiways (runway and direction checked, 20 path words) and apron points
 * are read from the named values of the base's layout key; otherwise the
 * default layout is used. The runways then get their world position, and
 * the airbase count goes up. An OWNER at or over the limit is reported
 * but still loaded. */
void load_airbase_8748(ef_addr32 data, ef_addr32 pos, uint8_t owner, int16_t side)
{
	ef_addr32 base;
	ef_addr32 runway;
	uint16_t key;
	int32_t i;
	double world_x;

	if ((int16_t)owner >= AIRBASE_LIMIT)
		guest_callptr1_x(g_gui_error_hook, MSG_BASE_TOO_BIG);
	base = AIRBASES + (uint32_t)owner * AIRBASE_SIZE;
	EF_U32(base + BASE_DATA) = data;
	EF_U32(base + BASE_ENTRY) = find_entry_815b4(pos);
	EF_U16(base + BASE_SIDE) = (uint16_t)side;
	EF_S32(base + BASE_X) = EF_S16(pos);
	EF_S32(base + BASE_Y) = EF_S16(pos + 2u);

	if (WORLD_LAYOUTS != 0u) {
		key = layout_key(base, EF_S16(pos), EF_S16(pos + 2u));
		load_runways(base, key);
		load_taxiways(base, key);
		load_apron(base, key);
	} else {
		load_default_layout(base);
	}

	for (i = 0; i < (int32_t)EF_U8(base + BASE_RUNWAYS); i++) {
		runway = EF_U32(base + BASE_RUNWAY_LIST) + (uint32_t)i * RUNWAY_SIZE;
		world_x = word_to_scaled_b4230(EF_S16(base + BASE_X)) + (double)EF_S32(runway + RUNWAY_X) * GRID_TO_METRES;
		EF_U32(runway + RUNWAY_BASE_Y) = EF_U32(base + BASE_Y);
		EF_U32(runway + RUNWAY_BASE_X) = EF_U32(base + BASE_X);
		F64(runway + RUNWAY_WORLD_X) = world_x;
		F64(runway + RUNWAY_WORLD_Y) =
			word_to_scaled_b4230(EF_S16(base + BASE_Y)) + (double)EF_S32(runway + RUNWAY_Y) * GRID_TO_METRES;
	}
	AIRBASE_COUNT++;
}
