/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

#define EVENT_KIND_LAST       0x85
#define EVENT_KIND_SIZE       7u       /* records at 0x126a60 */
#define EVENT_KIND_NOTIFY     0x00126a61u /* byte +1: 1 = tell the player */
#define EVENT_KIND_ALWAYS_A   0x4d     /* still shown while the message filter is set */
#define EVENT_KIND_ALWAYS_B   0x4f

#define UNIT_NONE             0xff
#define UNIT_SPECIAL_A        0x899
#define UNIT_SPECIAL_B        0x89a

#define OBJECT_FLAGS          0x24u
#define OBJECT_FLAG_GONE      0x08u
#define OBJECT_OWNER          0x18u    /* int16: player slot, or 0xff when unowned */
#define GRID_CELL_SIZE        0xcau
#define GRID_CELL_PLAYER      0x20u    /* byte: 1 when the cell is the player's own */

static int kind_notifies_player(int32_t kind)
{
    return EF_U8(EVENT_KIND_NOTIFY + (uint32_t)kind * EVENT_KIND_SIZE) == 1;
}

static int message_allowed(int32_t kind)
{
    return g_message_filter == 0 || kind == EVENT_KIND_ALWAYS_A || kind == EVENT_KIND_ALWAYS_B;
}

/* Objects owned by another player belong to a remote machine. */
static int owned_remotely(ef_addr32 obj)
{
    return EF_U16(obj + OBJECT_OWNER) != (uint16_t)g_world_grid_marker &&
           EF_S16(obj + OBJECT_OWNER) != UNIT_NONE;
}

/* 0x46254, 509 bytes. AX source unit, DX target unit, BX event kind
 * (0..0x85), ECX argument, then two stack dwords; callee cleans eight
 * bytes. Both units must exist (the source may be one of the special ids
 * 0xff, 0x899 and 0x89a, the target 0x899) and neither may be gone; a
 * source owned by another player drops the event. Events involving the
 * watched unit 0x1f71ca raise the alert flag 0x1f9011 or queue a player
 * message (0x47764) when the event kind asks for it. A target owned by
 * another player in a network game gets the event as packet 15 (0x548a4);
 * anything else is applied here by 0x46454. */
void dispatch_unit_event_46254(uint32_t source_in, int32_t target_in, uint32_t kind_in, uint32_t arg,
                               uint32_t stack_a, uint32_t stack_b)
{
    int16_t source = (int16_t)source_in;
    int16_t target = (int16_t)target_in;
    int16_t kind = (int16_t)kind_in;
    ef_addr32 target_obj;
    ef_addr32 source_obj;

    if (kind < 0 || kind > EVENT_KIND_LAST)
        return;
    target_obj = lookup_filtered_indexed_object(target);
    source_obj = lookup_filtered_indexed_object(source);
    if (source_obj == 0 && source != UNIT_SPECIAL_A && source != UNIT_NONE && source != UNIT_SPECIAL_B)
        return;
    if (target_obj == 0 && target != UNIT_SPECIAL_A)
        return;
    if (source_obj != 0) {
        if (EF_U8(source_obj + OBJECT_FLAGS) & OBJECT_FLAG_GONE)
            return;
        if (owned_remotely(source_obj))
            return;
    }

    if ((uint16_t)object_uses_secondary_grid(source) == (uint16_t)g_watched_unit &&
        kind_notifies_player(kind) && message_allowed(kind))
        g_watched_unit_alert = 1;
    if (source == g_watched_unit &&
        (EF_U8(g_world_grid_base + (uint32_t)((int32_t)g_active_grid_index * (int32_t)GRID_CELL_SIZE) + GRID_CELL_PLAYER) == 1 ||
         kind_notifies_player(kind)) &&
        message_allowed(kind))
        queue_message_47764((uint32_t)(int32_t)source, (uint32_t)(int32_t)kind, arg, stack_a, stack_b);

    if (target_obj != 0) {
        if (EF_U8(target_obj + OBJECT_FLAGS) & OBJECT_FLAG_GONE)
            return;
        if (owned_remotely(target_obj) && g_world_grid_mode != 0) {
            send_packet_15(source, target, (uint8_t)kind, arg, stack_a, stack_b);
            return;
        }
    }
    guest_fn_46454(source, target, (uint32_t)(int32_t)kind, arg, stack_a, stack_b);
}

