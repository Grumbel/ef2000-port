/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"

typedef struct {
    ef_addr32 driver;
    uint32_t reserved_04[4];
    uint32_t cursor;
    ef_addr32 override_table;
    ef_addr32 override_callback;
    ef_addr32 trigger_callback;
    ef_addr32 reset_callback;
    uint32_t reserved_28[4];
    uint32_t volume;
    uint32_t reserved_3c[8];
    uint32_t tick;
    uint32_t pending_ticks;
    uint32_t reserved_64;
    uint32_t interval;
    uint32_t next_tick;
    uint32_t reserved_70;
    uint32_t loop_cursors[4];
    int32_t loop_counts[4];
    uint32_t channel_map[16];
    uint8_t channel_cache[0x140];
    int32_t note_mute[16];
    uint8_t reserved_254[0x80];
    uint32_t next_override[16];
} ef_midi_sequence;

typedef struct {
    uint8_t reserved[0x20];
    uint32_t channel_lock[16];
    ef_addr32 lock_owner[16];
    uint8_t reserved_a0[0x40];
    ef_addr32 last_sequence[16];
    uint8_t reserved_120[0x40];
    uint32_t note_count[16];
    ef_addr32 event_callback;
    uint8_t reserved_1a4[12];
    uint32_t volume;
} ef_midi_driver;

EF_STATIC_ASSERT(midi_cache_offset, offsetof(ef_midi_sequence, channel_cache) == 0xd4);
EF_STATIC_ASSERT(midi_mute_offset, offsetof(ef_midi_sequence, note_mute) == 0x214);
EF_STATIC_ASSERT(midi_override_offset, offsetof(ef_midi_sequence, next_override) == 0x2d4);
EF_STATIC_ASSERT(midi_lock_owner_offset, offsetof(ef_midi_driver, lock_owner) == 0x60);
EF_STATIC_ASSERT(midi_event_callback_offset, offsetof(ef_midi_driver, event_callback) == 0x1a0);
EF_STATIC_ASSERT(midi_volume_offset, offsetof(ef_midi_driver, volume) == 0x1b0);

/* These original entries use caller-cleaned stack arguments. */
extern uint32_t guest_fn_103b08_stack(ef_addr32 driver);
extern void guest_fn_11288c_stack(ef_addr32 sequence, uint32_t channel);
extern void guest_fn_111e40_stack(ef_addr32 driver, uint32_t status,
                                  uint32_t data1, int32_t data2);
#ifdef __WATCOMC__
#pragma aux guest_fn_103b08_stack parm caller [] value [eax] modify [eax ebx ecx edx]
#pragma aux guest_fn_11288c_stack parm caller [] modify [eax ebx ecx edx]
#pragma aux guest_fn_111e40_stack parm caller [] modify [eax ebx ecx edx]
#endif

static void set_channel_lock(ef_addr32 sequence, ef_addr32 driver_addr,
                             ef_midi_driver *driver, uint32_t logical,
                             uint32_t channel, int32_t value)
{
    uint32_t logical_number = logical + 1;

    if (value >= 64) {
        uint32_t assigned;

        if (driver->channel_lock[channel] == 1)
            return;
        assigned = guest_fn_103b08_stack(driver_addr);
        if (assigned) {
            AIL_map_sequence_channel(sequence, logical_number, assigned);
            driver->lock_owner[assigned - 1] = sequence;
        }
    } else if (driver->channel_lock[channel] == 1) {
        guest_fn_11288c_stack(sequence, logical);
        AIL_release_channel(driver_addr, channel + 1);
        AIL_map_sequence_channel(sequence, logical_number, logical_number);
    }
}

static void start_loop(ef_midi_sequence *sequence, int32_t count)
{
    int slot;

    for (slot = 0; slot < 4; ++slot) {
        if (sequence->loop_counts[slot] == -1) {
            sequence->loop_counts[slot] = count;
            sequence->loop_cursors[slot] = sequence->cursor;
            return;
        }
    }
}

