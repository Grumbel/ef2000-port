/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"
#include "ef_structs/object_relation.h"

enum {
    RADIO_END = 0xff,
    RADIO_ROWS = 12,
    RADIO_TIMEOUT = 220
};

static const ef_world_grid_cell *radio_group(int16_t index)
{
    return ef_guest_memory_ptr(g_world_grid_base +
                               (int32_t)index * (int32_t)sizeof(ef_world_grid_cell));
}

static int16_t group_leader(const ef_world_grid_cell *group)
{
    return (int16_t)(group->indexed_object_packed >> 16);
}

static int can_start_attack_run(const ef_world_grid_cell *group)
{
    const ef_grid_clock_point *points;

    if (group->current_mode == 6)
        return 0;
    switch (group->detail_mode) {
    case 1:
        if (group->current_mode == 5)
            return 0;
        points = ef_guest_memory_ptr(group->clock_base);
        return points[group->activity_countdown].kind == 5;
    case 6:
    case 7:
        return 1;
    case 11:
        return (group->row_link_packed >> 16) != 0xff && group->link_pending_marker == 1;
    default:
        return 0;
    }
}

/* 0x47c20, 592 bytes. Test the phrase's role restriction first. Only the
 * role checks treat group 255 as absent. The command tests still index it. */
uint8_t radio_command_available(int16_t code)
{
    const ef_world_grid_cell *group = radio_group(g_active_grid_index);
    int leader = g_active_grid_index != 0xff &&
                 (uint16_t)group_leader(group) == g_watched_unit;
    uint8_t role = g_radio_phrases[code].required_role;

    if (role == 1 && !leader)
        return 0;
    if (role == 2 && !leader &&
        (g_active_grid_index == 0xff || group->second_pair_leader != g_watched_unit))
        return 0;

    switch (code) {
    case 4:    return group->current_mode == 2;
    case 0x0e: return group->current_mode != 2;
    case 0x1b: return (uint16_t)group_leader(group) != g_watched_unit;
    case 0x60: return can_start_attack_run(group);
    default:   return 1;
    }
}

/* 0x47e70, 113 bytes. Compact the available commands so the digits always
 * correspond to visible rows. The HUD chooses the initial highlight. */
void build_radio_menu(void)
{
    const uint8_t *codes = ef_guest_memory_ptr(g_radio_menu);
    unsigned i, row = 0;

    for (i = 0; i < RADIO_ROWS && codes[i] != RADIO_END; ++i) {
        if (radio_command_available(codes[i]))
            g_radio_menu_items[row++] = codes[i];
    }
    while (row < RADIO_ROWS)
        g_radio_menu_items[row++] = RADIO_END;
    g_radio_menu_cursor = RADIO_END;
}

/* 0x47f2c, 28 bytes. Both the first key and submenu changes restart the timer. */
void open_radio_menu(void)
{
    g_radio_menu_open = 1;
    g_radio_menu_ticks = RADIO_TIMEOUT;
    build_radio_menu();
}

/* 0x48a1c, 202 bytes. Choose the break direction from the lateral component
 * of the wingman's position relative to its target, in wingman axes. */
void order_wingman_break(int16_t sender, int16_t wingman)
{
    ef_addr32 unit = lookup_filtered_indexed_object(wingman);
    const ef_object_relation_fields *object;
    ef_addr32 target;
    double delta[3], local[3];

    if (!unit)
        return;
    object = ef_guest_memory_ptr(unit);
    if (object->state != 2)
        return;
    if (object->target_position) {
        const int32_t *position = ef_guest_memory_ptr(object->target_position);
        unsigned i;

        /* The fixed-point record stores the axes in Y, Z, X order. */
        for (i = 0; i < 3; ++i)
            delta[i] = (double)((long double)position[(i + 2) % 3] *
                                g_radio_target_scale * g_radio_target_fraction);
        target = ef_guest_address(delta);
    } else {
        ef_addr32 other = lookup_filtered_indexed_object((int16_t)object->pending_slot);
        if (!other)
            return;
        target = other + offsetof(ef_object_relation_fields, position);
    }
    sub_vectors_doubles(ef_guest_address(delta),
                        unit + offsetof(ef_object_relation_fields, position), target);
    mul_object_matrix_transpose_vector(ef_guest_address(delta), ef_guest_address(local), wingman);
    dispatch_unit_event_46254(sender, wingman, local[1] <= 0.0 ? 0x19 : 0x1a, 0, 0, 0);
}

