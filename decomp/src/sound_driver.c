/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The game's side of the sound library: samples and music. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x81394, 179 bytes. Queue the speech samples of the word list LIST (count,
 * then sample indices, ended by 0xffff) while they fit the rest of the
 * speech buffer (0x12b118): each index is appended to the queue at 0x1fc97e
 * (count 0x1fc9f8, at most 0x14) and its length subtracted. Returns SUM plus
 * the lengths queued; 0 when speech is off and SUM unchanged when SUM or
 * LIST is null. */
uint32_t queue_speech_samples(uint32_t unused, uint32_t list, uint32_t sum)
{
    uint32_t p = list;
    int16_t i = 1;
    (void)unused;
    if (g_speech_on == 0u)
        return 0u;
    if (sum == 0u || list == 0u)
        return sum;
    if (!((int16_t)i <= (int16_t)EF_U16(list)))
        return sum;
    p = list + 2u;
    for (;;) {
        uint32_t cost, slot;
        if (EF_U16(p) == 0xffffu)
            return sum;
        if ((int32_t)EF_U32(0x001fc9f8u) >= 0x14)
            return sum;
        cost = get_sample_length(EF_U32(g_speech_sample_table + (uint32_t)(int32_t)(int16_t)EF_U16(p) * 4u));
        if ((int32_t)cost > (int32_t)g_speech_buffer_remaining - 1)
            return sum;
        slot = EF_U32(0x001fc9f8u) + 1u;
        EF_U16(0x001fc97eu + slot * 2u) = EF_U16(p);
        EF_U32(0x001fc9f8u) = slot;
        g_speech_buffer_remaining = g_speech_buffer_remaining - cost;
        sum += cost;
        i++;
        p += 2u;
        if (!((int16_t)i <= (int16_t)EF_U16(list)))
            return sum;
    }
}

/* 0x98198, 230 bytes. Pick the music/sound mode for the selected object (high word of 0x1f71c8, 0x7489c) and switch to it: only while byte 0x420a72 is set and byte 0x420a70 is 1. The mode follows the object's state byte +0x16c minus one (0 for unknown states, 1 for 1/2/4/5/16, 3 for 8/13, 2 when there is no object or for 3/7/11/12/14, and for 0/6/9/10/15 1 + ... 2 when byte 0x12dd0e or word 0x1a81ce is set, else 0, clearing byte 0x12dd0e). Unless the mode equals byte 0x12dd0d: when the pair from 0xd5fa8 is (0, multiple of 8) or byte 0x12dd0c is clear, reset the old slot (0x980e8), select the new (0x98050) and remember it in 0x12dd0d with 0x12dd0c set. */
void update_sound_mode_98198(void)
{
    static const uint8_t modes[17] = {4, 1, 1, 2, 1, 1, 4, 2, 3, 4, 4, 2, 2, 3, 2, 4, 1};
    ef_addr32 obj;
    uint32_t pair[2];
    uint8_t mode;
    if (g_ui_status_flag_c == 0u || g_sound_slot_mode != 1u)
        return;
    obj = lookup_filtered_indexed_object(g_watched_unit);
    guest_fn_d5fa8_x(ef_guest_address(&pair[1]), ef_guest_address(&pair[0]));
    if (obj == 0u) {
        mode = 2u;
    } else {
        uint8_t k = (uint8_t)(EF_U8(obj + 0x16cu) - 1u);
        if (k > 0x10u) {
            mode = 0u;
        } else {
            switch (modes[k]) {
            case 1: mode = 1u; break;
            case 2: mode = 2u; break;
            case 3: mode = 3u; break;
            default:
                mode = (g_map_marker_alternate != 0u || g_hostile_contact_count != 0u) ? 2u : 0u;
                g_map_marker_alternate = 0u;
                break;
            }
        }
    }
    if (mode == g_active_sound_slot)
        return;
    if (!(pair[1] == 0u && pair[0] != 0u && (int32_t)pair[0] % 8 == 0) && g_sound_slot_selected != 0u)
        return;
    reset_sound_slot_980e8(g_active_sound_slot);
    select_sound_slot_98050(mode);
    g_active_sound_slot = mode;
    g_sound_slot_selected = 1u;
}

/* 0xd5d18, 188 bytes. "InitMusic": start the MIDI driver once (returns -1
 * when it already runs). Set the GTL file name prefix A, start the sound
 * library, install the driver from MDI.INI into 0x420a6c (reporting a
 * failure through 0x132a74), allocate the sequence handle 0x420a64, set the
 * music volume, register the exit handler 0xd5cc4 and return the driver
 * type. */
