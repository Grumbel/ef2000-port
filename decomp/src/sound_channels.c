/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Channels and samples of the sound driver. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xd6fa8, 83 bytes. Load the data of a sample record from its file, whose
 * size is looked up when the record has no length yet. */
void load_sample_file(ef_addr32 object)
{
    uint32_t length = EF_U32(object + 0x18u);
    uint32_t text = 0;

    if (length == 0) {
        text = sample_file_path(object);
        length = guest_callptr_eax_ret_x(g_resource_size_hook, text);
        if (length == 0)
            return;
    }
    EF_U32(object + 0x1cu) = guest_fn_c3f70(length);
    if (EF_U32(object + 0x1cu) == 0)
        ui_report_missing_record(0x0018f96cu);
    if (EF_U32(object + 0x18u) == 0) {
        EF_U32(object + 0x18u) = length;
        guest_callptr_eaxedx_x(g_resource_load_hook, (uint32_t)text, (uint32_t)(EF_U32(object + 0x1cu)));
    }
}

/* 0xd70a0, 103 bytes. Claim one of the first ten sample channels: a free
 * one, or the one with the lowest priority when that is below PRIORITY.
 * Returns 0xe when there is none. */
uint32_t claim_sample_channel(uint8_t priority)
{
    uint8_t best_slot = 0;
    uint8_t best_priority = 0x64;
    uint8_t slot;

    if (g_sfx_driver_ready == 0)
        return 0x0eu;

    for (slot = 0; slot < 10; ++slot) {
        if (sample_channel_is_done(slot)) {
            g_sample_priorities[slot] = priority;
            return slot;
        }
    }

    /* AL is zero after the last unsuccessful probe. Ties go to the
     * highest numbered channel. */
    for (slot = 0; slot < 10; ++slot) {
        if (g_sample_priorities[slot] <= best_priority) {
            best_priority = g_sample_priorities[slot];
            best_slot = slot;
        }
    }

    if (best_priority >= priority)
        return 0x0eu;
    /* ORIGINAL BUG: the new priority is stored at the loop-exit index, not at best_slot. */
    g_sample_priorities[slot] = priority;
    return best_slot;
}

/* 0xd73b8, 55 bytes. "ChangeSampleVolume": set the volume (EDX) of a channel
 * (0..13). */
void change_sample_volume(uint8_t channel, uint32_t value)
{
    if (g_sfx_driver_ready != 0) {
        if (channel >= 0xe)
            ui_report_missing_record(0x0018f9c0u);
        AIL_set_sample_volume(EF_U32(0x00420dd0u + (uint32_t)channel * 4u), value);
    }
}

/* 0xd7458, 55 bytes. "ChangeSampleRate": set the playback rate (EDX) of a
 * channel (0..13). */
void change_sample_rate(uint8_t channel, uint32_t value)
{
    if (g_sfx_driver_ready != 0) {
        if (channel >= 0xe)
            ui_report_missing_record(0x0018f9f0u);
        AIL_set_sample_playback_rate(EF_U32(0x00420dd0u + (uint32_t)channel * 4u), value);
    }
}

/* 0xd7490, 61 bytes. "StopSample": pause a channel (0..13). */
void stop_sample(uint8_t channel)
{
    if (g_sfx_driver_ready != 0) {
        if (channel >= 0xe)
            guest_fatal_arg(0x0018fa18u, channel);
        guest_fn_1027a0(EF_U32(0x00420dd0u + (uint32_t)channel * 4u));
    }
}

/* 0xd74d0, 96 bytes. "EndSample": end the sample of a channel (0..13),
 * unlock its memory and count it in 0x15bad4. */
void end_sample(uint8_t channel)
{
    if (g_sfx_driver_ready != 0) {
        ef_addr32 object;
        uint32_t follow_up;

        if (channel >= 0xe)
            guest_fatal_arg(0x0018fa34u, channel);
        object = EF_U32(0x00420dd0u + (uint32_t)channel * 4u);
        AIL_end_sample(object);
        follow_up = EF_U32(object + 8u);
        if (follow_up != 0)
            unlock_memory(follow_up, EF_U32(object + 0x10u) - 1u);
        EF_U32(0x0015bad4u) = EF_U32(0x0015bad4u) + 1u;
    }
}

