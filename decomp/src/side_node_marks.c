/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Side node marking during global node setup (0xb0f5c). Every side node
 * that is not done yet is checked against the 0x36-byte link records: a
 * complete record whose target node is known and whose source belongs to
 * the node's side marks the node done and, depending on the two sides,
 * flags the target's side in the node's two per-side tables. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Side nodes (list at *nodes, next link +4). */
#define NODE_NEXT        0x04u
#define NODE_SIDE        0x0bu  /* byte */
#define NODE_SIDE_VALUE  0x0cu  /* pointer to a byte per side */
#define NODE_SIDE_FLAG   0x10u  /* pointer to a byte per side */
#define NODE_STATE       0x2eu  /* byte */
#define NODE_DONE        2

/* Nodes found by their word +0x13 (find_node_by_word_cb5f8). */
#define FOUND_SIDE       0x0eu  /* byte */
#define ENTRY_SIDE       0x09u  /* byte of a list_nth entry, kind 3 */

/* Link records, 0x36 bytes each. */
#define RECORD_SIZE      0x36
#define RECORD_KIND      0x10u  /* word */
#define RECORD_ENTRY     0x12u  /* int16 list_nth index, kind 3 */
#define RECORD_SOURCE    0x1au  /* int16 source node key, kinds 0..2 */
#define RECORD_WORD_A    0x30u  /* int16, -1 unused */
#define RECORD_WORD_B    0x32u  /* int16, -1 unused */
#define RECORD_TARGET    0x34u  /* int16 target node key, -1 unused */
#define RECORD_UNUSED    (-1)

#define KIND_LAST_NODE   2
#define KIND_ENTRY       3

#define SIDE_FLAGGED     1u
#define SIDE_VALUE       0x9cu

static int16_t record_word(ef_addr32 record, uint32_t offset)
{
	return (int16_t)EF_U16(record + offset);
}

/* Whether SIDE takes notice of a target on side OTHER. Sides 4 and 5 and
 * unknown sides never do. */
static int side_marks_side(uint8_t side, uint8_t other)
{
	switch (side) {
	case 0:
		return other != 2 && other != 3;
	case 1:
		return other != 3;
	case 2:
		return other != 0 && other != 3;
	case 3:
		return other != 0 && other != 1 && other != 2;
	default:
		return 0;
	}
}

/* 0xcb800  size 0x181  Mark the side nodes at *NODES against the COUNT link
 * records at RECORDS; target and source nodes are looked up in the list
 * at TARGETS, kind 3 sources are entries of the list at ENTRIES. */
void mark_side_nodes_cb800(ef_addr32 nodes, ef_addr32 targets, ef_addr32 entries,
		ef_addr32 records, int32_t count)
{
	ef_addr32 node;
	/* Not reset per record or node: a record whose source cannot be
	 * checked keeps the previous verdict, as in the original. */
	int same_side = 0;

	for (node = EF_U32(nodes); node != 0; node = EF_U32(node + NODE_NEXT)) {
		int16_t i;

		if (EF_U8(node + NODE_STATE) == NODE_DONE)
			continue;
		for (i = 0; i < count; i++) {
			ef_addr32 record = records + (uint32_t)((int32_t)i * RECORD_SIZE);
			ef_addr32 target;
			uint16_t kind;
			uint8_t other;

			if (record_word(record, RECORD_WORD_A) == RECORD_UNUSED
					|| record_word(record, RECORD_WORD_B) == RECORD_UNUSED
					|| record_word(record, RECORD_TARGET) == RECORD_UNUSED)
				continue;
			target = find_node_by_word_cb5f8((uint16_t)record_word(record, RECORD_TARGET), targets);
			kind = EF_U16(record + RECORD_KIND);
			if (kind <= KIND_LAST_NODE) {
				ef_addr32 source = find_node_by_word_cb5f8((uint16_t)record_word(record, RECORD_SOURCE), targets);

				if (source != 0)
					same_side = EF_U8(source + FOUND_SIDE) == EF_U8(node + NODE_SIDE);
			} else if (kind == KIND_ENTRY) {
				ef_addr32 entry = list_nth(entries, (uint32_t)(int32_t)record_word(record, RECORD_ENTRY));

				same_side = EF_U8(entry + ENTRY_SIDE) == EF_U8(node + NODE_SIDE);
			}
			if (target == 0 || !same_side)
				continue;
			EF_U8(node + NODE_STATE) = NODE_DONE;
			other = EF_U8(target + FOUND_SIDE);
			if (side_marks_side(EF_U8(node + NODE_SIDE), other)) {
				EF_U8(EF_U32(node + NODE_SIDE_FLAG) + other) = SIDE_FLAGGED;
				EF_U8(EF_U32(node + NODE_SIDE_VALUE) + EF_U8(target + FOUND_SIDE)) = SIDE_VALUE;
			}
		}
	}
}