uint32_t init_music(uint32_t a)
{
    if (g_midi_driver_ready != 0u)
        return 0xffffffffu;
    g_midi_driver_ready = 1u;
    AIL_set_GTL_filename_prefix(a);
    start_sound_library();
    if (AIL_install_MDI_INI(0x00420a6cu) != 0u) {
        AIL_shutdown();
        g_midi_driver_ready = 0u;
        EF_U8(0x0015bac5u) = 0u;
        guest_callptr2_x(g_gui_error_hook, 0x0018f858u, EF_U32(0x0015b964u));
    }
    g_midi_sequence = AIL_allocate_sequence_handle(g_midi_driver);
    if (g_midi_sequence == 0u)
        guest_callptr2_x(g_gui_error_hook, 0x0018f868u, 0x004dd6b0u);
    set_music_volume(g_ui_status_flag_b);
    push_handler_9c3cf(0x000d5cc4u);
    return AIL_MDI_driver_type(g_midi_driver);
}

/* 0xd5e0c, 179 bytes. Play the MIDI sequence REC (size at +5, address at +9)
 * in an endless loop: touch each of its pages, lock its memory, initialize
 * the sequence handle with it, start it and remember REC at 0x420a68.
 * Returns 1 for a null REC, otherwise 0 (also without a MIDI driver). */
uint32_t play_midi_sequence(ef_addr32 rec)
{
    uint32_t off;
    if (g_midi_driver_ready == 0u)
        return 0u;
    if (rec == 0u)
        return 1u;
    for (off = 0u; (int32_t)off < (int32_t)EF_U32(rec + 5u); off += 0x1000u)
        (void)EF_U8(EF_U32(rec + 9u) + off);
    lock_memory(EF_U32(rec + 9u), EF_U32(rec + 5u));
    if ((int32_t)AIL_init_sequence(g_midi_sequence, EF_U32(rec + 9u), 0u) <= 0)
        guest_callptr1_x(g_gui_error_hook, 0x0018f880u);
    AIL_set_sequence_loop_count(g_midi_sequence, 0u);
    AIL_start_sequence(g_midi_sequence);
    EF_U32(0x00420a68u) = rec;
    return 0u;
}

/* 0xd6e58, 303 bytes. "InitSamplePlayer": start the digital audio driver.
 * When both configuration bytes 0x15bac6 and 0x15bac7 are zero clear the
 * three state bytes (0x15bac4, 0x15bac6, 0x15bac7) and return -1. Otherwise,
 * unless it already runs (byte 0x15bac4), start the sound library, set its
 * preferences, install the driver from DIG.INI into 0x420e0c (on failure
 * shut down, clear the state bytes and report) and allocate and initialize
 * the 14 sample handles at 0x420dd0. Returns 0 on success. */
uint32_t init_sample_player(void)
{
    uint32_t i;
    if (g_mode_input_enabled_b == 0u && g_mode_input_enabled_a == 0u) {
        g_mode_input_enabled_a = 0u;
        g_sfx_driver_ready = 0u;
        g_mode_input_enabled_b = 0u;
        return 0xffffffffu;
    }
    if (g_sfx_driver_ready != 0u)
        return 0u;
    start_sound_library();
    (void)AIL_set_preference(1u, 0x5622u);
    (void)AIL_set_preference(0u, 0x64u);
    (void)AIL_set_preference(8u, 0u);
    (void)AIL_set_preference(7u, 1u);
    (void)AIL_set_preference(4u, 0xeu);
    if (AIL_install_DIG_INI(0x00420e0cu) != 0u) {
        (void)AIL_shutdown();
        g_sfx_driver_ready = 0u;
        g_mode_input_enabled_a = 0u;
        g_mode_input_enabled_b = 0u;
        guest_callptr2_x(g_gui_error_hook, 0x0018f938u, EF_U32(0x0015bac8u));
    }
    for (i = 0u; i != 0x38u; i += 4u) {
        AIL_set_digital_master_volume(g_sfx_driver_handle, g_ui_status_flag_a);
        EF_U32(0x00420dd0u + i) = AIL_allocate_sample_handle(g_sfx_driver_handle);
        if (EF_U32(0x00420dd0u + i) == 0u)
            guest_callptr1_x(g_gui_error_hook, 0x0018f950u);
        AIL_init_sample(EF_U32(0x00420dd0u + i));
    }
    g_sfx_driver_ready = 1u;
    return 0u;
}

