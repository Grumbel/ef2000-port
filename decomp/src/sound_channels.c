/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Channels and samples of the sound driver. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xd6fa8, 83 bytes. Allocate the text buffer of an object and fill it from the default text. */
void alloc_object_text_d6fa8(ef_addr32 object)
{
    uint32_t length = EF_U32(object + 0x18u);
    uint32_t text = 0;

    if (length == 0) {
        text = build_path_d7070(object);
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

/* 0xd70a0, 103 bytes. Claim a device slot for a priority, or evict the lowest-priority one. */
uint32_t claim_device_slot_d70a0(uint8_t priority)
{
    uint8_t best_slot = 0;
    uint8_t best_priority = 0x64;
    uint8_t slot;

    if (g_sfx_driver_ready == 0)
        return 0x0eu;

    for (slot = 0; slot < 10; ++slot) {
        if (device_state_is_2(slot)) {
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

/* 0xd73b8, 55 bytes. Run channel call 0x102858 on the driver channel (0..13)
 * with VALUE (EDX) as its second argument. */
void channel_call_102858_d73b8(uint8_t channel, uint32_t value)
{
    if (g_sfx_driver_ready != 0) {
        if (channel >= 0xe)
            ui_report_missing_record(0x0018f9c0u);
        trace_call_102858(EF_U32(0x00420dd0u + (uint32_t)channel * 4u), value);
    }
}

/* 0xd7458, 55 bytes. Run channel call 0x102824 on the driver channel (0..13)
 * with VALUE (EDX) as its second argument. */
void channel_call_102824_d7458(uint8_t channel, uint32_t value)
{
    if (g_sfx_driver_ready != 0) {
        if (channel >= 0xe)
            ui_report_missing_record(0x0018f9f0u);
        trace_call_102824(EF_U32(0x00420dd0u + (uint32_t)channel * 4u), value);
    }
}

/* 0xd7490, 61 bytes. Run channel call 0x1027a0 on the driver channel (0..13). */
void channel_call_1027a0_d7490(uint8_t channel)
{
    if (g_sfx_driver_ready != 0) {
        if (channel >= 0xe)
            guest_fatal_arg(0x0018fa18u, channel);
        guest_fn_1027a0(EF_U32(0x00420dd0u + (uint32_t)channel * 4u));
    }
}

/* 0xd74d0, 96 bytes. Start the driver channel and queue its follow-up request. */
void channel_start_d74d0(uint8_t channel)
{
    if (g_sfx_driver_ready != 0) {
        ef_addr32 object;
        uint32_t follow_up;

        if (channel >= 0xe)
            guest_fatal_arg(0x0018fa34u, channel);
        object = EF_U32(0x00420dd0u + (uint32_t)channel * 4u);
        trace_call_1027f8(object);
        follow_up = EF_U32(object + 8u);
        if (follow_up != 0)
            stack_range_104920(follow_up, EF_U32(object + 0x10u) - 1u);
        EF_U32(0x0015bad4u) = EF_U32(0x0015bad4u) + 1u;
    }
}

/* 0xd7530, 61 bytes. Run channel call 0x1027cc on the driver channel (0..13). */
void channel_call_1027cc_d7530(uint8_t channel)
{
    if (g_sfx_driver_ready != 0) {
        if (channel >= 0xe)
            guest_fatal_arg(0x0018fa50u, channel);
        trace_call_1027cc(EF_U32(0x00420dd0u + (uint32_t)channel * 4u));
    }
}

/* 0xd7704, 15 bytes. Add to the word at +0xf and return the new value. */
uint32_t add_word_d7704(ef_addr32 record, uint16_t delta)
{
    uint16_t sum = (uint16_t)(EF_U16(record + 0xfu) + delta);

    EF_U16(record + 0xfu) = sum;
    return sum;
}

/* 0xd77dc, 34 bytes. Scale -(a << 6) by the magnitude of b plus one, biased by 0x40. */
int32_t scale_by_magnitude_d77dc(int16_t a, int16_t b)
{
    int32_t magnitude = (int32_t)abs_a28f2((int32_t)b);
    int32_t numerator = -(int32_t)a;

    numerator <<= 6;
    return numerator / (magnitude + 1) + 0x40;
}

/* 0xd76f4, 5 bytes. */
void set_word_d76f4(ef_addr32 record, uint16_t value)
{
    EF_U16(record + 0xfu) = value;
}

/* 0xd76fc, 5 bytes. */
uint16_t get_word_d76fc(ef_addr32 record)
{
    return EF_U16(record + 0xfu);
}

/* 0xd7714, 5 bytes. */
void set_word_d7714(ef_addr32 record, uint16_t value)
{
    EF_U16(record + 0x11u) = value;
}

/* 0xd771c, 7 bytes. High word of the dword at +0xf, sign-extended. */
int32_t get_high_word_d771c(ef_addr32 record)
{
    return (int32_t)EF_U32(record + 0xfu) >> 16;
}

/* 0xd7730, 4 bytes. */
uint32_t get_dword_d7730(ef_addr32 record)
{
    return EF_U32(record + 0x13u);
}

/* 0xd7738, 9 bytes. */
uint32_t read_field_d7738(ef_addr32 record)
{
    return EF_U8(record + 0xeu);
}

/* 0xd7748, 9 bytes. */
uint32_t read_field_d7748(ef_addr32 record)
{
    return EF_U8(record + 0x17u);
}

/* 0xd7754, 4 bytes. */
uint32_t get_dword_d7754(ef_addr32 record)
{
    return EF_U32(record + 0x18u);
}

/* 0xd7758, 4 bytes. */
void set_dword_d7758(ef_addr32 record, uint32_t value)
{
    EF_U32(record + 0x18u) = value;
}

/* 0xd775c, 4 bytes. */
uint32_t get_dword_d775c(ef_addr32 record)
{
    return EF_U32(record + 0x1cu);
}

/* 0xd7800, 4 bytes. */
void set_dword_d7800(ef_addr32 record, uint32_t value)
{
    EF_U32(record + 0x20u) = value;
}

/* 0xd7594, 50 bytes. With byte 0x15bac4 set, 0x1028f4(dword 0x420dd0[AL]) equals 2. */
uint8_t device_state_is_2(uint8_t index)
{
    if (g_sfx_driver_ready != 0 && trace_call_1028f4(EF_U32(0x00420dd0u + (uint32_t)index * 4u)) == 2u)
        return 1;
    return 0;
}

/* 0xd75fc, 49 bytes. As 0xd7594, comparing with 4. */
uint8_t device_state_is_4(uint8_t index)
{
    if (g_sfx_driver_ready != 0)
        return (uint8_t)(trace_call_1028f4(EF_U32(0x00420dd0u + (uint32_t)index * 4u)) == 4u);
    return 0;
}

/* 0xd7724, 11 bytes. Word +0x11 += DX; return the signed high word of dword +0xf. */
int32_t add_to_word_11(ef_addr32 record, uint16_t delta)
{
    EF_U16(record + 0x11u) = (uint16_t)(EF_U16(record + 0x11u) + delta);
    return EF_S32(record + 0xfu) >> 16;
}