/* 0xd7530, 61 bytes. "ResumeSample": go on playing a paused channel (0..13). */
void resume_sample(uint8_t channel)
{
    if (g_sfx_driver_ready != 0) {
        if (channel >= 0xe)
            guest_fatal_arg(0x0018fa50u, channel);
        AIL_resume_sample(EF_U32(0x00420dd0u + (uint32_t)channel * 4u));
    }
}

/* 0xd7704, 15 bytes. Add to the playback rate of a sample and return the new
 * rate. */
uint32_t add_to_sample_rate(ef_addr32 record, uint16_t delta)
{
    uint16_t sum = (uint16_t)(EF_U16(record + 0xfu) + delta);

    EF_U16(record + 0xfu) = sum;
    return sum;
}

/* 0xd77dc, 34 bytes. Pan of a sound at A to the side and B ahead: 0x40 is
 * the middle. */
int32_t pan_from_direction(int16_t a, int16_t b)
{
    int32_t magnitude = (int32_t)abs_a28f2((int32_t)b);
    int32_t numerator = -(int32_t)a;

    numerator <<= 6;
    return numerator / (magnitude + 1) + 0x40;
}

/* 0xd76f4, 5 bytes. Set the playback rate. */
void set_sample_rate(ef_addr32 record, uint16_t value)
{
    EF_U16(record + 0xfu) = value;
}

/* 0xd76fc, 5 bytes. Playback rate in Hz. */
uint16_t get_sample_rate(ef_addr32 record)
{
    return EF_U16(record + 0xfu);
}

/* 0xd7714, 5 bytes. Set the volume. */
void set_sample_volume(ef_addr32 record, uint16_t value)
{
    EF_U16(record + 0x11u) = value;
}

/* 0xd771c, 7 bytes. Volume, sign-extended. */
int32_t get_sample_volume(ef_addr32 record)
{
    return (int32_t)EF_U32(record + 0xfu) >> 16;
}

/* 0xd7730, 4 bytes. Squared distance at which the sample fades out; 1 for no
 * fading. */
uint32_t get_sample_range(ef_addr32 record)
{
    return EF_U32(record + 0x13u);
}

/* 0xd7738, 9 bytes. Priority on the channels. */
uint32_t get_sample_priority(ef_addr32 record)
{
    return EF_U8(record + 0xeu);
}

/* 0xd7748, 9 bytes. Whether the sample must not start again while it plays. */
uint32_t sample_plays_alone(ef_addr32 record)
{
    return EF_U8(record + 0x17u);
}

/* 0xd7754, 4 bytes. Length of the data in bytes. */
uint32_t get_sample_length(ef_addr32 record)
{
    return EF_U32(record + 0x18u);
}

/* 0xd7758, 4 bytes. Set the length of the data. */
void set_sample_length(ef_addr32 record, uint32_t value)
{
    EF_U32(record + 0x18u) = value;
}

/* 0xd775c, 4 bytes. Address of the data. */
uint32_t get_sample_data(ef_addr32 record)
{
    return EF_U32(record + 0x1cu);
}

/* 0xd7800, 4 bytes. Set the pan. */
void set_sample_pan(ef_addr32 record, uint32_t value)
{
    EF_U32(record + 0x20u) = value;
}

/* 0xd7594, 50 bytes. Whether the sample on a channel is done (AIL status 2). */
uint8_t sample_channel_is_done(uint8_t index)
{
    if (g_sfx_driver_ready != 0 && AIL_sample_status(EF_U32(0x00420dd0u + (uint32_t)index * 4u)) == 2u)
        return 1;
    return 0;
}

/* 0xd75fc, 49 bytes. Whether a channel plays (AIL status 4). */
uint8_t sample_channel_is_playing(uint8_t index)
{
    if (g_sfx_driver_ready != 0)
        return (uint8_t)(AIL_sample_status(EF_U32(0x00420dd0u + (uint32_t)index * 4u)) == 4u);
    return 0;
}

/* 0xd7724, 11 bytes. Add to the volume of a sample and return the new
 * volume. */
int32_t add_to_sample_volume(ef_addr32 record, uint16_t delta)
{
    EF_U16(record + 0x11u) = (uint16_t)(EF_U16(record + 0x11u) + delta);
    return EF_S32(record + 0xfu) >> 16;
}