/* FISTP consumes the rounded x87 value without spilling it to double. */
static int32_t store_event_distance(double value);
#pragma aux store_event_distance = \
    "call truncate_9d72c" "push eax" "fistp dword ptr [esp]" "pop eax" \
    parm [8087] value [eax] modify exact [eax]
#ifdef EF_DECOMP_NATIVE
static int32_t store_event_distance(double value)
{
    return (int32_t)truncate_9d72c(value);
}
#endif

#ifndef EF_DECOMP_NATIVE
extern uint16_t g_unit_event_cooldowns[][200];
#endif
#ifndef EF_DECOMP_NATIVE
extern uint8_t g_unit_event_cooldown_active;
#endif
#ifndef EF_DECOMP_NATIVE
extern uint16_t g_unit_event_entry_delay;
#endif
#ifndef EF_DECOMP_NATIVE
extern double g_unit_event_roster_distance;
#endif
#ifndef EF_DECOMP_NATIVE
extern double g_unit_event_grid_link_distance;
#endif
#ifndef EF_DECOMP_NATIVE
extern double g_unit_event_node_distance;
#endif
#ifndef EF_DECOMP_NATIVE
extern double g_unit_event_minimum_height;
#endif
#ifndef EF_DECOMP_NATIVE
extern double g_unit_event_message_distance_scale;
#endif

static int16_t object_grid_index(ef_addr32 object)
{
    return EF_S16(object + 0x28u);
}

static ef_world_grid_cell *unit_event_cell(int16_t index)
{
    return &((ef_world_grid_cell *)ef_guest_memory_ptr(g_world_grid_base))[index];
}

/* row_link_packed's high word holds the destination cell. */
static void set_pending_event_link(int16_t index, uint16_t destination)
{
    ef_world_grid_cell *cell = unit_event_cell(index);
    cell->row_link_packed = (int32_t)(((uint32_t)cell->row_link_packed & 0xffffu) |
                                    ((uint32_t)destination << 16));
    cell->link_pending_marker = 1;
}

static void mark_event_alert(ef_addr32 obj, uint16_t kind)
{
    if (obj != 0 && grid_is_current_or_external(object_grid_index(obj)) &&
        kind_notifies_player((int16_t)kind) && message_allowed((int16_t)kind))
        g_watched_unit_alert = 1;
}

static void send_changed_event(int16_t source, int16_t target, uint16_t kind)
{
    dispatch_unit_event_46254(source, target, kind, 0, 0, 0);
}

