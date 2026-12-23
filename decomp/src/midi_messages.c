/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Messages for the MIDI driver. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xd5fc8, 52 bytes. When the flag at 0x15b968 is set, trace-call 0x1033c8 with the pointer at 0x420a6c and the value, and remember the low byte at 0x420a71. */
void note_value_d5fc8(uint32_t value)
{
    if (g_midi_driver_ready != 0) {
        trace_call_1033c8(g_midi_driver, value);
        g_ui_status_flag_b = (uint8_t)value;
    }
}

/* 0xd6024, 53 bytes. Send two controller messages on each of the 16 MIDI channels (reset sequence). */
void midi_reset_channels_d6024(void)
{
    int32_t ch;

    for (ch = 0; ch < 16; ch++) {
        guest_fn_d605c_x((uint32_t)ch | 0xb0u, 0x40, 0);
        guest_fn_d605c_x((uint32_t)ch | 0xb0u, 0x7b, 0x7f);
    }
}

/* 0x1052f0, 67 bytes. Once per record: send message 0x401 with the two words at +0x14 and +0x18 (cdecl, record on the stack). */
void send_record_size_message_1052f0(ef_addr32 rec)
{
    uint16_t buf[6] = { 0, 0, 0, 0, 0, 0 };
    if (EF_U32(rec + 0x54u) == 0) {
        buf[2] = EF_U16(rec + 0x14u);
        buf[3] = EF_U16(rec + 0x18u);
        guest_fn_101f88(EF_U32(rec), 0x401u, (uint32_t)(uintptr_t)buf, 0);
        EF_U32(rec + 0x54u) = 1;
    }
}

/* 0x111df0, 77 bytes. If a pending count is set at +0x1a8, send message 0x502 with it and clear the count and +0x1ac (cdecl, record on the stack). */
void send_pending_count_message_111df0(ef_addr32 rec)
{
    uint16_t buf[6] = { 0, 0, 0, 0, 0, 0 };
    if (EF_S32(rec + 0x1a8u) > 0) {
        buf[2] = EF_U16(rec + 0x1a8u);
        guest_fn_101f88(EF_U32(rec), 0x502u, (uint32_t)(uintptr_t)buf, 0);
        EF_U32(rec + 0x1a8u) = 0;
        EF_U32(rec + 0x1acu) = 0;
    }
}

/* 0x111e40, 146 bytes. Append a MIDI event (status, data1 and, for three-byte events, data2) to the record's buffer at +8 (offset 0x100, fill count at +0x1ac), flushing first when it would overflow 0x200 bytes (cdecl, 4 stack args). */
void append_midi_event_111e40(ef_addr32 rec, uint32_t status, uint32_t data1, uint32_t data2)
{
    uint32_t length;
    length = midi_data_length_111d98(status);
    if (length + EF_U32(rec + 0x1acu) > 0x200u)
        send_pending_count_message_111df0(rec);
    EF_U8(EF_U32(rec + 8u) + EF_U32(rec + 0x1acu) + 0x100u) = (uint8_t)status;
    EF_U32(rec + 0x1acu) += 1u;
    EF_U8(EF_U32(rec + 8u) + EF_U32(rec + 0x1acu) + 0x100u) = (uint8_t)data1;
    EF_U32(rec + 0x1acu) += 1u;
    if (length == 3u) {
        EF_U8(EF_U32(rec + 8u) + EF_U32(rec + 0x1acu) + 0x100u) = (uint8_t)data2;
        EF_U32(rec + 0x1acu) += 1u;
    }
    EF_U32(rec + 0x1a8u) += 1u;
}

/* 0x111ed4, 76 bytes. Queue a raw MIDI block (at most 0x200 bytes) into the record's buffer, flushing before and after (cdecl: record, data, length). */
void append_midi_block_111ed4(ef_addr32 rec, ef_addr32 data, uint32_t length)
{
    send_pending_count_message_111df0(rec);
    guest_memmove_109e6f(EF_U32(rec + 8u) + 0x100u, data, length > 0x200u ? 0x200u : length);
    EF_U32(rec + 0x1a8u) += 1u;
    send_pending_count_message_111df0(rec);
}

/* 0x112048, 408 bytes. Read a stored MIDI channel value: program change (0xc0), pitch bend (0xe0, two 7-bit halves) or a controller (0xb0) from the per-channel tables; -1 when unknown. */
uint32_t get_channel_value_112048(ef_addr32 player, uint32_t status, uint32_t controller)
{
    ef_addr32 slot = player + (status & 0xfu) * 4u;
    uint32_t type = status & 0xf0u;

    if (type == 0xc0)
        return EF_U32(slot);
    if (type == 0xe0)
        return (EF_U32(slot + 0x80u) << 7) | EF_U32(slot + 0x40u);
    if (type == 0xb0) {
        switch (controller) {
        case 0x01: return EF_U32(slot + 0x280u);
        case 0x06: return EF_U32(slot + 0x440u);
        case 0x07: return EF_U32(slot + 0x2c0u);
        case 0x0a: return EF_U32(slot + 0x300u);
        case 0x0b: return EF_U32(slot + 0x340u);
        case 0x40: return EF_U32(slot + 0x380u);
        case 0x5b: return EF_U32(slot + 0x3c0u);
        case 0x5d: return EF_U32(slot + 0x400u);
        case 0x6b: return EF_U32(slot + 0x140u);
        case 0x6e: return EF_U32(slot + 0xc0u);
        case 0x6f: return EF_U32(slot + 0x100u);
        case 0x70: return EF_U32(slot + 0x180u);
        case 0x72: return EF_U32(slot + 0x1c0u);
        case 0x73: return EF_U32(slot + 0x200u);
        case 0x77: return EF_U32(slot + 0x240u);
        default: break;
        }
    }
    return 0xffffffffu;
}
