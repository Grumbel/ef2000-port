/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* Buffers, rate and control lines of the serial port. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0x117e0c, 153 bytes. Program the serial port at obj+0x1c with a divisor derived from the rate (clamped 300..115200); returns the actual rate, or 0 when there is no port. */
int32_t set_serial_rate_117e0c(ef_addr32 obj, int32_t rate)
{
    int32_t divisor;
    int32_t actual;
    uint32_t base = EF_U32(obj + 0x1cu);

    if (base == 0)
        return 0;
    if (rate < 0x12c)
        rate = 0x12c;
    else if (rate > 0x1c200)
        rate = 0x1c200;
    divisor = 0x1c200 / rate;
    actual = 0x1c200 / divisor;
    disable_interrupts_11f2d3();
    outp_117b0c(EF_U32(obj + 0x1cu) + 3u, 0x83u);
    outp_117b0c(EF_U32(obj + 0x1cu) + 1u, (uint32_t)(divisor >> 8));
    outp_117b0c(EF_U32(obj + 0x1cu), (uint32_t)divisor & 0xffu);
    outp_117b0c(EF_U32(obj + 0x1cu) + 3u, 3u);
    enable_interrupts_11f2d5();
    return actual;
}

/* 0x117ea8, 44 bytes. Free the buffer of a record and clear the record. */
void clear_buffered_record_117ea8(ef_addr32 record)
{
    ef_addr32 buffer = EF_U32(record + 4u);

    if (buffer != 0) {
        guest_fn_fa9d2(buffer);
        EF_U32(record + 4u) = 0;
    }
    guest_fn_b3fb0(record, 0, 10);
}

/* 0x117ed4, 62 bytes. Attach an object to a holder, allocating the holder's block when missing, and reset the object's header words (last word set to the size); returns 1 on success. */
uint32_t attach_buffer_117ed4(ef_addr32 obj, ef_addr32 holder, uint16_t size)
{
    EF_U32(holder) = obj;
    if (EF_U32(holder + 4u) == 0) {
        EF_U32(holder + 4u) = guest_fn_e8733(1, size);
        if (EF_U32(holder + 4u) == 0)
            return 0;
    }
    EF_U16(obj) = 0;
    EF_U16(obj + 2u) = 0;
    EF_U16(obj + 4u) = 0;
    EF_U16(obj + 6u) = size;
    return 1;
}

/* 0x117f14, 82 bytes. Allocate the 0x1a-byte state block of a serial record. */
uint32_t alloc_serial_state_117f14(ef_addr32 record)
{
    ef_addr32 state = guest_fn_e8733(1, 0x1a);

    EF_U32(record + 0x2cu) = state;
    if (state == 0)
        return 0;
    EF_U16(state + 2u) = EF_U16(record + 0x1cu);
    EF_U16(state + 4u) = 0;
    guest_fn_b3fb0(state + 6u, 0, 10);
    guest_fn_b3fb0(state + 0x10u, 0, 10);
    return 1;
}

/* 0x1184c4, 92 bytes. Pop one byte from the ring buffer of a serial record, -1 if empty. */
int32_t ring_pop_1184c4(ef_addr32 record)
{
    ef_addr32 ring;
    uint32_t value;

    if (EF_U32(record + 0x1cu) == 0)
        return -1;
    ring = EF_U32(record + 0xau);
    if (EF_S16(ring + 4u) <= 0)
        return -1;
    disable_interrupts_11f2d3();
    value = EF_U8(EF_U32(record + 0xeu) + (uint32_t)(int32_t)EF_S16(ring));
    EF_U16(ring) = (uint16_t)(EF_U16(ring) + 1u);
    if (EF_U16(ring) == EF_U16(ring + 6u))
        EF_U16(ring) = 0;
    EF_U16(ring + 4u) = (uint16_t)(EF_U16(ring + 4u) - 1u);
    enable_interrupts_11f2d5();
    return (int32_t)value;
}

/* 0x1185ec, 117 bytes. Reset both ring buffers of a serial record and quiesce the port. */
void serial_reset_1185ec(ef_addr32 record)
{
    ef_addr32 ring;
    ef_addr32 state;
    uint32_t port = EF_U32(record + 0x1cu);

    if (port == 0)
        return;
    disable_interrupts_11f2d3();
    ring = EF_U32(record);
    EF_U16(ring + 4u) = 0;
    EF_U16(ring) = 0;
    EF_U16(ring + 2u) = 0;
    ring = EF_U32(record + 0xau);
    EF_U16(ring + 4u) = 0;
    EF_U16(ring) = 0;
    EF_U16(ring + 2u) = 0;
    state = EF_U32(record + 0x2cu);
    EF_U16(state + 4u) = (uint16_t)(EF_U16(state + 4u) & 0xfffdu);
    (void)(uint8_t)inp_9c430(EF_U32(record + 0x1cu) + 5u);
    (void)(uint8_t)inp_9c430(EF_U32(record + 0x1cu) + 6u);
    (void)(uint8_t)inp_9c430(EF_U32(record + 0x1cu) + 2u);
    (void)(uint8_t)inp_9c430(EF_U32(record + 0x1cu));
    enable_interrupts_11f2d5();
}

/* 0x118664, 47 bytes. Set or clear the hardware-flow flag of a serial record. */
void serial_set_flow_118664(ef_addr32 record, uint32_t enable)
{
    ef_addr32 state;

    if (enable != 0) {
        EF_U32(record + 0x14u) = 1;
        state = EF_U32(record + 0x2cu);
        EF_U16(state + 4u) = (uint16_t)(EF_U16(state + 4u) | 1u);
    } else {
        EF_U32(record + 0x14u) = enable;
        state = EF_U32(record + 0x2cu);
        EF_U16(state + 4u) = (uint16_t)(EF_U16(state + 4u) & 0xfffeu);
    }
}

/* 0x118694, 53 bytes. Set or clear bit 0 of the modem control register. */
void serial_set_dtr_118694(ef_addr32 record, uint32_t enable)
{
    uint32_t port = EF_U32(record + 0x1cu);
    uint32_t value;

    if (port == 0)
        return;
    value = (uint8_t)inp_9c430(port + 4u);
    value = enable != 0 ? (value | 1u) & 0xffu : (value & 0xfeu);
    outp_117b0c(EF_U32(record + 0x1cu) + 4u, value);
}

/* 0x1186cc, 53 bytes. Set or clear bit 1 of the modem control register. */
void serial_set_rts_1186cc(ef_addr32 record, uint32_t enable)
{
    uint32_t port = EF_U32(record + 0x1cu);
    uint32_t value;

    if (port == 0)
        return;
    value = (uint8_t)inp_9c430(port + 4u);
    value = enable != 0 ? (value | 2u) & 0xffu : (value & 0xfdu);
    outp_117b0c(EF_U32(record + 0x1cu) + 4u, value);
}

/* 0x118520, 29 bytes. True when the record has no entry or its entry holds zero. */
uint32_t entry_empty_118520(ef_addr32 record)
{
    ef_addr32 entry;

    if (EF_U32(record + 0x1cu) == 0)
        return 1;
    entry = EF_U32(record + 0xau);
    return EF_U16(entry + 4u) == 0;
}
