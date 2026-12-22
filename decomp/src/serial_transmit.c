/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The transmit side of the network serial link: packets leave the UART as
 * seven segments, the CRC running over segments 3 to 6. */

#include "ef_abi.h"
#include "ef_mem.h"
#include "ef_globals.h"

#define EF_S8(a) (*(int8_t *)ef_guest_memory_ptr((ef_addr32)(a)))

#define UART_DATA 0u
#define UART_IER 1u
#define UART_LCR 3u
#define IER_TRANSMIT 0x02u
#define LCR_BREAK 0x40u

#define CRC_TABLE 0x0015f0f8u

/* Segment pointer and length pairs; 3 is the packet header, 4 its data. */
#define SEGMENTS 0x0015eee8u
#define SEGMENT_POINTER(n) EF_U32(SEGMENTS + (uint32_t)(n) * 8u)
#define SEGMENT_LENGTH(n) EF_U32(SEGMENTS + (uint32_t)(n) * 8u + 4u)
#define SEGMENT_CRC 5
#define SEGMENT_COUNT 7

/* The packet queue: 32-byte entries at 0x135870 holding the next entry's
 * index (byte +3 of the record at +0, -1 ends the queue), the header (+8)
 * and the data (+0xc). Sent packets are logged in a byte ring. */
#define QUEUE_RECORD(n) EF_U32(0x00135870u + (uint32_t)(n) * 32u)
#define QUEUE_HEADER(n) EF_U32(0x00135878u + (uint32_t)(n) * 32u)
#define QUEUE_DATA(n) EF_U32(0x0013587cu + (uint32_t)(n) * 32u)
#define SENT_LOG 0x0015eff6u

static void send_byte(void)
{
	uint8_t value = EF_U8(g_serial_tx_pointer);

	g_serial_tx_pointer++;
	g_serial_tx_sent++;
	outp_117b0c(g_serial_io_base + UART_DATA, value);
	if (g_serial_tx_segment > 2)
		g_serial_tx_crc = (g_serial_tx_crc << 8) ^ EF_U32(CRC_TABLE + ((value ^ (g_serial_tx_crc >> 24)) & 0xffu) * 4u);
}

static void stop_transmit_interrupt(void)
{
	outp_117b0c(g_serial_io_base + UART_IER, inp_9c430(g_serial_io_base + UART_IER) & 0xfdu);
}

/* 0xdf7b4, 786 bytes. UART transmit-ready handler: send the next byte of
 * the current segment (with the FIFO, as many as fit, framing segments one
 * at a time), and at the end of a segment move to the next. After segment
 * 1 the line control is restored, after 4 the CRC is saved for segment 5,
 * and after 6 the packet is logged and the next queued packet set up and
 * started (a break on the line marks its start when framed). With the
 * queue empty or transmission off the transmit interrupt is disabled. */
void transmit_serial_df7b4(void)
{
	uint32_t count;
	uint8_t next;

	if (g_serial_tx_active == 0u) {
		stop_transmit_interrupt();
		return;
	}

	if (g_serial_fifo_mode == 0u) {
		send_byte();
		g_serial_tx_left--;
	} else {
		count = g_serial_fifo_size;
		if (count > g_serial_tx_left)
			count = g_serial_tx_left;
		if (g_serial_framed != 0u && (g_serial_tx_segment < 2 || g_serial_tx_segment > 5))
			count = 1;
		g_serial_tx_left -= count;
		for (; count != 0u; count--)
			send_byte();
	}
	if (g_serial_tx_left != 0u)
		return;

	g_serial_tx_segment++;
	if (g_serial_framed != 0u && g_serial_tx_segment == 1)
		outp_117b0c(g_serial_io_base + UART_LCR, EF_U8(g_serial_settings + 5u));
	if (g_serial_tx_segment == SEGMENT_CRC)
		g_serial_tx_saved_crc = g_serial_tx_crc;
	if (g_serial_tx_segment != SEGMENT_COUNT) {
		g_serial_tx_pointer = SEGMENT_POINTER(g_serial_tx_segment);
		g_serial_tx_left = SEGMENT_LENGTH(g_serial_tx_segment);
		return;
	}

	/* The packet is out: log it and start the next one. */
	EF_U8(SENT_LOG + g_serial_sent_index) = g_serial_tx_packet;
	g_serial_sent_index++;
	next = EF_U8(QUEUE_RECORD(g_serial_tx_packet) + 3u);
	if (next == 0xffu) {
		stop_transmit_interrupt();
		g_serial_tx_active = 0;
		return;
	}
	g_serial_tx_packet = next;
	g_serial_tx_crc = 0xffffffffu;
	SEGMENT_POINTER(3) = QUEUE_HEADER(next) + 5u;
	SEGMENT_POINTER(4) = QUEUE_DATA(next);
	SEGMENT_LENGTH(4) = EF_U16(QUEUE_HEADER(next) + 9u);
	g_serial_tx_segment = 0;
	g_serial_tx_pointer = SEGMENT_POINTER(0);
	g_serial_tx_left = SEGMENT_LENGTH(0);
	if (g_serial_framed != 0u)
		outp_117b0c(g_serial_io_base + UART_LCR, EF_U8(g_serial_settings + 5u) | LCR_BREAK);
	g_serial_tx_sent = 0;
	g_serial_tx_pointer++;
	outp_117b0c(g_serial_io_base + UART_DATA, EF_U8(g_serial_tx_pointer - 1u));
}