static void repeat_loop(ef_midi_sequence *sequence)
{
    int slot;

    for (slot = 3; slot >= 0; --slot) {
        int32_t count = sequence->loop_counts[slot];

        if (count == -1)
            continue;
        if (count == 1) {
            sequence->loop_counts[slot] = -1;
        } else {
            if (count != 0)
                sequence->loop_counts[slot] = (int32_t)((uint32_t)count - 1);
            sequence->cursor = sequence->loop_cursors[slot];
        }
        return;
    }
}

/* 0x1123a4, 1122 bytes. Apply XMIDI controllers before routing the event
 * through its mapped driver channel. Callback addresses in guest records
 * use the same caller-cleaned convention as the driver entry. */
void dispatch_midi_event_1123a4(ef_addr32 sequence_addr, uint32_t status,
                              uint32_t data1, int32_t value, uint32_t use_override)
{
    ef_midi_sequence *seq = ef_guest_memory_ptr(sequence_addr);
    ef_addr32 driver_addr = seq->driver;
    ef_midi_driver *driver = ef_guest_memory_ptr(driver_addr);
    uint32_t logical = status & 15;
    uint32_t event = status & 0xf0;
    uint32_t channel = seq->channel_map[logical];

    if (event == 0xb0 || event == 0xc0 || event == 0xe0)
        cache_midi_channel_event_1121e0(sequence_addr + offsetof(ef_midi_sequence, channel_cache),
                                       event | logical, data1, (uint32_t)value);

    if (event == 0xb0) {
        if (use_override && seq->next_override[logical] != UINT32_MAX) {
            value = (int32_t)seq->next_override[logical];
            seq->next_override[logical] = UINT32_MAX;
        }
        switch (data1) {
        case 6:
            dispatch_midi_event_1123a4(sequence_addr, event | logical, 100, 0, 0);
            dispatch_midi_event_1123a4(sequence_addr, event | logical, 101, 0, 0);
            dispatch_midi_event_1123a4(sequence_addr, event | logical, 38, 0, 0);
            break;
        case 7:
            value = (int32_t)(seq->volume * (uint32_t)value * driver->volume) / 0x3f01;
            if (value < 0)
                value = 0;
            if (value > 127)
                value = 127;
            break;
        case 108:
            if (seq->override_callback)
                seq->next_override[logical] = guest_callptr3_ret_x(
                    seq->override_callback, sequence_addr, logical, (uint32_t)value);
            break;
        case 109:
            AIL_branch_index(sequence_addr, (uint32_t)value);
            return;
        case 110:
            set_channel_lock(sequence_addr, driver_addr, driver, logical, channel, value);
            return;
        case 111:
            if (driver->channel_lock[channel] != 1)
                driver->channel_lock[channel] = value < 64 ? 0 : 2;
            return;
        case 115:
            seq->next_override[logical] = EF_U8(seq->override_table + (uint32_t)value);
            break;
        case 116:
            start_loop(seq, value);
            return;
        case 117:
            if (value >= 64)
                repeat_loop(seq);
            return;
        case 118:
            seq->tick = 0;
            seq->pending_ticks = 0;
            seq->next_tick = 0u - seq->interval;
            if (seq->reset_callback)
                guest_callptr4c_x(seq->reset_callback, driver_addr, sequence_addr, 0, 0);
            return;
        case 119:
            if (seq->trigger_callback)
                guest_callptr3_x(seq->trigger_callback, sequence_addr, logical, (uint32_t)value);
            return;
        }
    }

    if (driver->channel_lock[channel] == 1 && driver->lock_owner[channel] != sequence_addr)
        return;

    if (event == 0x90)
        ++driver->note_count[channel];
    else if (event == 0x80)
        --driver->note_count[channel];
    driver->last_sequence[channel] = sequence_addr;

    if (event == 0x90 && seq->note_mute[logical] >= 64)
        return;
    status = event | channel;
    if (!driver->event_callback ||
        !guest_callptr5_x(driver->event_callback, driver_addr, sequence_addr, status,
                          data1, (uint32_t)value))
        guest_fn_111e40_stack(driver_addr, status, data1, value);
}
