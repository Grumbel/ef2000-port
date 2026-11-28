/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Filling a record's match list from a source's entry table or its
 * target list (0xbdeec). */

#include "ef_abi.h"
#include "ef_mem.h"

/* Source record. */
#define SOURCE_POS_A         0x16u   /* dword */
#define SOURCE_POS_B         0x1au   /* dword */
#define SOURCE_ENTRY_COUNT   0x2au   /* int16 */
#define SOURCE_ENTRIES       0x2cu   /* pointer to 0x15-byte entries */

/* Source entry. */
#define ENTRY_SIZE           0x15u
#define ENTRY_CODE           0x00u
#define ENTRY_AVAILABLE      0x06u
#define ENTRY_USES           0x14u
#define CODE_NONE            0xffu
#define CODE_UNUSED          0xfeu

/* Destination record. */
#define DEST_COUNT           0x01u   /* byte: matches wanted */
#define DEST_KIND            0x02u
#define DEST_MATCHES         0x51u   /* pointer to COUNT entries */
#define DEST_SIDE            0x6du
#define DEST_TARGET          0x6eu   /* word */
#define DEST_TARGET_ITEM     0x70u   /* word */
#define DEST_EXTRA           0x74u   /* dword */

/* Target list node and item. */
#define NODE_NEXT            0x04u
#define NODE_KIND            0x09u
#define NODE_SIDE            0x0au
#define NODE_TARGET          0x10u   /* word */
#define NODE_ITEM_COUNT      0x12u
#define NODE_ITEMS           0x13u   /* pointer to 0x7c-byte items */
#define ITEM_SIZE            0x7cu
#define ITEM_KIND            0x00u
#define ITEM_POS_A           0x08u
#define ITEM_POS_B           0x0cu

#define KIND_TARGET          1u
#define KIND_ENTRIES_A       2u
#define KIND_ENTRIES_B       0x0au
#define TARGET_RESULT        6u
#define ALLOC_FAILED_TEXT    0x0018ec70u

#define WANTED(dest)         ((int16_t)EF_U8((dest) + DEST_COUNT))
#define ENTRY_COUNT(source)  EF_S16((source) + SOURCE_ENTRY_COUNT)

static ef_addr32 source_entry(ef_addr32 source, int16_t index)
{
	return EF_U32(source + SOURCE_ENTRIES) + (uint32_t)((int32_t)index * (int32_t)ENTRY_SIZE);
}

static int entry_usable(ef_addr32 entry)
{
	uint8_t code;

	if ((uint16_t)record_is_strong(entry) == 0u)
		return 0;
	code = EF_U8(entry + ENTRY_CODE);
	return code != CODE_NONE && code != CODE_UNUSED && EF_U8(entry + ENTRY_AVAILABLE) != 0u;
}

static void copy_entry(ef_addr32 to, ef_addr32 from)
{
	uint32_t k;

	for (k = 0; k < ENTRY_SIZE; k++)
		EF_U8(to + k) = EF_U8(from + k);
}

/* Fill the match list with WANTED entries, least used first: the first
 * usable entry with fewer than THRESHOLD uses (raising THRESHOLD after
 * each pass), then entries with the same mapped code. Only the first one
 * counts as a use. Returns the first entry's mapped code. */
static uint8_t collect_entries(ef_addr32 source, ef_addr32 dest)
{
	ef_addr32 matches, entry;
	int16_t index = 0, found, threshold = 1, j;
	uint8_t code = 0;

	matches = guest_fn_cc6c0_x((uint32_t)EF_U8(dest + DEST_COUNT) * ENTRY_SIZE, ALLOC_FAILED_TEXT);
	EF_U32(dest + DEST_MATCHES) = matches;
	for (found = 0; found == 0;) {
		entry = source_entry(source, index);
		if (entry_usable(entry) && (int16_t)EF_U8(entry + ENTRY_USES) < threshold) {
			copy_entry(EF_U32(dest + DEST_MATCHES), entry);
			EF_U8(entry + ENTRY_USES)++;
			code = map_code_ba0e4(EF_U8(EF_U32(dest + DEST_MATCHES)));
			found = 1;
		}
		if (++index == ENTRY_COUNT(source)) {
			threshold++;
			index = 0;
		}
	}

	while (WANTED(dest) > found) {
		if (index < ENTRY_COUNT(source)) {
			j = index;
			do {
				entry = source_entry(source, j);
				if (entry_usable(entry) && map_code_ba0e4(EF_U8(entry + ENTRY_CODE)) == code &&
				    (int16_t)EF_U8(entry + ENTRY_USES) < threshold) {
					copy_entry(EF_U32(dest + DEST_MATCHES) + (uint32_t)((int32_t)found * (int32_t)ENTRY_SIZE), entry);
					found++;
				}
			} while (++j < ENTRY_COUNT(source) && WANTED(dest) > found);
		}
		threshold++;
		index = 0;
	}
	return code;
}

/* Record the side and target of each target-list item at the source's
 * position whose kind pairs with the node's, scanning the list again until
 * WANTED items were seen. */
static void collect_target(ef_addr32 source, ef_addr32 dest, ef_addr32 list_head)
{
	ef_addr32 node, item;
	int16_t found = 0, i;

	while (WANTED(dest) > found) {
		for (node = EF_U32(list_head); node != 0u && WANTED(dest) > found; node = EF_U32(node + NODE_NEXT)) {
			for (i = 0; i < (int16_t)EF_U8(node + NODE_ITEM_COUNT); i++) {
				item = EF_U32(node + NODE_ITEMS) + (uint32_t)((int32_t)i * (int32_t)ITEM_SIZE);
				if (EF_U32(item + ITEM_POS_A) != EF_U32(source + SOURCE_POS_A) ||
				    EF_U32(item + ITEM_POS_B) != EF_U32(source + SOURCE_POS_B))
					continue;
				if ((uint16_t)pair_matches_cc7e8(EF_U8(node + NODE_KIND), EF_U8(item + ITEM_KIND)) == 0u &&
				    (uint16_t)pair_matches_cc81c(EF_U8(node + NODE_KIND), EF_U8(item + ITEM_KIND)) == 0u)
					continue;
				EF_U8(dest + DEST_SIDE) = EF_U8(node + NODE_SIDE);
				found++;
				EF_U16(dest + DEST_TARGET) = EF_U16(node + NODE_TARGET);
				EF_U16(dest + DEST_TARGET_ITEM) = (uint16_t)i;
			}
		}
	}
	EF_U32(dest + DEST_MATCHES) = 0;
	EF_U32(dest + DEST_EXTRA) = 0;
}

/* 0xbdeec, 780 bytes. Fill DEST's matches by its kind: kinds 2 and 10
 * take entries from SOURCE's table and return the first one's mapped code
 * (0xba0e4); kind 1 takes the side and target from the list at LIST_HEAD
 * and returns 6; other kinds return FALLBACK. Like the original, the
 * searches do not end until enough matches exist. */
uint8_t fill_matches_bdeec(ef_addr32 source, ef_addr32 dest, ef_addr32 list_head, uint8_t fallback)
{
	uint8_t kind = EF_U8(dest + DEST_KIND);

	if (kind == KIND_ENTRIES_A || kind == KIND_ENTRIES_B)
		return collect_entries(source, dest);
	if (kind == KIND_TARGET) {
		collect_target(source, dest, list_head);
		return TARGET_RESULT;
	}
	return fallback;
}
