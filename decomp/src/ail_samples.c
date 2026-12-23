/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* State, volume and playback of the digital samples. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x105334, 40 bytes. If dword +0x54 is set, send message 0x402 through 0x101f88 and clear it. */
void stop_object_105334(ef_addr32 object)
{
    if (EF_U32(object + 0x54u) == 0)
        return;
    guest_fn_101f88(EF_U32(object), 0x402u, 0, 0);
    EF_U32(object + 0x54u) = 0;
}

/* 0x105da0, 149 bytes. Destroy a sound object: if it was started, stop it, clear its buffer, run 0x117a0f twice, trace 0xa; then trace its field 0xc, free the channel table (count at +0x60, 0x894 bytes each), the buffer and the 0x8c-byte record (cdecl, record on the stack). */
void destroy_sound_object_105da0(ef_addr32 rec)
{
    if (EF_U32(rec + 0x54u) != 0) {
        stop_object_105334(rec);
        clear_buffer_117aa2(rec);
        convert_dig_output_buffer_117a0f(rec, 0);
        convert_dig_output_buffer_117a0f(rec, 1);
        AIL_delay(0xa);
    }
    AIL_release_timer_handle(EF_U32(rec + 0xcu));
    nop_10483c();
    free_locked_memory(EF_U32(rec + 0x5cu), EF_U32(rec + 0x60u) * 0x894u);
    free_locked_memory(EF_U32(rec + 0x50u), EF_U32(rec + 0x4cu));
    free_locked_memory(rec, 0x8cu);
}

/* 0x106634, 16 bytes. Dword +4 = 1. */
#if defined(__WATCOMC__)
static void set_state_1_106634_original_sequence(void);
#pragma aux set_state_1_106634_original_sequence = \
    0x8b 0x44 0x24 0x04 0x85 0xc0 0x74 0x07 \
    0xc7 0x40 0x04 0x01 0x00 0x00 0x00 \
    __modify [eax]
#endif
void EF_CDECL AIL_API_release_sample_handle(ef_addr32 object)
{
#if defined(__WATCOMC__)
    (void)object;
    set_state_1_106634_original_sequence();
#else
    if (object != 0)
        EF_U32(object + 4u) = 1;
#endif
}

/* 0x106708, 13 bytes. Dword +4, or 0 for null. */
uint32_t EF_CDECL AIL_API_sample_status(ef_addr32 object)
{
    if (object == 0)
        return 0;
#if defined(__WATCOMC__)
    return *(uint32_t *)ef_guest_memory_ptr(object + 4u);
#else
    return EF_U32(object + 4u);
#endif
}

/* 0x106718, 37 bytes. Reset +0xc and +0x14, set +8 and +0x10. */
void AIL_API_set_sample_address(ef_addr32 object, uint32_t first, uint32_t second)
{
    if (object == 0)
        return;
    EF_U32(object + 0xcu) = 0;
    EF_U32(object + 0x14u) = 0;
    EF_U32(object + 8u) = first;
    EF_U32(object + 0x10u) = second;
}

/* 0x106740, 42 bytes. Update +0x34 / +0x38 and notify through 0x10535c when they change. */
void AIL_API_set_sample_type(ef_addr32 object, uint32_t first, uint32_t second)
{
    if (object == 0)
        return;
    if (first == EF_U32(object + 0x34u) && second == EF_U32(object + 0x38u))
        return;
    EF_U32(object + 0x34u) = first;
    EF_U32(object + 0x38u) = second;
    update_dig_sample_gain_10535c(object);
}

/* 0x10677c, 16 bytes. Dword +0x3c = value. */
#if defined(__WATCOMC__)
static void set_field_10677c_original_sequence(void);
#pragma aux set_field_10677c_original_sequence = \
    0x8b 0x44 0x24 0x04 0x85 0xc0 0x74 0x07 \
    0x8b 0x54 0x24 0x08 0x89 0x50 0x3c \
    __modify [eax edx]
