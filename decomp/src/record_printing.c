/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Records and lists printed as text. */

#include <stdarg.h>
#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xb1bb0, 70 bytes. printf to a handle (100..105): format into a 0x7c-byte buffer and write it (cdecl, variadic; all arguments on the stack). */
void print_to_handle_b1bb0(uint32_t handle, ef_addr32 fmt, ...)
{
    char buf[0x7c];
    va_list ap;
    uint32_t arg_cursor;
    uint32_t len;

    va_start(ap, fmt);
#ifdef EF_DECOMP_NATIVE
    (void)arg_cursor;
    ef_native_vsprintf(ef_guest_address(buf), fmt, ap);
#else
    arg_cursor = ef_guest_address(&ap[0]);
    format_to_buffer_e3022(ef_guest_address(buf), fmt,
                           ef_guest_address(&arg_cursor));
#endif
    len = strlen_ds(ef_guest_address(buf));
    write_handle_a7a1c(handle, len, ef_guest_address(buf));
    va_end(ap);
}

/* 0xb1c34, 77 bytes. Dump a numbered entry list: the format string, the entry count, then each entry (numbered from 0 in word +0x13) via 0xb1f80. */
void dump_entry_list_b1c34(ef_addr32 list_head, uint32_t handle, ef_addr32 fmt)
{
    int16_t count = (int16_t)list_count(list_head);
    ef_addr32 node;
    uint32_t number = 0;

    print_to_handle_b1bb0(handle, fmt);
    print_to_handle_b1bb0(handle, 0x0018de5cu, (int32_t)count);
    for (node = EF_U32(list_head); node != 0; node = EF_MOBILE(node)->next) {
        EF_MOBILE(node)->number = (uint16_t)number;
        guest_fn_b1f80_x(node, handle);
        number++;
    }
}

/* 0xb23bc, 226 bytes. Dump one 0x13-byte record to a handle: an index or fallback value, its kind name, an optional dword and six signed words. */
void dump_record_b23bc(ef_addr32 rec, int16_t index, uint32_t handle, int16_t fallback)
{
    uint32_t kind;
    uint32_t extra;

    if (index != -1)
        print_to_handle_b1bb0(handle, 0x0018e0ccu, EF_U32(0x00132bbcu + (uint32_t)(int32_t)index * 4u));
    else
        print_to_handle_b1bb0(handle, 0x0018e0d0u, (int32_t)fallback);
    kind = EF_PART(rec)->kind;
    if (kind == EF_TARGET_RESERVED_SITE)
        print_to_handle_b1bb0(handle, 0x0018e0d8u);
    else if (kind == EF_TARGET_DEFENCE_SITE)
        print_to_handle_b1bb0(handle, 0x0018e0f4u);
    else
        print_to_handle_b1bb0(handle, 0x0018e108u, EF_U32(0x00132fb4u + kind * 4u));
    print_to_handle_b1bb0(handle, 0x0018e114u);
    extra = EF_PART(rec)->name;
    if (extra != 0)
        print_to_handle_b1bb0(handle, 0x0018dee0u, extra);
    print_to_handle_b1bb0(handle, 0x0018e118u);
    print_to_handle_b1bb0(handle, 0x0018e11cu, (int32_t)EF_PART(rec)->x, (int32_t)EF_PART(rec)->y,
                          (int32_t)EF_PART(rec)->height, (int32_t)EF_PART(rec)->reserved_d,
                          (int32_t)EF_PART(rec)->reserved_f, (int32_t)(int16_t)EF_PART(rec)->heading);
}

/* 0xb2504, 89 bytes. Print a movement record with its kind name. */
void print_move_record_b2504(ef_addr32 rec, int16_t value, uint32_t handle)
{
    print_to_handle_b1bb0(handle, 0x0018e150u, (int32_t)value, EF_U32(rec), EF_U32(rec + 4u), EF_S32(rec + 0xau) >> 16,
                   EF_S32(rec + 6u) >> 16, EF_S32(rec + 8u) >> 16, EF_U32(0x00132c2cu + (uint32_t)EF_U8(rec + 0x18u) * 4u),
                   EF_S32(rec + 0xeu) >> 16, EF_S32(rec + 0x10u) >> 16, EF_S32(rec + 0x12u) >> 16);
}

/* 0xb2960, 71 bytes. Print a classified record with its class name. */
void print_class_record_b2960(ef_addr32 rec, uint32_t handle)
{
    print_to_handle_b1bb0(handle, 0x0018e278u, EF_U32(rec), EF_U32(rec + 4u), EF_S32(rec + 6u) >> 16, EF_S32(rec + 8u) >> 16,
                   EF_S32(rec + 0xau) >> 16, EF_S32(rec + 0xcu) >> 16,
                   EF_U32(0x00132cc4u + (uint32_t)EF_U8(rec + 0x10u) * 4u));
}

/* 0xb2a2c, 53 bytes. Print a plain coordinate record. */
void print_coordinate_record_b2a2c(ef_addr32 rec, uint32_t handle)
{
    print_to_handle_b1bb0(handle, 0x0018e2d0u, EF_U32(rec), EF_U32(rec + 4u), EF_U32(rec + 8u), EF_S32(rec + 0xau) >> 16,
                   EF_S32(rec + 0xcu) >> 16, EF_S32(rec + 0xeu) >> 16);
}

/* 0xb2e28, 59 bytes. Dump a point list: the format string, a value, then each entry via 0xb2e98. */
void dump_point_list_b2e28(uint32_t handle, ef_addr32 list_ptr, int16_t value, ef_addr32 fmt)
{
    ef_addr32 node = EF_U32(list_ptr);

    print_to_handle_b1bb0(handle, fmt);
    print_to_handle_b1bb0(handle, 0x0018e440u, (int32_t)value);
    for (; node != 0; node = EF_U32(node + 4u))
        guest_fn_b2e98_x(node, handle);
}

