/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Fields and headers of the records of a page. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xa0e98, 16 bytes. Bit 4 of byte +0xa of the record from 0xb3f58. */
uint8_t record_flag_bit4(int16_t index)
{
    ef_addr32 record = lookup_id_b3f58((int32_t)index);
    return (uint8_t)((EF_U8(record + 0xau) >> 4) & 1u);
}

/* 0xa0ea8, 19 bytes. Words +2, +4, +6 of the 0xb3f58 record = DX, BX, CX. */
void set_record_words(int16_t index, uint16_t first, uint16_t second, uint16_t third)
{
    ef_addr32 record = lookup_id_b3f58((int32_t)index);
    EF_U16(record + 2u) = first;
    EF_U16(record + 4u) = second;
    EF_U16(record + 6u) = third;
}

/* 0xa17e8, 58 bytes. Value of the type byte (bits 2..7) if bit 1 is set, else -1. */
int32_t record_type_value_a17e8(int16_t id)
{
    ef_addr32 record = lookup_id_b3f58(id);
    ef_addr32 type = EF_U32(0x0040d200u + (uint32_t)EF_U16(record) * 4u);

    if ((EF_U8(type + 4u) & 2u) == 0)
        return -1;
    return (int32_t)((EF_U8(type + 4u) & 0xfcu) >> 2);
}

/* 0xa1824, 52 bytes. Copy the header fields of record id into dest. */
void copy_record_header_a1824(ef_addr32 destination, int16_t id)
{
    ef_addr32 record = lookup_id_b3f58(id);

    EF_U16(destination) = (uint16_t)(((uint8_t)(EF_U8(record + 0xau) * 2u)) >> 6);
    EF_U16(destination + 2u) = EF_U16(record + 2u);
    EF_U16(destination + 4u) = EF_U16(record + 4u);
    EF_U16(destination + 6u) = EF_U16(record + 6u);
}

/* 0xa1858, 17 bytes. Bits 5..6 of byte +0xa of the 0xb3f58 record. */
uint8_t record_flag_bits56(int16_t index)
{
    ef_addr32 record = lookup_id_b3f58((int32_t)index);
    return (uint8_t)((EF_U8(record + 0xau) >> 5) & 3u);
}

/* 0xa1a10, 47 bytes. Resolve the record's word +0 through the pointer table
 * at 0x40d200 and return that entry's +0xa plus 6 times its byte +9. */
ef_addr32 record_entry_address(int16_t index)
{
    ef_addr32 record = lookup_id_b3f58((int32_t)index);
    ef_addr32 entry = EF_U32(0x0040d200u + (uint32_t)EF_U16(record) * 4u);
    return entry + 0xau + (uint32_t)EF_U8(entry + 9u) * 6u;
}
