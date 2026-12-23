/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_guest_memory.h"
#include "ef_mem.h"

static int16_t high_word(int32_t packed)
{
    return (int16_t)((uint32_t)packed >> 16);
}

static ef_scene_node *scene_node(ef_addr32 address)
{
    return (ef_scene_node *)ef_guest_memory_ptr(address);
}

/* 0x00090050, size 0x22. Caller functions 0x90880 and 0x90924 test AL.
 * A linked node's +0x14 index must resolve to the very same pointer. */
uint8_t scene_node_is_registered(ef_addr32 node)
{
    if (node == 0) {
        return 0;
    }
    return (uint8_t)(node == lookup_scene_node(high_word(scene_node(node)->index_packed)));
}

/* 0x00090074, size 0x4a. Callers 0x56890 and 0x90124; mark parent
 * state flags and clear bit 2 of every child slot's +0x16 byte.
 * The slot count comes from a 0xa4-byte kind table, not the list size. */
void clear_scene_node_children(int16_t index)
{
    ef_addr32 address = lookup_scene_node(index);
    if (address != 0) {
        ef_scene_node *node = scene_node(address);
        uint8_t count = g_scene_kind_child_counts[(uint32_t)node->kind * 0xa4u];
        ef_scene_child *children = (ef_scene_child *)ef_guest_memory_ptr(node->child_slots);
        uint16_t i;
        node->state_bits |= 3;
        for (i = 0; i < count; ++i) {
            children[i].flags &= (uint8_t)~4u;
        }
        notify_scene_owner(high_word(node->owner_packed));
    }
}

/* 0x000900c0, size 0x61, independent caller functions 0x566b4 and
 * 0x90438. In the alternate mode, a mismatched +0x18 subkind chooses
 * the external dispatch. Only the direct path sets +0x22 to five. */
void dispatch_scene_node_event(int16_t index, int16_t event, uint8_t code)
{
    ef_addr32 address = lookup_scene_node(index);
    if (address != 0) {
        ef_scene_node *node = scene_node(address);
        if (g_network_game != 0 && node->subkind != g_local_player) {
            send_object_params_55e1c(index, code, (uint16_t)event);
        } else {
            apply_slot_result_90124(index, code, (uint16_t)event);
            node->event_state = 5;
        }
    }
}

/* 0x000901ec, size 0x2e. Caller functions 0x21e04 and 0x3dd30.
 * Deliberately re-read +0x50 *after* the callback: the original allows
 * a callback to alter the next link before traversal continues. */
void visit_all_scene_nodes(void)
{
    ef_addr32 current = g_scene_head;
    while (current != 0) {
        ef_scene_node *node = scene_node(current);
        if (node->kind < 0x1b) {
            visit_scene_node_standard(current);
        } else {
            visit_scene_node_extended(current);
        }
        current = node->next;
    }
}

/* 0x0009065c, size 0x0e, callers 0x62edc, 0x6abac, 0x8be54.
 * NULL requests the first scene node. */
ef_addr32 next_scene_node(ef_addr32 node)
{
    return node == 0 ? g_scene_head : scene_node(node)->next;
}

/* 0x000906b4, size 0x4e. Callers 0x65e10, 0x89698,
 * 0x9075c and 0x907f0. A non-null filtered indexed object in any
 * 0x44-byte child slot suffices; zero count returns false. */
