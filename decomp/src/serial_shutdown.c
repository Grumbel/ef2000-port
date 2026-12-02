/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"

extern uint32_t g_serial_irq_code_lock;
extern uint32_t g_serial_receive_lock;
extern uint32_t g_serial_transmit_lock;
extern uint32_t g_serial_buffer_lock;
extern uint32_t g_serial_context_lock;
extern ef_addr32 g_serial_port_owners[4];

static void release_serial_lock(uint32_t *lock)
{
    if (*lock != 0) {
        finish_request_6b8(*lock);
        *lock = 0;
    }
}

/* 0x118290. Shut down the UART and release its buffers and locked ranges. */
void close_serial_driver_118290(ef_addr32 port)
{
    if (EF_U32(port + 0x1cu) == 0)
        return;

    disable_interrupts_11f2d3();
    release_hook_slot_7b4(EF_U32(port + 0x3cu));
    release_serial_lock(&g_serial_irq_code_lock);
    if (EF_U32(port + 0x2cu) != 0) {
        heap_free_find_fa9d2(EF_U32(port + 0x2cu));
        EF_U32(port + 0x2cu) = 0;
        release_serial_lock(&g_serial_buffer_lock);
    }

    outp_117b0c(EF_U32(port + 0x1cu) + 4u, 0);
    outp_117b0c(EF_U32(port + 0x1cu) + 1u, 0);
    outp_117b0c(EF_U32(port + 0x1cu) + 4u, EF_U32(port + 0x44u));
    if ((EF_U32(port + 0x28u) & EF_U32(port + 0x48u)) != 0) {
        uint32_t mask = inp_9c430(0x21u);
        outp_117b0c(0x21u, EF_U32(port + 0x28u) | mask);
    }
    outp_117b0c(EF_U32(port + 0x1cu) + 1u, EF_U32(port + 0x4cu));
    if ((EF_U32(port + 0x50u) & 0xf8u) != 0xc0u && EF_U32(port + 0x18u) != 0)
        outp_117b0c(EF_U32(port + 0x1cu) + 2u, 0);
    set_serial_rate_117e0c(port, EF_S32(port + 0x54u));
    outp_117b0c(EF_U32(port + 0x1cu) + 3u, EF_U32(port + 0x40u));

    clear_buffered_record_117ea8(port);
    release_serial_lock(&g_serial_transmit_lock);
    clear_buffered_record_117ea8(port + 0x0au);
    release_serial_lock(&g_serial_receive_lock);
    EF_U32((ef_addr32)(uintptr_t)g_serial_port_owners + EF_U32(port + 0x20u) * 4u) = 0;
    release_serial_lock(&g_serial_context_lock);

    fill_bytes_b3fb0(port, 0, 0x58u);
    /* The original reads the base again after zeroing the record. */
    inp_9c430(EF_U32(port + 0x1cu) + 2u);
    inp_9c430(EF_U32(port + 0x1cu));
    inp_9c430(EF_U32(port + 0x1cu) + 5u);
    inp_9c430(EF_U32(port + 0x1cu) + 6u);
    enable_interrupts_11f2d5();
}
