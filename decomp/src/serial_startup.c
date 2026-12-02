/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#include "ef_abi.h"
#include "ef_mem.h"

extern uint16_t g_serial_port_bases[4];
extern ef_addr32 g_serial_port_owners[4];
extern uint32_t g_serial_irq_code_lock;
extern uint32_t g_serial_receive_lock;
extern uint32_t g_serial_transmit_lock;
extern uint32_t g_serial_buffer_lock;
extern uint32_t g_serial_context_lock;

uint32_t serial_data_selector(void);
uint32_t serial_code_selector(void);
#ifdef __WATCOMC__
#pragma aux serial_data_selector = "xor eax,eax" "mov ax,ds" value [eax] modify [eax]
#pragma aux serial_code_selector = "xor eax,eax" "mov ax,cs" value [eax] modify [eax]
#endif

static uint32_t uart_read(ef_addr32 record, uint32_t reg)
{
    return inp_9c430(EF_U32(record + 0x1cu) + reg);
}

static void uart_write(ef_addr32 record, uint32_t reg, uint32_t value)
{
    outp_117b0c(EF_U32(record + 0x1cu) + reg, value);
}

/* 0x117f68. Allocate the serial rings, install the IRQ hook, and enable the UART. */
int32_t open_serial_driver_117f68(ef_addr32 record, uint32_t port,
                                 uint32_t options, uint32_t tx_size, uint32_t rx_size)
{
    uint32_t line_control, divisor, mask, code_selector;
    ef_addr32 handler;

    close_serial_driver_118290(record);
    if (port > 3u) {
        EF_U32(record + 0x1cu) = 0;
    } else {
        EF_U32(record + 0x24u) = (port & 1u) ? 0x0bu : 0x0cu;
        EF_U32(record + 0x28u) = (port & 1u) ? 8u : 16u;
        EF_U32(record + 0x1cu) = g_serial_port_bases[port];
    }
    if (EF_U32(record + 0x1cu) == 0 || g_serial_port_owners[port] != 0) {
        close_serial_driver_118290(record);
        return -1;
    }

    EF_U32(record + 0x20u) = port;
    g_serial_port_owners[port] = record;
    if (!alloc_serial_state_117f14(record) ||
        !attach_buffer_117ed4(EF_U32(record + 0x2cu) + 0x10u, record, (uint16_t)tx_size) ||
        !attach_buffer_117ed4(EF_U32(record + 0x2cu) + 0x06u, record + 0x0au, (uint16_t)rx_size)) {
        close_serial_driver_118290(record);
        return -2;
    }

    g_serial_transmit_lock = start_request_628(EF_U32(record + 0x04u),
                                              serial_data_selector(), (int32_t)tx_size);
    g_serial_receive_lock = start_request_628(EF_U32(record + 0x0eu),
                                             serial_data_selector(), (int32_t)rx_size);
    g_serial_buffer_lock = start_request_628(EF_U32(record + 0x2cu),
                                            serial_data_selector(), 0x1a);
    g_serial_context_lock = start_request_628((ef_addr32)(uintptr_t)g_serial_port_owners,
                                             serial_data_selector(), 0x160);
    g_serial_irq_code_lock = start_request_628(0x00117b00u, serial_code_selector(),
                                              0x117dec - 0x117b00);

    disable_interrupts_11f2d3();
    line_control = uart_read(record, 3);
    EF_U32(record + 0x40u) = line_control;
    uart_write(record, 3, line_control | 0x80u);
    divisor = uart_read(record, 1) << 8;
    divisor |= uart_read(record, 0);
    EF_U32(record + 0x54u) = divisor != 0 ? 115200u / divisor : 1200u;
    uart_write(record, 3, line_control & ~0x80u);
    EF_U32(record + 0x44u) = uart_read(record, 4);
    EF_U32(record + 0x48u) = inp_9c430(0x21u);
    EF_U32(record + 0x4cu) = uart_read(record, 1);
    EF_U32(record + 0x50u) = uart_read(record, 2);
    mask = inp_9c430(0x21u);
    outp_117b0c(0x21u, mask | EF_U32(record + 0x28u));
    uart_write(record, 4, 0);
    uart_write(record, 1, 0);
    uart_write(record, 2, 0);

    handler = handler_address_117dd8(port);
    code_selector = serial_code_selector();
    EF_U32(record + 0x3cu) = start_timer_734(EF_U32(record + 0x24u), code_selector,
                                           handler, code_selector);
    if (options & 1u) {
        uint32_t fifo = 0;

        uart_write(record, 2, 0xc1u);
        if ((uart_read(record, 2) & 0xf8u) == 0xc0u) {
            ef_addr32 state = EF_U32(record + 0x2cu);
            EF_U32(record + 0x18u) = 1;
            EF_U16(state + 4u) |= 8u;
            fifo = 0x41u;
        }
        uart_write(record, 2, fifo);
    }
    uart_write(record, 1, 0x0bu);
    uart_write(record, 4, 0x0bu);
    mask = ~EF_U32(record + 0x28u);
    mask &= inp_9c430(0x21u);
    outp_117b0c(0x21u, mask);
    uart_read(record, 2);
    uart_read(record, 0);
    uart_read(record, 5);
    uart_read(record, 6);
    enable_interrupts_11f2d5();
    serial_set_rts_1186cc(record, 1);
    serial_set_dtr_118694(record, 1);
    return 0;
}
