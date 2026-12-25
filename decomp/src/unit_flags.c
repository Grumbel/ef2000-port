/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Unit flag toggles and menu helpers, 0x6c3d0..0x8dc94. */

/* Copy bit `from` of the word at record+offset into bit `to`, as the original does with shifts. */
static void copy_flag_bit(ef_addr32 record, uint32_t offset, uint32_t from, uint32_t to)
{
    uint16_t word = EF_U16(record + offset);
    uint16_t bit = (uint16_t)((word >> from) & 1u);
    word = (uint16_t)(word & ~(1u << to));
    word = (uint16_t)(word | (bit << to));
    EF_U16(record + offset) = word;
}

/* 0x6c3d0, 99 bytes. */
void follow_group_state_6c3d0(void)
{
    ef_addr32 player = g_current_object;
    uint32_t type = EF_FLIGHT_GROUP(EF_UNIT(player)->flight)->mode;
    uint8_t kind;
    if (type != EF_MODE_DOGFIGHT)
        return;
    kind = EF_UNIT(player)->mode;
    if (kind == 1 || kind == 3) {
        player = g_current_object;
        type = EF_FLIGHT_GROUP(EF_UNIT(player)->flight)->mode;
        transition_indexed_object_state(g_current_unit_index, type);
    }
}

/* 0x6c8e0, 73 bytes. */
void scan_ai_contacts_6c8e0(void)
{
    uint8_t i;
    for (i = 0; i < 8; ++i)
        scan_unit_contact_links_73500(g_current_unit_index);
    if (EF_UNIT(g_current_object)->ecm_on != 0)
        hail_next_unit_73c38(g_current_unit_index);
    clear_unit_flag_73d1c(g_current_unit_index);
}

/* 0x7104c, 87 bytes. Advance the state byte +0x16e of the player record. */
void advance_state_7104c(void)
{
    ef_addr32 player = g_current_object;
    uint8_t state = EF_UNIT(player)->stage;
    if (state == 1) {
        uint32_t value = EF_FLIGHT_GROUP(EF_UNIT(player)->flight)->base;
        guest_fn_7bc0(g_current_unit_index, value);
        EF_UNIT(g_current_object)->stage = 2;
    } else if (state == 2 || state == 3) {
        update_approach_710a4();
    }
}

/* 0x7baa4, 91 bytes. */
void adjust_zoom_7baa4(void)
{
    int16_t value = g_tile_window_size;
    if (g_detail_level < 2 && g_cockpit_panels_drawn == 0) {
        uint16_t reference = g_frame_ticks;
        if (reference > 8 && value > 6)
            --value;
        if (reference < 6 && value < 0x0e)
            ++value;
    } else {
        value = (int16_t)EF_U16(0x0012afd8u);
    }
    g_tile_window_size = (int16_t)value;
}

/* 0x7fb9c, 77 bytes. Character code for an object. */
uint8_t object_glyph_7fb9c(ef_addr32 object)
{
    uint8_t type;
    if (object == 0 || EF_U8(object + 0x42u) != 0)
        return 0x47;
    type = EF_U8(object + 0x18u);
    if (EF_U8(object + 0x58u) != 0 || type == 5)
        return 0x26;
    if (type == 8)
        return g_view_mode == 0x10 ? 0x26 : 0x43;
    return 0x47;
}

/* 0x80120, 105 bytes. Reset the warnings and the rolling sound and release
 * all voices. */
void reset_flight_sounds(void)
{
    EF_U8(0x001f9097u) = 0x0e;
    g_gun_sound_state = 0;
    g_launch_cue_state = 0;
    g_seeker_tone = 0;
    g_unit_warning_latched = 0;
    g_low_value_warning_latched = 0;
    g_rolling_sound_on = 0;
    g_view_sound_sample = 0x47;
    g_rolling_start_played = 1;
    g_rolling_knots = 0;
    g_samples_paused = 0;
    if (sample_player_ready() != 0)
        end_all_samples();
}

/* 0x81308, 74 bytes. Prepare the 0x28-byte block at 0x1fc980; returns its descriptor or 0. */
uint32_t prepare_block_81308(void)
{
    if (g_speech_on == 0 || (uint8_t)sample_channel_is_playing(0xb) != 0)
        return 0;
    g_speech_buffer_remaining = 0x32000;
    guest_fn_b3fb0(0x001fc980u, 0, 0x28);
    EF_U32(0x001fc9f8u) = 0;
    return 0x00188994u;
}

