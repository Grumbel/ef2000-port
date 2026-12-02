/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* Sound object teardown, controller reset and stream refill. */

/* 0x117aa2, 44 bytes. Zero the buffer at +0x50 (length at +0x4c) of a record (cdecl, record on the stack). */
void clear_buffer_117aa2(uint32_t u0, uint32_t u1, uint32_t u2, uint32_t u3, ef_addr32 rec)
{
    uint32_t i;
    uint32_t length = EF_U32(rec + 0x4cu);
    ef_addr32 buf = EF_U32(rec + 0x50u);
    (void)u0; (void)u1; (void)u2; (void)u3;
    for (i = 0; i < length; i++)
        EF_U8(buf + i) = 0;
}

/* 0x105da0, 149 bytes. Destroy a sound object: if it was started, stop it, clear its buffer, run 0x117a0f twice, trace 0xa; then trace its field 0xc, free the channel table (count at +0x60, 0x894 bytes each), the buffer and the 0x8c-byte record (cdecl, record on the stack). */
void destroy_sound_object_105da0(uint32_t u0, uint32_t u1, uint32_t u2, uint32_t u3, ef_addr32 rec)
{
    (void)u0; (void)u1; (void)u2; (void)u3;
    if (EF_U32(rec + 0x54u) != 0) {
        stop_object_105334(rec);
        clear_buffer_117aa2(0, 0, 0, 0, rec);
        convert_dig_output_buffer_117a0f(rec, 0);
        convert_dig_output_buffer_117a0f(rec, 1);
        trace_call_101ff4(0xa);
    }
    trace_call_102384(EF_U32(rec + 0xcu));
    nop_10483c();
    free_block_1047c4(EF_U32(rec + 0x5cu), EF_U32(rec + 0x60u) * 0x894u);
    free_block_1047c4(EF_U32(rec + 0x50u), EF_U32(rec + 0x4cu));
    free_block_1047c4(rec, 0x8cu);
}

/* 0x114058, 171 bytes. Reset the controllers of a state-4 sound record: set state 8, run 0x112808, then for each of its 16 channels send controller 0x40 / 0x70 (control change) events and clear or retrigger the per-channel entries whose values are 0x40 or more (cdecl, record on the stack). */
void reset_controllers_114058(uint32_t u0, uint32_t u1, uint32_t u2, uint32_t u3, ef_addr32 rec)
{
    ef_addr32 p;
    ef_addr32 owner;
    (void)u0; (void)u1; (void)u2; (void)u3;
    if (rec == 0 || EF_U32(rec + 4u) != 4u)
        return;
    EF_U32(rec + 4u) = 8;
    guest_fn_112808_x(rec);
    owner = EF_U32(rec);
    for (p = rec; p != rec + 0x40u; p += 4u) {
        uint32_t channel = EF_U32(p + 0x94u);
        if (EF_S32(p + 0x454u) >= 0x40)
            append_midi_event_111e40(0, 0, 0, 0, owner, channel | 0xb0u, 0x40u, 0);
        if (EF_S32(p + 0x1d4u) >= 0x40)
            EF_U32(owner + channel * 4u + 0x20u) = 0;
        if (EF_S32(p + 0x254u) >= 0x40)
            append_midi_event_111e40(0, 0, 0, 0, owner, channel | 0xb0u, 0x70u, 0);
        if (EF_S32(p + 0x194u) >= 0x40)
            trace_call_103b5c(owner, channel + 1u);
    }
}

