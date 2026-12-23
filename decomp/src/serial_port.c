/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The serial port: setup, status, transmit and interrupt. */

#include "ef_abi.h"
#include "ef_globals.h"
#include "ef_mem.h"

/* 0xdf738, 122 bytes. Poll the modem status register (port dword 0x15eed0 + 6, saved in byte 0x15eed4): in mode 2 (byte 0x13579a) with the delta bit 0 set, mirror the CTS bit 4 onto bit 1 of the next register (clear it when CTS is low; set it when CTS is high and byte 0x15ef28 allows). Sets byte 0x13581e when carrier detect (bit 7) is low and byte 0x13578c is set. */
void poll_modem_status_df738(void)
{
    uint32_t base = g_serial_io_base;
    uint32_t st = inp_9c430(base + 6u) & 0xffu;
    EF_U8(0x0015eed4u) = (uint8_t)st;
    if (g_network_driver_mode == 2u && (st & 1u)) {
        if ((st & 0x10u) == 0u) {
            outp_117b0c(base + 1u, (inp_9c430(base + 1u) & 0xfdu));
        } else if (g_serial_tx_active != 0u) {
            outp_117b0c(base + 1u, (inp_9c430(base + 1u) & 0xffu) | 2u);
        }
    }
    if ((EF_U8(0x0015eed4u) & 0x80u) == 0u && g_comms_initialized != 0u)
        g_comms_initialize_flag_2 = 1u;
}

/* 0xdfeb8, 145 bytes. Line status interrupt: keep the error bits (port base
 * + 5) in byte 0x15eed5. A framing error counts as a line error and moves a
 * receiver that waits for a packet on to state 2. Any other status in state
 * 3 with the link up reports link event 5 and starts the receive packet
 * again (0xdf65c). */
void handle_line_status(void)
{
    uint32_t st = ((inp_9c430(g_serial_io_base + 5u) & 0xffu) >> 1) & 0xfu;
    EF_U8(0x0015eed5u) = (uint8_t)st;
    if ((EF_U8(0x0015eed5u) & 8u) != 0u) {
        if (g_serial_receive_state == 1u) {
            g_serial_sync_match = 1u;
            g_serial_sync_timeout = 0xeu;
            g_serial_receive_state = 2u;
        }
        g_serial_error_run = 0u;
        g_serial_line_errors = (uint16_t)(g_serial_line_errors + 1u);
        return;
    }
    if (g_serial_receive_state == 3u && g_serial_link_up != 0u) {
        g_serial_link_event = 5u;
        (void)restart_receive_packet();
    }
}

/* 0xdff4c, 24 bytes. Poll the serial line status register (port dword 0x15eed0 + 5): when its data-ready bit is set call the receive handler 0xdfac8. */
void poll_serial_dff4c(void)
{
    if (inp_9c430(g_serial_io_base + 5u) & 1u)
        receive_serial_dfac8();
}

/* 0xe06ac, 77 bytes. Set the serial divisor for the state record at dword 0x15eec0: take the divisor word from the table at 0xdf290 indexed by byte +0xa, store it at +0xc, set byte +5 = 3, open the divisor latch (base + 3 = 0x80), write the low and high divisor bytes to base and base + 1 and set the line control (base + 3) to 3. */
void set_serial_divisor_e06ac(void)
{
    ef_addr32 st = g_serial_settings;
    uint32_t div = EF_U16(0x000df290u + (uint32_t)EF_U8(st + 0xau) * 2u);
    uint32_t base;
    EF_U8(st + 5u) = 3u;
    EF_U16(st + 0xcu) = (uint16_t)div;
    outp_117b0c(g_serial_io_base + 3u, 0x80u);
    base = g_serial_io_base;
    outp_117b0c(base, div & 0xffu);
    outp_117b0c(base + 1u, (div >> 8) & 0xffu);
    outp_117b0c(base + 3u, 3u);
}

/* 0xe0930, 81 bytes. Program the serial port at base dword 0x15eed0 (nothing when it is zero): clear the modem control (base + 4), set the interrupt enable from byte 0x15eeac, open the divisor latch (base + 3 = 0x80), write the divisor bytes 0x15eeae/0x15eeaf (base and base + 1), close the latch (base + 3 = 0x7f) and set the line control from byte 0x15eead. */
void init_serial_port_e0930(void)
{
    uint32_t base = g_serial_io_base;
    if (base == 0u)
        return;
    outp_117b0c(base + 4u, 0u);
    outp_117b0c(g_serial_io_base + 1u, EF_U8(0x0015eeacu));
    outp_117b0c(g_serial_io_base + 3u, 0x80u);
    base = g_serial_io_base;
    outp_117b0c(base, EF_U8(0x0015eeaeu));
    outp_117b0c(base + 1u, EF_U8(0x0015eeafu));
    outp_117b0c(base + 3u, 0x7fu);
    outp_117b0c(base + 3u, EF_U8(0x0015eeadu));
}