enum {
    SPEECH_CHANNEL = 11,
    SPEECH_BUFFER_CAPACITY = 0x32000,
    MAX_QUEUED_SPEECH = 20
};

#ifndef EF_DECOMP_NATIVE
#endif
#ifndef EF_DECOMP_NATIVE
extern ef_addr32 g_combined_speech_sample;
#endif
#ifndef EF_DECOMP_NATIVE
extern int16_t g_speech_sample_queue[MAX_QUEUED_SPEECH];
#endif
#ifndef EF_DECOMP_NATIVE
extern ef_addr32 g_speech_sample_table;
#endif

static ef_addr32 queued_speech_sample(unsigned index)
{
    return EF_U32(g_speech_sample_table + (int32_t)g_speech_sample_queue[index] * 4u);
}

/* 0x81448. Combine the queued speech samples and start playback. */
uint32_t play_queued_speech_81448(void)
{
    ef_addr32 destination;
    unsigned i;

    if (g_speech_on == 0 || !sample_channel_is_done(SPEECH_CHANNEL))
        return 1;

    if (g_combined_speech_sample != 0)
        nop_d7760();
    g_combined_speech_sample =
        create_sample(0x00188910u, 1, 1, 0x5622u, 0x7fu, 1, 0);
    if (g_combined_speech_sample == 0)
        guest_callptr1_x(g_gui_error_hook, 0x00188998u);

    set_sample_length(g_combined_speech_sample,
                    SPEECH_BUFFER_CAPACITY - g_speech_buffer_remaining);
    load_sample_file(g_combined_speech_sample);
    destination = get_sample_data(g_combined_speech_sample);
    if (destination == 0) {
        guest_callptr1_x(g_gui_error_hook, 0x001889b8u);
        return 1;
    }

    for (i = 0; i < MAX_QUEUED_SPEECH && g_speech_sample_queue[i] != 0; ++i) {
        ef_addr32 source = get_sample_data(queued_speech_sample(i));

        if (source != 0) {
            uint32_t length = get_sample_length(queued_speech_sample(i));

            copy_blocks_e9a24(length, source, destination);
            destination += get_sample_length(queued_speech_sample(i));
            nop_d7760();
        }
    }

    nop_d7760();
    return play_voice_if_enabled_815f4(SPEECH_CHANNEL, g_combined_speech_sample,
                                       SPEECH_BUFFER_CAPACITY - g_speech_buffer_remaining);
}

/* 0x8160c, 111 bytes. Speak warning INDEX in the player's cockpit on channel
 * 12, unless the last one still plays, the view is outside or warnings are
 * off. */
void play_voice_warning(uint16_t index)
{
    ef_addr32 player = lookup_filtered_indexed_object(g_watched_unit);
    if (player == 0 || (EF_UNIT(player)->flags & EF_UNIT_EXPLODED) || index == 0xffffu)
        return;
    if (g_view_external != 0 || g_speech_on == 0 || g_voice_warnings_on == 0)
        return;
    if ((uint8_t)sample_channel_is_playing(0xc) != 0)
        return;
    play_sample(0xc, 1, EF_U32(g_speech_sample_table + (uint32_t)(int32_t)(int16_t)index * 4u), 0x7f);
}

/* 0x895bc, 77 bytes. */
void select_object_895bc(ef_addr32 object)
{
    g_ui_active_record_scan_latch = 1;
    g_preview_approach_phase = 1;
    if (EF_U8(object + 0x5au) == 0) {
        refresh_record_selection(object);
        return;
    }
    EF_U8(object + 0x58u) = 1;
    if (g_flight_world_active != 0)
        run_page_text_9e508(EF_S32(object + 0x2cu) >> 16, 3);
    step_flight_object_8a318(object);
}

/* 0x8960c, 79 bytes. */
void select_object_8960c(ef_addr32 object)
{
    g_preview_approach_phase = 2;
    g_ui_active_record_scan_latch = 0;
    if (EF_U8(object + 0x5au) == 0) {
        refresh_record_selection(object);
        return;
    }
    EF_U8(object + 0x58u) = 0;
    if (g_flight_world_active != 0)
        run_page_text_9e508(EF_S32(object + 0x2cu) >> 16, 4);
    step_flight_object_8a318(object);
}

