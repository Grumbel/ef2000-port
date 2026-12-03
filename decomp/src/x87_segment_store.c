/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include <stddef.h>

#include "ef_abi.h"

void store_es_float(ef_addr32 destination);
void store_es_double(ef_addr32 destination);
#ifdef __WATCOMC__
#pragma aux store_es_float = "fst dword ptr es:[edi]" parm [edi] modify exact []
#pragma aux store_es_double = "fst qword ptr es:[edi]" parm [edi] modify exact []
#endif

/* 0x120a52, 14 bytes. Store the live x87 value without removing it. */
void store_x87_st0_via_es(uint32_t format, ef_addr32 destination)
{
    if (format & 4u)
        store_es_double(destination);
    else
        store_es_float(destination);
}

#ifdef __WATCOMC__
typedef struct EF_PACKED soft_x87_add_context {
    uint8_t environment[0x1c];
    uint8_t slots[8][10];
    uint8_t scratch[10];
    ef_addr32 resume;
} soft_x87_add_context;

EF_STATIC_ASSERT(soft_x87_slots_offset, offsetof(soft_x87_add_context, slots) == 0x1c);
EF_STATIC_ASSERT(soft_x87_scratch_offset, offsetof(soft_x87_add_context, scratch) == 0x6c);
EF_STATIC_ASSERT(soft_x87_resume_offset, offsetof(soft_x87_add_context, resume) == 0x76);

static uint64_t soft_x87_add_addresses(ef_addr32 context, uint32_t destination_offset,
                                      uint32_t source_offset);
#pragma aux soft_x87_add_addresses parm [eax] [edi] [esi] value [edx eax] \
    modify exact [eax edx]

static uint64_t soft_x87_add_addresses(ef_addr32 context, uint32_t destination_offset,
                                      uint32_t source_offset)
{
    ef_addr32 destination = context + offsetof(soft_x87_add_context, slots)
                           + destination_offset;
    ef_addr32 source = context + offsetof(soft_x87_add_context, slots) + source_offset;

    return ((uint64_t)source << 32) | destination;
}

static uint64_t soft_x87_add_scratch_addresses(ef_addr32 context, uint32_t destination_offset);
#pragma aux soft_x87_add_scratch_addresses parm [eax] [edi] value [edx eax] \
    modify exact [eax edx]

static uint64_t soft_x87_add_scratch_addresses(ef_addr32 context, uint32_t destination_offset)
{
    return soft_x87_add_addresses(context, destination_offset,
                                 offsetof(soft_x87_add_context, scratch)
                                 - offsetof(soft_x87_add_context, slots));
}

/* The address arguments in EDX:EAX feed the original record adder.
 * Its GPR and flag results flow directly into the precision continuation. */
#define SOFT_X87_ADD_AND_RESUME \
    "mov ebx,eax" "call combine_records_ef950" "jmp dword ptr ds:[ebp+76h]"

static void add_soft_x87_single_entry(void);
#pragma aux add_soft_x87_single_entry = \
    "mov eax,dword ptr es:[esi]" "lea edx,[ebp+6ch]" "call float_to_extended_f017a" \
    "pushfd" "mov eax,ebp" "call soft_x87_add_scratch_addresses" "popfd" \
    SOFT_X87_ADD_AND_RESUME parm [] modify exact [eax ebx edx]

/* 0xee589. Fetch a single operand through ES and widen it before adding. */
void add_soft_x87_single_ee589(void)
{
    add_soft_x87_single_entry();
}

static void add_soft_x87_stack_entry(void);
#pragma aux add_soft_x87_stack_entry = \
    "pushfd" "mov eax,ebp" "call soft_x87_add_addresses" "popfd" \
    SOFT_X87_ADD_AND_RESUME parm [] modify exact [eax ebx edx]

/* 0xeed92. Add two slots in the software x87 register stack. */
void add_soft_x87_stack_eed92(void)
{
    add_soft_x87_stack_entry();
}

#undef SOFT_X87_ADD_AND_RESUME
#endif