static void apply_common_unit_event(int16_t source, int16_t target, uint16_t kind,
                                    uint32_t arg, uint32_t feature,
                                    ef_addr32 src, ef_addr32 dst)
{
    int16_t index;
    ef_world_grid_cell *cell;

    switch (kind) {
    case 0x0e:
        transition_indexed_object_state(target, 2);
        break;
    case 0x0f:
        cell = unit_event_cell(object_grid_index(dst));
        transition_indexed_object_state(target,
            EF_U8(cell->clock_base + 25u * cell->activity_countdown + 0x18u) == 5 ? 5 : 1);
        send_changed_event(target, source, 0x29);
        break;
    case 0x13:
        EF_U16(dst + 0x146u) = EF_U16(src + 0x146u);
        set_indexed_object_mode(target, 3);
        break;
    case 0x3c:
        index = object_grid_index(dst);
        if (unit_event_cell(index)->link_state == 0)
            copy_grid_link_position(index);
        else
            refresh_external_grid_position(index);
        break;
    case 0x42:
        if (EF_U8(dst + 0x2au) == 0)
            set_record_state_2b0b4(object_grid_index(dst), 14);
        transition_indexed_object_state(target, 15);
        break;
    case 0x43: case 0x44: case 0x45:
        transition_indexed_object_state(target, 16);
        EF_U16(dst + 0x188u) = (uint16_t)source;
        EF_U8(dst + 0x18bu) = (uint8_t)arg;
        break;
    case 0x46:
        if (EF_S16(dst + 0x16u) != g_watched_unit && EF_U8(dst + 0x16cu) == 14)
            transition_indexed_object_state(target, 1);
        break;
    case 0x47: case 0x48: case 0x49:
        trigger_linked_event_77534(target);
        break;
    case 0x4d:
        cell = unit_event_cell(object_grid_index(dst));
        select_nearest_route_point_78c0(target, cell->heading_entry,
                                       (uint8_t)feature, 1, 0, EF_U8(dst + 0x20bu));
        send_unit_command_7ae4(target, EF_U8(dst + 0x209u), EF_U8(dst + 0x20au), 10);
        break;
    case 0x4e:
        unit_event_cell(object_grid_index(dst))->heading_subentry = (uint8_t)arg;
        set_record_state_2b0b4(object_grid_index(dst), 11);
        break;
    case 0x4f:
        if (target == (uint16_t)((uint32_t)unit_event_cell(object_grid_index(dst))->indexed_object_packed >> 16))
            set_record_state_2b0b4(object_grid_index(dst), 7);
        break;
    case 0x54:
        unit_event_cell(object_grid_index(dst))->heading_subentry = (uint8_t)feature;
        set_record_state_2b0b4(object_grid_index(dst), 9);
        break;
    case 0x55:
        set_grid_link_state(object_grid_index(dst), 9);
        break;
    case 0x60:
        transition_indexed_object_state(target,
            unit_event_cell(object_grid_index(dst))->detail_mode == 1 ? 5 : 6);
        send_changed_event(target, source, 0x34);
        break;
    case 0x62:
        transition_indexed_object_state(target, 5);
        break;
    case 0x63:
        transition_indexed_object_state(target, 3);
        break;
    case 0x70:
        transition_indexed_object_state(target, 4);
        break;
    case 0x71:
        transition_indexed_object_state(target, 1);
        break;
    case 0x72:
        EF_U8(dst + 0x13fu) = (uint8_t)arg;
        if (g_active_grid_index != object_grid_index(dst)) {
            draw_object_entries_46168(target, 10, 0, 0, 0);
        } else if (g_unit_event_entry_delay == 0) {
            draw_object_entries_46168(target, 10, 0, 0, 0);
            g_unit_event_entry_delay = 5000;
        }
        break;
    case 0x73:
        transition_indexed_object_state(target, (uint8_t)arg);
        break;
    case 0x80:
        set_unit_target_73734(target, source);
        break;
    case 0x81:
        release_pending_73924(target, source);
        break;
    case 0x82:
        report_contact_73964(target, (int16_t)arg);
        break;
    }
}

static void apply_player_unit_event(int16_t source, int16_t target, uint16_t kind,
                                    uint32_t arg, uint32_t heading, uint32_t distance,
                                    ef_addr32 dst)
{
    int16_t parameter = (int16_t)arg;
    if (kind == 0x30 && grid_slot_matches_object(target) &&
        unit_event_cell(object_grid_index(dst))->detail_mode == 11) {
        ef_addr32 node = lookup_scene_node(parameter);
        if (node != 0)
            set_pending_event_link(object_grid_index(dst), EF_U16(node + 0x38u));
    } else if (kind == 0x3a || kind == 0x3b) {
        int16_t cell = (uint8_t)arg;
        ef_addr32 position = dst + 0x49u;
        distance = (uint32_t)store_event_distance(
            scaled_grid_distance_to_point(position, cell) * g_unit_event_message_distance_scale);
        heading = (uint32_t)(int32_t)(int16_t)scale_to_angle_45fc4(
            grid_distance_to_point(position, cell));
    }
    queue_message_47764(source, (int16_t)kind, arg, heading, distance);
}

