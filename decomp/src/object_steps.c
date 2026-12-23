/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Stepping, drawing and releasing the objects of the ring. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x878c8, 165 bytes. Remove an object from the active list and put it on the free list. */
void release_object_878c8(ef_addr32 object)
{
    ef_addr32 head;
    ef_addr32 next;
    uint8_t flag;

    if (((int32_t)EF_U32(object + 0x45u) >> 16) != 0x1234 &&
        ((int32_t)EF_U32(object + 0x47u) >> 16) != 0x1234)
        claim_page_slot_a1770((uint32_t)((int32_t)EF_U32(object + 0x45u) >> 16),
                              (uint32_t)((int32_t)EF_U32(object + 0x47u) >> 16));
    update_object_with_link(EF_U32(object + 0x30u), object);
    if (object == g_follow_target)
        g_follow_target = 0;
    if (g_flight_world_active != 0 && EF_U16(object + 0x2eu) != 0)
        run_page_text_9e508((int32_t)EF_U32(object + 0x2cu) >> 16, 0);
    head = g_ui_record_head;
    if (object == head)
        g_ui_record_head = EF_U32(head + 0x38u);
    next = EF_U32(object + 0x34u);
    EF_U32(EF_U32(object + 0x38u) + 0x34u) = next;
    EF_U32(next + 0x38u) = EF_U32(object + 0x38u);
    flag = EF_U8(object + 0x58u);
    next = g_ui_record_cursor;
    g_ui_record_cursor = object;
    EF_U32(object + 0x34u) = next;
    if (flag != 0)
        clear_panel_strip((int16_t)((int32_t)EF_U32(object + 0x66u) >> 16));
}

/* 0x880c8, 53 bytes. Run 878c8 for every ring node of kind 1. */
void process_ring_880c8(void)
{
    ef_addr32 node = EF_U32(g_object_list_head + 0x34u);

    while (node != g_object_list_end) {
        ef_addr32 next = EF_U32(node + 0x34u);

        if (EF_U8(node + 0x42u) == 1u)
            release_object_878c8(node);
        node = next;
    }
}

/* 0x883cc, 157 bytes. Step one object: run its handler when it is alive and has one. */
void step_object_883cc(ef_addr32 object)
{
    store_runtime_control_word(0x191);
    if ((int16_t)EF_U16(object + 0x40u) <= 0 || EF_U8(object + 0x42u) != 0 || EF_U32(object + 0x3cu) == 0) {
        initialize_ui_record_ring(object);
        return;
    }
    refresh_object_child_slot(object);
    if (g_network_game != 0 && (EF_U8(object + 0x67u) & 1u) == 0)
        send_record_state_55aac(object);
    EF_U32(object + 0x1au) = EF_U32(object);
    EF_U32(object + 0x1eu) = EF_U32(object + 4u);
    EF_U32(object + 0x22u) = EF_U32(object + 8u);
    store_runtime_control_word(0x193);
    g_preview_approach_phase = 0;
    if (original_record_selection_check(object) == 1)
        guest_callptr_eax_x(EF_U32(object + 0x3cu), object);
    store_runtime_control_word(0x194);
}

/* 0x8846c, 217 bytes. Step every object of the ring and publish the visible ones. */
void step_objects_8846c(void)
{
    ef_addr32 object;
    ef_addr32 next;

    clear_input_state_block();
    reset_target_search();
    object = EF_U32(g_object_list_head + 0x34u);
    if (object == g_object_list_end)
        return;
    do {
        next = EF_U32(object + 0x34u);
        if (g_network_game != 0 && g_local_player != EF_U8(object + 0x50u))
            advance_object_89e08(object);
        else
            step_object_883cc(object);
        check_object_contact_88134(object);
        track_closest_link_88574(object);
        if (EF_U8(object + 0x58u) != 0) {
            EF_S32(0x0020f16cu) = EF_S32(object) >> 8;
            EF_S32(0x0020f170u) = EF_S32(object + 4u) >> 8;
            EF_S32(0x0020f174u) = EF_S32(object + 8u) >> 8;
            if ((int32_t)translate_and_call_237c8(0x0020f16cu) < 0xfa0) {
                EF_U16(object + 0x78u) = EF_U16(object + 0xcu);
                EF_U16(object + 0x7au) = EF_U16(object + 0xeu);
                EF_U16(object + 0x7cu) = EF_U16(object + 0x10u);
                EF_U32(object + 0x6au) = EF_U32(object);
                EF_U32(object + 0x6eu) = EF_U32(object + 4u);
                EF_U32(object + 0x72u) = EF_U32(object + 8u);
                register_update_message_80b14(object + 0x68u);
            }
        }
        object = next;
    } while (object != g_object_list_end);
}

/* 0x887d0, 107 bytes. Flag the first kind-0x1f/0x20 record of the ring at 0x20f160 that passes the hit test. */
void flag_first_hit_887d0(void)
{
    ef_addr32 stop = g_object_list_end;
    ef_addr32 record = EF_U32(g_object_list_head + 0x34u);

    while (record != stop) {
        uint8_t kind = EF_U8(record + 0x18u);

        if (kind == 0x20 || kind == 0x1f) {
            if (segment_hits_object_d0470((int16_t)EF_U16(record + 0x2eu), (int32_t)EF_U32(record) >> 8,
                               (int32_t)EF_U32(record + 4u) >> 8, (int32_t)EF_U32(record + 8u) >> 8) != 0) {
                EF_U8(record + 0x42u) = 1;
                guest_fn_cd2e8(0x64);
                return;
            }
        }
        stop = g_object_list_end;
        record = EF_U32(record + 0x34u);
    }
}

/* 0x88cd0, 53 bytes. Copy three 8-byte fields of an object's detail block into caller buffers. */
void copy_detail_fields_88cd0(ef_addr32 object, ef_addr32 out_a, ef_addr32 out_b, ef_addr32 out_c)
{
    ef_addr32 d = EF_U32(object + 0x30u);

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
        guest_fn_9e0c4(id, EF_U32(record) << 8, EF_U32(record + 4u) << 8, EF_U32(record + 8u) << 8);
    else
        guest_fn_9e094(id, EF_U32(record) << 8, EF_U32(record + 4u) << 8, EF_U32(record + 8u) << 8, 0xfffffe06u);
}