/* 0x10f1bf, 171 bytes. Refill a stream buffer (_filbuf): allocate it if missing, flush stdout-style linked streams, then read from the handle (or take a pushed-back console character for an unbuffered console stream); sets EOF (0x10) or error (0x20) flags; returns the byte count in the stream's count field. */
int32_t stream_refill_10f1bf(ef_addr32 stream)
{
    uint32_t flags;
    int32_t count;

    if (EF_U32(stream + 8u) == 0)
        alloc_stream_buffer_10f071(stream);
    if ((EF_U8(stream + 0xdu) & 0x20) != 0 && (EF_U8(stream + 0xdu) & 6) != 0)
        count_matching_streams(0x2000u);
    flags = EF_U32(stream + 0xcu);
    EF_U32(stream) = EF_U32(stream + 8u);
    EF_U8(stream + 0xcu) &= 0xfb;
    if ((flags & 0x2400u) == 0x2400u && EF_U32(stream + 0x10u) == 0) {
        int32_t ch;
        EF_U32(stream + 4u) = 0;
        ch = (int32_t)guest_fn_11d63f_x();
        if (ch != -1) {
            EF_U8(EF_U32(stream)) = (uint8_t)ch;
            EF_U32(stream + 4u) = 1;
        }
    } else {
        uint32_t want;
        if ((EF_U8(stream + 0xdu) & 4) != 0)
            want = 1;
        else
            want = EF_U32(stream + 0x14u);
        EF_U32(stream + 4u) = guest_fn_10f0e8_x(EF_U32(stream + 0x10u), EF_U32(stream), want);
    }
    count = EF_S32(stream + 4u);
    if (count <= 0) {
        if (count == 0) {
            EF_U8(stream + 0xcu) |= 0x10;
        } else {
            EF_U32(stream + 4u) = 0;
            EF_U8(stream + 0xcu) |= 0x20;
        }
    }
    return EF_S32(stream + 4u);
}

/* 0x11402c, 42 bytes. Start a record that is not yet state 1: trace-call it, reset its table record and link, and set state 4 (cdecl, record on the stack). */
void start_record_11402c(uint32_t u0, uint32_t u1, uint32_t u2, uint32_t u3, ef_addr32 rec)
{
    (void)u0; (void)u1; (void)u2; (void)u3;
    if (rec != 0 && EF_U32(rec + 4u) != 1u) {
        trace_call_103148(rec);
        reset_table_record_and_link_112bbc(0, 0, 0, 0, rec);
        EF_U32(rec + 4u) = 4;
    }
}

/* 0x1128e4. Replay the cached program, pitch bend, and controller
 * values when a MIDI channel is reassigned to a sequence. */
void EF_CDECL restore_midi_channel_1128e4(ef_addr32 sequence, uint32_t channel)
{
    static const struct {
        uint16_t offset;
        uint8_t controller;
    } controllers[] = {
        { 0x214, 0x6b },
        { 0x1d4, 0x6f },
        { 0x254, 0x70 },
        { 0x354, 0x01 },
        { 0x394, 0x07 },
        { 0x3d4, 0x0a },
        { 0x414, 0x0b },
        { 0x454, 0x40 },
        { 0x494, 0x5b },
        { 0x4d4, 0x5d },
        { 0x514, 0x06 }
    };
    ef_addr32 cache = sequence + channel * 4u;
    uint32_t value;
    unsigned i;

    value = EF_U32(cache + 0x294u);
    if (value != UINT32_MAX)
        guest_fn_1123a4_x(sequence, channel | 0xb0u, 0x72u, value, 0);

    value = EF_U32(cache + 0xd4u);
    if (value != UINT32_MAX)
        guest_fn_1123a4_x(sequence, channel | 0xc0u, value, 0, 0);

    value = EF_U32(cache + 0x154u);
    if (value != UINT32_MAX)
        guest_fn_1123a4_x(sequence, channel | 0xe0u, EF_U32(cache + 0x114u),
                         value, 0);

    for (i = 0; i < sizeof(controllers) / sizeof(controllers[0]); ++i) {
        value = EF_U32(cache + controllers[i].offset);
        if (value != UINT32_MAX)
            guest_fn_1123a4_x(sequence, channel | 0xb0u,
                             controllers[i].controller, value, 0);
    }
}

/* 0x1121e0. Cache the latest program, pitch bend, and recognized
 * controller values for each of the 16 MIDI channels. */