/* 0xe0a90, 116 bytes. Shut down the serial port: restore the interrupt mask, release the hook slot and re-init. Returns 1 in AL. */
uint32_t shutdown_serial_port_e0a90(void)
{
	if (g_serial_io_base == 0) {
		return 1;
	}
	if (g_serial_settings != 0) {
		if (EF_U8(0x15f0f6) == 0) {
			uint32_t port = EF_U32(0x15eec4);
			uint32_t v = inp_9c430(port);

			outp_117b0c(port, (v & 0xff) | EF_U8(0x15eec8));
		}
		g_serial_settings = 0;
	}
	if (EF_U32(0x15eea8) != 0xffffffffu) {
		release_hook_slot_7b4(EF_U32(0x15eea8));
		EF_U32(0x15eea8) = 0xffffffffu;
	}
	init_serial_port_e0930();
	g_serial_io_base = 0;
	return 1;
}

/* 0xe10a0, 63 bytes. Send the text at TEXT (EAX) to the serial port at base dword 0x15eed0: remember the pointer in dword 0x15f690, set byte 0x15f694 = 1 and, while characters remain, wait for the line status register (base + 5) to show the transmitter ready (bit 0x20) and write the next character. The text pointer variable itself is not advanced. */
void send_serial_text_e10a0(ef_addr32 text)
{
    ef_addr32 p = text;
    g_serial_command_text = text;
    g_serial_command_pending = 1u;
    if (EF_U8(p) == 0u)
        return;
    do {
        while ((inp_9c430(g_serial_io_base + 5u) & 0x20u) == 0u)
            ;
        outp_117b0c(g_serial_io_base, EF_U8(p));
        p++;
    } while (EF_U8(p) != 0u);
}

/* 0x117b18, 198 bytes. Transmit pump of a serial port record P (EAX; I/O base at +0x1c, ring buffer record at +0, data at +4, flow control flag at +0x14, FIFO flag at +0x18, status record at +0x2c). With flow control on, bit 1 of the status word at +4 follows the modem line CTS (inb base+6 bit 4). When the transmitter holding register is empty (inb base+5 bit 5) send up to 16 bytes (1 without FIFO) from the ring: head word at +0, count word at +4, wrap size at +6. */
void pump_serial_transmit_117b18(ef_addr32 p)
{
    ef_addr32 base;
    ef_addr32 ring;
    uint32_t limit;
    uint32_t sent = 0u;
    if (EF_U32(p + 0x1cu) == 0u)
        return;
    if (EF_U32(p + 0x14u) != 0u) {
        ef_addr32 st = EF_U32(p + 0x2cu);
        if ((uint8_t)(inp_9c430(EF_U32(p + 0x1cu) + 6u) & 0x10u) == 0u) {
            EF_U16(st + 4u) = (uint16_t)(EF_U16(st + 4u) | 2u);
            return;
        }
        EF_U16(st + 4u) = (uint16_t)(EF_U16(st + 4u) & ~2u);
    }
    base = EF_U32(p + 0x1cu);
    if ((uint8_t)(inp_9c430(base + 5u) & 0x20u) == 0u)
        return;
    limit = EF_U32(p + 0x18u) != 0u ? 0x10u : 1u;
    ring = EF_U32(p);
    while ((int16_t)EF_U16(ring + 4u) > 0) {
        uint8_t b;
        int16_t head = (int16_t)EF_U16(ring);
        EF_U16(ring) = (uint16_t)(EF_U16(ring) + 1u);
        b = EF_U8(EF_U32(p + 4u) + (uint32_t)(int32_t)head);
        if (EF_U16(ring) == EF_U16(ring + 6u))
            EF_U16(ring) = 0u;
        EF_U16(ring + 4u) = (uint16_t)(EF_U16(ring + 4u) - 1u);
        sent = (sent + 1u) & 0xffu;
        outp_117b0c(EF_U32(p + 0x1cu), b);
        if ((int16_t)EF_U16(ring + 4u) <= 0)
            return;
        if ((int32_t)sent >= (int32_t)limit)
            return;
    }
}