static void apply_external_grid_request(int16_t target, uint16_t kind, int16_t parameter,
                                        ef_addr32 dst)
{
    int16_t index = object_grid_index(dst);
    ef_world_grid_cell *cell = unit_event_cell(index);
    ef_addr32 other;
    if (!grid_slot_matches_object(target))
        return;

    if (kind == 0x2a && (cell->detail_mode == 0 || cell->detail_mode == 13)) {
        ef_world_grid_cell *other_cell;
        other = lookup_filtered_indexed_object(parameter);
        if (other == 0)
            return;
        other_cell = unit_event_cell(object_grid_index(other));
        if ((cell->locator_packed >> 16) != (other_cell->locator_packed >> 16) && other_cell->unknown_21 == 0) {
            /* The destination retains the previous link bearing in +0x40. */
            *(double *)((uint8_t *)cell + 0x40u) =
                grid_distance_to_point(ef_guest_address(&cell->position_a),
                                       object_grid_index(other));
            set_grid_link_state(object_grid_index(dst), 4);
        }
    } else if (kind != 0x2e || cell->detail_mode != 2) {
        other = lookup_filtered_indexed_object(parameter);
        if (other != 0 && *(double *)ef_guest_memory_ptr(other + 0x15au) > g_unit_event_minimum_height)
            draw_linked_pages_2c600(object_grid_index(dst), object_grid_index(other));
    }
}

static void apply_unqueued_unit_event(int16_t source, int16_t target, uint16_t kind,
                                      uint32_t arg, ef_addr32 src, ef_addr32 dst)
{
    int16_t parameter = (int16_t)arg;
    int16_t index;
    ef_world_grid_cell *cell;
    ef_addr32 node;

    switch (kind) {
    case 6:
        if (EF_U8(dst + 0x12au) == 1) {
            clear_indexed_object_state(target);
            send_changed_event(target, source, 0x34);
        }
        break;
    case 7:
        if (EF_U8(dst + 0x12au) == 0) {
            set_indexed_object_state(target);
            send_changed_event(target, source, 0x34);
        }
        break;
    case 8:
        if (EF_U8(dst + 0x141u) == 0) {
            set_indexed_object_activation(target);
            send_changed_event(target, source, 0x34);
        }
        break;
    case 9:
        if (EF_U8(dst + 0x141u) == 1) {
            clear_indexed_object_activation(target);
            send_changed_event(target, source, 0x34);
        }
        break;
    case 0x0e:
        send_changed_event(target, source, 0x28);
        break;
    case 0x10:
        transfer_link_485a8(source, target);
        break;
    case 0x12: case 0x14:
        transfer_link_486a0(source, target);
        break;
    case 0x13: case 0x60: case 0x76: case 0x77: case 0x78:
        send_changed_event(target, source, 0x34);
        break;
    case 0x15: case 0x16:
        share_link_48798(source, target, kind == 0x16);
        break;
    case 0x17: case 0x18:
        share_link_48848(source, target, kind == 0x18);
        break;
    case 0x19: case 0x1a:
        if (EF_U8(dst + 0x16cu) == 2)
            set_indexed_object_mode((int16_t)g_grid_secondary_selector, EF_U32(dst + 0x1cu) != 0 ? 8 : 2);
        break;
    case 0x1b:
        set_grid_link_state(object_grid_index(dst), 2);
        enable_grid_slot_state(object_grid_index(dst));
        enable_grid_slot_activation(object_grid_index(dst));
        break;
    case 0x2a: case 0x2e:
        apply_external_grid_request(target, kind, parameter, dst);
        break;
    case 0x30:
        if (!grid_slot_matches_object(target) ||
            unit_event_cell(object_grid_index(dst))->detail_mode != 11)
            break;
        node = lookup_scene_node(parameter);
        if (node == 0 || scaled_pair_distance_37bc8(dst + 0x49u, EF_S16(node + 0x38u)) >=
                         g_unit_event_node_distance)
            break;
        index = object_grid_index(dst);
        cell = unit_event_cell(index);
        if (cell->current_mode != 6 || (cell->row_link_packed >> 16) == UNIT_NONE ||
            cell->link_pending_marker != 1) {
            set_pending_event_link(index, EF_U16(node + 0x38u));
            set_grid_link_state(object_grid_index(dst), 6);
        }
        break;
    case 0x3a: case 0x3b:
        if (grid_slot_matches_object(target))
            link_grid_cell(object_grid_index(dst), parameter);
        break;
    case 0x3e:
        if (!grid_slot_matches_object(target))
            break;
        cell = unit_event_cell(object_grid_index(dst));
        if (cell->detail_mode == 2) {
            if (cell->current_mode != 2) {
                int16_t link = object_grid_index(src);
                if (arg != UNIT_NONE && !(grid_cell_distance(link, parameter) >=
                                          g_unit_event_grid_link_distance))
                    link = parameter;
                link_grid_cell(object_grid_index(dst), link);
            }
            send_changed_event(target, source, 0x34);
        } else if (cell->detail_mode == 12) {
            enable_grid_slot_activation(object_grid_index(dst));
        }
        break;
    case 0x41:
        if (!(distance_2d_b415c(dst + 0x49u, src + 0x49u) >
              g_unit_event_roster_distance))
            refresh_unit_roster_76e2c(object_grid_index(src), target);
        break;
    case 0x4c:
        if (EF_U8(dst + 0x16cu) == 14)
            transition_indexed_object_state(target, 1);
        break;
    case 0x4f:
        transition_indexed_object_state(target, 7);
        break;
    case 0x52:
        assign_object_sub_entry_84b8(object_grid_index(src), dst);
        break;
    case 0x5f:
        cell = unit_event_cell(object_grid_index(src));
        node = EF_U32(g_route_roster + 34u * cell->heading_entry + 0x16u);
        EF_U16(node + 56u * cell->heading_subentry + 0x20u) = UNIT_NONE;
        break;
    case 0x64:
        if (grid_slot_matches_object(target))
            link_external_grid_cell(object_grid_index(dst), parameter);
        set_pending_event_link(object_grid_index(dst), (uint16_t)arg);
        break;
    }
}