/* 0xd6ffc, 65 bytes. Free the data of a list of sample records, which ends
 * with an empty name: unlock and free the data (+0x1c, length +0x18) when
 * there is any and clear the pointer. */
void free_sample_list(uint32_t list)
{
    for (;;) {
        uint32_t rec = EF_U32(list);
        uint32_t base;
        uint32_t length;
        if (EF_U8(rec) == 0u)
            return;
        base = EF_U32(rec + 0x1cu);
        length = EF_U32(rec + 0x18u);
        if (base != 0u && length != 0u) {
            unlock_memory(base, length);
            tail_jump_c3f80(EF_U32(EF_U32(list) + 0x1cu));
        }
        rec = EF_U32(list);
        list += 4u;
        EF_U32(rec + 0x1cu) = 0u;
    }
}

/* 0xd7158, 348 bytes. "PlaySample": play the sample record REC on channel
 * CHAN (< 0xe, else an error). Nothing happens unless it has data, the
 * driver runs and its flag +0xd is set; without a length the record at +0x1c
 * is used. Touch every page of the data and lock it, then set address, rate,
 * volume (VOL, or the volume of the record), loop count (PAN) and the end
 * callback 0xd710c, count the sample in 0x15bad0 and start it. */
void play_sample(uint32_t chan, uint32_t pan, uint32_t rec, uint32_t vol)
{
    uint32_t r = rec;
    uint32_t len, i, h, v;
    uint8_t c = (uint8_t)chan;
    if (EF_U32(r + 0x1cu) == 0u || g_sfx_driver_ready == 0u || EF_U8(r + 0xdu) == 0u)
        return;
    if (c >= 0xeu)
        guest_callptr2_x(g_gui_error_hook, 0x0018f998u, c);
    if (EF_U32(r + 0x18u) == 0u)
        r = EF_U32(r + 0x1cu);
    len = EF_U32(r + 0x18u);
    for (i = 0u; (int32_t)i < (int32_t)len; i += 0x1000u)
        (void)EF_U8(EF_U32(r + 0x1cu) + i);
    lock_memory(EF_U32(r + 0x1cu), EF_U32(r + 0x18u) - 1u);
    h = EF_U32(0x00420dd0u + c * 4u);
    AIL_set_sample_type(h, 0u, 0u);
    AIL_set_sample_address(h, EF_U32(r + 0x1cu), EF_U32(r + 0x18u));
    AIL_set_sample_playback_rate(h, 0x5622u);
    v = vol != 0u ? vol : (uint32_t)((int32_t)EF_U32(r + 0xfu) >> 16);
    AIL_set_sample_volume(h, v & 0xffu);
    AIL_set_sample_playback_rate(h, EF_U16(r + 0xfu));
    AIL_set_sample_loop_count(h, pan);
    AIL_register_EOS_callback(h, 0x000d710cu);
    EF_U32(0x0015bad0u) = EF_U32(0x0015bad0u) + 1u;
    AIL_start_sample(h);
}

/* 0xd72b4, 259 bytes. Play SIZE bytes (EBX) of the sample OBJ (EDX; data at
 * +0x1c) on channel IDX (AL) with rate 0x5622, volume 0x78 and the end
 * callback 0xd7138. Returns 0 without driver or sample or while the channel
 * plays, else 1. */
uint32_t play_speech_sample(uint32_t idx, ef_addr32 obj, uint32_t size)
{
    uint32_t voice = idx & 0xffu;
    uint32_t off;
    uint32_t p;
    volatile uint8_t touch;
    if (g_sfx_driver_ready == 0u || obj == 0u)
        return 0u;
    if ((uint8_t)sample_channel_is_done(voice) == 0u)
        return 0u;
    off = 0u;
    if ((int32_t)size > 0) {
        p = EF_U32(obj + 0x1cu);
        do {
            touch = EF_U8(p);
            off += 0x1000u;
            p += 0x1000u;
        } while ((int32_t)off < (int32_t)size);
    }
    (void)touch;
    lock_memory(obj, size - 1u);
    AIL_init_sample(EF_U32(0x00420dd0u + voice * 4u));
    (void)AIL_set_sample_type(EF_U32(0x00420dd0u + voice * 4u), 0u, 0u);
    AIL_set_sample_playback_rate(EF_U32(0x00420dd0u + voice * 4u), 0x5622u);
    AIL_set_sample_volume(EF_U32(0x00420dd0u + voice * 4u), 0x78u);
    (void)AIL_register_EOS_callback(EF_U32(0x00420dd0u + voice * 4u), 0x000d7138u);
    (void)AIL_set_sample_address(EF_U32(0x00420dd0u + voice * 4u), EF_U32(obj + 0x1cu), size);
    AIL_start_sample(EF_U32(0x00420dd0u + voice * 4u));
    return 1u;
}