void EF_CDECL cache_midi_channel_event_1121e0(ef_addr32 cache, uint32_t status,
                                              uint32_t data1, uint32_t data2)
{
    ef_addr32 channel = cache + (status & 0x0fu) * 4u;
    unsigned offset;

    switch (status & 0xf0u) {
    case 0xc0:
        EF_U32(channel) = (uint8_t)data1;
        return;

    case 0xe0:
        EF_U32(channel + 0x40u) = (uint8_t)data1;
        EF_U32(channel + 0x80u) = (uint8_t)data2;
        return;

    case 0xb0:
        break;

    default:
        return;
    }

    switch (data1) {
    case 0x6e: offset = 0x0c0; break;
    case 0x6f: offset = 0x100; break;
    case 0x6b: offset = 0x140; break;
    case 0x70: offset = 0x180; break;
    case 0x72: offset = 0x1c0; break;
    case 0x73: offset = 0x200; break;
    case 0x77: offset = 0x240; break;
    case 0x01: offset = 0x280; break;
    case 0x07: offset = 0x2c0; break;
    case 0x0a: offset = 0x300; break;
    case 0x0b: offset = 0x340; break;
    case 0x40: offset = 0x380; break;
    case 0x5b: offset = 0x3c0; break;
    case 0x5d: offset = 0x400; break;
    case 0x06: offset = 0x440; break;
    default: return;
    }
    EF_U32(channel + offset) = (uint8_t)data2;
}

/* Release sustain and stop notes mapped to the physical MIDI channel. */
static void stop_midi_channel_notes(ef_addr32 driver, uint32_t index)
{
    ef_addr32 sequence;
    uint32_t remaining;

    append_midi_event_111e40(0, 0, 0, 0, driver, index | 0xb0u, 0x40u, 0);

    sequence = EF_U32(driver + 0x18u);
    for (remaining = EF_U32(driver + 0x1cu); remaining != 0; --remaining) {
        if (EF_U32(sequence + 4u) != 1u) {
            unsigned i;

            for (i = 0; i < 32; ++i) {
                ef_addr32 note_slot = sequence + i * 4u;
                uint32_t note_channel = EF_U32(note_slot + 0x558u);

                if (note_channel != UINT32_MAX &&
                    EF_U32(sequence + 0x94u + note_channel * 4u) == index) {
                    guest_fn_1123a4_x(sequence, note_channel | 0x80u,
                                     EF_U32(note_slot + 0x5d8u), 0, 0);
                    EF_U32(note_slot + 0x558u) = UINT32_MAX;
                }
            }
        }
        sequence += 0x718u;
    }
}

/* 0x114878. Release a locked MIDI channel, stop its active notes,
 * then restore the controller values of the sequence that owned it. */
void EF_CDECL release_midi_channel_114878(ef_addr32 driver, uint32_t channel)
{
    uint32_t index = channel - 1u;
    ef_addr32 channel_fields = driver + index * 4u;
    ef_addr32 sequence;

    if (EF_U32(channel_fields + 0x20u) != 1u)
        return;

    ++EF_U32(driver + 0x14u);
    EF_U32(channel_fields + 0x20u) = EF_U32(channel_fields + 0x120u);
    EF_U32(channel_fields + 0xe0u) = EF_U32(channel_fields + 0xa0u);
    stop_midi_channel_notes(driver, index);

    sequence = EF_U32(channel_fields + 0xa0u);
    if (sequence != 0 && EF_U32(sequence + 4u) != 1u)
        restore_midi_channel_1128e4(sequence, index);
    --EF_U32(driver + 0x14u);
}

/* Search from channel 9 down to channel 2 so ties keep the highest
 * channel. Protected channels are considered only as a fallback. */
static unsigned find_midi_channel_to_lock(ef_addr32 driver, int allow_protected)
{
    int32_t fewest_notes = INT32_MAX;
    unsigned channel;
    unsigned selected = 0;

    for (channel = 8; channel != 0; --channel) {
        ef_addr32 fields = driver + channel * 4u;
        uint32_t lock = EF_U32(fields + 0x20u);
        int32_t notes;

        if (lock == 1u || (lock == 2u && !allow_protected))
            continue;

        notes = EF_S32(fields + 0x160u);
        if (notes < fewest_notes) {
            selected = channel;
            fewest_notes = notes;
        }
    }
    return selected;
}

/* 0x1146ec. Reserve one MIDI channel and return its one-based number,
 * or zero when no channel is eligible. */