/* 0xb2f48, 238 bytes. Dump one group record: its id, type name, extent words and, when any member byte at +5 is not 0x64, the member bytes. */
void dump_group_b2f48(ef_addr32 group, uint32_t handle)
{
    int16_t i;
    int16_t differs = 0;

    for (i = 0; i < EF_AREA(group)->part_count; i++) {
        if (EF_AREA_PART(group, i)->health != 0x64)
            differs = 1;
    }
    if (differs != 0) {
        print_to_handle_b1bb0(handle, 0x0018e490u, EF_AREA(group)->name,
                              EF_U32(0x00132f5cu + (uint32_t)EF_AREA(group)->side * 4u),
                              (int32_t)EF_AREA(group)->supply, (int32_t)EF_AREA(group)->part_count,
                              (int32_t)EF_AREA(group)->part_count);
        for (i = 0; i < EF_AREA(group)->part_count; i++)
            print_to_handle_b1bb0(handle, 0x0018e4b0u,
                                  (uint32_t)EF_AREA_PART(group, i)->health);
        print_to_handle_b1bb0(handle, 0x0018e060u);
    } else {
        print_to_handle_b1bb0(handle, 0x0018e4b8u, EF_AREA(group)->name,
                              EF_U32(0x00132f5cu + (uint32_t)EF_AREA(group)->side * 4u),
                              (int32_t)EF_AREA(group)->supply, (int32_t)EF_AREA(group)->part_count,
                              (int32_t)EF_AREA(group)->part_count);
    }
}

/* 0xb3038, 73 bytes. Dump a group list: heading with a title, the entry count, then each group via 0xb2f48. */
void dump_group_list_b3038(ef_addr32 list_head, uint32_t handle, uint32_t title)
{
    int16_t count = (int16_t)list_count(list_head);
    ef_addr32 node;

    print_to_handle_b1bb0(handle, 0x0018e4dcu, title);
    print_to_handle_b1bb0(handle, 0x0018e4e4u, (int32_t)count);
    for (node = EF_U32(list_head); node != 0; node = EF_AREA(node)->next)
        dump_group_b2f48(node, handle);
}

/* 0xb3580, 96 bytes. Hex dump 0x640 bytes through the printf sink, 40 values per line. */
void dump_buffer_b3580(ef_addr32 buffer, uint32_t handle, uint32_t title)
{
    int16_t i = 0;

    print_to_handle_b1bb0(handle, 0x0018dee0u, title);
    while (i < 0x640) {
        if ((int32_t)i % 40 == 0 && i > 0)
            print_to_handle_b1bb0(handle, 0x0018e060u);
        print_to_handle_b1bb0(handle, 0x0018e66cu, (uint32_t)EF_U8(buffer + (uint32_t)(int32_t)i));
        i++;
    }
}

/* 0xb1bf8, 57 bytes. Print the two status lines (0x1264e2; 0x1a364c and 0x1a364b) to a handle. */
void print_status_lines_b1bf8(uint32_t handle)
{
    print_to_handle_b1bb0(handle, 0x0018de34u, (uint32_t)g_combat_skill_level);
    print_to_handle_b1bb0(handle, 0x0018de44u, (uint32_t)g_performance_display, (uint32_t)g_performance_value);
}

/* 0xb3374, 56 bytes. Format a message from the global at 0x197674, the argument and the latch value, and pass it to 0xcc744. */
uint32_t report_message_b3374(uint32_t value)
{
    uint8_t buf[0xc8];
    uint32_t latched = latch_and_forward_b33ac();
    guest_sprintf_a4342((uint32_t)(uintptr_t)buf, 0x0018e5d0u, g_campaign_session_time, value, latched);
    return alloc_checked_cc744((uint32_t)(uintptr_t)buf);
}

/* 0xb1b10, 123 bytes. Free the lists of the campaign: groups, nodes,
 * missions, records and the rest, and clear their head pointers. */
void free_campaign_lists(void)
{
    guest_fn_b1814(ef_guest_address(&g_campaign_groups), ef_guest_address(&g_campaign_groups.tail));
    guest_fn_b1974(ef_guest_address(&g_campaign_bases), ef_guest_address(&g_campaign_bases.tail));
    guest_fn_b18b8(ef_guest_address(&g_campaign_targets), ef_guest_address(&g_campaign_targets.tail));
    guest_fn_b19e4(ef_guest_address(&g_campaign_mobiles), ef_guest_address(&g_campaign_mobiles.tail));
    guest_fn_b1ae4(ef_guest_address(&g_campaign_navigation), ef_guest_address(&g_campaign_navigation.tail));
    guest_fn_b188c(ef_guest_address(&g_campaign_sides), ef_guest_address(&g_campaign_sides.tail));
    guest_fn_b1a10(0x001379bcu);
    guest_fn_b1a3c(0x001379c0u);
    guest_fn_f8f8();
    guest_fn_cbf00();
}

/* 0xb2e64, 50 bytes. Count the 9-byte entries (pointer +0x4a, count word
 * +0x48) whose byte +3 is nonzero. */
uint32_t count_active_entries(ef_addr32 record)
{
    uint32_t count = 0;
    int16_t i = 0;
    if (EF_BASE(record)->slot_count > 0) {
        do {
            if (EF_BASE_SLOT(record, i)->action != EF_ACTION_NONE)
                ++count;
            ++i;
        } while (i < EF_BASE(record)->slot_count);
    }
    return count;
}