#endif
void EF_CDECL AIL_API_set_sample_playback_rate(ef_addr32 object, uint32_t value)
{
#if defined(__WATCOMC__)
    (void)object;
    (void)value;
    set_field_10677c_original_sequence();
#else
    if (object != 0)
        EF_U32(object + 0x3cu) = value;
#endif
}

/* 0x10679c, 30 bytes. Update +0x40 and notify when it changes. */
void AIL_API_set_sample_volume(ef_addr32 object, uint32_t value)
{
    if (object == 0 || value == EF_U32(object + 0x40u))
        return;
    EF_U32(object + 0x40u) = value;
    update_dig_sample_gain_10535c(object);
}

/* 0x1067cc, 30 bytes. As 0x10679c for +0x44. */
void AIL_API_set_sample_pan(ef_addr32 object, uint32_t value)
{
    if (object == 0 || value == EF_U32(object + 0x44u))
        return;
    EF_U32(object + 0x44u) = value;
    update_dig_sample_gain_10535c(object);
}

/* 0x10682c, 16 bytes. Dword +0x30 = value. */
#if defined(__WATCOMC__)
static void set_field_10682c_original_sequence(void);
#pragma aux set_field_10682c_original_sequence = \
    0x8b 0x44 0x24 0x04 0x85 0xc0 0x74 0x07 \
    0x8b 0x54 0x24 0x08 0x89 0x50 0x30 \
    __modify [eax edx]
#endif
void EF_CDECL AIL_API_set_sample_loop_count(ef_addr32 object, uint32_t value)
{
#if defined(__WATCOMC__)
    (void)object;
    (void)value;
    set_field_10682c_original_sequence();
#else
    if (object != 0)
        EF_U32(object + 0x30u) = value;
#endif
}

/* 0x10683c, 62 bytes. */
void AIL_API_start_sample(ef_addr32 object)
{
    ef_addr32 entry;
    if (object == 0 || EF_U32(object + 4u) == 1)
        return;
    entry = object + (EF_U32(object + 0x28u) << 2);
    if (EF_U32(entry + 0x10u) == 0 || EF_U32(entry + 8u) == 0)
        return;
    EF_U32(entry + 0x18u) = 0;
    EF_U32(object + 4u) = 4;
    guest_fn_1052f0(EF_U32(object));
}

/* 0x10687c, 22 bytes. State 4 becomes 8. */
void EF_CDECL AIL_API_stop_sample(ef_addr32 object)
{
    if (object != 0 && EF_U32(object + 4u) == 4)
        EF_U32(object + 4u) = 8;
}

/* 0x106894, 33 bytes. State 8 becomes 4 and 0x1052f0 runs. */
void AIL_API_resume_sample(ef_addr32 object)
{
    if (object != 0 && EF_U32(object + 4u) == 8) {
        uint32_t handle = EF_U32(object);
        EF_U32(object + 4u) = 4;
        guest_fn_1052f0(handle);
    }
}

/* 0x106938, 28 bytes. cdecl: exchange +0x850; null object returns 0. */
uint32_t EF_CDECL AIL_API_register_EOS_callback(ef_addr32 object, uint32_t value)
{
    uint32_t old;
    if (object == 0)
        return 0;
    old = EF_U32(object + 0x850u);
    EF_U32(object + 0x850u) = value;
    return old;
}

/* 0x106988, 63 bytes. Store dword +0x68 and notify each of the +0x60 entries (0x894 bytes each) whose state is not 1. */
void AIL_API_set_digital_master_volume(ef_addr32 object, uint32_t value)
{
    int32_t i;
    EF_U32(object + 0x68u) = value;
    for (i = 0; i < EF_S32(object + 0x60u); ++i) {
        ef_addr32 entry = EF_U32(object + 0x5cu) + (uint32_t)i * 0x894u;
        if (EF_U32(entry + 4u) != 1)
            update_dig_sample_gain_10535c(entry);
    }
}
