/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#include <stdint.h>

/* 27-byte completion record. Bytes at +0x15 are left untouched. */
typedef struct EF_PACKED ef_completion_entry {
    uint8_t kind;                 /* +0x00 */
    uint16_t tag;                 /* +0x01 */
    uint16_t mark_a;              /* +0x03 */
    uint16_t mark_b;              /* +0x05 */
    uint16_t heading;             /* +0x07 */
    int32_t scaled_a;             /* +0x09 */
    int32_t scaled_b;             /* +0x0d */
    int32_t scaled_c;             /* +0x11 */
    uint8_t untouched[6];
} ef_completion_entry;

/* External-grid fields read by 0xd290. The row stride is 0x45. */
typedef struct EF_PACKED ef_external_completion_row {
    uint8_t unknown_00[7];
    int32_t raw_x;                /* +0x07 */
    int32_t raw_y;                /* +0x0b */
    int32_t raw_z;                /* +0x0f */
    uint8_t present;              /* +0x13 */
    uint8_t unknown_14[8];
    uint8_t command;              /* +0x1c */
    uint8_t unknown_1d[4];
    int16_t mark_a;               /* +0x21 */
    int16_t mark_b;               /* +0x23 */
} ef_external_completion_row;

EF_STATIC_ASSERT(ef_completion_entry_size, sizeof(ef_completion_entry) == 0x1b);
EF_STATIC_ASSERT(ef_completion_scaled_c_off, offsetof(ef_completion_entry, scaled_c) == 0x11);
EF_STATIC_ASSERT(ef_external_command_off, offsetof(ef_external_completion_row, command) == 0x1c);
EF_STATIC_ASSERT(ef_external_mark_a_off, offsetof(ef_external_completion_row, mark_a) == 0x21);

/* fistp the already-truncated height into entry->scaled_c (+0x11). */
static void store_completion_height(ef_completion_entry *entry, double height);
#pragma aux store_completion_height = \
    "fistp dword ptr 11H[eax]" \
    parm [eax] [8087] modify exact []
#ifdef EF_DECOMP_NATIVE
static void store_completion_height(ef_completion_entry *entry, double height)
{
    entry->scaled_c = (int32_t)__builtin_rint(height);
}
#endif

/* The hook is an indirect callee-cleanup call. push the text, call
 * through the pointer, and leave the stack to the callee. */
static void call_completion_error(ef_addr32 hook, ef_addr32 message);
#pragma aux call_completion_error = \
    "push edx" \
    "call dword ptr [eax]" \
    parm [eax] [edx] modify exact [eax ecx edx]
#ifdef EF_DECOMP_NATIVE
static void call_completion_error(ef_addr32 hook, ef_addr32 message)
{
    guest_callptr1_x(hook, message);
}
#endif

/* 0x0000d290  size 0x29f. No register inputs. EAX is the number of
 * 0x1b-byte completion records written. Index 0xff is skipped in both
 * tables. A clear slot word is the unsigned value 0xff. */
int32_t fill_completion_events_d290(void)
{
    int32_t count = 0;
    int32_t cursor = 0;
    int32_t index = 0;
    uint8_t *entries = (uint8_t *)ef_guest_memory_ptr(g_completion_entries);
    int32_t rows = g_unit_count;
    while (index < rows) {
        ef_world_grid_cell *cell;
        ef_completion_entry *entry;
        int slot;
        uint8_t vacant = 1;
        if (count > g_completion_entry_limit) {
            call_completion_error(g_gui_error_hook,
                                  ef_guest_address(g_too_many_completion_events));
        }
        cell = (ef_world_grid_cell *)((uint8_t *)ef_guest_memory_ptr(g_world_grid_base) +
                                      index * 0xca);
        for (slot = 0; slot < 6; ++slot) {
            const uint16_t *links = (const uint16_t *)((const uint8_t *)cell + 0x50);
            uint16_t link = links[slot];
            ef_addr32 object;
            if (link == 0xff) {
                continue;
            }
            object = lookup_filtered_indexed_object((int16_t)link);
            if (object != 0 && (((const uint8_t *)ef_guest_memory_ptr(object))[0x24] & 0x04) == 0) {
                vacant = 0;
            }
        }
        entry = (ef_completion_entry *)(entries + cursor);
        if (vacant) {
            entry->kind = 0;
        } else if (cell->current_mode == 0x0c) {
            entry->kind = 2;
        } else {
            entry->kind = 1;
        }
        entry->mark_a = (uint16_t)cell->adjacency_group;
        entry->mark_b = (uint16_t)cell->companion_mark;
        entry->scaled_a = (int16_t)double_to_scaled_b4250(cell->position_b);
        entry->scaled_b = (int16_t)double_to_scaled_b4250(cell->position_a);
        {
            store_completion_height(entry, truncate_9d72c(
                cell->position_c / g_completion_height_divisor));
        }
        entry->heading = cell->heading_entry;
        entry->tag = cell->activity_countdown;
        cursor += 0x1b;
        ++count;
        ++index;
        if (index == 0xff) {
            ++index;
        }
    }
    index = 0;
    rows = g_map_row_count;
    while (index < rows) {
        ef_external_completion_row *row;
        ef_completion_entry *entry;
        if (count > g_completion_entry_limit) {
            call_completion_error(g_gui_error_hook,
                                  ef_guest_address(g_too_many_completion_events));
        }
        row = (ef_external_completion_row *)((uint8_t *)ef_guest_memory_ptr(g_external_grid_base) +
                                             index * 0x45);
        if (command_code_is_group_1b(row->command) != 0) {
            int32_t scaled_x = row->raw_x >> 11;
            int32_t scaled_z = row->raw_z >> 11;
            entries = (uint8_t *)ef_guest_memory_ptr(g_completion_entries);
            entry = (ef_completion_entry *)(entries + cursor);
            entry->mark_a = (uint16_t)row->mark_a;
            entry->mark_b = (uint16_t)row->mark_b;
            if (scaled_x < 0) {
                scaled_x = 0;
            } else if (scaled_x > 0x18f) {
                scaled_x = 0x18f;
            }
            if (scaled_z < 0) {
                scaled_z = 0;
            } else if (scaled_z > 0x18f) {
                scaled_z = 0x18f;
            }
            entry->scaled_a = scaled_x;
            entry->scaled_b = scaled_z;
            entry->scaled_c = 0x190 - (row->raw_y >> 11);
            entry->tag = (uint16_t)node_position_386f8((int16_t)index);
            row = (ef_external_completion_row *)((uint8_t *)ef_guest_memory_ptr(g_external_grid_base) +
                                                 index * 0x45);
            entries = (uint8_t *)ef_guest_memory_ptr(g_completion_entries);
            entries[cursor] = (uint8_t)(row->present != 0);
            cursor += 0x1b;
            ++count;
        }
        ++index;
        if (index == 0xff) {
            ++index;
        }
    }
    g_completion_entry_count = (uint32_t)count;
    return count;
}
