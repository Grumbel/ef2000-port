/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Stepping, drawing and releasing the objects of the ring. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x878c8, 165 bytes. Remove an object from the active list and put it on the free list. */
void release_object_878c8(ef_addr32 object)
{
    ef_projectile *round = EF_PROJECTILE(object);
    ef_addr32 head;
    ef_addr32 next;
    uint8_t smoke_active;

    if (round->slot_a != EF_ROUND_NO_SLOT && round->slot_b != EF_ROUND_NO_SLOT)
        claim_page_slot_a1770((uint32_t)round->slot_a,
                              (uint32_t)round->slot_b);
    update_object_with_link(round->target, object);
    if (object == g_follow_target)
        g_follow_target = 0;
    if (g_flight_world_active != 0 && round->page != 0)
        run_page_text_9e508(round->page, 0);
    head = g_ui_record_head;
    if (object == head)
        g_ui_record_head = EF_PROJECTILE(head)->prev;
    next = round->next;
    EF_PROJECTILE(round->prev)->next = next;
    EF_PROJECTILE(next)->prev = round->prev;
    smoke_active = round->smoke_active;
    next = g_ui_record_cursor;
    g_ui_record_cursor = object;
    round->next = next;
    if (smoke_active != 0)
        clear_panel_strip((int16_t)round->smoke_id);
}

/* 0x880c8, 53 bytes. Release rounds marked done, saving next before unlinking. */
void process_ring_880c8(void)
{
    ef_addr32 node = EF_PROJECTILE(g_object_list_head)->next;

    while (node != g_object_list_end) {
        ef_addr32 next = EF_PROJECTILE(node)->next;

        if (EF_PROJECTILE(node)->done == 1u)
            release_object_878c8(node);
        node = next;
    }
}

/* 0x883cc, 157 bytes. Step one object: run its handler when it is alive and has one. */
void step_object_883cc(ef_addr32 object)
{
    ef_projectile *round = EF_PROJECTILE(object);
    store_runtime_control_word(0x191);

    if (round->ticks_left <= 0 || round->done != 0 || round->step == 0) {
        initialize_ui_record_ring(object);
        return;
    }
    refresh_object_child_slot(object);
    if (g_network_game != 0 && (round->flags & EF_ROUND_NO_SEND) == 0)
        send_record_state_55aac(object);
    round->last_x = round->x;
    round->last_y = round->y;
    round->last_z = round->z;
    store_runtime_control_word(0x193);
    g_preview_approach_phase = 0;
    if (original_record_selection_check(object) == 1)
        guest_callptr_eax_x((ef_addr32)(uintptr_t)round->step, object);
    store_runtime_control_word(0x194);
}

/* 0x8846c, 217 bytes. Step every object of the ring and publish the visible ones. */
void step_objects_8846c(void)
{
    ef_addr32 object;
    ef_addr32 next;

    clear_input_state_block();
    reset_target_search();
    object = EF_PROJECTILE(g_object_list_head)->next;
    if (object == g_object_list_end)
        return;
    do {
        ef_projectile *round = EF_PROJECTILE(object);
        next = round->next;
        if (g_network_game != 0 && g_local_player != round->player)
            advance_object_89e08(object);
        else
            step_object_883cc(object);
        check_missile_contact(object);
        track_closest_link_88574(object);
        if (round->smoke_active != 0) {
            g_projectile_position[0] = round->x >> 8;
            g_projectile_position[1] = round->y >> 8;
            g_projectile_position[2] = round->z >> 8;
            if ((int32_t)translate_and_call_237c8(ef_guest_address(g_projectile_position)) < 0xfa0) {
                round->smoke_pitch = round->pitch;
                round->smoke_heading = round->heading;
                round->smoke_roll = round->roll;
                round->smoke_x = round->x;
                round->smoke_y = round->y;
                round->smoke_z = round->z;
                register_update_message_80b14(object + offsetof(ef_projectile, smoke_id));
            }
        }
        object = next;
    } while (object != g_object_list_end);
}

/* 0x887d0, 107 bytes. Flag the first kind-0x1f/0x20 record of the ring at 0x20f160 that passes the hit test. */
void flag_first_hit_887d0(void)
{
    ef_addr32 stop = g_object_list_end;
    ef_addr32 record = EF_PROJECTILE(g_object_list_head)->next;

    while (record != stop) {
        uint8_t kind = EF_PROJECTILE(record)->type;

        if (kind == EF_ROUND_CHAFF || kind == EF_ROUND_FLARE) {
            if (segment_hits_object_d0470(EF_PROJECTILE(record)->page, EF_PROJECTILE(record)->x >> 8,
                               EF_PROJECTILE(record)->y >> 8, EF_PROJECTILE(record)->z >> 8) != 0) {
                EF_PROJECTILE(record)->done = 1;
                add_progress_cd2e8(0x64);
                return;
            }
        }
        stop = g_object_list_end;
        record = EF_PROJECTILE(record)->next;
    }
}

/* 0x88cd0, 53 bytes. Copy three 8-byte fields of an object's detail block into caller buffers. */
void copy_detail_fields_88cd0(ef_addr32 object, ef_addr32 out_a, ef_addr32 out_b, ef_addr32 out_c)
{
    ef_addr32 d = EF_PROJECTILE(object)->target;

    EF_U32(out_a) = EF_U32(d + 0x69u);
    EF_U32(out_a + 4u) = EF_U32(d + 0x6du);
    EF_U32(out_b) = EF_U32(d + 0x61u);
    EF_U32(out_b + 4u) = EF_U32(d + 0x65u);
    EF_U32(out_c) = EF_U32(d + 0x91u);
    EF_U32(out_c + 4u) = EF_U32(d + 0x95u);
}

/* 0x8e5f0, 115 bytes. Draw a record: low records use the primary routine, deeper ones the offset one. */
void draw_record_8e5f0(ef_addr32 record)
{
    int16_t id = (int16_t)EF_U16(record + 0x20u);
    int32_t depth;

    set_record_words(id, (uint32_t)(int32_t)(int16_t)EF_U16(record + 0xcu), (int16_t)EF_U16(record + 0xeu),
                   (uint32_t)(int32_t)(int16_t)EF_U16(record + 0x10u));
    depth = (int32_t)EF_U32(record + 4u);
    if (depth < (int32_t)0xfffffd00)
        render_page_9e0c4(id, EF_U32(record) << 8, EF_U32(record + 4u) << 8, EF_U32(record + 8u) << 8);
    else
        run_with_hook_9e094(id, EF_U32(record) << 8, EF_U32(record + 4u) << 8, EF_U32(record + 8u) << 8, 0xfffffe06u);
}