static void report_attack(const ef_object_relation_fields *object)
{
    int16_t group = 0xff;

    if (object->pending_slot != 0xff) {
        ef_addr32 target = lookup_filtered_indexed_object((int16_t)object->pending_slot);
        const ef_object_relation_fields *other;
        if (!target)
            return;
        other = ef_guest_memory_ptr(target);
        group = other->grid_index;
    }
    draw_linked_pages_2c600(g_active_grid_index, group);
}

static void request_fuel(ef_addr32 unit)
{
    int16_t locator = (int16_t)(radio_group(g_active_grid_index)->locator_packed >> 16);
    int16_t tanker = (int16_t)find_nearest_object_2c454(
        unit + offsetof(ef_object_relation_fields, position), locator, 5, 1);

    if (tanker != 0xff)
        dispatch_unit_event_46254(g_watched_unit, group_leader(radio_group(tanker)),
                                  0x41, 0, 0, 0);
}

static void change_radio_menu(const uint8_t *codes)
{
    g_radio_menu = ef_guest_address(codes);
    open_radio_menu();
}

/* 0x48118, 1165 bytes. An empty row leaves the menu open. A valid choice
 * closes it before dispatch, including choices that open another menu. */
void select_radio_command(void)
{
    ef_addr32 unit = lookup_filtered_indexed_object(g_watched_unit);
    const ef_object_relation_fields *object = ef_guest_memory_ptr(unit);
    ef_addr32 previous = g_radio_menu;
    uint8_t code = g_radio_menu_items[g_radio_menu_cursor];

    if (code == RADIO_END)
        return;
    reset_pointer_126688();
    switch (code) {
    case 0: change_radio_menu(g_radio_main_menu); break;
    case 1: change_radio_menu(g_radio_tactics_menu); break;
    case 2: change_radio_menu(g_radio_formation_menu); break;
    case 3: change_radio_menu(g_radio_group_menu); break;
    case 4:
        if (g_active_grid_index == 0xff)
            return;
        if (radio_group(g_active_grid_index)->current_mode == 2)
            change_radio_menu(g_radio_attack_menu);
        break;
    case 5: change_radio_menu(g_radio_report_menu); break;
    case 6: case 7: case 8: case 9: /* Radar and jammer */
    case 0x2a: case 0x2e: case 0x2f: case 0x30: /* Reports */
        draw_object_entries_46168(g_watched_unit, code, 0, 0, 0);
        break;
    case 0x0e: /* Attack */
        if (g_active_grid_index == 0xff)
            return;
        set_grid_link_state(g_active_grid_index, 2);
        g_radio_menu = ef_guest_address(g_radio_main_menu);
        break;
    case 0x0f: /* Retreat */
        set_grid_link_state(g_active_grid_index, 1);
        break;
    case 0x10: case 0x12: case 0x13: case 0x15: case 0x16: case 0x17: case 0x18:
    case 0x2c:
        dispatch_unit_event_46254(g_watched_unit, object->wingman, code, 0, 0, 0);
        break;
    case 0x1b: /* Request permission to attack */
        dispatch_unit_event_46254(g_watched_unit, group_leader(radio_group(g_active_grid_index)),
                                  code, 0, 0, 0);
        break;
    case 0x3e:
        report_attack(object);
        break;
    case 0x60:
        set_grid_link_state(g_active_grid_index,
                            radio_group(g_active_grid_index)->detail_mode == 1 ? 5 : 6);
        break;
    case 0x75:
        order_wingman_break(g_watched_unit, object->wingman);
        break;
    case 0x76: case 0x77: case 0x78:
        if (g_watched_group != 0xff)
            set_unit_mode_488f8(g_active_grid_index, (uint8_t)(code - 0x76));
        break;
    case 0x79:
        request_fuel(unit);
        break;
    case 0x7b: /* Request landing */
        dispatch_unit_event_46254(g_watched_unit, 0x899, 0x52, 0, 0, 0);
        break;
    }
    if (previous != g_radio_menu)
        g_radio_menu_cursor = 0;
}