/* 0x898d4, 80 bytes. */
void force_select_898d4(ef_addr32 object)
{
    uint8_t saved = EF_U8(object + 0x5au);
    uint8_t type;
    EF_U8(object + 0x58u) = 1;
    g_ui_active_record_scan_latch = 1;
    EF_U8(object + 0x5au) = 1;
    type = EF_U8(object + 0x18u);
    if (type == 5 || type == 8)
        EF_U8(object + 0x58u) = 0;
    if (g_flight_world_active != 0)
        run_page_text_9e508(EF_S32(object + 0x2cu) >> 16, 3);
    step_flight_object_8a318(object);
    EF_U8(object + 0x5au) = saved;
}

/* 0x8b9e8, 71 bytes. Find the list node (list dword 0x12db5c, next at +0x1d) whose coordinates match; returns its word +0x1b or -1. */
uint32_t find_cell_8b9e8(int16_t x, int16_t z)
{
    uint32_t gx = ((uint32_t)(int32_t)x << 19) + 0x40000u;
    uint32_t gz = ((uint32_t)(int32_t)z << 19) + 0x40000u;
    ef_addr32 node = g_effect_list;
    while (node != 0) {
        if (gx == EF_U32(node + 0xfu) && gz == EF_U32(node + 0x17u))
            return EF_U16(node + 0x1bu);
        node = EF_U32(node + 0x1du);
    }
    return 0xffffffffu;
}

/* 0x8daa0, 126 bytes. Copy flag bit 2 of word +0x26 into bit 3 and announce it. */
void toggle_flag_8daa0(int16_t unit)
{
    ef_addr32 record = lookup_filtered_indexed_object((int32_t)unit);
    if (record == 0)
        return;
    copy_flag_bit(record, 0x26u, 2, 3);
    if (EF_U8(0x001285a1u + (uint32_t)EF_UNIT(record)->aircraft * 0xe5u) != 1 || g_flight_world_active == 0)
        return;
    run_page_text_9e508(EF_UNIT(record)->page, ((EF_UNIT(record)->flags3 & 8u) == 0) + 7u);
}

/* 0x8db20, 95 bytes. Follow the landing gear bit (6 of word +0x24) in the
 * shown state (bit 7) and run the page text for it. */
void show_unit_landing_gear(int16_t unit)
{
    ef_addr32 record = lookup_filtered_indexed_object((int32_t)unit);
    if (record == 0)
        return;
    copy_flag_bit(record, 0x24u, 6, 7);
    if (g_flight_world_active != 0)
        run_page_text_9e508(EF_UNIT(record)->page, ((EF_UNIT(record)->flags & 0x80u) == 0) + 3u);
}

/* 0x8db80, 95 bytes. Follow the refuelling probe bit (10 of word +0x24) in
 * the shown state (bit 11) and run the page text for it. */
void show_unit_probe(int16_t unit)
{
    ef_addr32 record = lookup_filtered_indexed_object((int32_t)unit);
    if (record == 0)
        return;
    copy_flag_bit(record, 0x24u, 10, 11);
    if (g_flight_world_active != 0)
        run_page_text_9e508(EF_UNIT(record)->page, ((EF_UNIT(record)->flags2 & 8u) == 0) + 0x0du);
}

/* 0x8dbe0, 95 bytes. Follow the airbrake bit (8 of word +0x24) in the shown
 * state (bit 9) and run the page text for it. */
void show_unit_airbrake(int16_t unit)
{
    ef_addr32 record = lookup_filtered_indexed_object((int32_t)unit);
    if (record == 0)
        return;
    copy_flag_bit(record, 0x24u, 8, 9);
    if (g_flight_world_active != 0)
        run_page_text_9e508(EF_UNIT(record)->page, ((EF_UNIT(record)->flags2 & 2u) != 0) + 0x14u);
}

/* 0x8dc40, 82 bytes. Follow the afterburner bit (0 of word +0x24) in the
 * shown state (bit 5) and run the page text for it. */
void show_unit_afterburner(int16_t unit)
{
    ef_addr32 record = lookup_filtered_indexed_object((int32_t)unit);
    if (record == 0)
        return;
    copy_flag_bit(record, 0x24u, 0, 5);
    if (g_flight_world_active != 0)
        run_page_text_9e508(EF_UNIT(record)->page, ((EF_UNIT(record)->flags & 0x20u) == 0) + 9u);
}

