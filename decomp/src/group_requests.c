/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Creating request missions for the group nodes of one index
 * (0xc1210). */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define GROUP_LIST_A         0x00137958u
#define GROUP_LIST_B         0x0013795cu
#define GROUP_LIST           0x00137980u
#define NODE_CELL_X          0x11u  /* word */
#define NODE_CELL_Y          0x15u  /* word */
#define NODE_POS_A           0x11u  /* dword */
#define NODE_POS_B           0x15u  /* dword */
#define NODE_KIND            0x0cu  /* byte */
#define NODE_KIND_REQUEST    0x31u
#define NODE_ACTIVE          0x50u  /* word */
#define SLOT_KIND            0x19u
#define SLOT_COUNT           0x05u  /* byte */
#define SLOT_ENTRIES         0x06u  /* pointer to 10-byte entries */
#define ENTRY_SIZE           10u
#define ENTRY_USED           0x00u  /* word */
#define ENTRY_WEIGHT         0x03u  /* byte */
#define CELL_CAPACITY        0x30

/* 0xc1210, 550 bytes. Walk the group nodes of INDEX, from the first one
 * (0xb4aec) through children (indices 0, 2, 5) or siblings (1, 3, 4).
 * While the weight placed so far stays below the free capacity of the
 * first node's cell, every reactivatable request node with a slot record
 * gets an owner (0xbdd64) and a request mission (0xbe59c), whose result
 * becomes the new value; the slot's used entries add their weights. A
 * node equal to the last owner is skipped. Returns the value. */
uint16_t create_group_requests_c1210(int16_t value, uint8_t index, ef_addr32 records, ef_addr32 list,
                                     uint32_t p0, uint32_t p1, uint32_t p2, uint32_t p3, uint32_t p4, uint32_t p5)
{
	ef_addr32 node, owner = 0;
	int16_t cells = 0, placed = 0;

	node = find_group_node_b4aec(GROUP_LIST_A, GROUP_LIST_B, index, GROUP_LIST);
	if (node != 0u)
		cells = (int16_t)count_records_at_cell_bfb2c(EF_S16(node + NODE_CELL_X), EF_S16(node + NODE_CELL_Y), p4);

	while (node != 0u) {
		int32_t room = CELL_CAPACITY - cells;

		if (room < 0)
			room = 0;
		if (placed >= room)
			break;

		if (EF_U8(node + NODE_KIND) == NODE_KIND_REQUEST && (int16_t)can_reactivate_c117c(node, p4, list) != 0 &&
		    EF_U16(node + NODE_ACTIVE) != 0u) {
			ef_addr32 slot = create_slot_record_fc0ec(index, SLOT_KIND);

			if (slot != 0u) {
				ef_addr32 target;

				owner = guest_fn_bdd64_x(slot, p0, p1, EF_U32(node + NODE_POS_A), EF_U32(node + NODE_POS_B),
				                         (uint32_t)(int32_t)value, p4, list, p2);
				target = find_node_by_record_a(node, records);
				if (owner != 0u) {
					uint16_t i;

					value = (int16_t)create_request_mission_be59c(slot, target, 0, owner, (uint32_t)(int32_t)value, 0, 1,
					                                              p2, p3, p5, p4, p0, p1, 0, list);
					for (i = 0; (int16_t)i < (int16_t)EF_U8(slot + SLOT_COUNT); i++) {
						ef_addr32 entry = EF_U32(slot + SLOT_ENTRIES) + (uint32_t)(int32_t)(int16_t)i * ENTRY_SIZE;

						if (EF_U16(entry + ENTRY_USED) != 0u)
							placed = (int16_t)(placed + EF_U8(entry + ENTRY_WEIGHT));
					}
				}
				free_entry_array_b16c0(slot);
			}
		}

		switch (index) {
		case 0:
		case 2:
		case 5:
			node = find_child_b4cdc(node, index, p0, list);
			if (node != 0u && node == owner)
				node = find_child_b4cdc(node, index, p0, list);
			break;
		case 1:
		case 3:
		case 4:
			node = find_sibling_b4d38(node, index, p0, list);
			if (node != 0u && node == owner)
				node = find_sibling_b4d38(node, index, p0, list);
			break;
		default:
			break;
		}
	}
	return (uint16_t)value;
}
