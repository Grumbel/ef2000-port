/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EF_F64(a) (*(double *)ef_guest_memory_ptr((ef_addr32)(a)))

/* List entries. */
#define ENTRY_WEIGHT 0x27 /* double */

#define KIND_UNIT 0x31
#define TABLE_TAG 0x18f380u

/* The original tests the double's bits, so -0.0 counts as zero. */
static int is_nonzero(ef_addr32 value)
{
	return (EF_U32(value + 4u) & 0x7fffffffu) != 0 || EF_U32(value) != 0;
}

/* Weigh every unit entry of the list by the summed distances to the
   friendly unit entries (0xcc1ac) that are within their range (0xcbfa0),
   total the weights per group in a temporary table and finally store
   each unit's weight divided by its group total. The weight is cleared
   before that division, so every unit ends up with a zero (signed like
   the group total) weight; this is the original behaviour. */
void update_group_weights(ef_addr32 list_holder, ef_addr32 groups)
{
	ef_addr32 entry = EF_U32(list_holder);
	uint32_t size = (uint32_t)((int32_t)(int16_t)guest_fn_bc5d0_x(groups) << 3);
	ef_addr32 totals = guest_fn_cc6c0_x(size, TABLE_TAG);

	fill_bytes_b3fb0(totals, 0, size);

	for (; entry != 0; entry = EF_BASE(entry)->next) {
		ef_addr32 other;
		ef_addr32 total;

		EF_U32(entry + ENTRY_WEIGHT) = 0;
		EF_U32(entry + ENTRY_WEIGHT + 4u) = 0;
		for (other = EF_U32(list_holder); other != 0; other = EF_BASE(other)->next) {
			double distance;

			if ((uint16_t)group_flag_negative_cc1ac(EF_BASE(entry)->side, EF_BASE(other)->side, groups) == 0
			    || EF_BASE(entry)->type != KIND_UNIT || EF_BASE(other)->type != KIND_UNIT)
				continue;
			distance = int_distance_2d_f83d0((int32_t)EF_BASE(entry)->position.x, (int32_t)EF_BASE(other)->position.x,
			                                 (int32_t)EF_BASE(entry)->position.y, (int32_t)EF_BASE(other)->position.y);
			if ((double)(int16_t)default_range_cbfa0(other) >= distance)
				EF_BASE(entry)->weight = EF_BASE(entry)->weight + distance;
		}
		total = totals + (uint32_t)EF_BASE(entry)->side * 8u;
		EF_F64(total) = EF_BASE(entry)->weight + EF_F64(total);
	}

	for (entry = EF_U32(list_holder); entry != 0; entry = EF_BASE(entry)->next) {
		ef_addr32 total = totals + (uint32_t)EF_BASE(entry)->side * 8u;

		EF_U32(entry + ENTRY_WEIGHT) = 0;
		EF_U32(entry + ENTRY_WEIGHT + 4u) = 0;
		if (is_nonzero(total) && EF_BASE(entry)->type == KIND_UNIT) {
			EF_BASE(entry)->weight = EF_BASE(entry)->weight / EF_F64(total);
		} else if (EF_BASE(entry)->type == KIND_UNIT) {
			EF_U32(entry + ENTRY_WEIGHT) = 0;
			EF_U32(entry + ENTRY_WEIGHT + 4u) = 0;
		}
	}

	if (totals != 0)
		guest_fn_cc768(totals);
}

/* 0xcbf20, 126 bytes. Concatenate the data blocks (length at +9, bytes at *(+0xc)) of a record list into one new buffer; the first block's length is stored at out and defines the buffer size (length squared). */
ef_addr32 flatten_record_blocks_cbf20(ef_addr32 out, ef_addr32 list)
{
    ef_addr32 rec = EF_U32(list);
    int16_t size = (int16_t)EF_U16(rec + 9u);
    ef_addr32 buffer;
    int16_t offset = 0;

    EF_U16(out) = 0;
    EF_U16(out) = (uint16_t)size;
    buffer = guest_fn_cc6c0_z((uint32_t)((int32_t)size * (int32_t)size), 0x0018f354u, (uint32_t)(int32_t)size);
    while (rec != 0) {
        int16_t i = 0;

        if ((int16_t)EF_U16(rec + 9u) > 0) {
            do {
                EF_U8(buffer + (uint32_t)(int32_t)offset) = EF_U8(EF_U32(rec + 0xcu) + (uint32_t)(int32_t)i);
                i++;
                offset++;
            } while (i < (int16_t)EF_U16(rec + 9u));
        }
        rec = EF_U32(rec + 4u);
    }
    return buffer;
}
