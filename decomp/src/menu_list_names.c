/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */
#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

static void report_name_error(ef_addr32 message)
{
#ifdef __WATCOMC__
    typedef void (__cdecl *Reporter)(ef_addr32);
#else
    typedef void (*Reporter)(ef_addr32);
#endif
#ifdef EF_DECOMP_NATIVE
    guest_callptr1_x(g_gui_error_hook, message);
#else
    ((Reporter)(uintptr_t)g_gui_error_hook)(message);
#endif
}

/* 0xaa3dc, 176 bytes. Walk the linked list at 0x4191fc for as many entries as the signed word at 0x4194c4 says: copy each entry's name (+9) into the 21-byte slots at 0x419218, record its flag byte (+8) at 0x41948e+index, and for flagged entries allocate a 21-byte block (stored at 0x418708 + 4 * index) preset with the 5 bytes from 0x18d8e4, for unflagged ones store 0. Reports errors through 0x132a74 when the list ends early or an allocation fails. */
void load_list_names_aa3dc(void)
{
    uint32_t slot = 0x00419218u;
    uint32_t node = g_flow_list_head;
    uint32_t idx = 0u;
    while ((int32_t)g_parser_variable_count > (int32_t)idx) {
        uint32_t cell = 0x00418708u + idx * 4u;
        /* ORIGINAL BUG: a returning diagnostic does not stop null-node use. */
        if (node == 0u)
            report_name_error(0x0018d8a8u);
        copy_string_9d749(slot, node + 9u);
        if (EF_U8(node + 8u) == 0u) {
            EF_U32(cell) = 0u;
        } else {
            EF_U32(cell) = guest_fn_c3f70(0x15u);
            /* ORIGINAL BUG: a returning diagnostic leaves the null allocation. */
            if (EF_U32(cell) == 0u)
                report_name_error(0x0018d8c0u);
            EF_U32(EF_U32(cell)) = EF_U32(0x0018d8e4u);
            EF_U8(EF_U32(cell) + 4u) = EF_U8(0x0018d8e8u);
        }
        idx++;
        slot += 0x15u;
        EF_U8(0x0041948du + idx) = EF_U8(node + 8u);
        node = EF_U32(node);
    }
}

/* 0xca780, 85 bytes. Find a name in the table of 25-byte entries at 0x13727e. */
uint32_t find_name_index_ca780(ef_addr32 name)
{
    ef_addr32 entry = 0x0013727eu;
    uint32_t index = 0;

    if (EF_U8(name) == 0)
        return 0;
    for (;;) {
        if (guest_string_length(entry) == 0) {
            guest_report_parser_enum_error(0x0018f2ecu, name, 0);
            return 0;
        }
        if ((uint32_t)ascii_stricmp_9d524(name, entry) == 0)
            return index;
        entry += 0x19u;
        index++;
    }
}

/* 0xca7e0, 88 bytes. */
void rebuild_tables_ca7e0(void)
{
    uint32_t block;
    guest_fn_f8f8();
    purge_groups_cb9f4(ef_guest_address(&g_campaign_groups), ef_guest_address(&g_campaign_groups.tail),
        ef_guest_address(&g_campaign_bases), ef_guest_address(&g_campaign_sides),
                       g_completion_entries, (int32_t)g_completion_entry_count);
    guest_fn_ca874(ef_guest_address(&g_campaign_mobiles), ef_guest_address(&g_campaign_groups));
    block = g_campaign_node_scratch;
    if (block != 0)
        guest_fn_cc768(block);
    perturb_orientation_b0448();
}