/* 0x117bfc, 314 bytes. Serial port interrupt service for the channel record REC (port base at +0x1c, state block at +0x2c, receive ring descriptor at +0xa with buffer +0xe, transmit-enable at +0x14): mark the state flags |= 0x10, then loop on the interrupt identification register (port+2) until no interrupt is pending, handling modem status (0: CTS low sets flag 2, CTS high with flag 2 set calls the transmit pump 0x117b18), THR empty (2: pump), received data (4: drain the receiver into the ring while the line status (port+5) shows data and the ring is not full) and line status (6: read port+5). Finishes by sending end-of-interrupt (0x20 to port 0x20); the same EOI is sent when the record has no port or state block. */
void serial_interrupt_117bfc(uint32_t rec)
{
    uint32_t port, st;
    if (rec == 0u)
        return;
    port = EF_U32(rec + 0x1cu);
    st = EF_U32(rec + 0x2cu);
    if (port == 0u || st == 0u) {
        outp_117b0c(0x20u, 0x20u);
        return;
    }
    EF_U16(st + 4u) = (uint16_t)(EF_U16(st + 4u) | 0x10u);
    for (;;) {
        uint32_t iir = inp_9c430(EF_U32(rec + 0x1cu) + 2u) & 0xffu;
        uint32_t id = iir & 7u;
        if (iir & 1u)
            break;
        if (id > 6u)
            continue;
        switch (id) {
        case 0: {
            uint32_t ms = inp_9c430(EF_U32(rec + 0x1cu) + 6u) & 0xffu;
            if (EF_U32(rec + 0x14u) == 0u)
                break;
            if ((ms & 0x10u) == 0u) {
                EF_U16(EF_U32(rec + 0x2cu) + 4u) = (uint16_t)(EF_U16(EF_U32(rec + 0x2cu) + 4u) | 2u);
            } else if (EF_U16(EF_U32(rec + 0x2cu) + 4u) & 2u) {
                pump_serial_transmit_117b18(rec);
            }
            break;
        }
        case 2:
            pump_serial_transmit_117b18(rec);
            break;
        case 4:
            while (inp_9c430(EF_U32(rec + 0x1cu) + 5u) & 1u) {
                uint32_t b = inp_9c430(EF_U32(rec + 0x1cu));
                uint32_t q = EF_U32(rec + 0xau);
                if ((int16_t)EF_U16(q + 4u) < (int16_t)EF_U16(q + 6u)) {
                    uint16_t idx = EF_U16(q + 2u);
                    EF_U16(q + 2u) = (uint16_t)(idx + 1u);
                    EF_U8(EF_U32(rec + 0xeu) + (uint32_t)(int32_t)(int16_t)idx) = (uint8_t)b;
                    if (EF_U16(q + 2u) == EF_U16(q + 6u))
                        EF_U16(q + 2u) = 0u;
                    EF_U16(q + 4u) = (uint16_t)(EF_U16(q + 4u) + 1u);
                }
            }
            break;
        case 6:
            (void)inp_9c430(EF_U32(rec + 0x1cu) + 5u);
            break;
        default:
            break;
        }
    }
    outp_117b0c(0x20u, 0x20u);
}

/* 0x117dd8, 50 bytes. Return the code address (EAX; EDX is set to the code
 * segment) of the interrupt handler of serial port INDEX (0..3): 0x117d38,
 * 0x117d5c, 0x117d80 or 0x117da4, or 0 for any larger index. */
uint32_t serial_interrupt_handler(uint32_t index)
{
    static const uint32_t tbl[4] = { 0x00117d38u, 0x00117d5cu, 0x00117d80u, 0x00117da4u };
    return index > 3u ? 0u : tbl[index];
}

/* 0x118428, 98 bytes. Queue byte CH in the transmit ring of a serial record
 * (buffer at +4; write position at +2, fill count at +4 and size at +6 of
 * the ring) and start sending. Returns 1 on success or when the port is
 * closed, 0 when the ring is full. */
uint32_t serial_put_byte(uint32_t obj, uint32_t ch)
{
    uint32_t q;
    int16_t head;
    if (EF_U32(obj + 0x1cu) == 0u)
        return 1u;
    q = EF_U32(obj);
    if (EF_U16(q + 4u) == EF_U16(q + 6u))
        return 0u;
    disable_interrupts_11f2d3();
    head = (int16_t)EF_U16(q + 2u);
    EF_U16(q + 2u) = (uint16_t)(EF_U16(q + 2u) + 1u);
    EF_U8(EF_U32(obj + 4u) + (uint32_t)(int32_t)head) = (uint8_t)ch;
    if (EF_U16(q + 2u) == EF_U16(q + 6u))
        EF_U16(q + 2u) = 0u;
    EF_U16(q + 4u) = (uint16_t)(EF_U16(q + 4u) + 1u);
    pump_serial_transmit_117b18(obj);
    enable_interrupts_11f2d5();
    return 1u;
}

/* 0xdf2b0, 51 bytes. Baud rate of the current rate index: 115200 divided by
 * its divisor. */
int32_t serial_baud_rate(void)
{
    uint32_t index = g_serial_parity_index;

    if (index >= 8)
        return 0;
    return (int32_t)0x1c200 / (int32_t)EF_U16(0x000df290u + index * 2u);
}

