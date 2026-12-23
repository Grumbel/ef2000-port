/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_guest_memory.h"

enum { PLANE_SLOT_SIZE = 10, PLANE_FORMATION_SIZE = 10 };

static int escort_slots(ef_addr32 grid, ef_addr32 group)
{
    return (int16_t)call_fba6c(grid, group) >= 3;
}

static uint8_t build_plane_slot(ef_addr32 slot, uint8_t kind, uint8_t selector,
                                uint8_t plane_class, uint8_t variant,
                                int count_divisor, ef_addr32 group)
{
    uint8_t count;

    EF_U16(slot) = 1u;
    EF_U8(slot + 9u) = kind;
    count = (uint8_t)select_slot_count_by_variant_fb1a0(
        selector, plane_class, variant, (uint32_t)count_divisor, group);
    EF_U8(slot + 3u) = count;
    EF_U8(slot + 2u) = count;
    EF_U32(slot + 4u) = alloc_plane_priority_fb87c(plane_class, selector, variant);
    return count;
}

ef_addr32 alloc_plane_formation_fbad8(ef_addr32 group, uint32_t variant_arg,
                                      ef_addr32 grid, ef_addr32 alternate_group,
                                      uint32_t type_arg)
{
    uint8_t variant = (uint8_t)variant_arg;
    uint8_t type = (uint8_t)type_arg;
    ef_addr32 result = guest_alloc_fmt_cc6c0(PLANE_FORMATION_SIZE, 0x001935e0u);
    uint8_t plane_class, main_kind, count = 0u;
    int primary, escorts = 0, reserve = 0, extra = 0;
    int16_t total;
    int i;
    ef_addr32 slots;

    switch (type) {
    case 21:
        plane_class = type;
        EF_U8(result + 1u) = plane_class;
        main_kind = 12u;
        primary = 1;
        escorts = escort_slots(grid, group);
        break;
    case 9:
    case 23:
        plane_class = type;
        EF_U8(result + 1u) = plane_class;
        main_kind = 11u;
        primary = variant == 0u ? 1 : (int16_t)half_active_entry_count_fab80(alternate_group);
        break;
    default:
        plane_class = scan_code_class_faa30(EF_AREA(group)->type);
        EF_U8(result + 1u) = plane_class;
        main_kind = 2u;
        primary = variant == 0u ? 1 : (int16_t)count_group_entries_faafc(group);
        escorts = escort_slots(grid, group);
        if (escorts == 0)
            reserve = (int16_t)has_active_entry_fabf0(group);
        break;
    }

    if (type == 21u || type == 9u || type == 23u || primary == 1) {
        if (variant == 0u) {
            extra = (type == 21u || type == 9u || type == 23u || g_network_player_count < 5u)
                ? (int)(step_generator_a45b3() & 1u) : 1;
        } else if (primary + reserve + escorts >= 4) {
            extra = 2;
        } else {
            extra = primary + reserve != 0;
        }
    }

    EF_U8(result) = variant;
    total = (int16_t)(primary + escorts + reserve + extra);
    slots = guest_alloc_fmt_cc6c0((uint32_t)(total * PLANE_SLOT_SIZE), 0x001935f8u);
    EF_U32(result + 6u) = slots;

    for (i = 0; i < primary; ++i) {
        count += build_plane_slot(slots + (uint32_t)(i * PLANE_SLOT_SIZE),
                                  main_kind, main_kind, plane_class, variant,
                                  primary, group);
    }
    for (i = primary; i < primary + reserve + escorts; ++i) {
        count += build_plane_slot(slots + (uint32_t)(i * PLANE_SLOT_SIZE),
                                  escorts != 0 ? 1u : 10u, 1u, plane_class,
                                  variant, reserve, group);
    }
    for (i = (int16_t)(primary + reserve + escorts); i < total; ++i) {
        count += build_plane_slot(slots + (uint32_t)(i * PLANE_SLOT_SIZE),
                                  0u, 0u, plane_class, variant, 0, group);
    }

    EF_U8(result + 2u) = count;
    EF_U8(result + 5u) = (uint8_t)total;
    EF_U8(result + 3u) = (uint8_t)total;
    return result;
}

/* 0xfc050, 57 bytes. Classify a kind into 1, 2 or 3. */
uint8_t classify_kind_fc050(uint8_t kind)
{
    if (kind == 0xd || kind == 0xe || kind == 0x19)
        return 3;
    if (kind >= 0xf && kind <= 0x11)
        return 2;
    return 1;
}

/* 0xfc08c, 93 bytes. Map a mode code (and a flag word) to a table index. */
uint32_t map_mode_fc08c(uint8_t mode, uint16_t flag)
{
    if (mode < 0x0d)
        return 3;
    if (mode <= 0x0e)
        return 9;
    if (mode == 0x0f)
        return flag == 0 ? 7 : 0;
    if (mode == 0x10)
        return flag == 0 ? 6 : 0;
    if (mode == 0x11)
        return flag == 0 ? 8 : 0;
    if (mode == 0x19)
        return 0;
    return 3;
}