/* 0x8dc94, 95 bytes. Follow the drag chute bit (12 of word +0x24) in the
 * shown state (bit 14) and run the page text for it. */
void show_unit_drag_chute(int16_t unit)
{
    ef_addr32 record = lookup_filtered_indexed_object((int32_t)unit);
    if (record == 0)
        return;
    copy_flag_bit(record, 0x24u, 12, 14);
    if (g_flight_world_active != 0)
        run_page_text_9e508(EF_UNIT(record)->page, ((EF_UNIT(record)->flags2 & 0x40u) == 0) + 5u);
}

/* 0x73d1c, 52 bytes. Clear a unit flag one time in five. */
void clear_unit_flag_73d1c(int16_t unit_id)
{
    ef_addr32 unit = lookup_filtered_indexed_object(unit_id);

    if (unit == 0)
        return;
    if ((half_word_9c960() & 0xffffu) % 5u == 0)
        EF_UNIT(unit)->jammed = 0;
}

/* 0x39e0c, 208 bytes. Claim a free slot in the 4-byte slot table for a unit and mark its owner. */
void claim_unit_slot_39e0c(int16_t unit_id)
{
    ef_addr32 unit = lookup_filtered_indexed_object((int32_t)unit_id);
    ef_addr32 slots;
    uint8_t count;
    uint8_t i;

    if (unit == 0)
        return;
    slots = g_slot_pointer_table;
    if (EF_UNIT(unit)->aircraft == 0x22)
        EF_U8(EF_FLIGHT_GROUP(EF_UNIT(unit)->flight)->side + 0x001fcc66u) = 1;
    count = g_unit_slot_count;
    for (i = 0; i < count; i++) {
        ef_addr32 slot = slots + (uint32_t)i * 4u;

        /* ORIGINAL BUG: the free test reads the high word of the first dword, i.e. +2. */
        if (((int32_t)EF_U32(slot) >> 16) == 0xff && EF_UNIT(unit)->tanker_row == 0xff) {
            EF_U16(slot) = 0;
            EF_U16(slot + 2u) = (uint16_t)unit_id;
            EF_UNIT(unit)->tanker_row = i;
        }
        count = g_unit_slot_count;
    }
    g_slot_pointer_table = slots;
    if (EF_UNIT(unit)->tanker_row == 0xff)
        ui_report_missing_record(0x00183540u);
}

/* 0x394e0, 104 bytes. Consume the pending request at 0x1a3608 and apply it through 0x1d5cc. */
void apply_pending_394e0(void)
{
    int32_t x, y;
    uint32_t type, size;
    int16_t value;
    uint32_t extra;
    if (EF_U8(0x001a3608u) == 0)
        return;
    x = EF_S16(0x001a360du);
    y = EF_S16(0x001a3615u);
    size = EF_U16(0x001a3611u);
    EF_U8(0x001a3608u) = 0;
    type = EF_U16(0x001a3609u);
    value = (int16_t)centre_view_sample_39744(y, type, x, size);
    if (value >= 0x70 && value <= 0x8f)
        extra = EF_U32(0x00425bd8u);
    else
        extra = EF_U32(0x00425bdau);
    dispatch_two_object_events(0x001a3609u, (int32_t)extra >> 16);
}

/* 0x39db0, 20 bytes. AL count; six registers preserved, plain RET.
 * Sole caller 39dd4 passes ten. */
void alloc_slot_table_39db0(uint8_t count)
{
    g_slot_pointer_table = guest_callptr_eax_ret_x(g_allocation_callback, (uint32_t)count * 4u);
}

/* 0x39dc4, 72 bytes. Allocate the table of ten follow slots and mark all as
 * free. */
void init_follow_slots(void)
{
    uint8_t count;
    uint8_t i;
    g_unit_slot_count = 10;
    alloc_slot_table_39db0(10);
    count = g_unit_slot_count;
    for (i = 0; i < count; ++i) {
        ef_addr32 table = g_slot_pointer_table;
        EF_U16(table + (uint32_t)i * 4u + 2u) = 0xffu;
        EF_U16(table + (uint32_t)i * 4u) = 0;
    }
    g_unit_slot_count = count;
}
