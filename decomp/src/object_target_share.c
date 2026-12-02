/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* Object record fields. */
#define OBJECT_LEADER        0x43u  /* word: index of the leading object */
#define OBJECT_ASSIGNED      0x146u /* word: index of the assigned target */
#define OBJECT_THREAT        0x150u /* double: accumulated threat value */
#define OBJECT_KIND          0x16cu /* byte */
#define OBJECT_TARGET        0x158u /* word: current object's target index */
#define OBJECT_TARGET_SCORE  0x15au /* double: current object's target score */

#define KIND_FOLLOWER        3u
#define NO_TARGET            0xffu
#define THREAT_MARGIN        0x00181c98u /* double 0.2 */

/* 0x243ac, 211 bytes. Share the current object's target with object
   INDEX. Does nothing when INDEX is not a live object. When the current
   object's target fails check_current_object_relation, the current
   object's target is cleared (index 0xff, score 0) instead. Otherwise
   the object takes the current object's target when its own threat value
   plus 0.2 stays below the target's score; with a negative score a
   follower (kind 3) takes its leader's assigned target instead. Last, an
   object whose previously assigned target was not live takes the current
   object's target in any case. */
void update_indexed_object_relation(int16_t index)
{
	ef_addr32 obj = lookup_filtered_indexed_object(index);
	ef_addr32 assigned;
	ef_addr32 leader;

	if (obj == 0u)
		return;
	assigned = lookup_filtered_indexed_object(EF_S16(obj + OBJECT_ASSIGNED));
	if (!check_current_object_relation()) {
		EF_U16(g_current_object + OBJECT_TARGET) = NO_TARGET;
		EF_U32(g_current_object + OBJECT_TARGET_SCORE) = 0u;
		EF_U32(g_current_object + OBJECT_TARGET_SCORE + 4u) = 0u;
		return;
	}
	if (EF_F64(obj + OBJECT_THREAT) + EF_F64(THREAT_MARGIN) <
	    EF_F64(g_current_object + OBJECT_TARGET_SCORE)) {
		EF_U16(obj + OBJECT_ASSIGNED) = EF_U16(g_current_object + OBJECT_TARGET);
	} else if (EF_F64(g_current_object + OBJECT_TARGET_SCORE) < 0.0 &&
		   EF_U8(obj + OBJECT_KIND) == KIND_FOLLOWER) {
		leader = lookup_filtered_indexed_object(EF_S16(obj + OBJECT_LEADER));
		if (leader != 0u)
			EF_U16(obj + OBJECT_ASSIGNED) = EF_U16(leader + OBJECT_ASSIGNED);
	}
	if (assigned == 0u)
		EF_U16(obj + OBJECT_ASSIGNED) = EF_U16(g_current_object + OBJECT_TARGET);
}