/* 0xd7764, 118 bytes. (ret 12) Create a sample record (0x25 bytes) with the
 * name EAX, the enabled flag +0xd (EDX), the priority +0xe (EBX), the rate
 * +0xf (ECX) and, from the stack, the volume +0x11, the range +0x13 and the
 * play-alone flag +0x17. Reports an error through 0x132a74 when allocation
 * fails. */
uint32_t create_sample(uint32_t name, uint32_t b13, uint32_t b14, uint32_t w15, uint32_t w17, uint32_t d19, uint32_t b23)
{
    uint32_t rec = allocate_heap_fc795(0x25u);
    if (rec == 0u)
        guest_callptr1_x(g_gui_error_hook, 0x0018fa70u);
    fill_bytes_b3fb0(rec, 0u, 0x25u);
    copy_string_9d749(rec, name);
    EF_U16(rec + 0xfu) = (uint16_t)w15;
    EF_U8(rec + 0xdu) = (uint8_t)b13;
    EF_U8(rec + 0xeu) = (uint8_t)b14;
    EF_U16(rec + 0x11u) = (uint16_t)w17;
    EF_U32(rec + 0x13u) = d19;
    EF_U8(rec + 0x17u) = (uint8_t)b23;
    return rec;
}

/* 0xd6df0, 49 bytes. Lock the code that runs in interrupts: the sample
 * callbacks (0xd7108, 0x48 bytes) and the unlock function (0x1048b4, 0x400
 * bytes). */
void lock_sample_callbacks(void)
{
    lock_memory(0x000d7108u, 0x000d7150u - 0x000d7108u);
    lock_memory(0x001048b4u, 0x400u);
}

/* 0xd710c, 44 bytes. End callback of a sample (cdecl): when its loop count
 * (+0x30) is 1, unlock its memory and set the pan back to the middle (0x40). */
void sample_ended(ef_addr32 rec)
{
    if (EF_U32(rec + 0x30u) == 1u) {
        unlock_memory(EF_U32(rec + 8u), EF_U32(rec + 0x10u) - 1u);
        AIL_API_set_sample_pan(rec, 0x40u);
    }
}

/* 0xd5ec0, 75 bytes. Stop the MIDI sequence, unlock the memory of its record
 * BLOCK (address +9, size +5) and reset the channels; forget BLOCK when it
 * is the current sequence at 0x420a68. */
void stop_midi_sequence(ef_addr32 block)
{
    if (g_midi_driver_ready == 0u)
        return;
    AIL_end_sequence(g_midi_sequence);
    unlock_memory(EF_U32(block + 9u), EF_U32(block + 5u) - 1u);
    midi_reset_channels_d6024();
    if (block == EF_U32(0x00420a68u))
        EF_U32(0x00420a68u) = 0u;
}

/* 0xd605c, 23 bytes. Send a MIDI channel message (status and two data bytes)
 * to the driver. */
void send_midi_message(uint32_t a, uint32_t b, uint32_t c)
{
    AIL_send_channel_voice_message(g_midi_driver, 0u, a, b, c);
}

/* 0xd6f88, 8 bytes. Whether the digital audio driver runs. */
uint32_t sample_player_ready(void)
{
    return g_sfx_driver_ready;
}

/* 0xd6d5c, 26 bytes. When bit 1 of g_joystick_axes_present is set store the
 * hat position 0x420da0 at DESTINATION; return whether it was. */
uint8_t read_joystick_hat(ef_addr32 destination)
{
    if (g_joystick_axes_present & 2u) {
        EF_U32(destination) = EF_U32(0x00420da0u);
        return 1;
    }
    return 0;
}

/* 0xd6dc4, 43 bytes. Start the AIL library once, lock the callbacks and
 * register the exit handler 0xd6da0. */
void start_sound_library(void)
{
    if (EF_U8(0x0015bac5u) == 0) {
        guest_fn_101c54();
        EF_U8(0x0015bac5u) = 1;
        guest_fn_d6df0();
        push_handler_9c3cf(0xd6da0u);
    }
}

/* 0xd6f90, 22 bytes. Load every sample of a list of records, which ends with
 * an empty name. */
void load_sample_list(ef_addr32 list)
{
    while (EF_U8(EF_U32(list)) != 0) {
        load_sample_file(EF_U32(list));
        list += 4u;
    }
}