/* 0x46454: Apply an event after routing it to this simulation instance. */
void apply_unit_event_46454(uint32_t source_arg, int32_t target_arg, uint32_t kind_arg,
                            uint32_t arg, uint32_t extra_a, uint32_t extra_b)
{
    int16_t source = (int16_t)source_arg;
    int16_t target = (int16_t)target_arg;
    uint16_t kind = (uint16_t)kind_arg;
    ef_addr32 dst = lookup_filtered_indexed_object(target);
    ef_addr32 src = lookup_filtered_indexed_object(source);

    if (src == 0 && source != UNIT_SPECIAL_A && source != UNIT_NONE && source != UNIT_SPECIAL_B)
        return;
    if (dst == 0 && target != UNIT_SPECIAL_A)
        return;
    if ((src != 0 && (EF_U8(src + OBJECT_FLAGS) & OBJECT_FLAG_GONE)) ||
        (dst != 0 && (EF_U8(dst + OBJECT_FLAGS) & OBJECT_FLAG_GONE)))
        return;

    if (target == g_watched_unit && src != 0 &&
        g_active_grid_index == object_grid_index(src)) {
        uint16_t *cooldown = &g_unit_event_cooldowns[EF_U8(src + 0x2au)][(int16_t)kind];
        if (*cooldown != 0)
            return;
        g_unit_event_cooldown_active = 1;
        *cooldown = 1000;
    }

    mark_event_alert(src, kind);
    apply_common_unit_event(source, target, kind, arg, extra_a, src, dst);
    mark_event_alert(dst, kind);
    if (target == g_watched_unit &&
        (unit_event_cell(g_active_grid_index)->reset_state == 1 ||
         kind_notifies_player((int16_t)kind)) && message_allowed((int16_t)kind)) {
        apply_player_unit_event(source, target, kind, arg, extra_a, extra_b, dst);
    } else {
        apply_unqueued_unit_event(source, target, kind, arg, src, dst);
    }
}