/* 0xdf4f4, 360 bytes. Take a packet buffer from the free list (count at
 * 0x15eff4, indices at 0x15ef70) and start receiving into it. Returns 0 with
 * the reason in the low byte of g_serial_link_detail when there is none
 * (0x11), one is already in use (0x12), the receiver is busy (0x13) or the
 * link is down (0x14). */
uint8_t take_receive_packet(void)
{
    uint32_t edx = g_serial_link_detail;
    uint32_t shifted = edx << 8;
    ef_addr32 entry;
    int32_t sel;

    g_modem_hangup_running = 1;
    g_serial_receive_state = 0;
    EF_U8(0x0015f093u) = 0;
    g_serial_rx_segment = 0;
    if (EF_U8(0x0015eff4u) == 0) {
        EF_U8(0x0015f093u) = 1;
        g_modem_hangup_running = 0;
        g_serial_link_detail = shifted + 0x11u;
        return 0;
    }
    if (g_serial_rx_packet != -1) {
        g_modem_hangup_running = 0;
        g_serial_link_detail = shifted + 0x12u;
        return 0;
    }
    if (g_serial_receive_state != 0) {
        g_modem_hangup_running = 0;
        g_serial_link_detail = shifted + 0x13u;
        return 0;
    }
    if (g_serial_link_up == 0) {
        g_modem_hangup_running = 0;
        g_serial_link_detail = shifted + 0x14u;
        return 0;
    }
    EF_U8(0x0015eff4u) = (uint8_t)(EF_U8(0x0015eff4u) - 1);
    g_serial_rx_packet = EF_U8(0x0015ef70u + EF_U8(0x0015eff4u));
    sel = g_serial_rx_packet;
    entry = 0x00135870u + (uint32_t)sel * 32u;
    g_serial_rx_header = EF_U32(entry + 8u);
    g_serial_line_status_port = EF_U32(entry + 8u) + 5u;
    EF_U32(0x0015ef3cu) = EF_U32(entry + 12u);
    g_serial_rx_pointer = g_serial_line_status_port;
    g_serial_rx_left = EF_U32(0x0015ef38u);
    EF_U8(EF_U32(entry) + 1u) = 3;
    if (g_serial_framed != 0) {
        g_serial_receive_state = 1;
    } else {
        g_serial_receive_state = 2;
        g_serial_sync_match = 1;
        g_serial_sync_timeout = 0x1f6;
    }
    g_modem_hangup_running = 0;
    g_serial_link_detail = edx;
    return 1;
}

/* 0xdf65c, 218 bytes. Start receiving into the current packet buffer from
 * its beginning. Returns 0 with a reason in g_serial_link_detail when there
 * is no buffer (0x22) or the link is down (0x21). */
uint8_t restart_receive_packet(void)
{
    int32_t sel = g_serial_rx_packet;
    uint32_t pos = g_serial_link_detail << 8;
    ef_addr32 entry;
    ef_addr32 sub;

    if (sel == -1) {
        g_serial_link_detail = pos + 0x22u;
        return 0;
    }
    if (g_serial_link_up == 0) {
        g_serial_link_detail = pos + 0x21u;
        return 0;
    }
    entry = 0x00135870u + (uint32_t)sel * 32u;
    g_serial_rx_header = EF_U32(entry + 8u);
    g_serial_line_status_port = EF_U32(entry + 8u) + 5u;
    EF_U32(0x0015ef3cu) = EF_U32(entry + 12u);
    g_serial_rx_pointer = g_serial_line_status_port;
    g_serial_rx_left = EF_U32(0x0015ef38u);
    sub = EF_U32(entry);
    EF_U8(sub + 1u) = 3;
    if (g_serial_framed != 0) {
        g_serial_receive_state = 1;
    } else {
        g_serial_receive_state = 2;
        g_serial_sync_match = 1;
        g_serial_sync_timeout = 0x1f6;
    }
    g_serial_rx_segment = 0;
    return 1;
}

/* 0xe0b10, 92 bytes. Search the modem reply at 0x15f5fd (length byte at
 * 0x15f684) for the text, ignoring case; on a hit remember its position at
 * 0x15f68c, set 0x15f695 and return 1. */
uint32_t find_modem_reply(ef_addr32 text)
{
    uint32_t len, pos, i;
    int32_t limit;
    if (g_serial_discard_count == 0u)
        return 0u;
    len = strlen_ds(text);
    pos = 0x0015f5fdu;
    limit = (int32_t)g_serial_discard_count - (int32_t)len;
    for (i = 0; (int32_t)i <= limit; i++, pos++) {
        if (compare_nocase_10901d(pos, text, len) == 0) {
            g_serial_reply_text = pos;
            g_serial_reply_pending = 1u;
            return 1u;
        }
    }
    return 0u;
}
