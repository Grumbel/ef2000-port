/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Channels of the MIDI driver: controllers, volume, locking and events. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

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

/* 0x112bd8, 54 bytes. Send controller 7 (volume) for each of the 16 channels whose stored value is not -1. */
void send_channel_volumes_112bd8(ef_addr32 player)
{
    uint32_t ch;

    for (ch = 0; ch < 16; ch++) {
        uint32_t v = EF_U32(player + 0x394u + ch * 4u);
        if (v != 0xffffffffu)
            guest_fn_1123a4_x(player, ch | 0xb0u, 7, v, 0);
    }
}

/* 0x114058, 171 bytes. Reset the controllers of a state-4 sound record: set state 8, run 0x112808, then for each of its 16 channels send controller 0x40 / 0x70 (control change) events and clear or retrigger the per-channel entries whose values are 0x40 or more (cdecl, record on the stack). */
void AIL_API_stop_sequence(ef_addr32 rec)
{
    ef_addr32 p;
    ef_addr32 owner;
    if (rec == 0 || EF_U32(rec + 4u) != 4u)
        return;
    EF_U32(rec + 4u) = 8;
    guest_fn_112808_x(rec);
    owner = EF_U32(rec);
    for (p = rec; p != rec + 0x40u; p += 4u) {
        uint32_t channel = EF_U32(p + 0x94u);
        if (EF_S32(p + 0x454u) >= 0x40)
            append_midi_event_111e40(owner, channel | 0xb0u, 0x40u, 0);
        if (EF_S32(p + 0x1d4u) >= 0x40)
            EF_U32(owner + channel * 4u + 0x20u) = 0;
        if (EF_S32(p + 0x254u) >= 0x40)
            append_midi_event_111e40(owner, channel | 0xb0u, 0x70u, 0);
        if (EF_S32(p + 0x194u) >= 0x40)
            AIL_release_channel(owner, channel + 1u);
    }
}

/* 0x1142cc, 75 bytes. When the value at the argument changes, resend the channel volumes of every active (state 4) channel of the player. */
void AIL_API_set_XMIDI_master_volume(ef_addr32 player, uint32_t value)
{
    uint32_t count;
    ef_addr32 ch;

    if (value == EF_U32(player + 0x1b0u))
        return;
    count = EF_U32(player + 0x1cu);
    EF_U32(player + 0x1b0u) = value;
    EF_U32(player + 0x14u) = EF_U32(player + 0x14u) + 1u;
    ch = EF_U32(player + 0x18u);
    while (count != 0) {
        if (EF_U32(ch + 4u) == 4)
            send_channel_volumes_112bd8(ch);
        count--;
        ch += 0x718u;
    }
    EF_U32(player + 0x14u) = EF_U32(player + 0x14u) - 1u;
}

/* Release sustain and stop notes mapped to the physical MIDI channel. */
static void stop_midi_channel_notes(ef_addr32 driver, uint32_t index)
{
    ef_addr32 sequence;
    uint32_t remaining;

    append_midi_event_111e40(driver, index | 0xb0u, 0x40u, 0);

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
uint32_t EF_CDECL AIL_API_lock_channel(ef_addr32 driver)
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

/* 0x114878. Release a locked MIDI channel, stop its active notes,
 * then restore the controller values of the sequence that owned it. */
void EF_CDECL AIL_API_release_channel(ef_addr32 driver, uint32_t channel)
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

/* 0x114994, 52 bytes. Record slot b of owner a as value c-1 (cdecl). */
void AIL_API_map_sequence_channel(ef_addr32 owner, uint32_t slot, uint32_t index)
{
    ef_addr32 entry;

    if (owner == 0)
        return;
    EF_U32(owner + 0x90u + slot * 4u) = index - 1u;
    entry = EF_U32(owner) + index * 4u;
    if (EF_U32(entry + 0x1cu) == 1u && EF_U32(entry + 0x5cu) != owner)
        EF_U32(entry + 0x5cu) = owner;
}

/* 0x1149e0, 178 bytes. Dispatch a MIDI event for a sound record (cdecl: record, port, status, data1, data2): with a non-zero port forward it to 0x1123a4; otherwise scale channel volume (controller 7) by the record's master volume at +0x1b0, offer it to the record's callback at +0x1a0 and, unless the callback consumes it, queue it in the event buffer; then flush. */
void AIL_API_send_channel_voice_message(ef_addr32 rec, uint32_t port, uint32_t status, uint32_t data1, int32_t data2)
{
    EF_U32(rec + 0x14u) += 1u;
    if (port == 0) {
        if ((status & 0xf0u) == 0xb0u && data1 == 7u) {
            data2 = (int32_t)EF_U32(rec + 0x1b0u) * data2 / 0x7f;
            if (data2 > 0x7f)
                data2 = 0x7f;
            if (data2 < 0)
                data2 = 0;
        }
        if (EF_U32(rec + 0x1a0u) == 0
            || guest_callptr5_x(EF_U32(rec + 0x1a0u), rec, 0, status, data1, (uint32_t)data2) == 0)
            append_midi_event_111e40(rec, status, data1, (uint32_t)data2);
    } else {
        guest_fn_1123a4_x(port, status, data1, (uint32_t)data2, 0);
    }
    send_pending_count_message_111df0(rec);
    EF_U32(rec + 0x14u) -= 1u;
}

/* 0x11288c, 88 bytes. Release every slot of a record whose id (+0x558) matches, then send the pending-count message. */
void release_matching_slots_11288c(ef_addr32 rec, uint32_t id)
{
    uint32_t slot;
    for (slot = rec; slot != rec + 0x80u; slot += 4u) {
        if (id == EF_U32(slot + 0x558u)) {
            guest_fn_1123a4_x(rec, EF_U32(slot + 0x558u) | 0x80u, EF_U32(slot + 0x5d8u), 0u, 0u);
            EF_U32(slot + 0x558u) = 0xffffffffu;
        }
    }
    send_pending_count_message_111df0(EF_U32(rec));
}