uint8_t scene_node_has_active_children(int16_t index)
{
    ef_addr32 address = lookup_scene_node(index);
    if (address != 0) {
        const ef_scene_node *node = scene_node(address);
        const ef_scene_child *children =
            (const ef_scene_child *)ef_guest_memory_ptr(node->child_slots);
        uint8_t count = g_scene_kind_child_counts[(uint32_t)node->kind * 0xa4u];
        uint16_t i;
        for (i = 0; i < count; ++i) {
            if (lookup_filtered_indexed_object(children[i].target_index) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

/* 0x000907f0, size 0x35. Caller functions 0x65d24 and 0x65e10.
 * Starts at the successor of a supplied node, or at the list head.
 * The original shares the 0x9000a EAX-return epilogue with 0x8ffe8;
 * any eventual guest splice must include/retarget that out-of-line tail. */
ef_addr32 next_scene_node_with_active_children(ef_addr32 node)
{
    ef_addr32 current = next_scene_node(node);
    while (current != 0) {
        if (scene_node_has_active_children(high_word(scene_node(current)->index_packed))) {
            return current;
        }
        current = scene_node(current)->next;
    }
    return 0;
}

/* 0x8ff48, 159 bytes. Create an effect record, link it at the head of the list and number it. */
uint16_t create_effect_record_8ff48(void)
{
    ef_addr32 record = guest_callptr_eax_ret_x(g_allocation_callback, 0x60u);
    ef_addr32 head;
    int32_t index;

    EF_U32(record + 0x4cu) = 0;
    head = g_scene_head;
    EF_U16(record + 0x1au) = 1;
    EF_U32(record + 0x50u) = head;
    if (head != 0)
        EF_U32(head + 0x4cu) = record;
    g_scene_head = record;
    if ((int16_t)g_next_scene_node > 0x3770)
        ui_report_missing_record(0x0018aa9cu);
    index = (int16_t)g_next_scene_node;
    EF_U32(g_scene_node_table + (uint32_t)(index * 4) - 4u) = record;
    EF_U16(record + 0x18u) = 0;
    EF_U16(record + 0x16u) = (uint16_t)(g_next_scene_node + 0x2000u);
    g_scene_node_count = (uint16_t)((uint16_t)g_scene_node_count + 1u);
    g_next_scene_node = (uint16_t)(g_next_scene_node + 1u);
    return EF_U16(record + 0x16u);
}

/* 0x90378, 189 bytes. Drop an object near the camera onto the terrain and register its move. */
void drop_object_near_camera_90378(ef_addr32 object)
{
    int32_t x = EF_S32(object) >> 8;
    int32_t z;
    int32_t metric;

    if (abs_a28f2(x - (int32_t)g_camera_ground_position[0]) >= 0x4000)
        return;
    if (abs_a28f2((EF_S32(object + 4u) >> 8) - g_camera_height) >= 0x4000)
        return;
    z = EF_S32(object + 8u) >> 8;
    if (abs_a28f2(z - (int32_t)g_camera_ground_position[1]) >= 0x4000)
        return;
    metric = evaluate_scene_metric(0, (ef_addr32)x, (ef_addr32)z) << 8;
    EF_S32(object + 4u) = metric;
    /* ORIGINAL BUG: the height is stored and then immediately overwritten with its negation. */
    EF_S32(object + 4u) = -metric;
    set_record_words((int32_t)EF_U32(object + 0x1eu) >> 16, (uint32_t)((int32_t)EF_U32(object + 0xau) >> 16),
                   (int32_t)EF_U32(object + 0xcu) >> 16, (uint32_t)((int32_t)EF_U32(object + 0xeu) >> 16));
    if ((scene_gate_allows(EF_S32(object + 4u)) & 0xffu) != 0)
        guest_fn_9e0c4((int32_t)EF_U32(object + 0x1eu) >> 16, EF_U32(object) << 8, EF_U32(object + 4u) << 8,
                       EF_U32(object + 8u) << 8);
}

/* 0x90880, 161 bytes. Keep the nearest candidate in an object's +0x1c link (Chebyshev-like distance). */
void update_nearest_link_90880(ef_addr32 object, ef_addr32 candidate)
{
    int32_t dx;
    int32_t dz;
    int32_t distance;
    ef_addr32 current;

    if (scene_node_is_registered(object) == 0)
        return;
    if (candidate == EF_U32(object + 0x1cu))
        return;
    dx = (int32_t)abs_cf94a((int32_t)(EF_U32(candidate) - EF_U32(object)));
    dz = (int32_t)abs_cf94a((int32_t)(EF_U32(candidate + 8u) - EF_U32(object + 8u)));
    if (dx > dz)
        distance = (int32_t)abs_cf94a((int32_t)(EF_U32(candidate) - EF_U32(object)));
    else
        distance = (int32_t)abs_cf94a((int32_t)(EF_U32(candidate + 8u) - EF_U32(object + 8u)));
    if (distance > 0x30d400)
        return;
    current = EF_U32(object + 0x1cu);
    if (current != 0) {
        int32_t cx = (int32_t)abs_cf94a((int32_t)(EF_U32(current) - EF_U32(object)));
        int32_t cz = (int32_t)abs_cf94a((int32_t)(EF_U32(current + 8u) - EF_U32(object + 8u)));
        int32_t current_distance;

        if (cx > cz)
            current_distance = (int32_t)abs_cf94a((int32_t)(EF_U32(current) - EF_U32(object)));
        else
            current_distance = (int32_t)abs_cf94a((int32_t)(EF_U32(current + 8u) - EF_U32(object + 8u)));
        if (current_distance < distance)
            return;
    }
    EF_U32(object + 0x1cu) = candidate;
}

/* Call the original allocator stored at 0x12dd9c. */
static uint32_t allocate_level_memory(uint32_t bytes, uint32_t flags)
{
    return guest_callptr_eax_ret_x(g_allocation_callback, bytes);
}

/* 0x8fee0, 64 bytes. Empty the scene node lists and allocate the node table
 * (0x5dc0 bytes). */
void init_scene_nodes(void)
{
    g_scene_head = 0;
    EF_U16(0x001a1504u) = 0;
    g_scene_scan_cursor = 0;
    g_scene_node_count = 0;
    g_next_scene_node = 1;
    g_scene_node_table = allocate_level_memory(0x5dc0u, 1);
}

/* 0x90828, 88 bytes. Decide whether this is a rare frame (one in twenty per
 * tick) and steer every scene node from 0x2001 on. */
void steer_formation_members(void)
{
    uint32_t random = half_word_9c960() & 0xffffu;
    int16_t i;
    int16_t id = 0x2001;
    g_rare_frame = (int32_t)(random % 20u) < (int32_t)g_simulation_tick_step;
    for (i = 0; i < g_scene_node_count; ++i) {
        steer_formation_member_38284((int32_t)id);
        ++id;
    }
}
