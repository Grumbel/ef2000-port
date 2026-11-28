/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Reading a saved flow stream (0xaaa50): the strip and its nodes. */

#include "ef_abi.h"
#include "ef_mem.h"

typedef void (EF_CDECL *ef_flow_error)(ef_addr32, ...);
#define ERROR_HOOK           EF_U32(0x00132a74u)
#define REPORT_ERROR         ((ef_flow_error)(uintptr_t)ERROR_HOOK)

#define LIST_HEAD            EF_U32(0x004191fcu)
#define STRIP_HEAD           EF_U32(0x00419200u)
#define STRIP_COUNT          EF_U16(0x004194c2u)
#define CURRENT_STRIP        EF_U32(0x004191f8u)

#define LIST_RECORD_SIZE     0x1eu
#define STRIP_SIZE           0x19u
#define STRIP_FIRST_NODE     0x08u   /* dword */
#define STRIP_NODE_COUNT     0x0cu   /* word */
#define NODE_SIZE            0x0du
#define NODE_KIND            0x00u   /* byte */
#define NODE_PAYLOAD         0x09u   /* dword */
#define BLOCK_SIZE           0x18u
#define BLOCK_DATA_SIZE      0x12u   /* word */
#define BLOCK_DATA           0x14u   /* dword */

#define MSG_MANY_STRIPS      0x0018d8ecu  /* "PARSER ERROR: Sub-flow has more than 1 strip" */
#define MSG_ULTRA_BOX        0x0018d91cu  /* "Found an Ultra box!" */
#define KIND_ULTRA_BOX       14u

static ef_addr32 read_block(uint32_t size, uint32_t handle)
{
	ef_addr32 block = state_allocate_a7bbc(size);

	guest_fn_9cde8(block, size, handle);
	return block;
}

/* A 0x18-byte block followed by its variable-length data. */
static ef_addr32 read_data_block(uint32_t handle)
{
	ef_addr32 block = read_block(BLOCK_SIZE, handle);
	uint32_t size = EF_U16(block + BLOCK_DATA_SIZE);

	EF_U32(block + BLOCK_DATA) = state_allocate_a7bbc(size);
	guest_fn_9cde8(EF_U32(block + BLOCK_DATA), size, handle);
	return block;
}

/* Payload size of a node kind, 0 for kinds without one. */
static uint32_t payload_size(uint8_t kind)
{
	switch (kind) {
	case 0: return 0x17u;
	case 1: return 0x12u;
	case 2: return 9u;
	case 3: return 0x11u;
	case 5: case 8: case 13: return 0x52u;
	case 6: return 0x5bu;
	case 9: return 0xbu;
	case 10: return 9u;
	case 11: return 4u;
	case 15: return 0xeu;
	default: return 0u;
	}
}

static void read_node(uint32_t handle)
{
	ef_addr32 node = read_block(NODE_SIZE, handle);
	uint8_t kind = EF_U8(node + NODE_KIND);
	uint32_t size = payload_size(kind);
	ef_addr32 payload;

	if (kind == KIND_ULTRA_BOX)
		REPORT_ERROR(MSG_ULTRA_BOX);
	if (size != 0u) {
		payload = state_allocate_a7bbc(size);
		EF_U32(node + NODE_PAYLOAD) = payload;
		guest_fn_9cde8(payload, size, handle);
		if (kind == 0 && EF_U8(payload + 0x11u) != 0u)
			EF_U32(payload + 0x13u) = read_data_block(handle);
		else if (kind == 1 && EF_U8(payload + 0xdu) != 0u)
			EF_U32(payload + 0xeu) = read_data_block(handle);
		else if (kind == 2)
			EF_U32(payload + 5u) = read_data_block(handle);
	}
	append_child_aa228(node);
}

/* 0xaaa50, 810 bytes. Read the flow stream from HANDLE: skip the list
 * records, then read the strips (only one is expected) with their nodes,
 * each node's payload by kind and the data blocks of kinds 0-2. Records
 * come from the 0x4191c4 arena. Counters compare signed 16-bit progress
 * against unsigned counts, as in the original. */
void load_flow_stream_aaa50(uint32_t handle)
{
	uint16_t list_count, strip_count, node_count;
	uint16_t i, j;
	ef_addr32 strip;

	LIST_HEAD = 0;
	guest_fn_9cde8((ef_addr32)(uintptr_t)&list_count, 2u, handle);
	seek_context_9cee8((uint32_t)list_count * LIST_RECORD_SIZE, handle);
	STRIP_HEAD = 0;
	STRIP_COUNT = 0;
	guest_fn_9cde8((ef_addr32)(uintptr_t)&strip_count, 2u, handle);
	if (strip_count > 1u)
		REPORT_ERROR(MSG_MANY_STRIPS);
	for (i = 0; (int32_t)(int16_t)i < (int32_t)strip_count; ++i) {
		strip = read_block(STRIP_SIZE, handle);
		EF_U32(strip) = 0;
		EF_U32(strip + 4u) = 0;
		CURRENT_STRIP = strip;
		node_count = EF_U16(strip + STRIP_NODE_COUNT);
		EF_U32(strip + STRIP_FIRST_NODE) = 0;
		EF_U16(strip + STRIP_NODE_COUNT) = 0;
		append_node_aa270(strip);
		for (j = 0; (int32_t)(int16_t)j < (int32_t)node_count; ++j)
			read_node(handle);
	}
}
