/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Records of the MIDI sequences. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x112bbc, 25 bytes. Reset the state of a MIDI sequence and set its event
 * pointer (+0x14) to the start of the events, 8 bytes into the chunk at
 * +0x10. */
void rewind_sequence(ef_addr32 rec)
{
    reset_sequence_state(rec);
    EF_U32(rec + 0x14u) = EF_U32(rec + 0x10u) + 8u;
}

/* 0x113398, 96 bytes. Release a record container: trace each 0x718-byte element, trace field 0xc, free the element array and the 0x1d4-byte container (cdecl, container on the stack). */
void release_record_array_113398(ef_addr32 ctx)
{
    int32_t i = 0;
    uint32_t offset = 0;
    if (EF_S32(ctx + 0x1cu) > 0) {
        do {
            AIL_end_sequence(EF_U32(ctx + 0x18u) + offset);
            i++;
            offset += 0x718u;
        } while (i < EF_S32(ctx + 0x1cu));
    }
    AIL_release_timer_handle(EF_U32(ctx + 0xcu));
    free_locked_memory(EF_U32(ctx + 0x18u), EF_U32(ctx + 0x1cu) * 0x718u);
    free_locked_memory(ctx, 0x1d4u);
}

/* 0x113c24, 86 bytes. Copy a path to 0x17e1d8 and cut the extension (cdecl). */
void AIL_API_set_GTL_filename_prefix(ef_addr32 path)
{
    uint32_t i;
    uint32_t length;

    copy_string_9d749(0x0017e1d8u, path);
    length = strlen_ds(0x0017e1d8u);
    for (i = length - 1u; i != 0; i--) {
        uint8_t c = EF_U8(0x0017e1d8u + i);

        if (c == 0x5c) {
            length = strlen_ds(0x0017e1d8u) - 1u;
            if (i == length)
                EF_U8(0x0017e1d8u + length) = 0;
            return;
        }
        if (c == 0x2e) {
            EF_U8(0x0017e1d8u + i) = 0;
            return;
        }
    }
}

/* 0x113cf4, 27 bytes. Trace-call a non-null record and mark its field 4 as 1. */
void trace_and_mark_113cf4(ef_addr32 rec)
{
    if (rec != 0) {
        AIL_stop_sequence(rec);
        EF_U32(rec + 4u) = 1;
    }
}

/* 0x11402c, 42 bytes. Start a record that is not yet state 1: trace-call it, reset its table record and link, and set state 4 (cdecl, record on the stack). */
void AIL_API_start_sequence(ef_addr32 rec)
{
    if (rec != 0 && EF_U32(rec + 4u) != 1u) {
        AIL_stop_sequence(rec);
        rewind_sequence(rec);
        EF_U32(rec + 4u) = 4;
    }
}

/* 0x1141b0, 95 bytes. Start a ramp of the value at +0x48 to a target over time; sets the per-step delta at +0x54. */
void AIL_API_set_sequence_tempo(ef_addr32 obj, int32_t target, int32_t time)
{
    if (obj == 0)
        return;
    EF_U32(EF_U32(obj) + 0x14u) += 1u;
    EF_S32(obj + 0x4cu) = target;
    if (EF_S32(obj + 0x48u) != target) {
        if (time == 0) {
            EF_S32(obj + 0x48u) = target;
        } else {
            int32_t span = (int32_t)abs_a28f2(EF_S32(obj + 0x48u) - target);
            EF_S32(obj + 0x50u) = 0;
            EF_S32(obj + 0x54u) = (time * 1000) / span;
        }
    }
    EF_U32(EF_U32(obj) + 0x14u) -= 1u;
}

/* 0x1141a0, 16 bytes. Store a value at +0x2c of a record when the record exists. */
void AIL_API_set_sequence_loop_count(ef_addr32 stack_record,
                             uint32_t stack_value)
{
    if (stack_record != 0)
        EF_U32(stack_record + 0x2cu) = stack_value;
}
