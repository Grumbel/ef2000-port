/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

/* The transmit side of the network serial link: packets leave the UART as
 * seven segments, the CRC running over segments 3 to 6. */

#include "ef_abi.h"
#include "ef_mem.h"

#define EF_S8(a) (*(int8_t *)ef_guest_memory_ptr((ef_addr32)(a)))

#define PORT_BASE EF_U32(0x0015eed0u)
#define UART_DATA 0u
#define UART_IER 1u
#define UART_LCR 3u
#define IER_TRANSMIT 0x02u
#define LCR_BREAK 0x40u
#define LINE_SETTINGS EF_U32(0x0015eec0u) /* +5 line control byte */

#define TX_ACTIVE EF_U8(0x0015ef28u)
#define TX_SEGMENT EF_S8(0x0015ef29u)
#define TX_POINTER EF_U32(0x0015ef20u)
#define TX_LEFT EF_U32(0x0015ef24u)
#define TX_SENT EF_U16(0x0015f09eu)
#define TX_CRC EF_U32(0x0015ef30u)
#define TX_SAVED_CRC EF_U32(0x0015ef2cu)
#define USE_FIFO EF_U8(0x0015f099u)
#define FIFO_SIZE EF_U32(0x0015f0a4u)
#define FRAMED EF_U8(0x0015f0a2u) /* framing segments go out one byte at a time */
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
#define CURRENT_PACKET EF_U8(0x0015f077u)
#define QUEUE_RECORD(n) EF_U32(0x00135870u + (uint32_t)(n) * 32u)
#define QUEUE_HEADER(n) EF_U32(0x00135878u + (uint32_t)(n) * 32u)
#define QUEUE_DATA(n) EF_U32(0x0013587cu + (uint32_t)(n) * 32u)
#define SENT_LOG 0x0015eff6u
#define SENT_INDEX EF_U8(0x0015f076u)

static void send_byte(void)
{
	uint8_t value = EF_U8(TX_POINTER);

	TX_POINTER++;
	TX_SENT++;
	outp_117b0c(PORT_BASE + UART_DATA, value);
	if (TX_SEGMENT > 2)
		TX_CRC = (TX_CRC << 8) ^ EF_U32(CRC_TABLE + ((value ^ (TX_CRC >> 24)) & 0xffu) * 4u);
}

static void stop_transmit_interrupt(void)
{
	outp_117b0c(PORT_BASE + UART_IER, inp_9c430(PORT_BASE + UART_IER) & 0xfdu);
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

	if (TX_ACTIVE == 0u) {
		stop_transmit_interrupt();
		return;
	}

	if (USE_FIFO == 0u) {
		send_byte();
		TX_LEFT--;
	} else {
		count = FIFO_SIZE;
		if (count > TX_LEFT)
			count = TX_LEFT;
		if (FRAMED != 0u && (TX_SEGMENT < 2 || TX_SEGMENT > 5))
			count = 1;
		TX_LEFT -= count;
		for (; count != 0u; count--)
			send_byte();
	}
	if (TX_LEFT != 0u)
		return;

	TX_SEGMENT++;
	if (FRAMED != 0u && TX_SEGMENT == 1)
		outp_117b0c(PORT_BASE + UART_LCR, EF_U8(LINE_SETTINGS + 5u));
	if (TX_SEGMENT == SEGMENT_CRC)
		TX_SAVED_CRC = TX_CRC;
	if (TX_SEGMENT != SEGMENT_COUNT) {
		TX_POINTER = SEGMENT_POINTER(TX_SEGMENT);
		TX_LEFT = SEGMENT_LENGTH(TX_SEGMENT);
		return;
	}

	/* The packet is out: log it and start the next one. */
	EF_U8(SENT_LOG + SENT_INDEX) = CURRENT_PACKET;
	SENT_INDEX++;
	next = EF_U8(QUEUE_RECORD(CURRENT_PACKET) + 3u);
	if (next == 0xffu) {
		stop_transmit_interrupt();
		TX_ACTIVE = 0;
		return;
	}
	CURRENT_PACKET = next;
	TX_CRC = 0xffffffffu;
	SEGMENT_POINTER(3) = QUEUE_HEADER(next) + 5u;
	SEGMENT_POINTER(4) = QUEUE_DATA(next);
	SEGMENT_LENGTH(4) = EF_U16(QUEUE_HEADER(next) + 9u);
	TX_SEGMENT = 0;
	TX_POINTER = SEGMENT_POINTER(0);
	TX_LEFT = SEGMENT_LENGTH(0);
	if (FRAMED != 0u)
		outp_117b0c(PORT_BASE + UART_LCR, EF_U8(LINE_SETTINGS + 5u) | LCR_BREAK);
	TX_SENT = 0;
	TX_POINTER++;
	outp_117b0c(PORT_BASE + UART_DATA, EF_U8(TX_POINTER - 1u));
}