uint32_t EF_CDECL lock_midi_channel_1146ec(ef_addr32 driver)
{
    unsigned selected;
    ef_addr32 fields;

    ++EF_U32(driver + 0x14u);
    selected = find_midi_channel_to_lock(driver, 0);
    if (selected == 0)
        selected = find_midi_channel_to_lock(driver, 1);

    if (selected != 0) {
        uint32_t previous_lock;

        stop_midi_channel_notes(driver, selected);
        fields = driver + selected * 4u;
        EF_U32(fields + 0x60u) = 0;
        previous_lock = EF_U32(fields + 0x20u);
        EF_U32(fields + 0x20u) = 1u;
        EF_U32(fields + 0x120u) = previous_lock;
        EF_U32(fields + 0xa0u) = EF_U32(fields + 0xe0u);
        ++selected;
    }

    --EF_U32(driver + 0x14u);
    return selected;
}

extern uint32_t g_dig_service_active;
extern uint32_t g_dig_service_irq_enabled;
extern uint32_t g_dig_service_irq_state;
extern ef_addr32 g_dig_service_driver;
extern ef_addr32 g_dig_service_sample;
extern uint32_t g_dig_service_samples_left;
extern int32_t g_dig_service_buffer_index;
extern uint32_t g_dig_service_mixed_samples;
extern uint16_t g_dig_service_buffer_message[4];

/* 0x105648. Mix into the newly available digital-audio buffer. */
void EF_CDECL service_digital_audio_105648(ef_addr32 driver)
{
    ef_addr32 state;

    if (g_dig_service_active != 0)
        return;

    g_dig_service_active = 1;
    g_dig_service_driver = driver;
    if (g_dig_service_irq_enabled != 0)
        g_dig_service_irq_state = tail_jump_101f70(0);

    state = g_dig_service_driver;
    if (EF_U32(state + 0x54u) != 0) {
        g_dig_service_buffer_index = EF_S16(EF_U32(state + 0x34u));
        if (g_dig_service_buffer_index != -1 &&
            (uint32_t)g_dig_service_buffer_index != EF_U32(state + 0x38u)) {
            EF_U32(state + 0x38u) = (uint32_t)g_dig_service_buffer_index;
            clear_buffer_117aa2(0, 0, 0, 0, state);

            state = g_dig_service_driver;
            g_dig_service_mixed_samples = 0;
            g_dig_service_samples_left = EF_U32(state + 0x60u);
            g_dig_service_sample = EF_U32(state + 0x5cu);
            while (g_dig_service_samples_left != 0) {
                if (EF_U32(g_dig_service_sample + 4u) == 4u) {
                    ++g_dig_service_mixed_samples;
                    mix_digital_sample_1177f4(g_dig_service_sample);
                }
                --g_dig_service_samples_left;
                g_dig_service_sample += 0x894u;
            }

            state = g_dig_service_driver;
            EF_U32(state + 0x64u) = g_dig_service_mixed_samples;
            convert_dig_output_buffer_117a0f(state, (uint32_t)g_dig_service_buffer_index ^ 1u);

            state = g_dig_service_driver;
            if ((EF_U8(state + 0x1cu) & 0x10u) != 0) {
                g_dig_service_buffer_message[2] = 0;
                g_dig_service_buffer_message[3] = (uint16_t)g_dig_service_buffer_index ^ 1u;
                guest_fn_101f88(EF_U32(state), 0x405u,
                                (ef_addr32)(uintptr_t)g_dig_service_buffer_message, 0);
            }

            state = g_dig_service_driver;
            if (EF_U32(state + 0x64u) != 0) {
                EF_U32(state + 0x58u) = 0;
            } else {
                uint32_t idle_count = EF_U32(state + 0x58u);

                EF_U32(state + 0x58u) = idle_count + 1u;
                if (idle_count == 2u)
                    stop_object_105334(state);
            }
        }
    }
    if (g_dig_service_irq_enabled != 0)
        forward_to_1111e5_101f78(0, 0, 0, 0, g_dig_service_irq_state);
    g_dig_service_active = 0;
}
